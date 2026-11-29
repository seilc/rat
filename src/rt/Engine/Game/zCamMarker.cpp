#include "xCommon.h"
#include "zCamMarker.h"

#include "containers.h"
#include "xBound.h"
#include "xCam.h"
#include "xCamAsset.h"
#include "xColor.h"
#include "xDebugTweak.h"
#include "xDraw.h"
#include "xEnt.h"
#include "xGlobals.h"
#include "xMath.h"
#include "xMath3.h"
#include "xMovePoint.h"
#include "xstransvc.h"
#include "zBase.h"
#include "zCam.h"
#include "zCam2Player.h"
#include "zCamPool.h"
#include "zCamSplineCommonMix.h"
#include "zEvent.h"
#include "zGlobals.h"
#include "zNPCBaseIN2.h"
#include "zOtherAsset.h"
#include "zPlayerConstrainer.h"
#include "zScene.h"

#include <stdio.h>
#include <string.h>

namespace {
bool activated;
struct zCamWidget;
zCamWidget* widget_cam;

void debug_update();

struct zCamWidget : xCam
{
    bool transitioning;
    bool restore_original;
    const xCamAsset* asset;
    F32 time;
    F32 end_time;
    F32 start_fov;
    F32 end_fov;
    xVec3 start_loc;
    xQuat start_dir;
    xQuat end_dir;
    F32 last_s;
    xEnt* target_ent;
    xMat4x3 end_mat;
    xMat4x3 original_mat;

    virtual F32 getCameraPlayerAudioBias() const { return 1.0f; }

    virtual void create()
    {
        xCam::create();
        coord_type = XCAM_COORD_CART;
        orient_type = XCAM_ORIENT_QUAT;
        transitioning = false;
        asset = NULL;
        target_ent = NULL;

        cfg_common.priority = 192;
        cfg_common.blend_time = 0.0f;
    }

    virtual void start()
    {
        xCam::start();
        original_mat = mat;
        activated = true;
        restore_original = false;

        coord_to_local(spatial.coord.cart, mat.pos);
        orient_to_local(spatial.orient.quat, mat);

        if (transitioning) start_transition();
        refresh_mat();
    }

    virtual void stop()
    {
        activated = false;
        transitioning = false;
        target_ent = NULL;
        xCam::stop();
        if (restore_original)
            mat = original_mat;
    }

    virtual void update(xScene&, F32 dt)
    {
        if (end_time <= 0.0f) {
            return;
        }

        time += dt;

        refresh_end_mat();

        if (time >= end_time) {
            finish_transition();
            return;
        }

        F32 t = time / end_time;
        F32 s = xSCurve(t);
        blend(fov, start_fov, end_fov, s);
        blend(spatial.coord.cart, start_loc, end_mat.pos, s);

        F32 qs = (s - last_s) / (1.0f - last_s);
        blend(spatial.orient.quat, start_dir, end_dir, qs);
        start_dir = spatial.orient.quat;

        last_s = s;

        refresh_mat();
    }

    void transition(const xCamAsset* asset, F32 time, xEnt* target_ent)
    {
        this->asset = asset;
        this->target_ent = target_ent;
        end_time = time > 0.0f ? time : asset->trans_time;

        this->time = 0.0f;
        last_s = 0.0f;
        refresh_end_mat();
        if (started())
            start_transition();
        transitioning = true;
    }

    void refresh_end_mat()
    {
        if (!target_ent) {
            end_mat.right = asset->right;
            end_mat.up = asset->up;
            end_mat.at = asset->at;
        } else {
            const xVec3& target = xEntGetFrame(target_ent)->pos;
            xVec3 at = {
                spatial.coord.cart.x - target.x,
                spatial.coord.cart.y - target.y,
                spatial.coord.cart.z - target.z
            };

            xMat3x3LookVec(&end_mat, &at);
        }

        end_mat.pos = asset->pos;
        xQuatFromMat(&end_dir, &end_mat);
    }

    void start_transition()
    {
        if (end_time <= 0.0f) {
            finish_transition();
            return;
        }

        start_fov = fov;
        start_loc = spatial.coord.cart;
        start_dir = spatial.orient.quat;
        end_fov = (PI / 180.0f) * asset->fov;
    }

    void finish_transition()
    {
        mat = end_mat;
        fov = (PI / 180.0f) * asset->fov;
        coord_to_local(spatial.coord.cart, mat.pos);
        orient_to_local(spatial.orient.quat, mat);
        refresh_mat();
    }
};

xCamAsset static_cam_asset;

void activate_camera(const xCamAsset& a, xEnt* ent)
{
#if DEBUG || RELEASE
    if (widget_cam->asset) {
        ((xCamAsset*)widget_cam->asset)->valid_flags &= ~0x1;
    }
#endif

    if (!activated) {
        widget_cam->cfg_common.blend_time = 0.0f;
        zCamAdd(*widget_cam, true);
        activated = true;
    }

    widget_cam->transition(&a, 0.0f, ent);
    debug_update();
}

void deactivate_camera(bool force_cut, bool restore_original)
{
    if (activated) {
#if DEBUG || RELEASE
        if (widget_cam->asset) {
            ((xCamAsset*)widget_cam->asset)->valid_flags &= ~0x1;
        }
#endif

        widget_cam->cfg_common.blend_time = force_cut ? 0.0f : widget_cam->asset->trans_time;
        widget_cam->restore_original = restore_original;
        zCamRemove(*widget_cam, force_cut);
    }

    debug_update();
}

#if DEBUG || RELEASE
void refresh_active_camera(const tweak_info& info)
{
    xCamAsset& a = *(xCamAsset*)info.context;
    if (widget_cam->asset != &a) return;
    if (!widget_cam->transitioning) return;
    if (widget_cam->time < widget_cam->end_time) return;
    widget_cam->transition(&a, 0.0f, NULL);
}

void on_change_active(const tweak_info& info)
{
    xCamAsset& a = *(xCamAsset*)info.context;
    if (activated && widget_cam->asset == &a)
        deactivate_camera(true, true);
    else
        activate_camera(a, NULL);
}

void on_deactivate(const tweak_info&)
{
    deactivate_camera(true, true);
}

void on_change_direction(const tweak_info& info)
{
    xCamAsset& a = *(xCamAsset*)info.context;
    xVec3& rdir = (xVec3&)a.cam_follow;
    xVec3 dir = { (PI / 180.0f) * rdir.x, (PI / 180.0f) * rdir.y, (PI / 180.0f) * rdir.z };
    xVec3 olddir = dir;
    dir.x = xrmod(dir.x); dir.z = xrmod(dir.z);
    if (dir.x != olddir.x) rdir.x = (180.0f / PI) * dir.x;
    if (dir.z != olddir.z) rdir.z = (180.0f / PI) * dir.z;

    xMat3x3 mat;
    xMat3x3Euler(&mat, &dir);
    a.right = mat.right;
    a.up = mat.up;
    a.at = mat.at;
    refresh_active_camera(info);
}

void add_tweaks(const char* prefix, xCamAsset& a)
{
    xASSERT_GE_L(264, sizeof(a.cam_follow), sizeof(xVec3));

    xMat3x3 mat; mat.right = a.right; mat.up = a.up; mat.at = a.at;
    xVec3& dir = (xVec3&)a.cam_follow;
    xMat3x3GetEuler(&mat, &dir);
    dir.x = (180.0f / PI) * dir.x; dir.y = (180.0f / PI) * dir.y; dir.z = (180.0f / PI) * dir.z;

    static const tweak_callback cb_active = { on_change_active };
    static const tweak_callback cb_refresh = { refresh_active_camera };
    static const tweak_callback cb_direction = { on_change_direction };

    xAUTOTWEAK_FLAG(prefix, "\001Active", &a.valid_flags, 1, &cb_active, &a, 0);

    xAUTOTWEAK(prefix, "blend time", &a.trans_time, 0.0f, 100.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "fov", &a.fov, 10.0f, 170.0f, &cb_refresh, &a, 0, false);
    xAUTOTWEAK(prefix, "location ", &a.pos, 0, 0, &cb_refresh, &a, 0, false);
    xAUTOTWEAK(prefix, "direction \001yaw", &dir.x, -1e9f, 1e9f, &cb_direction, &a, 0, false);
    xAUTOTWEAK(prefix, "direction pitch", &dir.y, -89.9f, 89.9f, &cb_direction, &a, 0, false);
    xAUTOTWEAK(prefix, "direction roll", &dir.z, -1e9f, 1e9f, &cb_direction, &a, 0, false);
}

void on_explode_tweaks(const tweak_info& info)
{
    xCamAsset& a = *(xCamAsset*)info.context;
    char prefix[128];
    memcpy(prefix, info.name.text, info.name.size);
    strcpy(prefix + info.name.size, "|");
    add_tweaks(prefix, a);
}

void add_tweak_stub(xCamAsset& a)
{
    static tweak_callback cb_explode = tweak_callback::create_expand(on_explode_tweaks);

    char name[128];
    sprintf(name, "Camera|Widgets|%s", xSTAssetNameOrID(a.id));
    xTWEAK_BRANCH(name, &cb_explode, &a, 2);

    a.valid_flags &= ~0x1;
}

char active_camera_name[64];

void add_global_tweaks()
{
    xTWEAK_REMOVE("Camera|Widgets");
    debug_update();

    static const tweak_callback cb_deactivate = { on_deactivate };

    xTWEAK_MESSAGE("Camera|Widgets|\001Globals|\001Currently Active", active_camera_name, NULL, NULL, 0);
    xTWEAK_MESSAGE("Camera|Widgets|\001Globals|\001Deactivate", "Go!", &cb_deactivate, NULL, 0);
}

void debug_update()
{
    if (!activated || !widget_cam->asset)
        strcpy(active_camera_name, "None");
    else {
        ((xCamAsset*)widget_cam->asset)->valid_flags |= 0x1;
        strcpy(active_camera_name, xSTAssetNameOrID(widget_cam->asset->id));
    }
}
#else
void add_tweak_stub(xCamAsset&) {}
void add_global_tweaks() {}
void debug_update() {}
#endif

} // namespace

void zCamMarkerActivateCamera(const xCamAsset& a, xEnt* ent)
{
    activate_camera(a, ent);
}

void zCamMarkerSceneEnter()
{
    widget_cam = new (eMemStaticType_0, eMemMgrTag_Camera) zCamWidget;
    widget_cam->create();
    activated = false;

    add_global_tweaks();
}

void zCamMarkerReset()
{
    if (activated)
        zCamRemove(*widget_cam, true);
    activated = false;
}

void zCamMarkerInit(xBase* b, xCamAsset* asset)
{
    xBaseInit(b, asset);

    xASSERT_L(371, b);

    if (b->linkCount) {
        b->link = (xLinkAsset*)(asset + 1);
    }

    b->eventFunc = zCamMarkerEventCB;
    ((zCamMarker*)b)->asset = asset;

    add_tweak_stub(*asset);
}

void zCamMarkerSave(zCamMarker* m, xSerial* s)
{
    xBaseSave(m, s);
    xASSERT_L(389, m);
    xASSERT_L(390, s);
}

void zCamMarkerLoad(zCamMarker* m, xSerial* s)
{
    xBaseLoad(m, s);
    xASSERT_L(398, m);
    xASSERT_L(399, s);
}

void zCamMarkerEventCB(xBase*, xBase* to, U32 toEvent, const F32*, xBase* toParamWidget, U32)
{
    xASSERT_L(406, to);

    switch (toEvent) {
    case eEventOn:
    case eEventSwitch:
        DBprintf(DBML_DBG, "CAMERA: CamMarker Activating\n");
        activate_camera(*((zCamMarker*)to)->asset, (xEnt*)toParamWidget);
        break;

    case eEventEndConversation:
        xFAIL_ONCE_L(419, "%s", "DESIGN: Old Style Cameras no longer support the End Conversation event");
        break;
    }
}

void zStaticCameraAsset_Init(xBase& data, xDynAsset& asset, size_t)
{
    zStaticCameraAsset_Init((zStaticCameraObject*)&data, (zStaticCameraAsset*)&asset);
}

void zStaticCameraAsset_Init(zStaticCameraObject* object, zStaticCameraAsset* asset)
{
    xBaseInit(object, asset);
    object->eventFunc = zStaticCameraAsset_EventCB;
    object->asset = asset;
}

void zStaticCameraAsset_EventCB(xBase*, xBase* to, U32 toEvent, const F32*, xBase* toParamWidget, U32)
{
    const zStaticCameraObject& cam = *(zStaticCameraObject*)to;
    const zStaticCameraAsset& asset = *cam.asset;

    switch (toEvent) {
    case eEventStaticCameraStart:
        static_cam_asset.pos.assign(asset.x, asset.y, asset.z);
        static_cam_asset.trans_time = asset.blend_time;
        static_cam_asset.fov = 75.0f * asset.end_fov;
        activate_camera(static_cam_asset, (xEnt*)toParamWidget);
        break;

    case eEventStaticCameraEnd:
        deactivate_camera(false, false);
        break;
    }
}

struct zCamPlayerPOI : zCam2Player
{
    const xCamBinaryAsset* mAsset;
    xBase* mTarget;

#if DEBUG || RELEASE
    static bool sTweakedAssetActive;
    static xCamBinaryAsset sTweakedAsset;
    static bool mDebugDraw;
#endif

    virtual void update(xScene& scene, F32 dt)
    {
        zCam2Player::update(scene, dt);

        refresh_mat();

#if DEBUG || RELEASE
        if (sTweakedAssetActive) {
            ApplyAssetSettings(sTweakedAsset);
        }

        if (mDebugDraw) {
            xDrawSetColor(g_GRAY50);

            xDrawSphere2(&mSecondary.position, mSecondary.radius, 12);
        }
#endif
    }

    virtual void start()
    {
        zCam2Player::start();
        cfg_common.priority = 129;

        ApplyAssetSettings(*mAsset);
        start_position_aim();
#if DEBUG || RELEASE
        sTweakedAsset = *mAsset;
#endif
    }

    void ApplyAssetSettings(const xCamBinaryAsset& asset)
    {
        xASSERT_FMT_L(511, mTarget, "Binary POI has no target (Programming error) aID: %x", asset.mTargetID);
        if (!mTarget) {
            return;
        }

        if (((pointer_asset*)mTarget)->valid()) {
            set_secondary_target(((pointer_asset*)mTarget)->loc, asset.mTargetRadiusScale, (PI / 180.0f) * asset.mTargetMarginAngle);
        }
        else if (((location_asset*)mTarget)->valid()) {
            set_secondary_target(((location_asset*)mTarget)->loc, asset.mTargetRadiusScale, (PI / 180.0f) * asset.mTargetMarginAngle);
        }
        else if (xBaseIsEntity(mTarget)) {
            xSphere entSphere;
            xBoundGetSphere(entSphere, ((xEnt*)mTarget)->bound);
            set_secondary_target(*(xEnt*)mTarget, entSphere.r * asset.mTargetRadiusScale, (PI / 180.0f) * asset.mTargetMarginAngle);
        }
        else switch (mTarget->baseType) {
        case eBaseTypeMovePoint:
            set_secondary_target(*((xMovePoint*)mTarget)->pos, asset.mTargetRadiusScale, (PI / 180.0f) * asset.mTargetMarginAngle);
            break;

        case eBaseTypeNPC:
            zNPC::zNPCBaseIN2* NPCBase = ((zNPC::zNPCInstance*)mTarget)->get_data();
            if (NPCBase) {
                xSphere entSphere;
                xBoundGetSphere(entSphere, NPCBase->bound);
                set_secondary_target(*NPCBase, entSphere.r * asset.mTargetRadiusScale, (PI / 180.0f) * asset.mTargetMarginAngle);
            }
            break;

        default:
            xASSERT_DESIGN_L(550, 0, "Binary POI: Widget type '%s' unsupported as target(%x).", zBaseTypeName(mTarget->baseType), mAsset->mTargetID);
        }

        rest_config newRest;
        get_rest_default(newRest);
        newRest.dist *= asset.mDistanceScale;
        newRest.yaw_offset += (PI / 180.0f) * asset.mYawOffset;
        newRest.input_center_phi += (PI / 180.0f) * asset.mPhiOffset;
        set_rest(newRest, true, 0.0f);

        F32 nearWall, farWall;
        zPlayerConstrainer::GetDefaults(nearWall, farWall);
        nearWall *= asset.mNearWallScale;
        farWall *= asset.mFarWallScale;
        zPlayerConstrainer::SetConstraints(nearWall, farWall);
    }

#if DEBUG || RELEASE
    virtual void add_tweaks(const char*)
    {
        AddTweaks();
    }

    static void asset_tweak_open(const tweak_info&);
    static void asset_tweak_close(const tweak_info&);
    static void AddTweaks();
#endif
};

static zCamPool<zCamPlayerPOI> POICamPool;

void zCamBinaryPOI::Init(const xCamBinaryAsset& asset)
{
    asset.Validate();
    xBaseInit(this, &asset);
    mAsset = &asset;
    eventFunc = EventCB;
    link = asset.Links();
}

void zCamBinaryPOI::Init(xBase& data, xDynAsset& asset, size_t)
{
    ((zCamBinaryPOI&)data).Init((const xCamBinaryAsset&)asset);

    if (POICamPool.NumCameras() <= 0) {
        POICamPool.AddCamera("");
        POICamPool.AddCamera("");
        POICamPool.AddCamera("");
    }
}

void zCamBinaryPOI::SceneExit()
{
    POICamPool.SceneExit();
}

bool zCamBinaryPOI::Activate(const xCamTransitionParams* transitionParams, bool forceRestart)
{
    xBase* target = zSceneFindObject(mAsset->mTargetID);
    if (!target)
        target = (xBase*)xSTFindAsset(mAsset->mTargetID, NULL);
    xASSERT_FMT_L(619, target, "Binary POI Target not found (%s). Transition aborted.", xSTAssetName(mAsset->mTargetID));
    if (!target) return false;

    zCamPlayerPOI* cam = POICamPool.GetNextCamera();
    xASSERT_FMT_L(623, cam, "Camera Pool Exhausted: Too many simultaneous blends!");
    if (cam) {
        cam->mAsset = mAsset;
        cam->mTarget = target;
        cam->owner = id;
        cam->cfg_common.priority = 129;
        cam->flags |= 0x2;
        cam->flags &= ~0x40;
        globals.cam->transition_to(*cam, transitionParams, forceRestart, false);
        return true;
    }

    return false;
}

void zCamBinaryPOI::EventCB(xBase*, xBase* to, U32 toEvent, const F32* toParam, xBase*, U32)
{
    switch (toEvent) {
    case eEventSwitch:
        ((zCamBinaryPOI*)to)->Activate(NULL, toParam && toParam[0] != 0.0f);
        break;

    default:
        break;
    }
}

#if DEBUG || RELEASE
bool zCamPlayerPOI::mDebugDraw;
bool zCamPlayerPOI::sTweakedAssetActive;
xCamBinaryAsset zCamPlayerPOI::sTweakedAsset;

void zCamPlayerPOI::asset_tweak_open(const tweak_info&)
{
    sTweakedAssetActive = true;
}

void zCamPlayerPOI::asset_tweak_close(const tweak_info&)
{
    sTweakedAssetActive = false;
}

void zCamPlayerPOI::AddTweaks()
{
    static bool tweaksAdded = false;
    if (tweaksAdded) {
        return;
    }

    tweaksAdded = true;
    static tweak_callback asset_tweak_cb = tweak_callback::create_expand(asset_tweak_open, asset_tweak_close);
    xTWEAK_BRANCH("Camera|BinaryPOI", &asset_tweak_cb, NULL, 4);
    static char* prefix = "Camera|";
    xCamBinaryAsset& BinaryPOI = sTweakedAsset;

    xAUTOTWEAK_VAR(prefix, BinaryPOI.mDistanceScale, 0.0f, 5.0f, NULL, NULL, 4, true);
    xAUTOTWEAK_VAR(prefix, BinaryPOI.mFarWallScale, 0.0f, 5.0f, NULL, NULL, 4, true);
    xAUTOTWEAK_VAR(prefix, BinaryPOI.mNearWallScale, 0.0f, 5.0f, NULL, NULL, 4, true);
    xAUTOTWEAK_VAR(prefix, BinaryPOI.mPhiOffset, -15.0f, 15.0f, NULL, NULL, 4, true);
    xAUTOTWEAK_VAR(prefix, BinaryPOI.mYawOffset, -50.0f, 50.0f, NULL, NULL, 4, true);
    xAUTOTWEAK_VAR(prefix, BinaryPOI.mTargetRadiusScale, 0.0f, 200.0f, NULL, NULL, 4, true);
    xAUTOTWEAK_VAR(prefix, BinaryPOI.mTargetMarginAngle, -45.0f, 45.0f, NULL, NULL, 4, true);

    prefix = "Camera|BinaryPOI|";
    xAUTOTWEAK(prefix, "mDebugDraw", &mDebugDraw, 0, 1, NULL, NULL, 0, true);
}
#endif
