#include "xCommon.h"
#include "zNPCDirectMode.h"

#include "xBase.h"
#include "xDecal.h"
#include "xDebugTweak.h"
#include "xEntMotion.h"
#include "xFont.h"
#include "xHud.h"
#include "xPad.h"
#include "xPtankPool.h"
#include "xRand.h"
#include "xScene.h"
#include "xstransvc.h"
#include "zCam.h"
#include "zGlobals.h"

#include "decomp.h"

namespace {
    xTWEAKABLE F32 REST_DISTANCE = 4.6f;
    xTWEAKABLE F32 REST_HEIGHT = 1.0f;
    xTWEAKABLE F32 REST_TARGET_OFFSET = 1.4f;
    xTWEAKABLE F32 UP_DISTANCE = 5.0f;
    xTWEAKABLE F32 UP_HEIGHT = 3.5f;
    xTWEAKABLE F32 UP_TARGET_OFFSET = 1.2f;
    xTWEAKABLE F32 DOWN_DISTANCE = 3.7f;
    xTWEAKABLE F32 DOWN_HEIGHT = 1.0f;
    xTWEAKABLE F32 DOWN_TARGET_OFFSET = 1.0f;
    xTWEAKABLE F32 TARGET_BLEND_K = 10.0f;
    xTWEAKABLE F32 PATH_COLLIDE_BLEND_K = 20.0f;
    xTWEAKABLE F32 INPUT_X_BLEND_K = 10.0f;
    xTWEAKABLE F32 INPUT_Y_BLEND_K = 10.0f;
    xTWEAKABLE F32 DIRECTION_SPEED = 3.0f;
    xTWEAKABLE F32 ANALOG_BLEND_K = 10.0f;
    xTWEAKABLE F32 SPEED_K = 10.0f;
    xTWEAKABLE F32 ROTATION_SPEED = 3.0f;
    xTWEAKABLE F32 GROW_EFFECT_TIME = 0.5f;
    xTWEAKABLE F32 GROW_EFFECT_SIZE = 2.0f;

    xDecal::emit_context context;
    xDecal::curve_node burn_curve[3] = {
        { 0.0f, { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f } },
        { 0.5f, { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f } },
        { 1.0f, { 1.0f, 1.0f, 1.0f, 0.0f, 1.0f, 1.0f } },
    };
    xResponseCurve curve;

    void setupContext(); // UNUSED
}

// UNUSED (reconstruction)
void zDirectModeCam::set(zPad* pad_, xVec3 direction_, xVec3* object_position_)
{
    pad = pad_;
    direction = direction_;
    object_position = object_position_;
    x = x_v = y = y_v = target_v = path_v = 0.0f;
}

// UNUSED (reconstruction)
void zDirectModeCam::create()
{
    xCam::create();
    flags |= 0x2;
    coord_type = XCAM_COORD_SPHERE;
    orient_type = XCAM_ORIENT_QUAT;

    cfg_common.priority = 1;
    cfg_common.blend_time = 0.0f;
    pad = NULL;
    object_position = NULL;

    xCamSupportLOSBar::cfg.rail_ymin = 0.0f;
    xCamSupportLOSBar::cfg.rail_ymax = 1.0f;
    xCamSupportLOSBar::cfg.pivot_bar_radius = 0.3f;
    xCamSupportLOSBar::cfg.compress_bar_radius = 0.2f;
    xCamSupportLOSBar::cfg.compress_ball_radius = 0.295f;
    xCamSupportLOSBar::cfg.compress_dist_min = 0.2f;

    path.create(128, 1024);
    path.cfg.min_segment_dist = 0.05f;
    path.cfg.smooth_factor = 0.9f;
    path.cfg.smooth_passes = 9;
    path.cfg.subdiv_thresh = 0.01f;
    path.refresh_config();

    debug_init();
}

// UNUSED (reconstruction)
void zDirectModeCam::start()
{
    xCam::start();
    target = *object_position;
    target_v = 0.0f;
    path_v = 0.0f;
    updatePosition();
    lastCameraPosition = mat.pos;
    losbar.reset(target, mat.pos);
    path.reset(mat.pos);
    setCamera();
}

DECOMP_FORCEACTIVE(&xCamSupportPath::size, &xCamSupportPath::total_distance)
#if DEBUG || RELEASE
DECOMP_FORCEACTIVE("zNPCDirectMode.cpp", "velmag <= 0.0f", "%s")
#endif

// UNUSED (reconstruction)
void zDirectModeCam::updateLosbar(F32)
{
    losbar.begin_update(target);
    losbar.precollide();

    losbar.stern_loc = mat.pos;
    if (losbar.collide_pivot()) {
        mat.pos = losbar.stern_loc;
        lastCameraPosition = mat.pos;
    }

    losbar.stern_loc = mat.pos;
    if (losbar.collide_compress()) {
        mat.pos = losbar.stern_loc;
        lastCameraPosition = mat.pos;
    }
}

// UNUSED (reconstruction)
void zDirectModeCam::updatePosition()
{
    F32 distance, height;
    if (y < 0.0f) {
        distance = DOWN_DISTANCE * -y + REST_DISTANCE * (1.0f + y);
        height = DOWN_HEIGHT * -y + REST_HEIGHT * (1.0f + y);
    } else {
        distance = UP_DISTANCE * y + REST_DISTANCE * (1.0f - y);
        height = UP_HEIGHT * y + REST_HEIGHT * (1.0f - y);
    }
    mat.pos.AddCombine(target, direction, -distance, g_Y3, height);
}

// UNUSED (reconstruction)
void zDirectModeCam::setCamera()
{
    F32 target_offset;
    if (y < 0.0f) {
        target_offset = DOWN_TARGET_OFFSET * -y + REST_TARGET_OFFSET * (1.0f + y);
    } else {
        target_offset = UP_TARGET_OFFSET * y + REST_TARGET_OFFSET * (1.0f - y);
    }
    xVec3 useTarget;
    useTarget.AddScale(target, g_Y3, target_offset);
    xMat3x3 mat;
    xMat3x3LookAt(&mat, &this->mat.pos, &useTarget);
    xQuatFromMat(&spatial.orient.quat, &mat);
}

// UNUSED (reconstruction)
void zDirectModeCam::updateTarget(F32 dt)
{
    spring_interp(target, target_v, target, *object_position, dt, TARGET_BLEND_K);
}

// UNUSED (reconstruction)
void zDirectModeCam::updateInput(F32 dt)
{
    spring_interp(x, x_v, x, pad->GetAnalog2()->GetX(), dt, INPUT_X_BLEND_K);
    spring_interp(y, y_v, y, pad->GetAnalog2()->GetY(), dt, INPUT_Y_BLEND_K);
}

// UNUSED (reconstruction)
void zDirectModeCam::updateDirection(F32 dt)
{
    F32 rotation = x * -DEG2RAD(DIRECTION_SPEED) * dt;
    xMat3x3 mat;
    xMat3x3Rot(&mat, &g_Y3, rotation);
    xMat3x3RMulVec(&direction, &mat, &direction);
}

// UNUSED (reconstruction)
void zDirectModeCam::update(xScene&, F32 dt)
{
    updateInput(dt);
    updateDirection(dt);
    updateTarget(dt);
    updatePosition();
    setCamera();
    refresh_mat();
}

// UNUSED (reconstruction)
void zDirectModeCam::add_tweaks(const char* prefix)
{
    xAUTOTWEAK_VAR(prefix, REST_DISTANCE, 0.0f, 100.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, REST_HEIGHT, -100.0f, 100.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, REST_TARGET_OFFSET, -100.0f, 100.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, UP_DISTANCE, 0.0f, 100.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, UP_HEIGHT, -100.0f, 100.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, UP_TARGET_OFFSET, -100.0f, 100.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, DOWN_DISTANCE, 0.0f, 100.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, DOWN_HEIGHT, -100.0f, 100.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, DOWN_TARGET_OFFSET, -100.0f, 100.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, TARGET_BLEND_K, 0.0f, 100.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, PATH_COLLIDE_BLEND_K, 0.0f, 100.0f, NULL, NULL, 0, true);
}

// UNUSED (reconstruction)
void zDirectModeCam::debug_render()
{
    xCam::debug_render();
    path.debug_render();
    losbar.debug_render();
}

// UNUSED (reconstruction)
void zDirectMode::updateRotation(F32 dt)
{
    rotation = xAngleClamp(rotation + ROTATION_SPEED * dt);
}

// UNUSED (reconstruction)
void zDirectMode::renderTarget()
{
    xMat4x3 mat;
    xMat3x3Rot(&mat, &g_Y3, rotation);
    mat.up = mat.at;
    mat.at.Negate(g_Y3);
    mat.pos.AddScale(target, g_Y3, 1.0f);
    xVec2 size;
    size.assign(1.0f, 1.0f);
    size *= 1.0f + (GROW_EFFECT_SIZE - 1.0f) * growEffectTime / GROW_EFFECT_TIME;
    context.size = size;
    xDecal::emit(context, mat, k_XENT_COLLTYPE_STAT | k_XENT_COLLTYPE_ENV);
    if (growEffectTime < GROW_EFFECT_TIME) {
        size.assign(1.0f, 1.0f);
        context.size = size;
        xDecal::emit(context, mat, k_XENT_COLLTYPE_STAT | k_XENT_COLLTYPE_ENV);
    }
}

// UNUSED (reconstruction)
void zDirectMode::init()
{
    setupContext();
    cam.create();
    pad = zPad::GetDebugPad();
    rotation = 0.0f;
    analog_x = 0.0f;
    analog_y = 0.0f;
}

namespace {
    // UNUSED (reconstruction)
    void setupContext()
    {
        curve.reset(6, burn_curve, ARRAY_LENGTH(burn_curve));
        context.flags = xDecal::emit_context::FLAG_ANIM_COLOR;
        context.priority = 0;
        context.max_owned = 2;
        context.hard_max_owned = 0;
        context.life = 0.1f;
        context.pause_time = 0.0f;
        context.accel_aging = 0.0f;
        context.max_dist = 100.0f;
        context.lod_dist = 100.0f;
        context.blend_mode = xDecal::BLEND_MODE_ADDITIVE;
        context.uv[0].assign(0.0f, 0.0f);
        context.uv[1].assign(1.0f, 1.0f);
        context.curve = &curve;
        RwTexture* target_texture = (RwTexture*)xSTFindAsset(xStrHash("target"), NULL);
        context.texture = target_texture;
        xASSERT(target_texture);
        context.owner = IDTAG('D','M','O','D');
    }
}

// UNUSED (reconstruction)
bool zDirectMode::runnable(F32)
{
    return pad->KeyCheck();
}

// UNUSED (reconstruction)
void zDirectMode::enter_state(const behavior*)
{
    pad = zPad::GetDebugPad();
    target = *(xVec3*)&owner->model->Mat->pos;
    cam.set(pad, globals.cam->coll_atXZ, &target);
    globals.cam->transition_to(cam, NULL, true, false);
}

// UNUSED (reconstruction)
void zDirectMode::exit_state()
{
    zCamRemove(cam, true);
}

// UNUSED (reconstruction)
void zDirectMode::add_tweaks(const char* prefix)
{
    xAUTOTWEAK_VAR(prefix, ANALOG_BLEND_K, 0.0f, 100.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, SPEED_K, 0.0f, 100.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, ROTATION_SPEED, 0.0f, 1e9f, &cb_tweak_convert_degrees, NULL, 0, true);
}

// UNUSED (reconstruction)
void zDirectMode::updateControl(F32 dt)
{
    F32 x, y;
    pad->GetAnalog1()->Get(x, y);
    x = (x > 1.0f) ? 1.0f : x;
    y = (y > 1.0f) ? 1.0f : y;
    xCam::spring_interp(analog_x, analog_x_v, analog_x, x, dt, ANALOG_BLEND_K);
    xCam::spring_interp(analog_y, analog_y_v, analog_y, y, dt, ANALOG_BLEND_K);
}

// UNUSED (reconstruction)
void zDirectMode::updateMovement(F32 dt)
{
    xVec3 at, right;
    xMat3x3RMulVec(&at, &cam.mat, &g_Z3);
    at.y = 0.0f;
    at.safe_normalize(g_Z3);
    right.cross(cam.mat.up, at);
    right.y = 0.0f;
    right.safe_normalize(g_X3);
    if (xabs(analog_y) > 0.01f) {
        target.AddScale(at, analog_y * SPEED_K * dt);
    }
    if (xabs(analog_x) > 0.01f) {
        target.AddScale(right, -analog_x * SPEED_K * dt);
    }
}

// UNUSED (reconstruction)
void zDirectMode::updateInput()
{
}

// UNUSED (reconstruction)
void zDirectMode::update(F32 dt)
{
    updateControl(dt);
    updateInput();
    updateRotation(dt);
    updateMovement(dt);
    growEffectTime += dt;
    renderTarget();
}
