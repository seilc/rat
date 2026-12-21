#include "xCommon.h"
#include "zHumanVehiclePlayerActions.h"

#include "xCollide.h"
#include "xColor.h"
#include "xDebugTweak.h"
#include "xDraw.h"
#include "xFile.h"
#include "xFX.h"
#include "xGrid.h"
#include "xHud.h"
#include "xQuickCull.h"
#include "xSndMgr.h"
#include "xSurface.h"
#include "zCam.h"
#include "zCompLogicWaiter.h"
#include "zEntSimpleObj.h"
#include "zEvent.h"
#include "zGlobals.h"
#include "zGrid.h"
#include "zHashes.h"
#include "zICompNPCEntity.h"
#include "zNPCCommon.h"
#include "zPlatform.h"
#include "zScene.h"
#include "zSurface.h"

#include "decomp.h"

#include <stdio.h>
#include <string.h>

static void InitAttackState(zCombatAttack* attack, char* state, F32 start, F32 end, F32 radius, U16 bone0, zHitSource source, S16 damage); // UNUSED
static void AddEffects(zCombatAttack* attack, zAttackHitEffect hitEffect, zAttackEffect effect, F32 start, F32 end, U16 bone0, U16 bone1, zCombatAttack::hitCallback hitCB); // UNUSED

static char* surfaceNames[NUM_DRIVE_SURFACES] = { "Regular", "Slippery", "Sticky", "Hazard" };
static zHumanVehiclePlayerDrive::driveSurfaceDescriptor surfaceDescriptors[NUM_DRIVE_SURFACES] = {
    { 1.0f, 0.6f, 1.2f, 1.0f },
    { 0.2f, 0.1f, 0.1f, 1.0f },
    { 1.0f, 0.6f, 1.2f, 0.2f },
    { 1.0f, 0.6f, 1.2f, 1.0f }
};

namespace
{

bool cameraRestartHack;
bool altControls = true;
xTWEAKABLE F32 IDLE_SPEED = 0.4f;
xTWEAKABLE F32 WALK_SPEED = 3.0f;
xTWEAKABLE F32 GRAVITY = 0.25f;
xTWEAKABLE F32 FORWARD_ROLL_RETARDING = 0.02f;
xTWEAKABLE F32 MAX_ACCELERATION = 0.4f;
xTWEAKABLE F32 MAX_NORMAL_SPEED = 6.5f;
xTWEAKABLE F32 MAX_TURN_SPEED = 6.0f;
xTWEAKABLE F32 MIN_SPEED = 0.0f;
xTWEAKABLE F32 ENGINE_BRAKING_DECELERATION = 0.2f;
xTWEAKABLE F32 TURN_MAX = 321.0f;
xTWEAKABLE F32 COLLISION_REFLECTION_VERTICAL = 0.5f;
xTWEAKABLE F32 COLLISION_REFLECTION_HORIZONTAL = 0.0f;
xTWEAKABLE F32 COLLISION_REFLECTION_HORIZONTAL_NPC = 0.7f;
xTWEAKABLE F32 COLLISION_REFLECTION_HORIZONTAL_DST = 0.7f;
xTWEAKABLE F32 SECONDARY_DIST = 30.0f;
xTWEAKABLE F32 MARGIN_ANGLE = 0.0f;
xTWEAKABLE F32 SKID_FX_VEL_MIN = 1.8f;
xTWEAKABLE F32 SKID_FX_VEL_MAX = 3.6f;
xTWEAKABLE F32 TURN_SPEED = 14.0f;
xTWEAKABLE F32 ACCEL_THRESHOLD = 0.2f;
xTWEAKABLE bool ACCEL_ON_STICK = false;
xTWEAKABLE bool HIT_REACT_ANIM = false;
xTWEAKABLE F32 KNOCKBACK_DIST = 2.0f;
xTWEAKABLE F32 BIG_EPSILON = 0.01f;
zCamPlayer::rest_config driveRest = { 2.5f, DEG2RAD(5.0f), 0.0f, 0.0f };

} // namespace

#if DEBUG || RELEASE
void zHumanVehiclePlayerDrive::AddTweaks()
{
    char prefix[128];
    sprintf(prefix, "Player|Human Vehicle|");

    char buffer[256];

    for (S32 i = 0; i < NUM_DRIVE_SURFACES; i++) {
        sprintf(buffer, "Player|Human Vehicle|Surfaces|%c: %s Slide Threshold", 'A' + i, surfaceNames[i]);
        xTWEAK(buffer, &surfaceDescriptors[i].slideThreshold, 0.0f, 50.0f, NULL, NULL, 2);
        sprintf(buffer, "Player|Human Vehicle|Surfaces|%c: %s Traction Static", 'A' + i, surfaceNames[i]);
        xTWEAK(buffer, &surfaceDescriptors[i].staticTraction, 0.0f, 1.0f, NULL, NULL, 2);
        sprintf(buffer, "Player|Human Vehicle|Surfaces|%c: %s Traction Sliding", 'A' + i, surfaceNames[i]);
        xTWEAK(buffer, &surfaceDescriptors[i].slidingTraction, 0.0f, 1.0f, NULL, NULL, 2);
        sprintf(buffer, "Player|Human Vehicle|Surfaces|%c: %s Top Speed Factor", 'A' + i, surfaceNames[i]);
        xTWEAK(buffer, &surfaceDescriptors[i].topSpeedFactor, 0.0f, 1.0f, NULL, NULL, 2);
    }

    xTWEAK_BOOL("Player|Human Vehicle|Is Sliding", &isSliding, NULL, NULL, 0);
    xTWEAK_BOOL("Player|Human Vehicle|Hit React Anim", &HIT_REACT_ANIM, NULL, NULL, 0);
    xAUTOTWEAK_VAR(prefix, scalarVel, 0.0f, 0.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, IDLE_SPEED, 0.01f, 1.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, MAX_NORMAL_SPEED, 0.01f, 25.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, MAX_TURN_SPEED, 0.01f, 25.0f, NULL, NULL, 0, true);

    xAUTOTWEAK_VAR(prefix, MIN_SPEED, 0.0f, 100.0f, NULL, NULL, 0, true);

    xTWEAK("Player|Human Vehicle|Knockback", &COLLISION_REFLECTION_HORIZONTAL, 0.0f, 1.0f, NULL, NULL, 0);
    xTWEAK("Player|Human Vehicle|Knockback NPC", &COLLISION_REFLECTION_HORIZONTAL_NPC, 0.0f, 1.0f, NULL, NULL, 0);
    xTWEAK("Player|Human Vehicle|Knockback Dest", &COLLISION_REFLECTION_HORIZONTAL_DST, 0.0f, 1.0f, NULL, NULL, 0);
    xAUTOTWEAK_VAR(prefix, WALK_SPEED, 0.0f, 100.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, TURN_SPEED, 0.0f, 100.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, MAX_ACCELERATION, 0.0f, 100.0f, NULL, NULL, 0, true);

    sprintf(prefix, "Player|Human Vehicle|Bound|");
    xAUTOTWEAK_VAR(prefix, boundYShift, 0.01f, 5.0f, NULL, NULL, 0, true);
}
#endif

void zHumanVehiclePlayerDrive::CameraRestartHack()
{
    cameraRestartHack = true;
}

void zHumanVehiclePlayerDrive::AddStates(xAnimTable* table)
{
    NewState(table, "Idle01", AnimState_EndLoop, 0);
    NewState(table, "Walk01", AnimState_EndLoop, 0);
    NewState(table, "Run01", AnimState_EndLoop, 0x10);
    NewState(table, "SmHitReact01", AnimState_EndStop, 0);
    NewState(table, "LgHitReact01", AnimState_EndStop, 0);
}

void zHumanVehiclePlayerDrive::AddActionTransitions(xAnimTable*)
{
}

void zHumanVehiclePlayerDrive::AddInternalTransitions(xAnimTable* table)
{
    xAnimTableNewTransition(table, "Idle01", "Walk01", anMoveStartCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "Walk01", "Idle01", anMoveStopCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.3f);
    xAnimTableNewTransition(table, "Walk01", "Run01", anRunStartCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "Run01", "Walk01", anRunStopCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "Walk01", "SmHitReact01", anSmHitReactStartCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "Run01", "SmHitReact01", anSmHitReactStartCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "Walk01", "LgHitReact01", anLgHitReactStartCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "Run01", "LgHitReact01", anLgHitReactStartCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "SmHitReact01", "Walk01", anHitReactToWalkCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "SmHitReact01", "Run01", anHitReactToRunCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "LgHitReact01", "Walk01", anHitReactToWalkCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "LgHitReact01", "Run01", anHitReactToRunCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
}

U32 zHumanVehiclePlayerDrive::MoveStartCheck(xAnimTransition*, xAnimSingle*)
{
    return scalarVel > IDLE_SPEED && player->model->Anim->Single->State->ID == HASH_Idle01;
}

U32 zHumanVehiclePlayerDrive::MoveStopCheck(xAnimTransition*, xAnimSingle*)
{
    return scalarVel <= IDLE_SPEED && player->model->Anim->Single->State->ID == HASH_Walk01;
}

U32 zHumanVehiclePlayerDrive::RunStartCheck(xAnimTransition*, xAnimSingle*)
{
    return scalarVel > WALK_SPEED && player->model->Anim->Single->State->ID == HASH_Walk01;
}

U32 zHumanVehiclePlayerDrive::RunStopCheck(xAnimTransition*, xAnimSingle*)
{
    return scalarVel <= WALK_SPEED && player->model->Anim->Single->State->ID == HASH_Run01 && !controllerInput;
}

U32 zHumanVehiclePlayerDrive::SmHitReactStartCheck(xAnimTransition*, xAnimSingle*)
{
    if (HIT_REACT_ANIM)
        return player->model->Anim->Single->State->ID != HASH_SmHitReact01 && player->model->Anim->Single->State->ID != HASH_LgHitReact01 && smHitReactPending;

    return 0;
}

U32 zHumanVehiclePlayerDrive::LgHitReactStartCheck(xAnimTransition*, xAnimSingle*)
{
    if (HIT_REACT_ANIM)
        return player->model->Anim->Single->State->ID != HASH_SmHitReact01 && player->model->Anim->Single->State->ID != HASH_LgHitReact01 && lgHitReactPending;

    return 0;
}

U32 zHumanVehiclePlayerDrive::HitReactToWalkCheck(xAnimTransition*, xAnimSingle*)
{
    return isAnimStateStopped(player->model->Anim->Single->State->ID) && scalarVel <= WALK_SPEED;
}

U32 zHumanVehiclePlayerDrive::HitReactToRunCheck(xAnimTransition*, xAnimSingle*)
{
    return isAnimStateStopped(player->model->Anim->Single->State->ID) && scalarVel > WALK_SPEED;
}

bool zHumanVehiclePlayerDrive::isAnimStateStopped(U32 stateID) const
{
    xAnimState* astate = player->model->Anim->Single->State;
    if (!astate)
        return false;
    if (stateID != astate->ID)
        return false;

    if (astate->Flags & AnimState_EndMask)
        return false;

    return player->model->Anim->Single->Time >= astate->Data->Duration;
}

void zHumanVehiclePlayerDrive::AddTransitionsFrom(xAnimTable*, const char*, U16, F32, U32, U32)
{
}

void zHumanVehiclePlayerDrive::Setup()
{
}

void zHumanVehiclePlayerDrive::Reset()
{
    inGroundContact = true;
    started = false;
    smHitReactPending = false;
    lgHitReactPending = false;
    steeringPosition = 0.0f;
    pCurrentSurface = &surfaceDescriptors[0];

    xAnimPlaySetState(player->model->Anim->Single, xAnimTableGetState(player->model->Anim->Table, "Idle01"));
    manager->SetCurrentAction(this);
}

void zHumanVehiclePlayerDrive::Begin()
{
    initCameraPending = true;
}

void zHumanVehiclePlayerDrive::ForceCameraOrientation()
{
    xVec3 targetPos;
    targetPos.AddScale(player->frame->mat.pos, player->frame->mat.at, SECONDARY_DIST);
    zCamGetDefault()->set_secondary_target(targetPos, 0.0f, MARGIN_ANGLE);
}

void zHumanVehiclePlayerDrive::End()
{
    if (!altControls) {
        zCamPlayer::rest_config defaultConfig;
        zCamGetDefault()->get_rest_default(defaultConfig);
        zCamGetDefault()->set_current_fov(zCamGetDefault()->get_current_default_fov());
        zCamGetDefault()->set_rest(defaultConfig, true, 0.0f);
        zCamGetDefault()->set_current_height(zCamGetDefault()->get_current_default_height());
        zCamGetDefault()->set_current_pitch_offset(zCamGetDefault()->get_current_default_pitch_offset());
        zCamGetDefault()->set_current_look_xz(zCamGetDefault()->get_current_default_look_xz());
        zCamGetDefault()->set_blend_speed_rest_dist(zCamGetDefault()->get_default_blend_speed_rest_dist());
        zCamGetDefault()->set_blend_speed_collide_dist(zCamGetDefault()->get_default_blend_speed_collide_dist());
        zCamGetDefault()->set_speed_input_theta(zCamGetDefault()->get_speed_input_theta_default());
        zCamGetDefault()->reset_secondary_target();
    }
}

void zHumanVehiclePlayerDrive::Move(xScene* s, F32 dt, xEntFrame* frame)
{
    zHumanVehiclePlayer* hvPlayer = (zHumanVehiclePlayer*)player;

    if (initCameraPending || cameraRestartHack) {
        if (!altControls) {
            zCamGetDefault()->set_rest(driveRest, false, 0.0f);
            zCamGetDefault()->set_current_height(1.4f);
            zCamGetDefault()->set_blend_speed_rest_dist(80.0f);
            zCamGetDefault()->set_blend_speed_collide_dist(40.0f);
            zCamGetDefault()->set_current_pitch_offset(-DEG2RAD(9.0f));
            zCamGetDefault()->set_current_look_xz(100.0f);
            zCamGetDefault()->set_speed_input_theta(5.0f);
            zCamGetDefault()->set_current_fov(DEG2RAD(85.0f));
            ForceCameraOrientation();
        }
        initCameraPending = false;
        cameraRestartHack = false;
        xAnimPlaySetState(player->model->Anim->Single, xAnimTableGetState(player->model->Anim->Table, "Idle01"));
    }

    if (player->HandleFlyCheat(s, dt, frame))
        return;

    F32 steer = 0.0f;
    F32 accel = 0.0f;
    if (player->IsControlOn() && hvPlayer->isOn) {
        steer = player->GetPlayerInput().stick1.x;
        if (ACCEL_ON_STICK) {
            if (player->GetPlayerInput().stick1.y > ACCEL_THRESHOLD)
                accel = 1.0f;
        }
        else if (!altControls) {
            if (player->GetPlayerInput().on.jump)
                accel = 1.0f;
        }
    }

    Physics(dt, steer, accel, frame);
    if (!altControls)
        ForceCameraOrientation();

    hvPlayer->contextManager.UpdateProximityFX(hvPlayer, dt);
}

void zHumanVehiclePlayerDrive::Physics(F32 dt, F32 steer, F32 accel, xEntFrame* frame)
{
    zHumanVehiclePlayer* hvPlayer = (zHumanVehiclePlayer*)player;
    F32 lastSpeed = xVec3Length(&hvPlayer->velocity);
    F32 forwardSpeed = xVec3Dot(&frame->mat.at, &hvPlayer->velocity);
    F32 rightSpeed = xVec3Dot(&frame->mat.right, &hvPlayer->velocity);
    F32 upSpeed = xVec3Dot(&frame->mat.up, &hvPlayer->velocity);

    if (!player->IsControlOn()) {
        hvPlayer->velocity.x = 0.0f;
        hvPlayer->velocity.y = 0.0f;
        hvPlayer->velocity.z = 0.0f;
        scalarVel = 0.0f;
        if (player->model->Anim->Single->State->ID != HASH_Idle01) {
            xAnimPlaySetState(player->model->Anim->Single, xAnimTableGetState(player->model->Anim->Table, "Idle01"));
            player->model->Anim->Single->CurrentSpeed = 1.0f;
        }
        return;
    }
    F32 speedPercentage;
    if (xabs(steer) < 0.1f)
        speedPercentage = lastSpeed / MAX_NORMAL_SPEED;
    else
        speedPercentage = lastSpeed / MAX_TURN_SPEED;

    F32 surfaceSpeedPercentage = MAX(0.0f, speedPercentage / pCurrentSurface->topSpeedFactor);
    speedPercentage = CLAMP(speedPercentage, 0.0f, 1.0f);

    F32 steerAngle = 0.0f, absmag;
    if (altControls) {
        F32 x, z, stickCameraAngle, analogMag;
        player->GetPlayerInput().GetAnalog1(x, z, stickCameraAngle, analogMag);
        absmag = MAX(xabs(x), xabs(z));
        accel = analogMag;

        xMat4x3 playerAbsMat;
        xMat4x3Copy(&playerAbsMat, &zCamGetMatrix());

        if (analogMag > 0.001f) {
            F32 camAngle = xatan2(playerAbsMat.right.z, playerAbsMat.right.x);

            stickCameraAngle -= camAngle;
            stickCameraAngle = xClampAngle0_2PI(stickCameraAngle);

            F32 angle_difference = stickCameraAngle - hvPlayer->modelYaw;
            if (angle_difference > M_PI)
                angle_difference -= 2.0f * M_PI;
            else if (angle_difference < -M_PI)
                angle_difference += 2.0f * M_PI;

            steerAngle = CLAMP(angle_difference, -TURN_SPEED * dt, TURN_SPEED * dt);
            hvPlayer->modelYaw += steerAngle;
            CalculateIdealOrientation(hvPlayer->modelYaw, (xMat3x3*)frame);

            controllerInput = true;
        } else
            controllerInput = false;
    } else {
        absmag = xabs(steer);
        steeringPosition += steer - steeringPosition;

        static F32 driveAngle = 0.0f;
        F32 steerFactor = steeringPosition / 128.0f;
        if (speedPercentage < 0.01f && !(accel > 0.0f))
            steerFactor = 0.0f;
        steerAngle = dt * (steerFactor * TURN_MAX);

        hvPlayer->modelYaw += steerAngle;

        if (absmag > 0.001f)
            controllerInput = true;
        else
            controllerInput = false;
    }

    if (hvPlayer->modelYaw > M_PI)
        hvPlayer->modelYaw -= 2.0f * M_PI;
    else if (hvPlayer->modelYaw < -M_PI)
        hvPlayer->modelYaw += 2.0f * M_PI;

    isSliding = xabs(rightSpeed) > pCurrentSurface->slideThreshold;

    F32 accelerationFactor = 0.0f;
    xVec3 tempVelocity = hvPlayer->velocity;
    tempVelocity.y = 0.0f;
    F32 oldVelMag = tempVelocity.length();
    if (accel > 0.0f) {
        started = true;

        if (surfaceSpeedPercentage <= 1.0f)
            accelerationFactor = accel * ((1.0f - surfaceSpeedPercentage) * MAX_ACCELERATION);
        else
            accelerationFactor = (1.0f - surfaceSpeedPercentage) * ENGINE_BRAKING_DECELERATION;
    }
    else if (oldVelMag <= MIN_SPEED && started) {
        accelerationFactor = (1.0f - surfaceSpeedPercentage) * MAX_ACCELERATION;
    }

    xVec3 newVelocity;
    xVec3 acceleration = frame->mat.at;
    acceleration.Scale(accelerationFactor);
    if (!(accel > 0.0f)) {
        xVec3 forwardVelocity = frame->mat.at;
        forwardVelocity.Scale(forwardSpeed);
        acceleration.AddScale(forwardVelocity, -FORWARD_ROLL_RETARDING);
    }

    xVec3 rightVelocity = frame->mat.right;
    rightVelocity.Scale(rightSpeed);

    if (isSliding)
        acceleration.AddScale(rightVelocity, -0.1f * pCurrentSurface->slidingTraction);
    else
        acceleration.AddScale(rightVelocity, -0.1f * pCurrentSurface->staticTraction);

    acceleration.y -= GRAVITY;

    newVelocity.Add(hvPlayer->velocity, acceleration);

    tempVelocity = newVelocity;
    tempVelocity.y = 0.0f;
    F32 velMag = tempVelocity.length();
    if (!player->IsControlOn() || !hvPlayer->isOn || (velMag < IDLE_SPEED && !(accel > 0.0f) && player->model->Anim->Single->State->ID == HASH_Idle01)) {
        newVelocity.x = 0.0f;
        newVelocity.z = 0.0f;
    }

    xVec3 oldPos, newPos;
    hvPlayer->GetCenter(&oldPos);
    newPos.AddScale(oldPos, newVelocity, dt);

    xVec3 groundNormal;
    SphereCollision(&newPos, &newVelocity, &inGroundContact, &groundNormal);

    ApplyCollisionRebounds(&newVelocity, frame);

    hvPlayer->velocity = newVelocity;

    tempVelocity = hvPlayer->velocity;
    tempVelocity.y = 0.0f;
    scalarVel = tempVelocity.length();

    if (player->model->Anim->Single->State->ID == HASH_Idle01 ||
        player->model->Anim->Single->State->ID == HASH_SmHitReact01 ||
        player->model->Anim->Single->State->ID == HASH_LgHitReact01)
        player->model->Anim->Single->CurrentSpeed = 1.0f;
    else if (player->model->Anim->Single->State->ID == HASH_Walk01)
        hvPlayer->HVCalcAnimSpeed(scalarVel, hvPlayer->animWalk);
    else if (player->model->Anim->Single->State->ID == HASH_Run01) {
        if (scalarVel < WALK_SPEED)
            hvPlayer->HVCalcAnimSpeed(WALK_SPEED, hvPlayer->animRun);
        else
            hvPlayer->HVCalcAnimSpeed(scalarVel, hvPlayer->animRun);
    } else
        player->model->Anim->Single->CurrentSpeed = scalarVel;

    DepenetrateCollisionList(&newPos, PLSBOUND_RADIUS);

    PreventPoppingThroughWorld(&oldPos, &newPos, &newVelocity);

    CalculateIdealOrientation(hvPlayer->modelYaw, (xMat3x3*)frame);

    frame->mat.pos.AddScale(newPos, frame->mat.up, -boundYShift);

    hvPlayer->LeanUpdate(steerAngle * absmag, dt);

    U32 animUserFlag = player->model->Anim->Single->State ? player->model->Anim->Single->State->UserFlags : 0;
    if (animUserFlag & 0x10) {
        if (player->model->Anim->Single->State->ID == HASH_Idle01)
            player->model->Anim->Single->BilinearLerp[0] = steer < 0.0f ? 0.0f : 2.0f;
        else
            player->model->Anim->Single->BilinearLerp[0] = hvPlayer->leanLerp;
    }

    U32 blendUserFlag = player->model->Anim->Single->Blend && player->model->Anim->Single->Blend->State ? player->model->Anim->Single->Blend->State->UserFlags | 0x80000000 : 0;
    if (blendUserFlag & 0x10) {
        if (player->model->Anim->Single->State->ID == HASH_Idle01)
            player->model->Anim->Single->Blend->BilinearLerp[0] = steer < 0.0f ? 0.0f : 2.0f;
        else
            player->model->Anim->Single->Blend->BilinearLerp[0] = hvPlayer->leanLerp;
    }

    F32 skidFXIntensity = (xabs(rightSpeed) - SKID_FX_VEL_MIN) / (SKID_FX_VEL_MAX - SKID_FX_VEL_MIN);
    skidFXIntensity = CLAMP(skidFXIntensity, 0.0f, 1.0f);
}

void zHumanVehiclePlayerDrive::CalculateIdealOrientation(F32 yaw, xMat3x3* pIdealOrientation)
{
    xMat3x3 yawMatrix;
    xMat3x3RotY(&yawMatrix, yaw);

    *pIdealOrientation = yawMatrix;
}

bool zHumanVehiclePlayerDrive::operator()(xEnt& ent)
{
    if (numCollisions == MAX_COLLISIONS)
        return false;

    if (!(ent.chkby & k_XENT_COLLTYPE_PC))
        return true;

    xCollis* pCollis = &collisions[numCollisions];
    xBoundHitsBound(&bound[currBound], &ent.bound, pCollis);
    if (!(pCollis->flags & k_HIT_IT))
        return true;

    S32 collisionsDetected = 0;
    if (ent.collLev == k_XENT_COLLLEV_MODEL) {
        xASSERT_L(771, MAX_COLLISIONS>=numCollisions);
        S32 maxCollisions = MAX_COLLISIONS - numCollisions;
        xASSERT_L(773, maxCollisions<255);
        xBoundHitsModel(&bound[currBound], ent.collModel, pCollis, maxCollisions, DEG2RAD(22.5f));

        for (S32 f = 0; f < maxCollisions; f++) {
            if (pCollis[f].flags & k_HIT_IT)
                collisionsDetected++;
            else
                break;
        }
        if (collisionsDetected == 0)
            return true;
    } else {
        collisionsDetected = 1;
    }

    for (S32 f = 0; f < collisionsDetected; f++) {
        pCollis[f].oid = ent.id;
        pCollis[f].optr = &ent;
        pCollis[f].mptr = ent.collModel;
        if (currBound == 0)
            collisionUserFlags[f + numCollisions] |= zCOLLISION_REFLECT_Y;
    }

    numCollisions += collisionsDetected;
    return true;
}

void zHumanVehiclePlayerDrive::SphereCollision(const xVec3* pNewPosition, const xVec3* pVelocity, bool* pInGroundContact, xVec3* pGroundNormal)
{
    for (S32 i = 0; i < NUM_DRIVE_SURFACES; i++)
        collisionTypes[i] = 0;

    xSphere collisionSphere[NUM_BOUNDS];
    collisionSphere[0].center = *pNewPosition;
    collisionSphere[0].r = PLSBOUND_RADIUS;
    xModelGetBoneLocationScaled(collisionSphere[1].center, *player->model, 3);
    collisionSphere[1].r = PLSBOUND_MIDRADIUS;
    xModelGetBoneLocationScaled(collisionSphere[2].center, *player->model, 9);
    collisionSphere[2].r = PLSBOUND_RADIUS;
    xModelGetBoneLocationScaled(collisionSphere[3].center, *player->model, 21);
    collisionSphere[3].r = PLSBOUND_RADIUS;
    xModelGetBoneLocationScaled(collisionSphere[4].center, *player->model, 36);
    collisionSphere[4].r = PLSBOUND_RADIUS;
#if DEBUG || RELEASE
    if (((zHumanVehiclePlayer*)player)->debugDrawDebugLines) {
        xDrawSetColor(g_CYAN);
        for (S32 i = 0; i < NUM_BOUNDS; i++)
            xDrawSphere(&collisionSphere[i]);
    }
#endif

    memset(collisions, 0, sizeof(collisions));
    for (S32 i = 0; i < MAX_COLLISIONS; i++) {
        collisionUserFlags[i] = 0;
        collisions[i].flags = k_HIT_CALC_ALL;
    }

    currBound = 0;
    numCollisions = 0;
    S32 numGroundCollisions = 0;
    for (currBound = 0; currBound < NUM_BOUNDS; currBound++) {
        S32 tempNumCollisions = xSphereHitsEnv3(&collisionSphere[currBound], globals.sceneCur->env, &collisions[numCollisions], MAX_JSP_COLLISIONS, 0.0f);
        if (currBound == 0) {
            for (S32 i = 0; i < tempNumCollisions; i++)
                collisionUserFlags[i] |= zCOLLISION_REFLECT_Y;
            numGroundCollisions = tempNumCollisions;
        }
        numCollisions += tempNumCollisions;
    }

    for (currBound = 0; currBound < NUM_BOUNDS; currBound++) {
        bound[currBound].type = k_XBOUNDTYPE_SPHERE;
        bound[currBound].sph.r = collisionSphere[currBound].r;
        xVec3Copy(&bound[currBound].sph.center, &collisionSphere[currBound].center);
        xQuickCullForSphere(&bound[currBound].qcd, &bound[currBound].sph);
        xGridCheckBound(colls_grid, bound[currBound], bound[currBound].qcd, *this);
        xGridCheckBound(colls_oso_grid, bound[currBound], bound[currBound].qcd, *this);
        xGridCheckBound(npcs_grid, bound[currBound], bound[currBound].qcd, *this);
    }

    xVec3 averageGroundNormal;
    averageGroundNormal.assign(0.0f, 0.0f, 0.0f);

    smHitReactPending = false;
    lgHitReactPending = false;

    for (S32 i = 0; i < numCollisions; i++) {
        xASSERT_L(881, collisions[i].flags & k_HIT_IT);

        const xSurface* pSurface = NULL;
        if (i < numGroundCollisions) {
            if (collisions[i].optr) {
                if (collisions[i].mptr)
                    pSurface = ((xModelInstance*)collisions[i].mptr)->Surf;
            } else {
                pSurface = zSurfaceGetSurface(collisions[i].oid);
            }
        }

        bool isWallSurfaceType = false;
        if (pSurface) {
            zSurfaceProps* pSurfaceProps = (zSurfaceProps*)pSurface->moprops;
            xASSERT_L(902, pSurfaceProps && pSurfaceProps->asset);

            U32 surfaceType = pSurfaceProps->asset->surf_type;
            DECOMP_FORCEVREGS((U32)pSurfaceProps->asset->surf_type);
            if (surfaceType == 16) {
                pCurrentSurface = &surfaceDescriptors[1];
                collisionTypes[1] = 1;
            }
            else if (surfaceType == 19) {
                pCurrentSurface = &surfaceDescriptors[2];
                collisionTypes[2] = 1;
            }
            else if (pSurfaceProps->asset->game_damage_type == 6) {
                pCurrentSurface = &surfaceDescriptors[3];
                collisionTypes[3] = 1;
            } else {
                pCurrentSurface = &surfaceDescriptors[0];
                collisionTypes[0] = 1;
            }
        }

        xEnt* pEntity = (xEnt*)collisions[i].optr;
        if (pEntity) {
            switch (pEntity->baseType) {
            case eBaseTypeNPC:
            case eBaseTypeNPCEntity:
            {
                xVec3 playerPos = *xEntGetPos(CURPLAYERS[0]);
                xVec3 npcPos = *xEntGetPos(pEntity);

                xVec3 knockback, delta;
                delta.Sub(npcPos, playerPos);
                knockback.x = delta.x;
                knockback.y = 0.0f;
                knockback.z = delta.z;
                knockback.normalize();

                xVec3 tempVelocity = *pVelocity;
                tempVelocity.y = 0.0f;
                F32 scalarVel2 = tempVelocity.length();
                knockback *= scalarVel2 * KNOCKBACK_DIST;

                zICompNPCEntity* npcEnt = (zICompNPCEntity*)pEntity;
                zNPCBase* npcOwn = npcEnt->GetOwner();
                zICompLogic* logicComponent = npcOwn->GetLogicComponent();
                zCompLogicWaiter* waiterLogicComponent = (zCompLogicWaiter*)logicComponent;
                waiterLogicComponent->knockback(&knockback);
                DECOMP_FORCEVREGS(i << 1 | i << 2 | i << 3 | i);

                collisionUserFlags[i] |= zCOLLISION_NPC;
                break;
            }
            case eBaseTypeStatic:
            case eBaseTypeCarryableObject:
            {
                zEntSimpleObj* pSimpleObj = (zEntSimpleObj*)pEntity;
                if (pSimpleObj->destructible) {
                    F32 hitParams[4] = { 1.0f, 1.0f, 0.0f, 0.0f };
                    zEntEvent(CURPLAYERS[0], pEntity, eEventHit, hitParams);
                    collisionUserFlags[i] |= zCOLLISION_DST;
                }
                break;
            }
            case eBaseTypePlatform:
            {
                zPlatform* pPlatform = (zPlatform*)pEntity;
                F32 hitParams[4] = { 1.0f, 1.0f, 0.0f, 0.0f };
                zEntEvent(CURPLAYERS[0], pEntity, eEventHit, hitParams);
                if (pPlatform->destructible)
                    collisionUserFlags[i] |= zCOLLISION_DST;
                break;
            }
            default:
                xFAIL_MSG_L(1021, "Unknown entity type in vehicle collision");
                break;
            }
        }

        xVec3 downVec = player->frame->mat.up;
        downVec.Negate();

        F32 collisionDownDist = xVec3Dot(&downVec, &collisions[i].tohit);
        bool isLowCollision = xVec3Dot(&downVec, &collisions[i].hdng) > boundYShift / PLSBOUND_RADIUS && collisionDownDist > boundYShift - BIG_EPSILON;

        bool isHighCollision = collisionDownDist < boundYShift;

        F32 normDotUp = xVec3Dot(&g_Y3, &collisions[i].norm);
        normDotUp = CLAMP(normDotUp, 0.0f, 1.0f);
        F32 angleFromFlat = xacos(normDotUp);

        bool isSteepSurface = angleFromFlat > DEG2RAD(45.0f);

        bool drawLine = true;

        if (isSteepSurface) {
            collisionUserFlags[i] |= zCOLLISION_NEEDS_DEPEN_OUTER_BOUND;

            F32 normDot = xVec3Dot(&collisions[i].norm, pVelocity);
            if (normDot < 0.0f) {
                xDrawSetColor(g_RED);
                collisionUserFlags[i] |= zCOLLISION_NEEDS_REFLECTION;
            }
        }
        else if (!isSteepSurface && isLowCollision) {
            F32 downDist = xVec3Dot(&downVec, &collisions[i].tohit);
            F32 distFromMidShockPos = downDist - boundYShift;
            if (distFromMidShockPos < 0.0f) {
                averageGroundNormal += collisions[i].norm;
                collisionUserFlags[i] |= zCOLLISION_NEEDS_DEPEN_INNER_BOUND;
            }
        }
        else if (!isSteepSurface && !isLowCollision) {
            collisionUserFlags[i] |= zCOLLISION_NEEDS_REFLECTION | zCOLLISION_NEEDS_DEPEN_INNER_BOUND;
        }

        if (drawLine)
            DECOMP_FORCEVREGS(i << 2);
    }

    if (numGroundCollisions) {
        averageGroundNormal /= numGroundCollisions;
        xVec3Normalize(&averageGroundNormal, &averageGroundNormal);
    }

    *pGroundNormal = averageGroundNormal;
    *pInGroundContact = numGroundCollisions > 0;

    if (smHitReactPending && lgHitReactPending)
        smHitReactPending = false;
}

void zHumanVehiclePlayerDrive::CollisionFX(eCollisionType type, F32)
{
    zHumanVehiclePlayer* hvPlayer = (zHumanVehiclePlayer*)player;

    switch (type) {
    case eCollisionTypeHeadOn:
        hvPlayer->Rumble(1);
        break;
    case eCollisionTypeSideKnock:
        hvPlayer->Rumble(0);
        break;
    case eCollisionTypeDamage:
        hvPlayer->Rumble(2);
        break;
    default:
        xFAIL_L(1194);
    }
    xSndMgrPlay(hvPlayer->soundAsset[1], 0, NULL);
}

void zHumanVehiclePlayerDrive::ApplyCollisionRebounds(xVec3* pVelocity, xEntFrame* frame)
{
    for (S32 i = 0; i < numCollisions; i++) {
        F32 collisionReflectionHorizontal = COLLISION_REFLECTION_HORIZONTAL;
        if (collisionUserFlags[i] & zCOLLISION_NPC)
            collisionReflectionHorizontal = COLLISION_REFLECTION_HORIZONTAL_NPC;
        else if (collisionUserFlags[i] & zCOLLISION_DST)
            collisionReflectionHorizontal = COLLISION_REFLECTION_HORIZONTAL_DST;

        if (collisionUserFlags[i] & zCOLLISION_NEEDS_REFLECTION) {
            F32 normDot = xVec3Dot(&collisions[i].norm, pVelocity);
            if (normDot >= 0.0f)
                continue;

            xVec3 initialVel = *pVelocity;

            if (collisionUserFlags[i] & zCOLLISION_REFLECT_Y)
                pVelocity->y = pVelocity->y - collisions[i].norm.y * (normDot * (1.0f + COLLISION_REFLECTION_VERTICAL));
            pVelocity->x = pVelocity->x - collisions[i].norm.x * (normDot * (1.0f + collisionReflectionHorizontal));
            pVelocity->z = pVelocity->z - collisions[i].norm.z * (normDot * (1.0f + collisionReflectionHorizontal));

            F32 vehicleWallAngle = xacos(xVec3Dot(&frame->mat.at, &collisions[i].norm));
            F32 VEHICLE_FRONT_ANGLE_RANGE = DEG2RAD(35.0f);
            if (vehicleWallAngle > M_PI - VEHICLE_FRONT_ANGLE_RANGE) {
                F32 forwardSpeed = xVec3Dot(&frame->mat.at, &initialVel);
                xVec3 forwardVel = frame->mat.at;
                forwardVel.Scale(forwardSpeed);

                F32 wallForce = -xVec3Dot(&collisions[i].norm, &forwardVel);
                F32 CRASH_SPEED_THRESHOLD = 4.0f;
                if (wallForce > CRASH_SPEED_THRESHOLD)
                    CollisionFX(eCollisionTypeHeadOn, 1.0f);

                if (wallForce > 2.0f) {
                    if (collisionUserFlags[i] & zCOLLISION_NPC)
                        lgHitReactPending = true;
                    else
                        smHitReactPending = true;
                }
            } else {
                xVec3 velocityDelta;
                velocityDelta.Sub(*pVelocity, initialVel);
                F32 verticalVelocityDelta = xabs(velocityDelta.y);
                F32 velocityDeltaSize = xVec3Length(&velocityDelta);
                if (velocityDeltaSize > 10.0f && xabs(collisions[i].norm.y) < 0.4f) {
                    F32 SIDE_KNOCK_MIN_VEL = 4.0f;
                    F32 SIDE_KNOCK_MAX_VEL = 10.0f;
                    F32 volumeFactor = (velocityDeltaSize - SIDE_KNOCK_MIN_VEL) / (SIDE_KNOCK_MAX_VEL - SIDE_KNOCK_MIN_VEL);

                    volumeFactor = CLAMP(volumeFactor, 0.0f, 1.0f);

                    if (volumeFactor) {
                        CollisionFX(eCollisionTypeSideKnock, volumeFactor);
                        if (collisionUserFlags[i] & zCOLLISION_NPC)
                            lgHitReactPending = true;
                        else
                            smHitReactPending = true;
                    }
                }
            }
        }
    }
}

void zHumanVehiclePlayerDrive::DepenetrateCollisionList(xVec3* pPosition, F32)
{
    for (S32 i = 0; i < numCollisions; i++) {
        if (collisionUserFlags[i] & (zCOLLISION_NEEDS_DEPEN_OUTER_BOUND | zCOLLISION_NEEDS_DEPEN_INNER_BOUND)) {
            if (collisionUserFlags[i] & zCOLLISION_NEEDS_DEPEN_INNER_BOUND) {
                F32 innerBound = boundYShift;
                F32 depenDepth = xVec3Length(&collisions[i].depen);

                xVec3 depen = collisions[i].depen;
                if (depenDepth > PLSBOUND_RADIUS - innerBound) {
                    F32 depenScale = (depenDepth - (PLSBOUND_RADIUS - innerBound)) / depenDepth;
                    depen *= depenScale;
                    *pPosition += depen;
                }
            } else {
                *pPosition += collisions[i].depen;
            }
        }
    }
}

void zHumanVehiclePlayerDrive::PreventPoppingThroughWorld(const xVec3* pStartPosition, xVec3* pEndPosition, xVec3* pVelocity)
{
    xVec3 startPos, endPos, direction;
    startPos = *pStartPosition;
    endPos = *pEndPosition;
    direction.Sub(endPos, startPos);
    F32 rayLength = xVec3Normalize(&direction, &direction);

    xRay3 ray;
    xVec3Copy(&ray.origin, &startPos);
    xVec3Copy(&ray.dir, &direction);
    ray.max_t = rayLength;
    ray.min_t = 0.0f;
    ray.flags = XRAY3_USE_MIN | XRAY3_USE_MAX;
    xCollis collision;
    collision.flags = k_HIT_CALC_DIST | k_HIT_CALC_NORM;

    xRayHitsEnv(&ray, globals.sceneCur->env, &collision);

    xDrawSetColor(g_GREEN);
    if (collision.flags & k_HIT_IT) {
        S32 a = 0;
        xDrawSetColor(g_RED);
        *pEndPosition = startPos;

        F32 normDot = xVec3Dot(&collision.norm, pVelocity);
        if (normDot < 0.0f) {
            pVelocity->y = pVelocity->y - collision.norm.y * (normDot * (1.0f + COLLISION_REFLECTION_VERTICAL));
            pVelocity->x = pVelocity->x - collision.norm.x * (normDot * (1.0f + COLLISION_REFLECTION_HORIZONTAL));
            pVelocity->z = pVelocity->z - collision.norm.z * (normDot * (1.0f + COLLISION_REFLECTION_HORIZONTAL));
        }
    }

#if DEBUG || RELEASE
    if (((zHumanVehiclePlayer*)player)->debugDrawDebugLines) {
        F32 offset = 3.0f;
        startPos.y += offset;
        endPos.y += offset;
        xDrawLine(&startPos, &endPos);
    }
#endif
}
