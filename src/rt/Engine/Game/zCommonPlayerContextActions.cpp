#include "xCommon.h"
#include "zCommonPlayerContextActions.h"

#include "xDraw.h"
#include "xSplineAsset.h"
#include "zCam.h"
#include "zCompLogicSpringBoard.h"
#include "zContextObjectPoleSwing.h"
#include "zContextObjectTightrope.h"
#include "zEvent.h"
#include "zHeistLookoutPoint.h"
#include "zINPC.h"
#include "zScene.h"
#include "zSpringboard.h"

U32 zPlayerContextAction::MountedCheck(xAnimTransition*, xAnimSingle*)
{
    return GetCommonPlayer()->contextManager.Mounted();
}

namespace
{
    xTWEAKABLE F32 TURN_ANIM_TIME = 0.5f;
    xTWEAKABLE F32 WALK_SPEED = 4.0f;
    xTWEAKABLE F32 LEAN_BALANCING_FORCE = 2.0f;
    xTWEAKABLE F32 LEAN_GRAVITY_FORCE = 1.15f;
    xTWEAKABLE F32 LEAN_FALL_ANGLE = M_PI * 45.0f / 180.0f;
    xTWEAKABLE F32 LEAN_DIFF_ACCEL = 9.5f;
    xTWEAKABLE F32 TURN_AROUND_ANGLE = M_PI * 153.0f / 180.0f;
    xTWEAKABLE F32 TURN_AROUND_MAGNITUDE = 0.5f;
    xTWEAKABLE F32 ORIENTATION_LOOK_AHEAD_SPEED = 20.0f;
    xTWEAKABLE F32 SPEED_INPUT_THETA = 25.0f;
    xTWEAKABLE F32 START_BLEND_TIME = 1.0f;
    xTWEAKABLE F32 INAIR_LEAN_RATE = 0.33f;
    xTWEAKABLE bool CONST_LEAN_GRAVITY = false;
    xTWEAKABLE F32 CONST_LEAN_GRAVITY_FORCE = 0.45f;
    xTWEAKABLE F32 LEAN_GRAVITY_FORCE_MAX = 0.65f;
    xTWEAKABLE F32 LEAN_GRAVITY_FORCE_MIN = 0.2f;
    zCamPlayer::rest_config tightropeRest = { 4.5f, DEG2RAD(40.0f), 0.0f, 0.0f };
#if DEBUG || RELEASE
    bool debugDraw = false;
    bool debugDrawLandState = true;
    bool debugDrawBalanceMeter = true;
#endif
} // namespace

#if DEBUG || RELEASE
void zPlayerTightrope::AddTweaks()
{
    zContextObjectTightrope::AddStaticTweaks();
    const char* prefix = "Player|Context Objects|Tightrope|";
    xAUTOTWEAK_VAR(prefix, WALK_SPEED, 0.0f, 1000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, TURN_AROUND_MAGNITUDE, 0.0f, 1.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, TURN_AROUND_ANGLE, 0.0f, 180.0f, &cb_tweak_convert_degrees, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, LEAN_FALL_ANGLE, 0.0f, 90.0f, &cb_tweak_convert_degrees, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, LEAN_DIFF_ACCEL, 0.0f, 1000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, ORIENTATION_LOOK_AHEAD_SPEED, 0.0f, 1000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, LEAN_BALANCING_FORCE, 0.0f, 1000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, LEAN_GRAVITY_FORCE, 0.0f, 1000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_BOOL_VAR(prefix, debugDraw, NULL, NULL, 0, true);
    xAUTOTWEAK_BOOL_VAR(prefix, debugDrawLandState, NULL, NULL, 0, true);
    xAUTOTWEAK_BOOL_VAR(prefix, debugDrawBalanceMeter, NULL, NULL, 0, true);

    xAUTOTWEAK_VAR(prefix, TURN_ANIM_TIME, 0.0f, 1000.0f, NULL, NULL, 0, true);

    xAUTOTWEAK_VAR(prefix, tightropeRest.dist, 0.0f, 1000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, tightropeRest.input_center_phi, 0.0f, 360.0f, &cb_tweak_convert_degrees, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, tightropeRest.pitch_offset, 0.0f, 360.0f, &cb_tweak_convert_degrees, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, tightropeRest.yaw_offset, 0.0f, 360.0f, &cb_tweak_convert_degrees, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, START_BLEND_TIME, 0.0f, 1000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, INAIR_LEAN_RATE, 0.0f, 1000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, CONST_LEAN_GRAVITY, 0, 1, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, CONST_LEAN_GRAVITY_FORCE, 0.0f, 1000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, LEAN_GRAVITY_FORCE_MAX, 0.0f, 1000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, LEAN_GRAVITY_FORCE_MIN, 0.0f, 1000.0f, NULL, NULL, 0, true);
}
#endif

void zPlayerTightrope::AddStates(xAnimTable* table)
{
    NewState(table, "TightropeMount01", AnimState_EndLoop, 0);

    NewState(table, "TightropeIdle01", AnimState_EndLoop, PLAYERANIM_TIGHTROPE_LEAN | PLAYERANIM_TIGHTROPE_MOVE);

    NewState(table, "TightropeWalk01", AnimState_EndLoop, PLAYERANIM_TIGHTROPE_LEAN | PLAYERANIM_TIGHTROPE_MOVE);

    NewState(table, "TightropeTurn01", AnimState_EndTransition, PLAYERANIM_TIGHTROPE_TURN);

    NewState(table, "TightropeStartFallR01", AnimState_EndTransition, 0);
    NewState(table, "TightropeStartFallL01", AnimState_EndTransition, 0);
    NewState(table, "TightropeCaughtR01", AnimState_EndTransition, 0);
    NewState(table, "TightropeCaughtL01", AnimState_EndTransition, 0);
    NewState(table, "TightropeFallLeft01", AnimState_EndTransition, 0);
    NewState(table, "TightropeFallRight01", AnimState_EndTransition, 0);
    NewState(table, "TightropeDismount01", AnimState_EndTransition, 0);
    NewState(table, "TightropeFallBelowR01", AnimState_EndTransition, 0);
    NewState(table, "TightropeFallBelowL01", AnimState_EndTransition, 0);
    NewState(table, "TightropeHang01", AnimState_EndLoop, 0);
    NewState(table, "TightropeGetUp01", AnimState_EndTransition, 0);
    NewState(table, "TightropeDrop01", AnimState_EndTransition, 0);

    NewState(table, "TightropeLand01", AnimState_EndTransition, PLAYERANIM_TIGHTROPE_LEAN);
}

void zPlayerTightrope::AddInternalTransitions(xAnimTable* table)
{
    xAnimTableNewTransition(table, "TightropeMount01", "TightropeIdle01", anIdleMountCheck, anMountedCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "TightropeMount01", "TightropeWalk01", anWalkMountCheck, anMountedCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);

    xAnimTableNewTransition(table, "TightropeWalk01", "TightropeIdle01", anIdleCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "TightropeIdle01", "TightropeWalk01", anWalkCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);

    xAnimTableNewTransition(table, "TightropeWalk01 TightropeIdle01", "TightropeTurn01", anTurnAroundCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "TightropeTurn01", "TightropeIdle01", anIdleCheck, anTurnAroundCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "TightropeTurn01", "TightropeWalk01", anWalkCheck, anTurnAroundCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.15f);

    xAnimTableNewTransition(table, "TightropeWalk01 TightropeIdle01", "TightropeFallLeft01", anFallLeftCheck, anFallCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "TightropeWalk01 TightropeIdle01", "TightropeFallRight01", anFallRightCheck, anFallCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);

    xAnimTableNewTransition(table, "TightropeStartFallL01", "TightropeCaughtL01", anCaughtCheck, anCaughtCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "TightropeStartFallR01", "TightropeCaughtR01", anCaughtCheck, anCaughtCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "TightropeCaught*", "TightropeIdle01", anIdleCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "TightropeCaught*", "TightropeWalk01", anWalkCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.15f);

    xAnimTableNewTransition(table, "TightropeWalk01", "TightropeDismount01", anDismountCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
}

void zPlayerTightrope::AddActionTransitions(xAnimTable* table)
{
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Jump, table, GetTransitionString());

    AddActionTransition(table, "TightropeFall*", "Fall01", NULL, 1000, 0.15f, AnimTransition_Default, 0);

    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Launch, table, GetTransitionString());

    zCommonPlayerActionsNormalTransitions(manager, table, "TightropeDismount01", 1000, 0.15f);

    AddActionTransition(table, "TightropeWalk01", "Fall01", NULL, 999, 0.15f, AnimTransition_Default, 0);
}

void zPlayerTightrope::AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags)
{
    AddActionTransition(table, fromStates, "TightropeMount01", anStartCheck, priority, blend, flags, userFlags);
}

U32 zPlayerTightrope::StartCheck(xAnimTransition*, xAnimSingle*)
{
    return GetCommonPlayer()->contextManager.CheckObjectType(ezContextObjectType_Tightrope);
}

U32 zPlayerTightrope::FallLeftCheck(xAnimTransition*, xAnimSingle*)
{
    return leanAngle < -LEAN_FALL_ANGLE;
}

U32 zPlayerTightrope::FallRightCheck(xAnimTransition*, xAnimSingle*)
{
    return leanAngle > LEAN_FALL_ANGLE;
}

U32 zPlayerTightrope::FallCB(xAnimTransition*, xAnimSingle*)
{
    leanAngle = 0.0f;
    player->Clear_gravityDisabled();
    return 0;
}

U32 zPlayerTightrope::CaughtCheck(xAnimTransition*, xAnimSingle*)
{
    return player->GetPlayerInput().pressed.contextMove;
}

U32 zPlayerTightrope::CaughtCB(xAnimTransition*, xAnimSingle*)
{
    leanAngle = 0.0f;
    leanSpeed = 0.0f;
    return 0;
}

U32 zPlayerTightrope::TurnAroundCheck(xAnimTransition*, xAnimSingle*)
{
    return xabs(angleDiff) > TURN_AROUND_ANGLE && magnitude >= TURN_AROUND_MAGNITUDE;
}

U32 zPlayerTightrope::TurnAroundCB(xAnimTransition*, xAnimSingle*)
{
    forward = !forward;
    return 0;
}

U32 zPlayerTightrope::DismountCheck(xAnimTransition*, xAnimSingle*)
{
    return hitEnd;
}

U32 zPlayerTightrope::IdleCheck(xAnimTransition*, xAnimSingle*)
{
    return speed == 0.0f;
}

U32 zPlayerTightrope::WalkCheck(xAnimTransition*, xAnimSingle*)
{
    return speed > 0.0f;
}

U32 zPlayerTightrope::IdleMountCheck(xAnimTransition* tran, xAnimSingle* anim)
{
    return speed == 0.0f && MountedCheck(tran, anim);
}

U32 zPlayerTightrope::WalkMountCheck(xAnimTransition* tran, xAnimSingle* anim)
{
    return speed > 0.0f && MountedCheck(tran, anim);
}

U32 zPlayerTightrope::MountedCB(xAnimTransition*, xAnimSingle*)
{
    player->Set_gravityDisabled();
    player->frame->vel.assign(0.0f);
    return 0;
}

void zPlayerTightrope::Begin()
{
    hitEnd = false;
    speed = 0.0f;
    leanSpeed = 0.0f;
    camBlendTimer = 0.0f;

    const zContextObjectTightrope* tightrope = (const zContextObjectTightrope*)GetCommonPlayer()->contextManager.GetCurrentObject();
    u = GetCommonPlayer()->contextManager.GetMountData().tightrope.u;
    xVec3 splineDir = tightrope->GetCurve()->evaluate(u, 1);
    splineDir.y = 0.0f;
    forward = player->frame->mat.at.dot(splineDir) >= 0.0f;
    zCamGetDefault()->set_rest(tightropeRest, false, START_BLEND_TIME);
    ForceCameraOrientation();
}

void zPlayerTightrope::ForceCameraOrientation()
{
    xVec3 targetPos;
    targetPos.AddScale(player->frame->mat.pos, player->frame->mat.at, 30.0f);
    zCamGetDefault()->set_secondary_target(targetPos, 0.0f, M_PI);
}

void zPlayerTightrope::End()
{
    GetCommonPlayer()->contextManager.Dismount(GetCommonPlayer());
    zCamPlayer::rest_config defaultConfig;
    zCamGetDefault()->get_rest_default(defaultConfig);
    zCamGetDefault()->set_rest(defaultConfig, true, 0.0f);
    zCamGetDefault()->reset_secondary_target();
    zCamGetDefault()->set_speed_input_theta(zCamGetDefault()->get_speed_input_theta_default());
}

void zPlayerTightrope::UpdateLean(F32 magnitude, F32 cosDiff, F32 dt)
{
    F32 leanDeltaSpeed = dt * (LEAN_DIFF_ACCEL * (magnitude * MIN(1.0f - cosDiff, 1.0f)));
    leanSpeed += (angleDiff > 0.0f) ? leanDeltaSpeed : -leanDeltaSpeed;

    leanSpeed -= leanSpeed * (LEAN_BALANCING_FORCE * dt);

    leanAngle += leanSpeed * dt;

    F32 gravityAdj;

    if (CONST_LEAN_GRAVITY) {
        F32 sin = isin(leanAngle);
        if (sin > 0.0f)
            gravityAdj = CONST_LEAN_GRAVITY_FORCE;
        else if (sin < 0.0f)
            gravityAdj = -CONST_LEAN_GRAVITY_FORCE;
        else
            gravityAdj = 0.0f;
    } else {
        gravityAdj = LEAN_GRAVITY_FORCE * isin(leanAngle);

        gravityAdj = CLAMP(gravityAdj, -LEAN_GRAVITY_FORCE_MAX, LEAN_GRAVITY_FORCE_MAX);
        if (gravityAdj > 0.0f && gravityAdj < LEAN_GRAVITY_FORCE_MIN)
            gravityAdj = LEAN_GRAVITY_FORCE_MIN;
        if (gravityAdj < 0.0f && gravityAdj > -LEAN_GRAVITY_FORCE_MIN)
            gravityAdj = -LEAN_GRAVITY_FORCE_MIN;
    }

    leanSpeed += gravityAdj * dt;

    player->model->Anim->Single->BilinearLerp[0] = 1.0f + leanAngle / LEAN_FALL_ANGLE;
}

void zPlayerTightrope::UpdatePos(const zContextObjectTightrope* tightrope, F32 dt)
{
    if (speed > 0.0f) {
        player->model->Anim->Single->CurrentSpeed = speed / WALK_SPEED;
        if (tightrope->Advance(speed * dt, u, forward))
            hitEnd = true;
        xVec3 newPos;
        tightrope->GetCurve()->evaluate(u, newPos);
        player->frame->dpos.Sub(newPos, player->frame->mat.pos);
    }
}

void zPlayerTightrope::TightropeMove(F32 dt, xEntFrame* frame, const zContextObjectTightrope* tightrope)
{
    F32 x = player->GetPlayerInput().stick1.x;
    F32 z = player->GetPlayerInput().stick1.y;
    magnitude = xsqrt(xsqr(x) + xsqr(z));
    F32 stickAngle = xatan2(x, z);
    stickAngle -= xatan2(zCamGetMatrix().right.z, zCamGetMatrix().right.x);

    F32 orientationLookAheadU = u;
    F32 lookAheadDist = magnitude * (ORIENTATION_LOOK_AHEAD_SPEED * dt);
    tightrope->Advance(lookAheadDist, orientationLookAheadU, forward);
    xVec3 lookAheadSplineDir = tightrope->GetCurve()->evaluate(orientationLookAheadU, 1);
    F32 lookAheadSplineAngle = xatan2(lookAheadSplineDir.x, lookAheadSplineDir.z);
    if (!forward)
        lookAheadSplineAngle -= M_PI;

    angleDiff = xDangleClamp(stickAngle - lookAheadSplineAngle);
    F32 cosDiff = icos(angleDiff);
    speed = WALK_SPEED * (magnitude * cosDiff);

    if (xEntGetAnimFlags(player) & PLAYERANIM_TIGHTROPE_MOVE)
        UpdatePos(tightrope, dt);
    if (xEntGetAnimFlags(player) & PLAYERANIM_TIGHTROPE_LEAN)
        UpdateLean(magnitude, cosDiff, dt);
    if (!(xEntGetAnimFlags(player) & PLAYERANIM_TIGHTROPE_TURN)) {
        xVec3 splineDir = tightrope->GetCurve()->evaluate(u, 1);
        zContextObject::MatchOrientation(frame, splineDir, dt, forward);
    } else {
        xAnimSingle* single = player->model->Anim->Single;
        single->CurrentSpeed = single->State->Data->Duration / TURN_ANIM_TIME;
        player->frame->drot.angle = single->CurrentSpeed * (M_PI * dt / single->State->Data->Duration);
        frame->mode |= k_XENT_SET_DROT;
    }

#if DEBUG || RELEASE
    if (debugDraw) {
        xDrawSetColor(g_CYAN);
        xMat3x3 test;
        xVec3 stickDir = { isin(stickAngle), 0.0f, 1.0f - icos(stickAngle) };
        xMat3x3Rot(&test, &frame->rot.axis, stickAngle);
        xDrawArrow(&frame->mat.pos, &test.at, false, 10.0f);

        xDrawSetColor(g_YELLOW);
        xVec3 drawPos;
        tightrope->GetCurve()->evaluate(orientationLookAheadU, drawPos);
        xDrawSphere(&drawPos, lookAheadDist);
        xVec3 drawDir = lookAheadSplineDir;
        drawDir.y = 0.0f;
        drawDir.normalize();
        if (!forward)
            drawDir.negate();
        xDrawArrow(&drawPos, &drawDir, false, 10.0f);

        xVec3 leanDir = { 0.0f, icos(leanAngle), 0.0f };
        leanDir.AddScale(frame->mat.right, isin(leanAngle));
        xDrawSetColor(g_RED);
        xDrawArrow(&frame->mat.pos, &leanDir, false, 3.0f);
    }

    if (debugDrawLandState) {
        xAnimSingle* playerSingle = CURPLAYERS[0]->model->Anim->Single;

        if (!strcmp(playerSingle->State->Name, "TightropeLand01") || !strcmp(playerSingle->State->Name, "TightropeStartFallL01") ||
            !strcmp(playerSingle->State->Name, "TightropeStartFallR01")) {
            char text[32];
            sprintf(text, "!!!");
            xVec3 pos;
            xVec3Copy(&pos, xEntGetPos(player));
            xDrawText(pos, 40.0f, 40.0f, text);
        }
    }

    if (debugDrawBalanceMeter) {
        char text[32];
        F32 leanAngleAbs = xabs(leanAngle);
        if (leanAngleAbs > 0.75f * LEAN_FALL_ANGLE)
            sprintf(text, "!!!");
        else if (leanAngleAbs > 0.6f * LEAN_FALL_ANGLE)
            sprintf(text, "!!");
        else if (leanAngleAbs > 0.5f * LEAN_FALL_ANGLE)
            sprintf(text, "!");
        else
            sprintf(text, "");

        xVec3 pos;
        xVec3Copy(&pos, xEntGetPos(player));
        xDrawText(pos, 40.0f, 40.0f, text);
    }
#endif
}

void zPlayerTightrope::Move(xScene* s, F32 dt, xEntFrame* frame)
{
    const zContextObjectTightrope* tightrope = (const zContextObjectTightrope*)GetCommonPlayer()->contextManager.GetCurrentObject();
    if (camBlendTimer <= START_BLEND_TIME) {
        if (camBlendTimer + dt > START_BLEND_TIME)
            zCamGetDefault()->set_speed_input_theta(SPEED_INPUT_THETA);
        camBlendTimer += dt;
    }

    if (GetCommonPlayer()->contextManager.Mounted()) {
        TightropeMove(dt, frame, tightrope);
    } else {
        GetCommonPlayer()->HandleControl(dt);
    }

    GetCommonPlayer()->HandleMovement(s, dt, frame);

    U8 prevChkby = tightrope->ClearChkby();
    GetCommonPlayer()->DoCollision(dt);
    tightrope->RestoreChkby(prevChkby);
    ForceCameraOrientation();
}

void zPlayerTightrope::Timestep(F32 dt)
{
    if (leanAngle != 0.0f) {
        if (player->Get_floor_collision())
            leanAngle = 0.0f;
    }

    xAnimSingle* playerSingle = CURPLAYERS[0]->model->Anim->Single;
    if (manager->GetCurrentActionID() == ezCommonPlayerActions_Jump || manager->GetCurrentActionID() == ezCommonPlayerActions_DoubleJump || manager->GetCurrentActionID() == ezCommonPlayerActions_Fall ||
        (manager->GetCurrentActionID() == ezCommonPlayerActions_Tightrope && !strcmp(playerSingle->State->Name, "TightropeMount01"))) {
        if (leanAngle == 0.0f) {
            if (xrand_RandomChance(0.5f))
                leanAngle = -0.01f;
            else
                leanAngle = 0.01f;
        }

        if (leanAngle > 0.0f)
            leanAngle += INAIR_LEAN_RATE * dt;
        else
            leanAngle -= INAIR_LEAN_RATE * dt;
    }
}

namespace
{
    xTWEAKABLE F32 DISMOUNT_VEL_Y = 20.0f;
    xTWEAKABLE F32 DISMOUNT_VEL_XZ = 8.9f;
    xTWEAKABLE F32 FLING_TIME = 0.25f;
    xTWEAKABLE F32 FLING_FUDGE_TIME = 0.22f;
    xTWEAKABLE F32 REVERSE_STICK_MAG_MIN = 0.5f;
    xTWEAKABLE F32 REVERSE_STICK_ANGLE = M_PI * 100.0f / 180.0f;
    xTWEAKABLE U32 ALLOW_FULL_JUMP_CONTROL = 0;
} // namespace

#if DEBUG || RELEASE
void zPlayerPoleSwing::AddTweaks()
{
    zContextObjectPoleSwing::AddStaticTweaks();
    const char* prefix = "Player|Context Objects|Pole Swing|";
    xAUTOTWEAK_VAR(prefix, DISMOUNT_VEL_XZ, 0.0f, 1000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, DISMOUNT_VEL_Y, 0.0f, 1000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, FLING_FUDGE_TIME, 0.0f, 1000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, FLING_TIME, 0.0f, 1000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, REVERSE_STICK_MAG_MIN, 0.0f, 1.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, REVERSE_STICK_ANGLE, 0.0f, 180.0f, &cb_tweak_convert_degrees, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, ALLOW_FULL_JUMP_CONTROL, 0, 1, NULL, NULL, 0, true);
}
#endif

void zPlayerPoleSwing::AddStates(xAnimTable* table)
{
    NewState(table, "PoleSwingReverse01", AnimState_EndTransition, PLAYERANIM_POLESWING_REVERSE);
    NewState(table, "PoleSwingGrab01", AnimState_EndLoop, 0);
    NewState(table, "PoleSwingSpin01", AnimState_EndTranToSelf, 0);
    NewState(table, "PoleSwingFling01", AnimState_EndTransition, PLAYERANIM_POLESWING_FLING);
}

void zPlayerPoleSwing::AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16, F32, U32, U32)
{
    AddActionTransition(table, fromStates, "PoleSwingGrab01", anStartCheck, 1000, 0.15f, 0, 0);
}

void zPlayerPoleSwing::AddInternalTransitions(xAnimTable* table)
{
    xAnimTableNewTransition(table, "PoleSwingGrab01", "PoleSwingSpin01", anMountedCheck, anGrabbedCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "PoleSwingSpin01", "PoleSwingSpin01", NULL, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "PoleSwingSpin01", "PoleSwingFling01", anFlingDefCheck, anFlingCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1002, 0, 0.0f);
    xAnimTableNewTransition(table, "PoleSwingSpin01", "PoleSwingFling01", anFlingTranCheck, anFlingCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "PoleSwingSpin01", "PoleSwingReverse01", anReverseDefCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1001, 0, 0.0f);
    xAnimTableNewTransition(table, "PoleSwingSpin01", "PoleSwingReverse01", anReverseTranCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "PoleSwingReverse01", "PoleSwingSpin01", NULL, anReverseCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
}

void zPlayerPoleSwing::AddActionTransitions(xAnimTable* table)
{
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Land, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Launch, table, "PoleSwing*");

    AddActionTransition(table, "PoleSwingFling01", "Fall01", NULL, 1000, 0.5f, AnimTransition_Default, 0);

    manager->AddStandardTransitionsTo(ezCommonPlayerActions_PoleSwing, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Tightrope, table, GetTransitionString());
}

U32 zPlayerPoleSwing::StartCheck(xAnimTransition*, xAnimSingle*)
{
    return GetCommonPlayer()->contextManager.CheckObjectType(ezContextObjectType_PoleSwing);
}

U32 zPlayerPoleSwing::FlingDefCheck(xAnimTransition*, xAnimSingle*)
{
    return pressed;
}

U32 zPlayerPoleSwing::FlingTranCheck(xAnimTransition*, xAnimSingle*)
{
    return pressed && player->model->Anim->Single->Time <= FLING_FUDGE_TIME;
}

U32 zPlayerPoleSwing::ReverseDefCheck(xAnimTransition*, xAnimSingle*)
{
    return StickBackwards();
}

U32 zPlayerPoleSwing::ReverseTranCheck(xAnimTransition*, xAnimSingle*)
{
    return player->model->Anim->Single->Time <= FLING_FUDGE_TIME && StickBackwards();
}

U32 zPlayerPoleSwing::ReverseCB(xAnimTransition*, xAnimSingle*)
{
    rotate = true;
    return 0;
}

U32 zPlayerPoleSwing::FlingCB(xAnimTransition* tran, xAnimSingle* anim)
{
    player->Clear_gravityDisabled();
    xASSERT_FMT_L(713, xfeq0( player->frame->mat.at.y ), "The player at vector should be in the XZ plane");

    player->frame->vel.Scale(player->frame->mat.at, DISMOUNT_VEL_XZ);
    player->frame->vel.y = DISMOUNT_VEL_Y;
    anim->CurrentSpeed = tran->Dest->Data->Duration / FLING_TIME;
    player->Set_useBaseSphere(true);
    GetContextObjectManager().Dismount(GetCommonPlayer());
    return 0;
}

U32 zPlayerPoleSwing::GrabbedCB(xAnimTransition*, xAnimSingle*)
{
    player->Set_gravityDisabled();
    player->frame->vel.assign(0.0f);
    return 0;
}

bool zPlayerPoleSwing::StickBackwards()
{
    F32 x = player->GetPlayerInput().stick1.x;
    F32 z = player->GetPlayerInput().stick1.y;
    F32 magnitude = xsqr(x) + xsqr(z);
    if (magnitude < xsqr(REVERSE_STICK_MAG_MIN))
        return false;
    magnitude = xsqrt(magnitude);

    F32 stickAngle = xatan2(x, z);
    stickAngle -= xatan2(zCamGetMatrix().right.z, zCamGetMatrix().right.x);
    return xabs(xDangleClamp(stickAngle - player->frame->rot.angle)) >= REVERSE_STICK_ANGLE;
}

void zPlayerPoleSwing::Begin()
{
    rotate = false;
    pressed = false;
    player->Set_useBaseSphere(false);
    player->Clear_collisionOn();
}

void zPlayerPoleSwing::End()
{
    player->Clear_gravityDisabled();
    player->Set_collisionOn();
}

void zPlayerPoleSwing::Move(xScene* s, F32 dt, xEntFrame* frame)
{
    if (rotate) {
        player->frame->drot.angle = M_PI;
        player->frame->mode |= k_XENT_SET_DROT;
        rotate = false;
    }
    U32 animFlags = xEntGetAnimFlags(player);
    if (GetCommonPlayer()->contextManager.Mounting()) {
        GetCommonPlayer()->HandleControl(dt);
    }
    else if (animFlags & PLAYERANIM_POLESWING_FLING) {
        if (ALLOW_FULL_JUMP_CONTROL)
            GetCommonPlayer()->HandleControl(dt);
    }
    else if (player->GetPlayerInput().pressed.jump) {
        pressed = true;
    }

    GetCommonPlayer()->HandleMovement(s, dt, frame);

    const zContextObjectPoleSwing* poleSwing = (const zContextObjectPoleSwing*)GetCommonPlayer()->contextManager.GetCurrentObject();
    U8 prevChkby;
    if (poleSwing)
        prevChkby = poleSwing->ClearChkby();
    GetCommonPlayer()->DoCollision(dt);
    if (poleSwing)
        poleSwing->RestoreChkby(prevChkby);
}

void zPlayerPoleSwing::Update(F32 dt)
{
    zPlayerAction::Update(dt);
}

namespace
{
    xTWEAKABLE F32 INTERP_SPEED = 4.0f;
    xTWEAKABLE F32 ROTATION_SPEED = M_PI * 720.0f / 180.0f;

    bool TurnToFace(xEntFrame* frame, const xVec3& dir, F32 dt)
    {
        F32 targetAngle = xatan2(dir.x, dir.z);
        F32 angleDiff = targetAngle - frame->rot.angle;
        if (!xfeq0(angleDiff)) {
            frame->mode |= k_XENT_SET_DROT;
            F32 deltaRot = ROTATION_SPEED * dt;
            if (deltaRot >= xabs(angleDiff)) {
                frame->drot.angle = angleDiff;
                return true;
            } else {
                frame->drot.angle = deltaRot * (angleDiff / xabs(angleDiff));
                return false;
            }
        }
        return true;
    }
} // namespace

#if DEBUG || RELEASE
void zPlayerSpringboard::AddTweaks()
{
    const char* prefix = "Player|Context Objects|Springboard|";
    xAUTOTWEAK_VAR(prefix, INTERP_SPEED, 0.0f, 1000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, ROTATION_SPEED, 0.0f, 1000.0f, &cb_tweak_convert_degrees, NULL, 0, true);
}
#endif

void zPlayerSpringboard::InterpolateToBoard(zSpringboard* springboard, F32 dt)
{
    if (springboard->GetAngle() != 90.0f) {
        xVec3 diff;
        diff.Sub(((xMat4x3*)springboard->model->Mat)->pos, player->frame->mat.pos);
        diff.y = 0.0f;

        F32 length = diff.length2();
        if (!xfeq0(length)) {
            player->frame->mode |= k_XENT_SET_DPOS;
            length = xsqrt(length);
            player->frame->dpos.AddScale(diff, MIN(1.0f, INTERP_SPEED * dt / length));
        }
        TurnToFace(player->frame, ((xMat4x3*)springboard->model->Mat)->at, dt);
    }
}

namespace
{
    xTWEAKABLE F32 VEL_FAILED = 15.0f;
    xTWEAKABLE F32 TIME_COMPRESS_SUCCEEDED = 0.25f;
    xTWEAKABLE F32 TIME_LAUNCH_SUCCEEDED = 0.25f;
    U32 PLAYERANIM_SPRINGBOARD_LAUNCH = 0x4000;
} // namespace

#if DEBUG || RELEASE
void zPlayerTrampoline::AddTweaks()
{
    zPlayerSpringboard::AddTweaks();
    const char* prefix = "Player|Context Objects|Springboard|";
    xAUTOTWEAK_VAR(prefix, VEL_FAILED, 0.0f, 1000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, TIME_COMPRESS_SUCCEEDED, 0.0f, 1000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, TIME_LAUNCH_SUCCEEDED, 0.0f, 1000.0f, NULL, NULL, 0, true);
}
#endif

void zPlayerTrampoline::SpringboardBeforeEnter(xAnimPlay* play, xAnimState* state)
{
    xAnimSetMultifileFromCode(play, state, GetCommonPlayer()->springboard->GetAngle());
}

void zPlayerTrampoline::AddStates(xAnimTable* table)
{
    NewState(table, "SpringboardCompress01", AnimState_EndTransition, 0, 1.0f, NULL, NULL, 0.0f, NULL, anSpringboardBeforeEnter);
    NewState(table, "SpringboardLaunch01", AnimState_EndTransition, PLAYERANIM_SPRINGBOARD_LAUNCH, 1.0f, NULL, NULL, 0.0f, NULL, anSpringboardBeforeEnter);
    NewState(table, "SpringboardFailed01", AnimState_EndTransition, PLAYERANIM_MOVE_AIR);
}

void zPlayerTrampoline::AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags)
{
    AddActionTransition(table, fromStates, "SpringboardCompress01", anStartCheck, priority, blend, flags, userFlags);
}

void zPlayerTrampoline::AddInternalTransitions(xAnimTable* table)
{
    xAnimTableNewTransition(table, "SpringboardCompress01", "SpringboardLaunch01", NULL, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "SpringboardCompress01", "SpringboardLaunch01", anLaunchEarlyCheck, anLaunchEarlyCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "SpringboardLaunch01", "SpringboardFailed01", NULL, anFailureCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
}

U32 zPlayerTrampoline::SuccessCheck(xAnimTransition*, xAnimSingle*)
{
    return state == SUCCESS;
}

U32 zPlayerTrampoline::StartCheck(xAnimTransition*, xAnimSingle*)
{
    return GetCommonPlayer()->springboard && GetCommonPlayer()->springboard->GetType() == zSpringboardAsset::Trampoline;
}

U32 zPlayerTrampoline::LaunchEarlyCheck(xAnimTransition*, xAnimSingle* anim)
{
    if (player->GetPlayerInput().pressed.jump) {
        if (state == NO_INPUT)
            state = ((anim->State->Data->Duration - anim->Time) / anim->CurrentSpeed < TIME_COMPRESS_SUCCEEDED) ? SUCCESS : FAILURE;
        return 1;
    }

    return 0;
}

U32 zPlayerTrampoline::LaunchEarlyCB(xAnimTransition*, xAnimSingle*)
{
    GetCommonPlayer()->springboard->Launch();
    return 0;
}

U32 zPlayerTrampoline::FailureCB(xAnimTransition*, xAnimSingle*)
{
    GetCommonPlayer()->springboard->GetLaunchVelocity(player->frame->vel);
    player->frame->vel.Scale(VEL_FAILED / player->frame->vel.length());
    GetCommonPlayer()->springboard = NULL;
    return 0;
}

void zPlayerTrampoline::AddActionTransitions(xAnimTable* table)
{
    AddActionTransition(table, "SpringboardFailed01", "Fall01", NULL, 1000, 0.0f, AnimTransition_Default, 0);
    AddActionTransition(table, "SpringboardLaunch01", "SpringboardFly01", anSuccessCheck, 1001, 0.0f, AnimTransition_Default, 0);
}

void zPlayerTrampoline::Begin()
{
    GetCommonPlayer()->springboard->Compress();
    state = NO_INPUT;
}

void zPlayerTrampoline::Move(xScene* s, F32 dt, xEntFrame* frame)
{
    xAnimSingle* single = player->model->Anim->Single;
    U32 animFlags = single->State->UserFlags;
    if (animFlags & PLAYERANIM_SPRINGBOARD_LAUNCH) {
        if (state == NO_INPUT && player->GetPlayerInput().pressed.jump)
            state = (single->Time / single->CurrentSpeed < TIME_LAUNCH_SUCCEEDED) ? SUCCESS : FAILURE;
    }
    if (animFlags & PLAYERANIM_MOVE_AIR) {
        player->DefaultMove(s, dt, frame);
    } else {
        InterpolateToBoard(GetCommonPlayer()->springboard, dt);
        GetCommonPlayer()->HandleMovement(s, dt, frame);
        GetCommonPlayer()->DoCollision(dt);
    }
}

void zPlayerBoardLaunch::AddStates(xAnimTable* table)
{
    NewState(table, "SpringboardFly01", AnimState_EndLoop, PLAYERANIM_MOVE_AIR);
    NewState(table, "SpringboardApex01", AnimState_EndTransition, PLAYERANIM_MOVE_AIR);
    NewState(table, "SpringboardFall01", AnimState_EndLoop, PLAYERANIM_MOVE_AIR);
}

void zPlayerBoardLaunch::AddStandardTransitionsFrom(xAnimTable* table, const char* fromStates)
{
    AddTransitionsFrom(table, fromStates, 1010, 0.15f, 0, 0);
}

void zPlayerBoardLaunch::AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags)
{
    AddActionTransition(table, fromStates, "SpringboardFly01", anStartBounceCheck, priority, blend, flags, userFlags);
    AddActionTransition(table, fromStates, "SpringboardApex01", anStartApexCheck, priority + 1, blend, flags, userFlags);

    manager->AddTransitionsTo(ezCommonPlayerActions_Trampoline, table, fromStates, priority, blend, flags, userFlags);
    manager->AddTransitionsTo(ezCommonPlayerActions_Chargeboard, table, fromStates, priority, blend, flags, userFlags);
}

void zPlayerBoardLaunch::AddActionTransitions(xAnimTable* table)
{
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Ledge, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Hit, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Launch, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Tightrope, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_PoleSwing, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_FallToDeath, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Land, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_BoardLaunch, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_DoubleJump, table, GetTransitionString());
}

void zPlayerBoardLaunch::AddInternalTransitions(xAnimTable* table)
{
    xAnimTableNewTransition(table, "SpringboardFly01", "SpringboardApex01", anApexCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "SpringboardApex01", "SpringboardFall01", NULL, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
}

U32 zPlayerBoardLaunch::StartBounceCheck(xAnimTransition*, xAnimSingle*)
{
    bool springBoardNPC = GetCommonPlayer()->interactingNPC && zINPC::IsSpringboardNPC(GetCommonPlayer()->interactingNPC);
    bool realSpringBoard = GetCommonPlayer()->springboard && GetCommonPlayer()->springboard->GetType() == zSpringboardAsset::BouncePad;

    return realSpringBoard || springBoardNPC;
}

U32 zPlayerBoardLaunch::StartApexCheck(xAnimTransition* tran, xAnimSingle* anim)
{
    if (StartBounceCheck(tran, anim)) {
        xVec3 launchVel;

        if (GetCommonPlayer()->springboard) {
            xASSERT_FMT_L(1068, GetCommonPlayer()->springboard, "You should have a springboard if you get here");
            GetCommonPlayer()->springboard->GetLaunchVelocity(launchVel);
        } else {
            zICompLogic* npcLogic = zINPC::GetNPCLogic(GetCommonPlayer()->interactingNPC);
            zCompLogicSpringBoard* springBoardLogic = (zCompLogicSpringBoard*)npcLogic;
            springBoardLogic->GetLaunchVelocity(launchVel);
        }

        F32 time = 0.5f * tran->Dest->Data->Duration / tran->Dest->Speed;
        return launchVel.y + globals.sceneCur->gravity * time <= 0.0f;
    }

    return 0;
}

U32 zPlayerBoardLaunch::ApexCheck(xAnimTransition* tran, xAnimSingle*)
{
    F32 time = 0.5f * tran->Dest->Data->Duration / tran->Dest->Speed;
    return player->frame->vel.y + globals.sceneCur->gravity * time <= 0.0f;
}

void zPlayerBoardLaunch::Begin()
{
    faceVel = false;
    if (GetCommonPlayer()->springboard) {
        if (GetCommonPlayer()->springboard->GetType() != zSpringboardAsset::Chargeboard)
            GetCommonPlayer()->springboard->GetLaunchVelocity(player->frame->vel);
        if (GetCommonPlayer()->springboard->GetType() == zSpringboardAsset::BouncePad) {
            // BUG: tests vel.x twice, not vel.x and vel.z
            faceVel = !xfeq0(player->frame->vel.x) || !xfeq0(player->frame->vel.x);
            GetCommonPlayer()->springboard->Launch();
        }
        GetCommonPlayer()->springboard = NULL;
    } else {
        zICompLogic* npcLogic = zINPC::GetNPCLogic(GetCommonPlayer()->interactingNPC);
        zCompLogicSpringBoard* springBoardLogic = (zCompLogicSpringBoard*)npcLogic;
        springBoardLogic->GetLaunchVelocity(player->frame->vel);
        // BUG: tests vel.x twice, not vel.x and vel.z
        faceVel = !xfeq0(player->frame->vel.x) || !xfeq0(player->frame->vel.x);
        springBoardLogic->Launch();
        GetCommonPlayer()->interactingNPC = NULL;
    }
}

void zPlayerBoardLaunch::Move(xScene* s, F32 dt, xEntFrame* frame)
{
    if (faceVel) {
        faceVel = !TurnToFace(player->frame, player->frame->vel, dt);
    } else {
        GetCommonPlayer()->HandleControl(dt);
    }
    GetCommonPlayer()->HandleMovement(s, dt, frame);
    GetCommonPlayer()->DoCollision(dt);
}

void zPlayerChargeboard::SpringboardBeforeEnter(xAnimPlay* play, xAnimState* state)
{
    xAnimSetMultifileFromCode(play, state, springboard->GetAngle());
}

void zPlayerChargeboard::AddStates(xAnimTable* table)
{
    NewState(table, "ChargeboardCompress01", AnimState_EndTransition, 0, 1.0f, NULL, NULL, 0.0f, NULL, anSpringboardBeforeEnter);
    NewState(table, "ChargeboardCompressed01", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, anSpringboardBeforeEnter);
    NewState(table, "ChargeboardLaunch01", AnimState_EndTransition, 0, 1.0f, NULL, NULL, 0.0f, NULL, anSpringboardBeforeEnter);
}

void zPlayerChargeboard::AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags)
{
    AddActionTransition(table, fromStates, "ChargeboardCompress01", anStartCheck, priority, blend, flags, userFlags);
}

void zPlayerChargeboard::AddInternalTransitions(xAnimTable* table)
{
    xAnimTableNewTransition(table, "ChargeboardCompress01", "ChargeboardCompressed01", NULL, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "ChargeboardCompress*", "ChargeboardLaunch01", anLaunchCheck, anLaunchCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
}

U32 zPlayerChargeboard::StartCheck(xAnimTransition*, xAnimSingle*)
{
    if (!player->GetPlayerInput().pressed.jump || !player->GetFloorEntity() || player->GetFloorEntity()->baseType != eBaseTypeSpringboard)
        return 0;
    zSpringboard* groundBoard = (zSpringboard*)player->GetFloorEntity();
    if (groundBoard->GetType() == zSpringboardAsset::Chargeboard) {
        springboard = groundBoard;
        return 1;
    }

    return 0;
}

U32 zPlayerChargeboard::LaunchCheck(xAnimTransition*, xAnimSingle*)
{
    return !player->GetPlayerInput().on.jump;
}

U32 zPlayerChargeboard::LaunchCB(xAnimTransition*, xAnimSingle*)
{
    if (springboard->GetState() == zSpringboard::Compressing)
        scale = springboard->model->Anim->Single->Time / springboard->model->Anim->Single->State->Data->Duration;
    springboard->Launch();
    return 0;
}

void zPlayerChargeboard::AddActionTransitions(xAnimTable* table)
{
    AddActionTransition(table, "ChargeboardLaunch01", "SpringboardFly01", NULL, 1001, 0.0f, AnimTransition_Default, 0);
}

void zPlayerChargeboard::Begin()
{
    scale = 1.0f;
    springboard->Compress();
}

void zPlayerChargeboard::Move(xScene* s, F32 dt, xEntFrame* frame)
{
    InterpolateToBoard(springboard, dt);
    GetCommonPlayer()->HandleMovement(s, dt, frame);
    GetCommonPlayer()->DoCollision(dt);
}

void zPlayerChargeboard::End()
{
    springboard->GetLaunchVelocity(player->frame->vel);
    F32 length = player->frame->vel.length();
    player->frame->vel.Scale((scale * (length - VEL_FAILED) + VEL_FAILED) / length);
    GetCommonPlayer()->springboard = springboard;
}

namespace
{
    U32 PLAYERANIM_LAUNCH_FLYING = 0x4000;
} // namespace

#if DEBUG || RELEASE
void zPlayerActionLaunch::AddTweaks()
{
}
#endif
void zPlayerActionLaunch::AddStates(xAnimTable* table)
{
    NewState(table, "ActionLaunchIntro01", AnimState_EndTransition, 0, 1.0f, NULL, NULL, 0.0f, NULL, anLaunchBeforeEnter);
    NewState(table, "ActionLaunchGrab01", AnimState_EndTransition, 0, 1.0f, NULL, NULL, 0.0f, NULL, anLaunchBeforeEnter);
    NewState(table, "ActionLaunchIdle01", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, anLaunchBeforeEnter);
    NewState(table, "ActionLaunchFling01", AnimState_EndTransition, 0, 1.0f, NULL, NULL, 0.0f, NULL, anLaunchBeforeEnter);
    NewState(table, "ActionLaunchLift01", AnimState_EndLoop, PLAYERANIM_LAUNCH_FLYING);
    NewState(table, "ActionLaunchApex01", AnimState_EndTransition, PLAYERANIM_LAUNCH_FLYING);
    NewState(table, "ActionLaunchFall01", AnimState_EndLoop, PLAYERANIM_LAUNCH_FLYING);
    NewState(table, "ActionLaunchLand01", AnimState_EndTransition, PLAYERANIM_LAUNCH_FLYING);
}

void zPlayerActionLaunch::AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags)
{
    AddActionTransition(table, fromStates, "ActionLaunchIntro01", anStartCheck, priority, blend, flags, userFlags);
}

void zPlayerActionLaunch::AddInternalTransitions(xAnimTable* table)
{
    xAnimTableNewTransition(table, "ActionLaunchIntro01", "ActionLaunchGrab01", NULL, anGrabCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "ActionLaunchGrab01", "ActionLaunchIdle01", NULL, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "ActionLaunchIdle01", "ActionLaunchFling01", anFlingCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "ActionLaunchFling01", "ActionLaunchLift01", NULL, anLiftCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "ActionLaunchLift01", "ActionLaunchApex01", anApexCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.1f);

    xAnimTableNewTransition(table, "ActionLaunchLift01 ActionLaunchApex01", "ActionLaunchFall01", NULL, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);

    xAnimTableNewTransition(table, "ActionLaunchLift01 ActionLaunchApex01 ActionLaunchFall01", "ActionLaunchLand01", anLandCheck, anLandCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.1f);
}

void zPlayerActionLaunch::AddActionTransitions(xAnimTable* table)
{
    AddActionTransition(table, "ActionLaunchGrab01 ActionLaunchIdle01 ActionLaunchLand01", "Idle01", anQuitCheck, 1000, 0.15f, 0, 0);
    AddActionTransition(table, "ActionLaunchFling01 ActionLaunchLift01 ActionLaunchApex01 ActionLaunchFall01", "Fall01", anQuitCheck, 1000, 0.15f, 0, 0);
    zCommonPlayerActionsNormalTransitions(manager, table, "ActionLaunchLand01", 900, 0.15f);
}

void zPlayerActionLaunch::End()
{
    zLaunch* launch = (zLaunch*)GetCommonPlayer()->currAction;
    if (launch->GetState() == eLaunchStateReleased) {
        zEntEvent(launch, eEventFailure);
    } else {
        launch->Release();
    }

    zCamGetDefault()->track_ground();

    zPlayerInteraction::End();
}

void zPlayerActionLaunch::LaunchBeforeEnter(xAnimPlay*, xAnimState* state)
{
    xASSERT_FMT_L(1305, GetCommonPlayer()->currAction, "Entering interaction with NULL currAction");
    xASSERT_L(1306, state->MultiFile != NULL && state->MultiFile->Count > 0);

    zLaunch* launch = (zLaunch*)GetCommonPlayer()->currAction;
    if (!launch)
        return;

    U32 animCode = launch->GetAsset()->launchType;
    xASSERT_L(1315, animCode != 0);

    for (U32 i = 0; i < state->MultiFile->Count; i++)
        if (state->MultiFile->Files[i].ID == animCode) {
            state->Data = state->MultiFile->Files[i].File;
            return;
        }
    xFAIL_MSG_L(1325, "Launch animation is not present");
}

U32 zPlayerActionLaunch::StartCheck(xAnimTransition*, xAnimSingle*)
{
    if (!GetCommonPlayer()->currAction)
        return 0;
    if (GetCommonPlayer()->currAction->GetType() != eInteractionTypeLaunch)
        return 0;
    zLaunch* launch = (zLaunch*)GetCommonPlayer()->currAction;
    if (!launch)
        return 0;
    if (launch->GetState() == eLaunchStateIntro)
        return 1;
    return 0;
}

U32 zPlayerActionLaunch::GrabCB(xAnimTransition*, xAnimSingle*)
{
    xASSERT_L(1347, GetCommonPlayer()->currAction);
    zLaunch* launch = (zLaunch*)GetCommonPlayer()->currAction;
    launch->WindupGrab();

    zCamGetDefault()->track_target();

    return 0;
}

U32 zPlayerActionLaunch::FlingCheck(xAnimTransition*, xAnimSingle*)
{
    zLaunch* launch = (zLaunch*)GetCommonPlayer()->currAction;
    if (launch == NULL)
        return 0;
    return launch->GetState() == eLaunchStateFlingBegin;
}

U32 zPlayerActionLaunch::QuitCheck(xAnimTransition*, xAnimSingle*)
{
    zLaunch* launch = (zLaunch*)GetCommonPlayer()->currAction;
    return !launch || launch->GetState() == eLaunchStateReleased;
}

U32 zPlayerActionLaunch::LiftCB(xAnimTransition*, xAnimSingle*)
{
    zLaunch* launch = (zLaunch*)GetCommonPlayer()->currAction;
    launch->GotoLiftState();

    return 0;
}

U32 zPlayerActionLaunch::ApexCheck(xAnimTransition*, xAnimSingle*)
{
    zLaunch* launch = (zLaunch*)GetCommonPlayer()->currAction;
    if (launch == NULL)
        return 0;
    return launch->GetState() == eLaunchStateFlungFall;
}

U32 zPlayerActionLaunch::LandCheck(xAnimTransition*, xAnimSingle*)
{
    zLaunch* launch = (zLaunch*)GetCommonPlayer()->currAction;
    if (launch == NULL)
        return 0;
    return launch->GetState() == eLaunchStateFlungLand;
}

U32 zPlayerActionLaunch::LandCB(xAnimTransition*, xAnimSingle*)
{
    GetCommonPlayer()->EmitDust();
    return 0;
}

void zPlayerActionLaunch::Move(xScene* s, F32 dt, xEntFrame* frame)
{
    zLaunch* launch = (zLaunch*)GetCommonPlayer()->currAction;
    xVec3 dpos;
    xVec3Sub(&dpos, &launch->playerMat.pos, &frame->mat.pos);
    if (!(xEntGetAnimFlags(player) & PLAYERANIM_LAUNCH_FLYING))
        dpos.y = 0.0f;
    frame->setDpos() = dpos;
    frame->mode |= k_XENT_SET_DPOS;
    xMat3x3Copy(&frame->mat, &launch->playerMat);

    GetCommonPlayer()->HandleMovement(s, dt, frame);
    GetCommonPlayer()->DoCollision(dt);
}

void zPlayerActionUseLookoutPoint::AddStates(xAnimTable* table)
{
    NewState(table, "UseLookoutPoint01", AnimState_EndLoop, 0);
}

void zPlayerActionUseLookoutPoint::AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags)
{
    AddActionTransition(table, fromStates, "UseLookoutPoint01", anStartCheck, priority, blend, flags, userFlags);
}

void zPlayerActionUseLookoutPoint::AddActionTransitions(xAnimTable* table)
{
    AddActionTransition(table, "UseLookoutPoint01", "Idle01", anQuitCheck, 1000, 0.15f, 0, 0);
}

void zPlayerActionUseLookoutPoint::Render()
{
    zHeistLookoutPoint* lookoutPoint = (zHeistLookoutPoint*)GetCommonPlayer()->currAction;
    lookoutPoint->RenderOverlays();
}

U32 zPlayerActionUseLookoutPoint::StartCheck(xAnimTransition*, xAnimSingle*)
{
    inStateTimer = 0.0f;
    if (!GetCommonPlayer()->currAction)
        return 0;
    if (GetCommonPlayer()->currAction->GetType() != eInteractionTypeLookoutPoint)
        return 0;
    zHeistLookoutPoint* lookoutPoint = (zHeistLookoutPoint*)GetCommonPlayer()->currAction;
    if (!lookoutPoint)
        return 0;
    return 1;
}

U32 zPlayerActionUseLookoutPoint::QuitCheck(xAnimTransition*, xAnimSingle*)
{
    zHeistLookoutPoint* lookoutPoint = (zHeistLookoutPoint*)GetCommonPlayer()->currAction;
    return lookoutPoint == NULL;
}

void zPlayerActionUseLookoutPoint::Move(xScene*, F32 dt, xEntFrame*)
{
    inStateTimer += dt;
    if (inStateTimer >= 1.0f) {
        zHeistLookoutPoint* lookoutPoint = (zHeistLookoutPoint*)GetCommonPlayer()->currAction;
        if (lookoutPoint) {
            zPad* currPad = GetCommonPlayer()->GetPad();
            if (currPad->On(k_XPAD_B)) {
                lookoutPoint->Stop();
            } else {
                lookoutPoint->HandleInput(currPad, dt);
            }
        }
    }
}
