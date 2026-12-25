#include "xCommon.h"
#include "zCommonPlayerActionPushPull.h"

#include "xCollideSweptSphere.h"
#include "xDraw.h"
#include "zCam.h"
#include "zGrid.h"
#include "zPushableObject.h"
#include "zScene.h"

namespace
{
    xTWEAKABLE F32 STICK_MAGNITUDE = 0.7f;
    xTWEAKABLE F32 PERP_DIST = 1.298f;
    xTWEAKABLE F32 ACCELERATION = 2.0f;
    xTWEAKABLE F32 SPEED_MAX = 4.0f;
} // namespace

#if DEBUG || RELEASE
void zCommonPlayerActionPushPull::AddTweaks()
{
    zPushableObject::AddStaticTweaks();
    const char* prefix = "Player|Context Objects|Push/Pull|";
    xAUTOTWEAK_VAR(prefix, STICK_MAGNITUDE, 0.0f, 1.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, PERP_DIST, 0.0f, 100.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, ACCELERATION, 0.0f, 100.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, SPEED_MAX, 0.0f, 100.0f, NULL, NULL, 0, true);
}
#endif

void zCommonPlayerActionPushPull::AddStates(xAnimTable* table)
{
    NewState(table, "PushPullGrab01", AnimState_EndTransition, PLAYERANIM_PUSHPULL_GRAB);
    NewState(table, "PushPullIdle01", AnimState_EndLoop, 0);
    NewState(table, "PushPullPush01", AnimState_EndLoop, PLAYERANIM_PUSHPULL_PUSH);
    NewState(table, "PushPullPull01", AnimState_EndLoop, PLAYERANIM_PUSHPULL_PULL);
    NewState(table, "PushPullRelease01", AnimState_EndTransition, 0);
}

void zCommonPlayerActionPushPull::AddActionTransitions(xAnimTable* table)
{
    zCommonPlayerActionsNormalTransitions(manager, table, "pushPullRelease01", 1000, 0.15f);
}

void zCommonPlayerActionPushPull::AddInternalTransitions(xAnimTable* table)
{
    xAnimTableNewTransition(table, "PushPullGrab01", "PushPullPush01", anPushCheck, anGrabFinishCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "PushPullGrab01", "PushPullPull01", anPullCheck, anGrabFinishCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "PushPullGrab01", "PushPullIdle01", NULL, anGrabFinishCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "PushPullGrab01", "PushPullRelease01", anReleaseCheck, anGrabFinishCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "PushPullPush01 PushPullPull01", "PushPullIdle01", anMoveStopCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "PushPullPush01 PushPullPull01", "PushPullRelease01", anMoveReleaseCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "PushPullIdle01", "PushPullRelease01", anReleaseCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "PushPullPush01 PushPullIdle01", "PushPullPull01", anPullCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "PushPullPull01 PushPullIdle01", "PushPullPush01", anPushCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
}

U32 zCommonPlayerActionPushPull::PushCheck(xAnimTransition*, xAnimSingle*)
{
    return state == k_ZPUSHPULL_STATE_PUSH && PushCanSucceed(0.0f);
}

U32 zCommonPlayerActionPushPull::StartCheck(xAnimTransition*, xAnimSingle*)
{
    return object && player->GetPlayerInput().on.contextMove;
}

U32 zCommonPlayerActionPushPull::PullCheck(xAnimTransition*, xAnimSingle*)
{
    return state == k_ZPUSHPULL_STATE_PULL && PullCanSucceed(0.0f);
}

U32 zCommonPlayerActionPushPull::MoveStopCheck(xAnimTransition*, xAnimSingle*)
{
    return state == k_ZPUSHPULL_STATE_IDLE && held;
}

U32 zCommonPlayerActionPushPull::MoveReleaseCheck(xAnimTransition*, xAnimSingle*)
{
    return state == k_ZPUSHPULL_STATE_IDLE && !held;
}

U32 zCommonPlayerActionPushPull::ReleaseCheck(xAnimTransition*, xAnimSingle*)
{
    return !held;
}

U32 zCommonPlayerActionPushPull::GrabFinishCB(xAnimTransition*, xAnimSingle*)
{
    player->Set_collisionOn();
    player->Clear_gravityDisabled();
    speed = 0.0f;
    distance = 0.0f;
    return 0;
}

void zCommonPlayerActionPushPull::AddStandardTransitionsFrom(xAnimTable* table, const char* fromStates)
{
    AddTransitionsFrom(table, fromStates, 1020, 0.15f, 0, 0);
}

void zCommonPlayerActionPushPull::AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags)
{
    AddActionTransition(table, fromStates, "PushPullGrab01", anStartCheck, priority, blend, flags, userFlags);
}

void zCommonPlayerActionPushPull::Reset()
{
    object = NULL;
    nextObject = NULL;
}

U8 zCommonPlayerActionPushPull::GetDesiredState()
{
    const zPlayerInput::AnalogStick& controlStick = player->GetPlayerInput().stick1;
    if (!held || (xfeq0(controlStick.x) && xfeq0(controlStick.y))) {
        return k_ZPUSHPULL_STATE_IDLE;
    }
    xVec3 stickDir;
    stickDir.Scale(zCamGetMatrix().at, controlStick.y);
    stickDir.AddScale(zCamGetMatrix().right, controlStick.x);
    stickDir.y = 0.0f;
    stickDir.normalize();
    xDrawArrow(&player->frame->mat.pos, &stickDir, false, 3.0f);
    xMat3x3LMulVec(&stickDir, &player->frame->mat, &stickDir);

    if (stickDir.z > STICK_MAGNITUDE) {
        return k_ZPUSHPULL_STATE_PUSH;
    }
    else if (stickDir.z < -STICK_MAGNITUDE) {
        return k_ZPUSHPULL_STATE_PULL;
    } else {
        return k_ZPUSHPULL_STATE_IDLE;
    }
}

bool zCommonPlayerActionPushPull::PullCanSucceed(F32 translation)
{
    xVec3 startPos = player->bound.sph.center, endPos;
    endPos.AddScale(startPos, player->frame->mat.at, translation + -zPushableObject::GetGridCellSize());
    xSweptSphere sws(startPos, endPos, player->bound.sph.r, 0);
    return !xSweptSphereToNonMoving(&sws, globals.sceneCur, player, k_XENT_COLLTYPE_PC, 0);
}

bool zCommonPlayerActionPushPull::PushCanSucceed(F32 translation)
{
    xVec3 pos = object->frame->mat.pos;
    pos.AddScale(player->frame->mat.at, translation + zPushableObject::GetGridCellSize());
    return object->CheckPos(pos);
}

void zCommonPlayerActionPushPull::Timestep(F32)
{
    if (manager->GetCurrentActionID() != GetID()) {
        object = nextObject;
        nextObject = NULL;
    }
}

void zCommonPlayerActionPushPull::Move(xScene* s, F32 dt, xEntFrame* frame)
{
    F32 gridCellSize = zPushableObject::GetGridCellSize();
    if (held) {
        held = player->GetPlayerInput().on.contextMove;
    }

    bool toIdle = false;
    F32 translation = 0.0f;
    U32 animFlags = xEntGetAnimFlags(player);
    bool moved = false;
    bool moveable = zContextObject::MatchOrientation(frame, targetAngle, dt);
    if (animFlags & PLAYERANIM_PUSHPULL_GRAB) {
        frame->dpos.Scale(blendVel, dt);
        state = GetDesiredState();
    }
    else if (moveable && ((animFlags & PLAYERANIM_PUSHPULL_PUSH) || (animFlags & PLAYERANIM_PUSHPULL_PULL))) {
        moved = true;
        U8 desiredState = GetDesiredState();
        if (desiredState && desiredState != state) {
            state = desiredState;
        }

        F32 oldSpeed = speed;
        if (state == k_ZPUSHPULL_STATE_PUSH) {
            speed = MIN(SPEED_MAX, speed + ACCELERATION * dt);
            if (oldSpeed < 0.0f && speed >= 0.0f) {
                distance -= gridCellSize;
            }
        } else {
            speed = MAX(-SPEED_MAX, speed - ACCELERATION * dt);
            if (oldSpeed > 0.0f && speed <= 0.0f) {
                distance += gridCellSize;
            }
        }

        translation = speed * dt;
        S32 newCell = (distance + translation) / gridCellSize;
        if (newCell != (S32)(distance / gridCellSize)) {
            F32 pos;
            if (xfeq0(frame->mat.at.x)) {
                pos = object->frame->mat.pos.z;
            } else {
                pos = object->frame->mat.pos.x;
            }
            F32 cellPos = gridCellSize * (S32)((pos + translation) / gridCellSize);
            if (pos < 0.0f && translation > 0.0f) {
                cellPos -= gridCellSize;
            }
            else if (pos > 0.0f && translation < 0.0f) {
                cellPos += gridCellSize;
            }

            F32 toCell = cellPos - pos;
            if (!desiredState || (speed < 0.0f && !PullCanSucceed(toCell)) || (speed > 0.0f && !PushCanSucceed(toCell))) {
                toIdle = true;
                translation = toCell;
            }
        }
        frame->dpos.Scale(frame->mat.at, translation);
    } else {
        speed = 0.0f;
        distance = 0.0f;
        state = GetDesiredState();
    }

    GetCommonPlayer()->HandleMovement(s, dt, frame);
    GetCommonPlayer()->DoCollision(dt);
    if (moved) {
        F32 actualTranslation = frame->dpos.length();
        distance += speed > 0.0f ? actualTranslation : -actualTranslation;
        if (toIdle && xfeq0(xabs(translation) - actualTranslation)) {
            state = k_ZPUSHPULL_STATE_IDLE;
        }

        xVec3& objectPos = object->frame->mat.pos;
        objectPos.Add(frame->dpos);
        if (state == k_ZPUSHPULL_STATE_IDLE) {
            objectPos.x = zPushableObject::RoundToGrid(objectPos.x);
            objectPos.z = zPushableObject::RoundToGrid(objectPos.z);
        }
        object->model->Mat->pos = objectPos.m_RwV3d;
        zGridUpdateEnt(object);
    }
}

void zCommonPlayerActionPushPull::Begin()
{
    held = true;

    S32 side = -1;
    F32 distance = HUGE;
    const xBound& bound = object->bound;
    const xVec3& playerPos = player->frame->mat.pos;
    xPlane plane;
    xVec3 upper, lower;
    xMat4x3ToWorld(&upper, bound.mat, &bound.box.box.upper);
    xMat4x3ToWorld(&lower, bound.mat, &bound.box.box.lower);

    plane.Init(bound.mat->at, upper);
    F32 tempDist = plane.Dist(playerPos);
    if (tempDist >= 0.0f) {
        distance = tempDist; side = 0;
    } else {
        plane.norm.Negate(bound.mat->at);
        plane.Init(lower);
        F32 tempDist = plane.Dist(playerPos);
        if (tempDist >= 0.0f) {
            side = 1;
            distance = tempDist;
        }
    }

    plane.Init(bound.mat->right, upper);
    tempDist = plane.Dist(playerPos);
    if (tempDist >= 0.0f) {
        if (tempDist < distance) {
            side = 2;
        }
    } else {
        plane.norm.Negate(bound.mat->right);
        plane.Init(lower);
        F32 tempDist = plane.Dist(playerPos);
        if (tempDist >= 0.0f && tempDist < distance) {
            side = 3;
        }
    }

    blendVel = bound.mat->pos;
    xVec3 norm;
    switch (side) {
    case 0:
        blendVel.AddScale(bound.mat->at, bound.box.box.upper.z);
        norm = bound.mat->at;
        norm.negate();
        break;
    case 1:
        blendVel.AddScale(bound.mat->at, bound.box.box.lower.z);
        norm = bound.mat->at;
        break;
    case 2:
        blendVel.AddScale(bound.mat->right, bound.box.box.upper.x);
        norm = bound.mat->right;
        norm.negate();
        break;
    case 3:
        blendVel.AddScale(bound.mat->right, bound.box.box.lower.x);
        norm = bound.mat->right;
        break;
    }
    blendVel.AddScale(norm, -PERP_DIST);
    blendVel.Sub(player->frame->mat.pos);

    F32 timeScale = player->model->Anim->Single->CurrentSpeed / player->model->Anim->Single->State->Data->Duration;
    blendVel.Scale(timeScale);

    targetAngle = xatan2(norm.x, norm.z);

    player->Clear_collisionOn();

    player->Set_gravityDisabled();
    GetCommonPlayer()->Clear_UseMidSphere();
}

void zCommonPlayerActionPushPull::End()
{
    object = NULL;
    GetCommonPlayer()->Set_UseMidSphere();
}

void zCommonPlayerActionPushPull::NotifyCollision(const xVec3&, const SphereCollisionResults& sceneCollide)
{
    if (sceneCollide.optr && ((xBase*)sceneCollide.optr)->baseType == eBaseTypePushableObject) {
        nextObject = (zPushableObject*)sceneCollide.optr;
    }
}
