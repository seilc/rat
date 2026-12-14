#include "xCommon.h"
#include "zCam.h"

#include "xCamTransition.h"
#include "xDebugTweak.h"
#include "xDraw.h"
#include "xEvent.h"
#include "xSpacePartitionTree.h"
#include "xstransvc.h"
#include "zCameraCurve.h"
#include "zCameraTweak.h"
#include "zCamMarker.h"
#include "zCommonPlayer.h"
#include "zCommonPlayerActions.h"
#include "zEntTrigger.h"
#include "zEvent.h"
#include "zGlobals.h"
#include "zOtherAsset.h"
#include "zPad.h"
#include "zPlayer.h"
#include "zScene.h"

static void zCamCollideTriggersCamera();
static void zCamCollideTriggersCamTarget(xScene* sc);
static void zCamUpdateBlendedTargets(F32 dt);

class zTargetBlender
{
public:
    const xVec3& Update(F32 dt);

    void Reset()
    {
        mResult = mLastPos;
        mBlending = false;
        mFirstTime = true;
    }
    void SetBlendTime(F32 time, bool lazy)
    {
        mBlendTime = time;
        mLazy = lazy;
#if DEBUG || RELEASE
        sBlendTime = time;
#endif
    }
    F32 BlendTime()
    {
#if DEBUG || RELEASE
        return sBlendTime;
#else
        return mBlendTime;
#endif
    }
    bool IsBlending() { return mBlending; }

    void blend(F32& o, F32 a, F32 b, F32 s)
    {
        o = a * (1.0f - s) + b * s;
    }

    void SetGoal(const xVec3& position, S32 numTargets)
    {
        mPositionIn = position;
        mNumTargetsIn = numTargets;
    }

    const xVec3& Result() const { return mResult; }

    operator const xVec3&() const { return Result(); }

#if DEBUG || RELEASE
    void AddTweaks(const char* prefix);
#endif

private:
#if DEBUG || RELEASE
    static F32 sBlendTime;
#endif

    F32 mBlendTime;
    bool mLazy;
    xVec3 mPositionIn;
    S32 mNumTargetsIn;
    bool mBlending;
    bool mFirstTime;
    xVec3 mLastPos;
    xVec3 mStartPos;
    xVec3 mResult;
    S32 mNumTargets;
    F32 mTime;
};

#if DEBUG || RELEASE
F32 zTargetBlender::sBlendTime = 1.5f;
#endif

const xVec3& zTargetBlender::Update(F32 dt)
{
    if (mFirstTime) {
        mNumTargets = mNumTargetsIn;
        mFirstTime = false;
    }
    if (!mBlending && BlendTime() > 0.0f) {
        if (mNumTargetsIn != mNumTargets) {
            mNumTargets = mNumTargetsIn;
            mStartPos = mResult;
            mLastPos = mPositionIn;
            mBlending = true;
            mTime = 0.0f;
        } else {
            mResult = mPositionIn;
        }
    }

    if (mBlending) {
        if (mNumTargetsIn != mNumTargets) {
            mNumTargets = mNumTargetsIn;
            mStartPos = mResult;
            mLastPos = mPositionIn;
            mTime = 0.0f;
        }
        if (!mLazy || !xVec3Eq(mPositionIn, mLastPos, 0.01f)) {
            F32 t;
            mLastPos = mPositionIn;
            mTime += dt;

            if (mTime < BlendTime()) {
                t = mTime / BlendTime();
            } else {
                mBlending = false;
                t = 1.0f;
            }
            F32 s = t;
            blend(mResult.x, mStartPos.x, mPositionIn.x, s);
            blend(mResult.y, mStartPos.y, mPositionIn.y, s);
            blend(mResult.z, mStartPos.z, mPositionIn.z, s);
        }
    }
    return *this;
}

#if DEBUG || RELEASE
void zTargetBlender::AddTweaks(const char* prefix)
{
    xAUTOTWEAK_VAR(prefix, sBlendTime, 0.0f, 5.0f, NULL, NULL, 0, true);
}
#endif

namespace
{
U32 input_disabled;
bool have_default_orientation;
xVec3 default_orientation = { 0.0f, 0.0f, 0.0f };
zCamPlayer* follow_cam;
xCamGroup global_cam;
xCamScreen global_screen;
zTargetBlender blendedLookat;
zTargetBlender blendedMidPoint;
zTargetBlender blendedFloorMount;
bool sYTrackingBelowFloorEnabled;
bool firstFrame = true;
xVec3 lastCameraLookAt;

#if DEBUG || RELEASE
bool debug_cam_active;
xCamGroup debug_cam_group;
xCamDebug* debug_cam;
bool debug_cam_triggers;
bool allow60fpsEmulation = true;

void init_debug_cam(xScene&)
{
    debug_cam_active = false;
    debug_cam_group.create();
    debug_cam_group.fov_default = globals.screen->fov;

    debug_cam = new (eMemStaticType_0, eMemMgrTag_Camera) xCamDebug;
    debug_cam->create();

    debug_cam->cfg_common.priority = 0;
    debug_cam->cfg_common.blend_time = 0.0f;
    debug_cam->cfg.stick_vel.x = DEG2RAD(135.0f);
    debug_cam->cfg.stick_vel.y = DEG2RAD(90.0f);
    debug_cam->cfg.move_vel.assign(10.0f, 10.0f, 20.0f);
    debug_cam->cfg.slow_turn = 0.25f;
    debug_cam->cfg.slow_move = 0.25f;

    debug_cam->add_tweaks("Camera|Debug|");
    xTWEAK_BOOL("Camera|Debug|Use for trigger events", &debug_cam_triggers, NULL, NULL, 0);
}

void reset_debug_cam()
{
    debug_cam_group.reset();
}

bool update_debug_cam(F32 dt)
{
    if (globals.slowdown) {
        dt *= (F32)(1 << globals.slowdown);
    }

    if (debug_cam_active && !zPad::GetDebugPad()->Active()) {
        debug_cam_group.remove(*debug_cam, true);
        debug_cam_active = false;
        return false;
    }

    if (zPad::GetDebugPad()->Pressed(0x200)) {
        debug_cam_active = !debug_cam_active;
        if (debug_cam_active) {
            debug_cam_group.mat = globals.cam->mat;
            debug_cam_group.add(*debug_cam, true);
        } else {
            debug_cam_group.reset();
        }
    }

    if (!debug_cam_active) {
        return false;
    }

    debug_cam->refresh_input();

    debug_cam_group.update(*globals.sceneCur, dt);
    if (globals.screen->fov != debug_cam_group.fov)
        globals.screen->set_fov(debug_cam_group.fov);
    globals.screen->set_world_matrix(debug_cam_group.mat);

    return true;
}
#else
inline void init_debug_cam(xScene&) {}
inline void reset_debug_cam() {}
inline bool update_debug_cam(F32) { return false; }
#endif
} // namespace

void zCamSceneEnter(zScene& scene)
{
    xCam::scene_enter();

    have_default_orientation = false;
    input_disabled = 0;

    globals.screen = &global_screen;
    globals.screen->create(FB_XRES, FB_YRES);
    globals.screen->set_scene(scene);
    globals.screen->set_fov(globals.settings.CameraFOV);

    globals.cam = &global_cam;
    globals.cam->create();
    globals.cam->fov_default = globals.screen->fov;

    follow_cam = new (eMemStaticType_0, eMemMgrTag_Camera) zCamPlayer;
    follow_cam->create();
    follow_cam->owner = IDTAG('Z','C','A','M');

#if DEBUG || RELEASE
    follow_cam->add_tweaks("Camera|Follow|");

    blendedLookat.AddTweaks("Camera|Players Look At|");
    blendedMidPoint.AddTweaks("Camera|Players MidPoint|");
    blendedFloorMount.AddTweaks("Camera|Players Floor Mount|");
    xTWEAK_BOOL("Camera|Debug|Allow 60fps Camera Update", &allow60fpsEmulation, NULL, NULL, 0);
#endif

    globals.cameraLookAt = xVec3::m_Null;

    zCamReset(false);

    init_debug_cam(scene);
}

void zCamSceneExit()
{
    xDebugRemoveTweaks("Camera|Follow|");
    globals.cam->destroy();
    globals.screen->destroy();
#if DEBUG || RELEASE
    debug_cam_group.destroy();
#endif
    zCameraCurve::SceneExit();
    zCamBinaryPOI::SceneExit();
    xCam::scene_exit();
    firstFrame = true;
}

static void zCamStartDefaultCamera()
{
    zCamPlayer& cam = *zCamGetDefault();
    xMat4x3 frame = *xEntGetFrame(CURPLAYERS[0]);
    cam.set_start_theta(xClampAngle0_2PI(M_PI + xatan2(frame.at.x, frame.at.z)));
    globals.cam->transition_to(cam, NULL, true, true);
}
static inline void zCamRestartDefaultCamera()
{
    zCamStartDefaultCamera();
}

void zCamReset(bool refreshCameraTarget)
{
    input_disabled = 0;
    globals.cam->reset();

    reset_debug_cam();

    blendedLookat.Reset();
    blendedMidPoint.Reset();
    blendedFloorMount.Reset();
    blendedLookat.SetBlendTime(1.0f, false);
    blendedMidPoint.SetBlendTime(1.0f, false);
    blendedFloorMount.SetBlendTime(1.0f, false);
    firstFrame = true;
    zCamSetYTracking(false);
    if (refreshCameraTarget) {
        zCamUpdateBlendedTargets(0.0f);
        lastCameraLookAt = globals.cameraLookAt;

        zCamStartDefaultCamera();
    }

    CURPLAYERS[0]->SetCamera();

    zCameraTweakGlobal_Update(0.0f);
}

void zCamSetCamera(U32 cameraID, bool forceRestart)
{
    if (forceRestart) {
        blendedLookat.Reset();
        blendedMidPoint.Reset();
        blendedFloorMount.Reset();
        zCamUpdateBlendedTargets(0.0f);
        lastCameraLookAt = globals.cameraLookAt;
    }
    if (cameraID) {
        zEntEvent(cameraID, eEventSwitch, forceRestart ? 1.0f : 0.0f);
        if (globals.cam->primary) {
            globals.cam->mat = globals.cam->primary->mat;
            globals.cam->coll_mat = globals.cam->primary->coll_mat;
            F32 len;
            xVec3NormalizeXZMacro(&globals.cam->coll_atXZ, &globals.cam->coll_mat.at, &len);
            globals.cam->coll_atXZ.y = 0.0f;
        }
    } else {
        zCamRestartDefaultCamera();
    }
}

void zCamSceneSetup()
{
    zCamCollideTriggersCamera();
    zCamCollideTriggersCamTarget(globals.sceneCur);
}

void zCamHalfAngleIntercept(xVec3& o, const xVec3& A, const xVec3& B, const xVec3& C)
{
    xVec3 BC;
    F32 lengthBC;
    xVec3 BA, CA;
    BC.Sub(C, B);
    lengthBC = BC.length();
    if (lengthBC < EPSILON) {
        o = B;
        return;
    }
    BA.Sub(A, B);
    CA.Sub(A, C);
    F32 lengthBA = BA.length();
    F32 lengthCA = CA.length();
    if (lengthBA < EPSILON || lengthCA < EPSILON) {
        if (lengthBA <= lengthCA)
            o = B;
        else
            o = C;
        return;
    }

    F32 angleA2 = 0.5f * xacos(BA.dot(CA) / (lengthBA * lengthCA));
    F32 angleB = xacos(BA.dot(BC) / (lengthBA * lengthBC));
    F32 angleCPrime = M_PI - (angleB + angleA2);

    F32 lengthBCPrime = lengthBA * isin(angleA2) / isin(angleCPrime);
    o.AddScale(B, BC, lengthBCPrime / lengthBC);
}

xVec3& zCamLookPlayer()
{
    return globals.cameraLookAt;
}

xVec3& zCamTransitionTarget()
{
    return globals.cameraLookAt;
}

void zCamSetYTracking(bool enable)
{
    sYTrackingBelowFloorEnabled = enable;
}

bool zCamIsChangingFocus()
{
    return blendedLookat.IsBlending();
}

static F32 GetTargetFloorHeight(S32 whichTarget)
{
    zCommonPlayer* player = (zCommonPlayer*)CURPLAYERS[whichTarget];
    F32 mountY = player->GetFloorPosition()->y;
    if (player->actionManager.GetCurrentActionID() != ezCommonPlayerActions_Ledge) {
        F32 dyFromMount = player->frame->mat.pos.y - mountY;
        if (dyFromMount > 3.5f)
            mountY = player->frame->mat.pos.y;
        else if (dyFromMount < 0.0f) {
            if (sYTrackingBelowFloorEnabled || player->IsCheating()) {
                mountY = player->frame->mat.pos.y;
            }
        }
    }
    return mountY;
}

F32 zCamFloorMountY()
{
    return blendedFloorMount.Result().y;
}

static void zCamCollideTriggersCamera()
{
    xScene& s = *globals.sceneCur;
    xSphere camSphere;
    xVec3 dummyDir;

#if DEBUG || RELEASE
    if (debug_cam_triggers) {
        camSphere.center = zCamGetMatrix().pos;
    } else
#endif
    {
        camSphere.center = globals.cam->mat.pos;
    }
    camSphere.r = 0.1f;

    dummyDir.assign(0.0f, 0.0f, 0.0f);
    zEntTrigger** it = (zEntTrigger**)s.trigs;
    zEntTrigger** end = it + s.numTrigs;
    for (; it != end; ++it) {
        zEntTrigger& trig = **it;
        if (!xBaseIsEnabled(&trig))
            continue;
        const xTriggerAsset& asset = zEntTriggerAsset(trig);

        if (asset.flags & (eSpecialVolumesMask | eDirectionalTrigger)) {
            continue;
        }

        bool want_enter = false, want_exit = false;
        const xLinkAsset* link = trig.link;
        const xLinkAsset* end_link = link + trig.linkCount;
        for (; link != end_link; ++link) {
            if (link->srcEvent == eEventEnterCamera)
                want_enter = true;
            else if (link->srcEvent == eEventExitCamera)
                want_exit = true;
        }

        want_enter = want_enter && !(trig.entered & 0x4);
        want_exit = want_exit && (trig.entered & 0x4);
        if (!want_enter && !want_exit) {
            continue;
        }
        bool inside = zEntTriggerHitsSphere(trig, camSphere, dummyDir);
        if (inside)
            trig.entered |= 0x4;
        else
            trig.entered &= ~0x4;

        if (want_enter && inside)
            zEntEvent(&trig, eEventEnterCamera);
        else if (want_exit && !inside)
            zEntEvent(&trig, eEventExitCamera);
    }
}

static void zCamCollideTriggersCamTarget(xScene* sc)
{
    xASSERT_L(629, sc);

    xVec3 end_pos = zCamLookPlayer();
    xVec3 start_pos = lastCameraLookAt;

    xVec3 frame_disp;
    xVec3Sub(frame_disp, end_pos, start_pos);

    xVec3 frame_dir;
    F32 frame_dist = xVec3NormalizeSafe(frame_dir, frame_disp);
    if (0.0f == frame_dist) {
        frame_dir = globals.cam->mat.at;
    }

    for (S32 i = sc->numTrigs - 1; i >= 0; i--) {
        zEntTrigger* trig = (zEntTrigger*)sc->trigs[i];
        if (!xBaseIsEnabled(trig)) {
            continue;
        }

        xTriggerAsset* tasset = &trig->Asset();

        xASSERT_L(688, trig->collType == k_XENT_COLLTYPE_TRIG);

        xRay3 ray;
        ray.origin = start_pos;
        ray.dir = frame_dir;
        ray.min_t = 0.0f;
        ray.max_t = frame_dist;
        ray.flags = XRAY3_USE_MIN | XRAY3_USE_MAX;

        bool start_inside = (trig->entered & 0x20) ? true : false;
        bool end_inside = false;
        bool collide = false;

        switch (trig->subType) {
        case eEntTriggerTypeBox:
            xVec3 start, end;
            xMat4x3ToLocal(&end, &trig->frame->mat, &end_pos);
            xMat4x3ToLocal(&start, &trig->frame->mat, &start_pos);
            collide = xRayHitsTrigger(start, end, trig->triggerBox, end_inside);
            break;
        case eEntTriggerTypeSphere:
            xSphere sphere;
            sphere.center = tasset->p[0];
            sphere.r = tasset->p[1].x;
            collide = xRayHitsTrigger(start_pos, end_pos, frame_dir, frame_dist, sphere,
                                      end_inside);
            break;
        }

        if (!start_inside && (end_inside || collide)) {
            if (!(tasset->flags & eDirectionalTrigger) || xVec3Dot(&tasset->direction, &ray.dir) <= 0.0f) {
                zEntEvent(trig, eEventEnterCameraTarget);
            }
            trig->entered |= 0x20;
        }

        if (!end_inside && (start_inside || collide)) {
            if (!(tasset->flags & eDirectionalTrigger) || xVec3Dot(&tasset->direction, &ray.dir) <= 0.0f) {
                zEntEvent(trig, eEventExitCameraTarget);
            }
            trig->entered &= ~0x20;
        }
    }

    zEntTrigger* camVolumeTriggers[3];
    S32 numVolumes = zSpecialTriggersTree::IntersectingSphere(zCamTransitionTarget(), 0.0f, eCameraTransitionVolume, 0, 3, camVolumeTriggers);
    for (S32 i = 0; i < numVolumes; i++) {
        xCamTransition* camTransition = camVolumeTriggers[i]->camTransition;
        xASSERT_FMT_L(760, camTransition, "Camera Transition Volume %s has no Transition Object!", xSTAssetName(camVolumeTriggers[i]->id));
        if (camTransition && !camTransition->IsActive()) {
            camTransition->Start();
        }
    }
}

static void zCamUpdateBlendedTargets(F32 dt)
{
    S32 theSingleFocusTarget = -1, dontFocus = -1;
    bool hasFocus = true;

    if (CURPLAYERS.size() > 1) {
        if (CURPLAYERS[0]->GetCameraFocus() == 0 && CURPLAYERS[1]->GetCameraFocus() == 0) {
            hasFocus = false;
        } else {
            if (CURPLAYERS[0]->GetCameraFocus() == 0) {
                dontFocus = 0;
            }
            else if (CURPLAYERS[1]->GetCameraFocus() == 0) {
                dontFocus = 1;
            }

            if (dontFocus >= 0) {
                theSingleFocusTarget = 1 - dontFocus;
            }
        }
    } else {
        theSingleFocusTarget = 0;
    }
    if (hasFocus) {
        if (theSingleFocusTarget >= 0) {
            xVec3 floorMount = { 0.0f, GetTargetFloorHeight(theSingleFocusTarget), 0.0f };
            blendedFloorMount.SetGoal(floorMount, theSingleFocusTarget + 1);
            xVec3 pos = CURPLAYERS[theSingleFocusTarget]->frame->mat.pos;
            pos.y = floorMount.y;
            blendedMidPoint.SetGoal(pos, theSingleFocusTarget + 1);
            blendedLookat.SetGoal(pos, theSingleFocusTarget + 1);
        } else {
            xVec3 floorMount0 = { 0.0f, GetTargetFloorHeight(0), 0.0f };
            xVec3 floorMount1 = { 0.0f, GetTargetFloorHeight(1), 0.0f };
            xVec3 midPointFM;
            midPointFM.Average(floorMount0, floorMount1);
            blendedFloorMount.SetGoal(midPointFM, 3);

            xVec3 Pos0 = CURPLAYERS[0]->frame->mat.pos;
            Pos0.y = floorMount0.y;
            xVec3 Pos1 = CURPLAYERS[1]->frame->mat.pos;
            Pos1.y = floorMount1.y;
            xVec3 midPoint;
            midPoint.Average(Pos0, Pos1);
            blendedMidPoint.SetGoal(midPoint, 3);

            xVec3 lookAt;
            zCamHalfAngleIntercept(lookAt, globals.cam->mat.pos, Pos0, Pos1);
            blendedLookat.SetGoal(lookAt, 3);
        }

        globals.cameraLookAt = blendedLookat.Update(dt);
        globals.cameraPlayersMidpoint = blendedMidPoint.Update(dt);
        blendedFloorMount.Update(dt);
    }
}

static void zCamDoAnalogInput()
{
    if (globals.sceneCur->sceneID == IDTAG('M','N','U','S')) {
        return;
    }

    if (!globals.cam->primary || globals.cam->primary->owner != IDTAG('Z','C','A','M')) {
        globals.cam->analog.ang = 0.0f;
        globals.cam->analog.dir.assign(1.0f, 0.0f);
        globals.cam->analog.mag = 0.0f;
        globals.cam->analog.offset.assign(0.0f);
        return;
    }

    zPlayer* human = CURPLAYERS[0];
    if (human) {
        zPad* pad = human->GetPad();
        zPadAnalogControl* analog = pad->GetAnalog2();
        globals.cam->analog.ang = analog->GetAngle();
        globals.cam->analog.mag = analog->GetMag();
        globals.cam->analog.dir.assign(0.0f, 0.0f);

        globals.cam->analog.offset.assign(-globals.cam->analog.mag * isin(globals.cam->analog.ang), globals.cam->analog.mag * -icos(globals.cam->analog.ang));
    }
}

void zCamUpdate(F32 dt)
{
#if DEBUG || RELEASE
    if (zPlayer::IsAnyCheating())
        globals.cam->set_child_flags(0x40, 0);
    else
        globals.cam->set_child_flags(0, 0x40);
#endif

    lastCameraLookAt = globals.cameraLookAt;

    zCamDoAnalogInput();

    zCamUpdateBlendedTargets(dt);

#if DEBUG || RELEASE
    if (allow60fpsEmulation && dt > 0.03333f) {
        F32 step = 0.01666667f;
        F32 remain = dt;
        while (remain > EPSILON) {
            globals.cam->update(*globals.sceneCur, step);
            remain -= step;
            if (remain < step)
                step = remain;
        }
    } else
#endif
    {
        globals.cam->update(*globals.sceneCur, dt);
    }
    bool InDebugCam = update_debug_cam(dt);
    if (!InDebugCam) {
        if (globals.screen->fov != globals.cam->fov) {
            globals.screen->set_fov(globals.cam->fov);
        }
        globals.screen->set_world_matrix(globals.cam->mat);
    }

    zCamCollideTriggersCamera();

    zCamCollideTriggersCamTarget(globals.sceneCur);

    zCameraTweakGlobal_Update(dt);
}

void zCamPrepareRender()
{
    globals.screen->prepare_render();
}

void zCamBeginRender()
{
    globals.screen->begin_render(false);
}

void zCamEndRender()
{
#if DEBUG || RELEASE
    xDrawBegin();
    globals.cam->debug_render(debug_cam_active, false);
    xDrawEnd();
#endif
    globals.screen->end_render();
}

void zCamExitDebugCam()
{
#if DEBUG || RELEASE
    debug_cam_active = false;
#endif
}

void zCamAdd(xCam& cam, bool force_cut)
{
    globals.cam->add(cam, force_cut);
}

void zCamRemove(xCam& cam, bool force_cut)
{
    globals.cam->remove(cam, force_cut);
}

void zCamSetStartOrientation(U32 pointer_id)
{
    xASSERT_FMT_L(1020, pointer_id != 0, "SetCameraStartOrientation: You must specify a pointer widget.");
    U32 size;
    void* a = xSTFindAsset(pointer_id, &size);
    xASSERT_FMT_L(1023, a != 0, "SetCameraStartOrientation: Cannot find pointer widget 0x%x.", pointer_id);
    const pointer_asset& pa = *(pointer_asset*)a;
    xDynAssetValidate_L(1025, pa, size, pointer_asset, pa.type_name());
    zCamSetStartOrientation(pa.yaw, pa.pitch, pa.roll);
}

void zCamSetStartOrientation(F32 yaw, F32 pitch, F32 roll)
{
    have_default_orientation = true;
    default_orientation.assign(yaw, pitch, roll);

    follow_cam->set_start_theta(M_PI + yaw);
}

xCam* zCamGetPrimary()
{
    return globals.cam->primary;
}

F32 zCamGetCameraPlayerAudioBias()
{
    return globals.cam->cameraPlayerAudioBias;
}

xMat4x3& zCamGetMatrix()
{
#if MASTERDEBUG || MASTER
    return globals.cam->mat;
#else
    return debug_cam_active ? debug_cam->mat : globals.cam->mat;
#endif
}

bool zCamGetDebugMode(xMat4x3** ppDebugCamMtx)
{
#if DEBUG || RELEASE
    if (ppDebugCamMtx) {
        *ppDebugCamMtx = debug_cam_active ? &debug_cam->mat : NULL;
    }
    return debug_cam_active;
#else
    if (ppDebugCamMtx) {
        *ppDebugCamMtx = NULL;
    }

    return false;
#endif
}

zCamPlayer* zCamGetDefault()
{
    return follow_cam;
}
