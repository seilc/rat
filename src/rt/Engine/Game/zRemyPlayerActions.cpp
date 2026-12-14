#include "xCommon.h"
#include "zRemyPlayerActions.h"

#include "iAnim.h"
#include "xCollideSweptSphere.h"
#include "xDebugTweak.h"
#include "xDraw.h"
#include "xEntBoulder.h"
#include "xEntMotion.h"
#include "xGrid.h"
#include "xHud.h"
#include "xSndMgr.h"
#include "zCam.h"
#include "zCamPlayer.h"
#include "zCarryableObject.h"
#include "zCarryableProperty.h"
#include "zCommonPlayerActionPushPull.h"
#include "zCutsceneMgr.h"
#include "zEvent.h"
#include "zFX.h"
#include "zGame.h"
#include "zGlobals.h"
#include "zGrid.h"
#include "zHashes.h"
#include "zLightning.h"
#include "zMiniGameBase.h"
#include "zNPCCommon.h"
#include "zOneLinerSystem.h"
#include "zScene.h"
#include "zShrapnel.h"
#include "zSurface.h"

#define MAX_CARRY_OBJECTS 32 // GUESSED NAME

namespace
{

xTWEAKABLE S16 szRemyHitPoints_Punch1[3] = { 5, 7, 10 };
xTWEAKABLE S16 szRemyHitPoints_Punch2[3] = { 10, 15, 20 };
xTWEAKABLE S16 szRemyHitPoints_Punch3[3] = { 15, 22, 30 };
xTWEAKABLE S16 szRemyHitPoints_Punch4[3] = { 20, 30, 40 };

} // namespace

static void InitAttackState(zCombatAttack* attack, char* state, F32 start, F32 end, F32 radius, U16 bone0, zHitSource source, S16 damage)
{
    attack->state = xStrHash(state);
    attack->attackStart = start;
    attack->attackEnd = end;
    attack->attackRadius = radius;
    attack->hitBones[0].bone = bone0;
    attack->source = source;
    attack->damage = damage;
}

static void AddEffects(zCombatAttack* attack, zAttackHitEffect hitEffect, zAttackEffect effect, F32 start, F32 end, U16 bone0, U16 bone1, zCombatAttack::hitCallback hitCB)
{
    attack->hitEffect |= hitEffect;

    attack->effect |= effect;
    attack->effectStart = start;
    attack->effectEnd = end;
    attack->effectBones[0].bone = bone0;
    attack->effectBones[1].bone = bone1;

    attack->hitCB = hitCB;
}

namespace
{
static inline bool ControlOff(zCommonPlayer* player)
{
    return player->GetControlOff() || player->Get_cutsceneReady();
}

xTWEAKABLE F32 CARRY_CHECK_RADIUS = 1.25f;
xTWEAKABLE F32 CARRY_FORWARD_OFFSET = 0.9f;
xTWEAKABLE F32 CARRY_HEIGHT_OFFSET = 1.0f;
xTWEAKABLE F32 CARRY_MIN_HEIGHT = -0.1f;
xTWEAKABLE F32 CARRY_MAX_HEIGHT = 0.3f;
xTWEAKABLE F32 CARRY_BOUND_RADIUS = 1.25f;
#if DEBUG || RELEASE
bool drawGrabCheck = false;
#endif
xTWEAKABLE F32 MAX_GRAB_DIST = 2.5f;

class grab_collide_callback
{
public:
    grab_collide_callback(zPlayer* player, U32& objectCount, zCarryableObject** objects) : player(player), objectCount(objectCount), objects(objects)
    {
    }
    bool operator()(xEnt& ent)
    {
        if (!(ent.chkby & k_XENT_COLLTYPE_PC)) {
            return true;
        }
        if (zCarryableObject::IsCarryable(ent)) {
            if (objectCount < MAX_CARRY_OBJECTS - 1) {
                objects[objectCount] = (zCarryableObject*)&ent;
                objectCount++;
            } else {
                iprintf("PLAYER: Too many potential GetCommonPlayer()->carry objects.");
                return false;
            }
        }
        return true;
    }

private:
    zPlayer* player;
    U32& objectCount;
    zCarryableObject** objects;
};
bool IsStaticCarry(xEnt*)
{
    return true;
}

} // namespace

#if DEBUG || RELEASE
void zRemyPlayerCarry::AddTweaks()
{
    const char* prefix = "Player|Grab|";

    xAUTOTWEAK_VAR(prefix, CARRY_CHECK_RADIUS, 0.01f, 1000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, CARRY_FORWARD_OFFSET, 0.01f, 1000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, CARRY_HEIGHT_OFFSET, 0.01f, 1000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, CARRY_MIN_HEIGHT, 0.01f, 1000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, CARRY_MAX_HEIGHT, 0.01f, 1000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, CARRY_BOUND_RADIUS, 0.01f, 1000.0f, NULL, NULL, 0, true);
}
#endif

void zRemyPlayerCarry::AddStates(xAnimTable* table)
{
    NewState(table, "CarryPickup01", AnimState_EndTransition, 0x20);
    NewState(table, "CarryIdle01", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, anGrabCarryBeforeEnter);
    NewState(table, "CarryWalk01", AnimState_EndLoop, 0xC, 1.0f, NULL, NULL, 0.0f, NULL, anGrabCarryBeforeEnter);
    NewState(table, "CarryDrop01", AnimState_EndTransition, 0x4020);

    NewState(table, "CarryPickup01X", AnimState_EndTransition, 0, 1.0f, NULL, NULL, 0.0f, NULL, anGrabCarryBeforeEnter);
    NewState(table, "CarryIdle01X", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, anGrabCarryBeforeEnter);
    NewState(table, "CarryWalk01X", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, anGrabCarryBeforeEnter);
    NewState(table, "CarryDrop01X", AnimState_EndTransition, 0);
}

void zRemyPlayerCarry::AddInternalTransitions(xAnimTable* table)
{
    xAnimTableNewTransition(table, "CarryPickup01", "CarryIdle01", NULL, anPickedUpCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);

    xAnimTableNewTransition(table, "CarryIdle01", "CarryWalk01", anAnyMoveCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "CarryWalk01", "CarryIdle01", anAnyStopCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "CarryWalk01 CarryIdle01", "CarryDrop01", anDropCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
}
void zRemyPlayerCarry::AddActionTransitions(xAnimTable* table)
{
    AddActionTransition(table, "Carry*", "Idle01", anControlOffCheck, 1010, 0.05f, 0, 0);

    AddActionTransition(table, "Carry*", "Idle01", anGrabKillIdleNormalCheck, 1000, 0.15f, 0, 0);
    AddActionTransition(table, "Carry*", "Idle02", anGrabKillIdleEnemyCheck, 1000, 0.15f, 0, 0);
    AddActionTransition(table, "Carry*", "Walk01", anGrabKillWalkCheck, 1000, 0.15f, 0, 0);
    AddActionTransition(table, "Carry*", "Run01", anGrabKillRunCheck, 1000, 0.15f, 0, 0);

    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Defeated, table, "Carry*");
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Hit, table, "Carry*");
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Launch, table, "Carry*");

    manager->AddStandardTransitionsTo(ezRemyPlayerActions_UseGeneric, table, "CarryWalk# CarryIdle#");
    manager->AddStandardTransitionsTo(ezRemyPlayerActions_UseAttract, table, "CarryWalk# CarryIdle#");
    manager->AddStandardTransitionsTo(ezRemyPlayerActions_UseRepel, table, "CarryWalk# CarryIdle#");
    manager->AddStandardTransitionsTo(ezRemyPlayerActions_UseSwipe, table, "CarryWalk# CarryIdle#");
    manager->AddStandardTransitionsTo(ezRemyPlayerActions_UseHide, table, "CarryWalk# CarryIdle#");
    manager->AddStandardTransitionsTo(ezRemyPlayerActions_UseGlide, table, "CarryWalk# CarryIdle#");
    manager->AddStandardTransitionsTo(ezRemyPlayerActions_UseRoll, table, "CarryWalk# CarryIdle#");

    zCommonPlayerActionsNormalTransitions(manager, table, "CarryDrop01", 1000, 0.15f);
}

void zRemyPlayerCarry::AddUseTransitionsFrom(xAnimTable* table, const char* fromStates)
{
    AddActionTransition(table, fromStates, "CarryWalk01", anAnyMoveCheck, 1000, 0.15f, AnimTransition_Default, 0);
    AddActionTransition(table, fromStates, "CarryIdle01", NULL, 1000, 0.15f, AnimTransition_Default, 0);
}

void zRemyPlayerCarry::AddUseEndTransitionsFrom(xAnimTable* table, const char* fromStates)
{
    AddActionTransition(table, fromStates, "CarryWalk01", anAnyMoveNotUsingCheck, 1000, 0.15f, AnimTransition_Default, 0);
    AddActionTransition(table, fromStates, "CarryWalk01", anAnyMoveNotUsingCheck, 1000, 0.15f, 0, 0);
    AddActionTransition(table, fromStates, "CarryIdle01", anNotUsingCheck, 1000, 0.15f, 0, 0);
}

void zRemyPlayerCarry::AddGlideTransitionsFrom(xAnimTable* table, const char* fromStates)
{
    AddActionTransition(table, fromStates, "CarryWalk01", anAnyMoveLandingCheck, 1000, 0.15f, 0, 0);
    AddActionTransition(table, fromStates, "CarryIdle01", anLandingCheck, 1000, 0.15f, 0, 0);
}

void zRemyPlayerCarry::AddWhifTransitionsFrom(xAnimTable* table, const char* fromStates)
{
    AddActionTransition(table, fromStates, "CarryPickup01", anWhifCheck, 1000, 0.15f, 0, 0);
}

void zRemyPlayerCarry::AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags)
{
    AddActionTransition(table, fromStates, "CarryPickup01", anGrabCheck, priority, blend, flags, userFlags);
}

void zRemyPlayerCarry::AddPunchTransitionsFrom(xAnimTable* table, const char* fromStates)
{
    AddActionTransition(table, fromStates, "CarryPickup01", anPunchInterruptGrabCheck, 1010, 0.15f, 0, 0);
}

U32 zRemyPlayerCarry::ControlOffCheck(xAnimTransition*, xAnimSingle*)
{
    return ControlOff(GetCommonPlayer()) && !GetCommonPlayer()->carry.grabbed;
}

U32 zRemyPlayerCarry::AnyMoveCheck(xAnimTransition*, xAnimSingle*)
{
    return GetCommonPlayer()->GetSpeed() != 0;
}

U32 zRemyPlayerCarry::AnyMoveNotUsingCheck(xAnimTransition*, xAnimSingle*)
{
    return GetCommonPlayer()->GetSpeed() && !player->GetPlayerInput().on.actionMove;
}

U32 zRemyPlayerCarry::AnyMoveLandingCheck(xAnimTransition*, xAnimSingle*)
{
    return GetCommonPlayer()->GetSpeed() && player->Get_floor_collision();
}

U32 zRemyPlayerCarry::LandingCheck(xAnimTransition*, xAnimSingle*)
{
    return player->Get_floor_collision();
}

U32 zRemyPlayerCarry::AnyStopCheck(xAnimTransition*, xAnimSingle*)
{
    return GetCommonPlayer()->GetSpeed() == 0;
}

U32 zRemyPlayerCarry::GrabCheck(xAnimTransition*, xAnimSingle*)
{
    if (!GetCommonPlayer()->carry.grabbed && !tossObject && player->GetPlayerInput().pressed.contextMove) {
        TryGrab();
    }
    return grabFound != NULL;
}

U32 zRemyPlayerCarry::DropCheck(xAnimTransition*, xAnimSingle*)
{
    return player->GetPlayerInput().pressed.contextMove;
}

U32 zRemyPlayerCarry::NotUsingCheck(xAnimTransition*, xAnimSingle*)
{
    return !player->GetPlayerInput().on.actionMove;
}

U32 zRemyPlayerCarry::WhifCheck(xAnimTransition*, xAnimSingle*)
{
    if (!GetCommonPlayer()->carry.grabbed && !tossObject) {
        TryGrab();
    }
    return grabFound != NULL;
}

U32 zRemyPlayerCarry::PickedUpCB(xAnimTransition*, xAnimSingle*)
{
    GetCommonPlayer()->carry.orientToPlayer = false;
    xVec3Init(&GetCommonPlayer()->carry.objScale, 1.0f, 1.0f, 1.0f);
    if (GetCommonPlayer()->carry.grabbed) {
        zEntEvent(player, GetCommonPlayer()->carry.grabbed, eEventCarried);
    } else {
        xFAIL_MSG_L(359, "Carry grabbed is NULL, but it shouldn't be. Crisis is averted, but this means there's some bad programming logic going on");
    }
    return 0;
}

void zRemyPlayerCarry::GetCarryBound(xSphere* sphere)
{
    xVec3* playerPos = xEntGetPos(GetCommonPlayer());
    sphere->center = *xEntGetPos(GetCommonPlayer()->carry.grabbed);
    sphere->r = CARRY_BOUND_RADIUS;

    F32 minY = playerPos->y + sphere->r;
    if (sphere->center.y < minY) {
        sphere->center.y = minY;
    }
}

U32 zRemyPlayerCarry::GrabKillIdleNormalCheck(xAnimTransition* tran, xAnimSingle* anim)
{
    zPlayerIdle* idle = (zPlayerIdle*)tran->Dest->CallbackData;
    return idle->IdleNormalCheck(tran, anim) && (!GetCommonPlayer()->carry.grabbed || !xEntIsVisible(GetCommonPlayer()->carry.grabbed));
}

U32 zRemyPlayerCarry::GrabKillIdleEnemyCheck(xAnimTransition* tran, xAnimSingle* anim)
{
    zPlayerIdle* idle = (zPlayerIdle*)tran->Dest->CallbackData;
    return idle->IdleEnemyCheck(tran, anim) && (!GetCommonPlayer()->carry.grabbed || !xEntIsVisible(GetCommonPlayer()->carry.grabbed));
}

U32 zRemyPlayerCarry::GrabKillWalkCheck(xAnimTransition* tran, xAnimSingle* anim)
{
    zPlayerWalk* walk = (zPlayerWalk*)tran->Dest->CallbackData;
    return walk->WalkCheck(tran, anim) && (!GetCommonPlayer()->carry.grabbed || !xEntIsVisible(GetCommonPlayer()->carry.grabbed));
}

U32 zRemyPlayerCarry::GrabKillRunCheck(xAnimTransition* tran, xAnimSingle* anim)
{
    zPlayerRun* run = (zPlayerRun*)tran->Dest->CallbackData;
    return run->RunCheck(tran, anim) && GrabbedObjectKilled();
}

bool zRemyPlayerCarry::GrabbedObjectKilled()
{
    return !GetCommonPlayer()->carry.grabbed || !xEntIsVisible(GetCommonPlayer()->carry.grabbed);
}

void zRemyPlayerCarry::End()
{
    if (prevAnimFlags & 0x4000) {
        if (GetCommonPlayer()->carry.grabbed) {
            GetCommonPlayer()->carry.grabbed->Drop();
        }
        GetCommonPlayer()->RemoveCarriedObject();
    }
}

bool zRemyPlayerCarry::ExtraCarrySphere()
{
    return GetCommonPlayer()->carry.grabbed && IsStaticCarry(GetCommonPlayer()->carry.grabbed);
}

void zRemyPlayerCarry::Move(xScene* s, F32 dt, xEntFrame* frame)
{
    prevAnimFlags = xEntGetAnimFlags(player);

    xAnimSingle* single = player->model->Anim->Single;
    xAnimState* state = single->State;
    bool skipAbsControl = false;

    if (GetCommonPlayer()->carry.grabTarget) {
        if (state->ID != HASH_CarryPickup01 && state->ID != HASH_CarryThrow01) {
            GetCommonPlayer()->carry.grabTarget = FALSE;
        } else {
            frame->mode &= ~k_XENT_SET_DPOS;
            F32 diffAngle = GetCommonPlayer()->carry.targetRot - frame->rot.angle;
            if (diffAngle > M_PI)
                diffAngle -= 2.0f * M_PI;
            else if (diffAngle < -M_PI)
                diffAngle = 2.0f * M_PI + diffAngle;

            frame->drot.angle = 4.0f * diffAngle * dt;
            frame->mode |= k_XENT_SET_DROT;

            if (xabs(frame->drot.angle) < 0.006f) {
                if (xabs(diffAngle) > 0.006f) {
                    if (diffAngle > 0.0f)
                        diffAngle = 0.006f;
                    else
                        diffAngle = -0.006f;
                }
                frame->drot.angle = diffAngle;
            }

            F32 atime = single->Time;
            if (GetCommonPlayer()->carry.grabLerpLast < 0.2f && atime > 0.0f) {
                F32 lerp = (MIN(0.2f, atime) - MAX(0.0f, GetCommonPlayer()->carry.grabLerpLast)) / 0.2f;
                frame->setDpos().x = -lerp * GetCommonPlayer()->carry.grabOffset.x;
                frame->setDpos().z = -lerp * GetCommonPlayer()->carry.grabOffset.z;
                frame->mode |= k_XENT_SET_DPOS;
                GetCommonPlayer()->carry.grabLerpLast = atime;
            }

            skipAbsControl = true;
        }
    }

    if (!skipAbsControl) {
        GetCommonPlayer()->AbsControl(player->GetPlayerInput().stick1.x, player->GetPlayerInput().stick1.y, dt);
    }

    GetCommonPlayer()->HandleMovement(s, dt, frame);
    GetCommonPlayer()->DoCollision(dt);
}

void zRemyPlayerCarry::Setup()
{
    total_grab_dust_time = 1.0f;
    pickupSmall = xSndMgrGetSoundGroup(xStrHash("PickupSmall"));
    throwSmall = xSndMgrGetSoundGroup(xStrHash("ThrowSmall"));
    pickupMed = xSndMgrGetSoundGroup(xStrHash("PickupMedium"));
    throwMed = xSndMgrGetSoundGroup(xStrHash("ThrowMedium"));
    pickupLarge = xSndMgrGetSoundGroup(xStrHash("PickupLarge"));
    throwLarge = xSndMgrGetSoundGroup(xStrHash("ThrowLarge"));
}

void zRemyPlayerCarry::Reset()
{
    grabFound = NULL;
    grabFailed = false;
    tossObject = NULL;
}

void zRemyPlayerCarry::Begin()
{
    if (!grabFound) {
        return;
    }

    GetCommonPlayer()->carry.grabbed = grabFound;
    GetCommonPlayer()->carry.grabbed->Picked(GetCommonPlayer());

    if (grabFound->baseType == eBaseTypeNPC) {
        zOneLinerSystemPlay(player, (zOneLinerTypes)0x16);
    } else {
        zOneLinerSystemPlay(player, (zOneLinerTypes)0x17);
    }

    switch (GetCommonPlayer()->carry.grabbed->bound.type) {
    case k_XBOUNDTYPE_SPHERE:
        GetCommonPlayer()->carry.radius = GetCommonPlayer()->carry.grabbed->bound.sph.r;
        break;
    case k_XBOUNDTYPE_BOX:
    case k_XBOUNDTYPE_OBB:
    {
        F32 tx = GetCommonPlayer()->carry.grabbed->bound.box.box.upper.x - GetCommonPlayer()->carry.grabbed->bound.box.box.lower.x;
        // BUG: upper.y and upper.z swapped
        F32 ty = GetCommonPlayer()->carry.grabbed->bound.box.box.upper.z - GetCommonPlayer()->carry.grabbed->bound.box.box.lower.y;
        F32 tz = GetCommonPlayer()->carry.grabbed->bound.box.box.upper.y - GetCommonPlayer()->carry.grabbed->bound.box.box.lower.z;
        GetCommonPlayer()->carry.radius = MIN3(tx, ty, tz);
        break;
    }
    default:
        xFAIL_MSG_L(566, "Unsupported bounds type for carried object");
    }

    xASSERT_L(569, !GetCommonPlayer()->carry.destroyed);

    if (grabFound->baseType == eBaseTypeRubbleChunk)
        GetCommonPlayer()->carry.grabbedModelID = grabFound->model->modelID;
    else
        GetCommonPlayer()->carry.grabbedModelID = grabFound->asset->modelInfoID;

    GetCommonPlayer()->carry.physicsTranslation.assign(0.0f);
    GetCommonPlayer()->carry.grabTarget = TRUE;
    GetCommonPlayer()->carry.grabYclear = FALSE;
    GetCommonPlayer()->carry.lerpedIn = FALSE;
    zEntEvent(grabFound, eEventPickup);

    UpdateCarryAnimCode();
    switch (GetCommonPlayer()->carry.animCode) {
    case HASH_Small:
        if (pickupSmall != ISND_INVALID_SND_GROUP_HANDLE)
            xSndMgrPlay(pickupSmall, 0, NULL);
        break;
    case HASH_Large:
        if (pickupLarge != ISND_INVALID_SND_GROUP_HANDLE)
            xSndMgrPlay(pickupLarge, 0, NULL);
        break;
    case HASH_Medium:
    default:
        if (pickupMed != ISND_INVALID_SND_GROUP_HANDLE) {
            xSndMgrPlay(pickupMed, 0, NULL);
        }
    }

    if (grabFound->baseType == eBaseTypeBoulder) {
        GetCommonPlayer()->carry.targetRot = xatan2(grabFound->bound.sph.center.x - player->frame->mat.pos.x, grabFound->bound.sph.center.z - player->frame->mat.pos.z);
    } else {
        GetCommonPlayer()->carry.targetRot = xatan2(grabFound->model->Mat->pos.x - player->frame->mat.pos.x, grabFound->model->Mat->pos.z - player->frame->mat.pos.z);
    }

    GetCommonPlayer()->carry.grab_dust_time = total_grab_dust_time;

    GetCommonPlayer()->carry.grabLerpLast = 0.0f;

    GrabCarryBeforeEnter(player->model->Anim, player->model->Anim->Single->State);

    xAnimState* stat = xAnimTableGetState(player->model->Anim->Table, "CarryPickup01X");
    if (stat) {
        if (grabFound->baseType == eBaseTypeNPC) {
            zNPC::zNPCCommon* npc = (zNPC::zNPCCommon*)grabFound;
            GetCommonPlayer()->carry.grabOffset.x = 0.0f;
            GetCommonPlayer()->carry.grabOffset.y = 0.0f;
            GetCommonPlayer()->carry.grabOffset.z = 0.0f;

            xVec3Copy(&GetCommonPlayer()->carry.spin.pos, (xVec3*)&grabFound->model->Mat->pos);

            GetCommonPlayer()->carry.startRot = M_PI + xatan2(npc->model->Mat->at.x, npc->model->Mat->at.z);
            GetCommonPlayer()->carry.startRot = xDangleClamp(GetCommonPlayer()->carry.startRot);
            if (GetCommonPlayer()->carry.startRot > GetCommonPlayer()->carry.targetRot + M_PI) {
                GetCommonPlayer()->carry.startRot -= 2.0f * M_PI;
            }
            else if (GetCommonPlayer()->carry.startRot < GetCommonPlayer()->carry.targetRot - M_PI) {
                GetCommonPlayer()->carry.startRot += 2.0f * M_PI;
            }
            GetCommonPlayer()->carry.orientToPlayer = npc->player_orient_carry();
            xVec3Init(&GetCommonPlayer()->carry.objScale, 1.0f, 1.0f, 1.0f);
        } else {
            if (stat->BeforeEnter) {
                stat->BeforeEnter(player->model->Anim, stat, player);
            }
            xVec3 tmptran;
            xQuat tmpquat;
            xMat4x3 objMat, targetMat;
            iAnimEval(stat->Data->RawData[0], 0.03336667f, 1, &tmptran, &tmpquat);
            xQuatToMat(&tmpquat, &objMat);
            objMat.pos = tmptran;
            xMat3x3Rot(&targetMat, &g_Y3, GetCommonPlayer()->carry.targetRot);
            targetMat.pos = player->frame->mat.pos;
            xMat4x3Mul(&objMat, &objMat, &targetMat);
            if (grabFound->baseType == eBaseTypeBoulder) {
                xEntBoulder* boul = (xEntBoulder*)grabFound;
                F32 rsqr = xsqr(boul->bound.sph.r);
                F32 restHeight = rsqr - zCommonPlayer::GetCarrySphereCorrection();
                if (restHeight > 0.0f) {
                    restHeight = xsqrt(restHeight);
                } else {
                    restHeight = 0.0f;
                }

                GetCommonPlayer()->carry.grabOffset.Sub(objMat.pos, grabFound->bound.sph.center);
                GetCommonPlayer()->carry.grabOffset.y += restHeight;
            } else {
                GetCommonPlayer()->carry.grabOffset.Sub(objMat.pos, *(xVec3*)&grabFound->model->Mat->pos);
            }
        }
    } else {
        GetCommonPlayer()->carry.grabOffset = xVec3::m_Null;
    }

    if (IsStaticCarry(GetCommonPlayer()->carry.grabbed)) {
        xMat3x3Rot(&GetCommonPlayer()->carry.spin, &g_Y3, -GetCommonPlayer()->carry.targetRot);
        xMat3x3Mul(&GetCommonPlayer()->carry.spin, (xMat3x3*)grabFound->model->Mat, &GetCommonPlayer()->carry.spin);
        GetCommonPlayer()->carry.spin.pos = xVec3::m_Null;
    }
    xQuatFromMat(&GetCommonPlayer()->carry.startQuat, &GetCommonPlayer()->carry.spin);

    grabFound = NULL;
}

U32 zRemyPlayerCarry::GetAnimCode()
{
    xASSERT_L(732, GetCommonPlayer()->carry.grabbed!=NULL);
    return GetCommonPlayer()->carry.grabbed->GetProperty()->animCode;
}

void zRemyPlayerCarry::UpdateCarryAnimCode()
{
    GetCommonPlayer()->carry.animCode = GetAnimCode();
}

void zRemyPlayerCarry::TryGrab()
{
    U32 objectCount = 0;
    zCarryableObject* objects[MAX_CARRY_OBJECTS];
    xSphere normSphere, lowSphere;

    xVec3 offset = { 0.0f, CARRY_HEIGHT_OFFSET, CARRY_FORWARD_OFFSET };
    GetCommonPlayer()->GetBonePos(&normSphere.center, 1, &offset, (xMat4x3*)player->model->Mat);

    normSphere.r = CARRY_CHECK_RADIUS;
    xVec3Copy(&lowSphere.center, &normSphere.center);
    lowSphere.r = CARRY_CHECK_RADIUS;

#if DEBUG || RELEASE
    if (drawGrabCheck) {
        xDrawSetColor(g_PIMP_GOLD);
        xDrawSphere(&normSphere);
        xDrawSphere(&lowSphere);
    }
#endif

    xBound normBound;
    xBoundFromSphere(normBound, normSphere);
    xQuickCullForBound(&normBound.qcd, &normBound);
    xBound lowBound;
    xBoundFromSphere(lowBound, lowSphere);
    xQuickCullForBound(&lowBound.qcd, &lowBound);

    xQuickCullMerge(&normBound.qcd, &normBound.qcd, &lowBound.qcd);

    grab_collide_callback cb(player, objectCount, objects);
    xGridCheckBound(colls_grid, normBound, normBound.qcd, cb);
    xGridCheckBound(colls_oso_grid, normBound, normBound.qcd, cb);

    F32 bestDot = -1.0f;
    zCarryableObject* bestObject = NULL;

    for (U32 i = 0; i < objectCount; i++) {
        zCarryableObject* carryableObject = objects[i];

        if (!xBoundHitsBound(normBound, carryableObject->bound)) {
            continue;
        }

        if (carryableObject->CarriedBy()) {
            continue;
        }

        xVec3 center;
        xBoundGetCenter(&carryableObject->bound, &center);

        if (carryableObject->baseType != eBaseTypeNPC && center.y < player->frame->mat.pos.y - 0.2f) {
            continue;
        }

        if (!carryableObject->model || !xEntIsVisible(carryableObject) || carryableObject->driving_count) {
            continue;
        }

        if (!carryableObject->model) {
            continue;
        }

        if (carryableObject->driving_count) {
            continue;
        }

        xVec3 disp;
        xVec3Sub(&disp, xBoundCenter(&carryableObject->bound), xBoundCenter(&player->bound));
        F32 dist = xVec3Length(&disp);
        if (dist > MAX_GRAB_DIST) {
            continue;
        }
        if (dist > EPSILON) {
            xVec3SMulBy(&disp, 1.0f / dist);

            xRay3 ray;
            xCollis rayCollis;
            rayCollis.flags = 0;
            xVec3Copy(&ray.origin, xBoundCenter(&player->bound));
            xVec3Copy(&ray.dir, &disp);
            ray.min_t = 0.0f;
            ray.max_t = dist;
            ray.flags = XRAY3_USE_MIN | XRAY3_USE_MAX;
            xRayHitsSceneFlags(globals.sceneCur, &ray, &rayCollis, k_XENT_COLLTYPE_PC,
                               k_XENT_COLLTYPE_STAT | k_XENT_COLLTYPE_DYN | k_XENT_COLLTYPE_ENV);

            if (rayCollis.flags & k_HIT_IT) {
                if (rayCollis.optr != carryableObject) {
                    continue;
                }
            }
        }
#if DEBUG || RELEASE
        if (drawGrabCheck) {
            xDrawSetColor(0, 0, 255);
            xBoundDraw(&carryableObject->bound);
        }
#endif

        F32 newDot = xVec3Dot(&disp, (xVec3*)&player->model->Mat->at);
        // BUG: bestDot is never updated
        if (bestDot < newDot) {
            bestObject = carryableObject;
        }
    }

    grabFound = bestObject;

    if (grabFound && IsStaticCarry(grabFound) && grabFound->driver) {
        xASSERT_L(888, grabFound->driver->driving_count);
        grabFound->driver->driving_count--;
        grabFound->driver = NULL;
    }

    if (!grabFound)
        grabFailed = true;
}

void zRemyPlayerCarry::GrabCarryBeforeEnter(xAnimPlay* play, xAnimState* state)
{
    xAnimSetMultifileFromCode(play, state, GetAnimCode());
}

void zRemyPlayerUseGeneric::AddStates(xAnimTable* table)
{
    NewState(table, "UseGeneric01", AnimState_EndTransition, 0, 1.0f, NULL, NULL, 0.0f, NULL, anUseBeforeEnter);
    NewState(table, "UseGeneric01X", AnimState_EndTransition, 0);
}

void zRemyPlayerUseGeneric::AddActionTransitions(xAnimTable* table)
{
    zRemyPlayerCarry* carry = (zRemyPlayerCarry*)manager->GetAction(ezRemyPlayerActions_Carry);
    carry->AddUseTransitionsFrom(table, "UseGeneric01");
}

void zRemyPlayerUseGeneric::AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags)
{
    AddActionTransition(table, fromStates, "UseGeneric01", anStartCheck, priority, blend, flags, userFlags);
}

U32 zRemyPlayerUseGeneric::StartCheck(xAnimTransition*, xAnimSingle*)
{
    xASSERT_FMT_L(936, GetCommonPlayer()->carry.grabbed, "Must have an object grabbed to transition to use");
    return player->GetPlayerInput().pressed.actionMove && zCarryableGenericUseProperty::Is(GetCommonPlayer()->carry.grabbed->GetProperty());
}

void zRemyPlayerUseGeneric::UseBeforeEnter(xAnimPlay* play, xAnimState* state)
{
    zCarryableGenericUseProperty* useProperty = (zCarryableGenericUseProperty*)GetCommonPlayer()->carry.grabbed->GetProperty();
    GetCommonPlayer()->carry.animCode = useProperty->animCode + useProperty->useAnimCode;
    xAnimSetMultifileFromCode(play, state, GetCommonPlayer()->carry.animCode);
}

void zRemyPlayerUseGeneric::BeginHide()
{
    GetCommonPlayer()->Set_Hidden();
}
void zRemyPlayerUseGeneric::Begin()
{
    zCarryableGenericUseProperty* useProperty = (zCarryableGenericUseProperty*)GetCommonPlayer()->carry.grabbed->GetProperty();
    if (useProperty->useAnimCode == HASH_Hide) {
        BeginHide();
    }
    zEntEvent(GetCommonPlayer()->carry.grabbed, eEventPickupUseStartAction);
}

void zRemyPlayerUseGeneric::Update(F32 dt)
{
    player->DefaultUpdate(dt);
}

void zRemyPlayerUseGeneric::EndHide()
{
    GetCommonPlayer()->Clear_Hidden();
}
void zRemyPlayerUseGeneric::End()
{
    zCarryableGenericUseProperty* useProperty = (zCarryableGenericUseProperty*)GetCommonPlayer()->carry.grabbed->GetProperty();
    if (useProperty->useAnimCode == HASH_Hide)
        EndHide();
}

void zRemyPlayerUseSwipe::AddStates(xAnimTable* table)
{
    NewState(table, "UseSwipe01", AnimState_EndTransition, 0x4000007, 1.0f, NULL, NULL, 0.0f, NULL, anUseBeforeEnter);
    NewState(table, "UseSwipe01X", AnimState_EndTransition, 0);
}

void zRemyPlayerUseSwipe::AddActionTransitions(xAnimTable* table)
{
    zRemyPlayerCarry* carry = (zRemyPlayerCarry*)manager->GetAction(ezRemyPlayerActions_Carry);
    carry->AddUseTransitionsFrom(table, "UseSwipe01");
}

void zRemyPlayerUseSwipe::AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags)
{
    AddActionTransition(table, fromStates, "UseSwipe01", anStartCheck, priority, blend, flags, userFlags);
}

U32 zRemyPlayerUseSwipe::StartCheck(xAnimTransition*, xAnimSingle*)
{
    xASSERT_FMT_L(1006, GetCommonPlayer()->carry.grabbed, "Must have an object grabbed to transition to use");
    return player->GetPlayerInput().pressed.actionMove && zCarryableSwipeUseProperty::Is(GetCommonPlayer()->carry.grabbed->GetProperty());
}

static const xVec3 SWIPE_BONE_OFFSET = { 0.0f, 0.9f, 2.9f };

static void InitializeSwipeAttack(zCombatAttack* attack, U32 stateID, U16 SwipeBone, zCombatAttack::hitCallback hitCB)
{
    attack->state = stateID;
    attack->attackStart = 0.1f;
    attack->attackEnd = 0.57f;
    attack->attackRadius = 1.3f;
    attack->hitBones[0].bone = SwipeBone;
    attack->source = zHS_INCREDISLAM_FALL_LEVEL1;
    attack->damage = 5;
    attack->hitCB = hitCB;
    attack->hitBones[0].boneOffset = SWIPE_BONE_OFFSET;
}

void zRemyPlayerUseSwipe::AddAttacks(zCombatAttack* attackStates, zCombatAttack::hitCallback hitCB)
{
    InitializeSwipeAttack(&attackStates[13], HASH_UseSwipe01, 0x2A, hitCB);
}

void zRemyPlayerUseSwipe::UseBeforeEnter(xAnimPlay* play, xAnimState* state)
{
    zCarryableSwipeUseProperty* useProperty = (zCarryableSwipeUseProperty*)GetCommonPlayer()->carry.grabbed->GetProperty();
    GetCommonPlayer()->carry.animCode = useProperty->animCode + useProperty->useAnimCode;
    xAnimSetMultifileFromCode(play, state, GetCommonPlayer()->carry.animCode);
}

void zRemyPlayerUseSwipe::Update(F32 dt)
{
    player->DefaultUpdate(dt);
}

void zRemyPlayerUseSwipe::Begin()
{
    zEntEvent(GetCommonPlayer()->carry.grabbed, eEventPickupUseStartAction);
}

void zRemyPlayerUseHide::AddStates(xAnimTable* table)
{
    NewState(table, "UseHideIn01", AnimState_EndTransition, 0);
    NewState(table, "UseHideIn01X", AnimState_EndTransition, 0);
    NewState(table, "UseHide01", AnimState_EndLoop, 0);
    NewState(table, "UseHide01X", AnimState_EndLoop, 0);
    NewState(table, "UseHideOut01", AnimState_EndTransition, 0);
    NewState(table, "UseHideOut01X", AnimState_EndTransition, 0);
}

void zRemyPlayerUseHide::AddActionTransitions(xAnimTable* table)
{
    zRemyPlayerCarry* carry = (zRemyPlayerCarry*)manager->GetAction(ezRemyPlayerActions_Carry);
    carry->AddUseTransitionsFrom(table, "UseHide01");
    carry->AddUseEndTransitionsFrom(table, "UseHide*");
}

void zRemyPlayerUseHide::AddInternalTransitions(xAnimTable* table)
{
    xAnimTableNewTransition(table, "UseHideIn01", "UseHide01", anStartCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
}

void zRemyPlayerUseHide::AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags)
{
    AddActionTransition(table, fromStates, "UseHideIn01", anStartCheck, priority, blend, flags, userFlags);
}

U32 zRemyPlayerUseHide::StartCheck(xAnimTransition*, xAnimSingle*)
{
    xASSERT_FMT_L(1092, GetCommonPlayer()->carry.grabbed, "Must have an object grabbed to transition to use");
    return player->GetPlayerInput().on.actionMove && zCarryableHideUseProperty::Is(GetCommonPlayer()->carry.grabbed->GetProperty());
}

void zRemyPlayerUseHide::Update(F32 dt)
{
    player->DefaultUpdate(dt);

    if (GetCommonPlayer()->Get_Hidden()) {
        xDrawSetColor(0, 100, 100);
        xDrawSphere2(xEntGetPos(player), 3.0f, 16);
    }
}

void zRemyPlayerUseHide::Begin()
{
    GetCommonPlayer()->Set_Hidden();
    zEntEvent(GetCommonPlayer()->carry.grabbed, eEventPickupUseStartAction);
}

void zRemyPlayerUseHide::End()
{
    GetCommonPlayer()->Clear_Hidden();
    zEntEvent(GetCommonPlayer()->carry.grabbed, eEventPickupUseStopAction);
}

static F32 sREMYUSEATTRACT_RADIUS;

void zRemyPlayerUseAttract::AddStates(xAnimTable* table)
{
    NewState(table, "UseAttractIn01", AnimState_EndTransition, 0);
    NewState(table, "UseAttractIn01X", AnimState_EndTransition, 0);
    NewState(table, "UseAttract01", AnimState_EndLoop, 0);
    NewState(table, "UseAttract01X", AnimState_EndLoop, 0);
    NewState(table, "UseAttractOut01", AnimState_EndTransition, 0);
    NewState(table, "UseAttractOut01X", AnimState_EndTransition, 0);
}

void zRemyPlayerUseAttract::AddActionTransitions(xAnimTable* table)
{
    zRemyPlayerCarry* carry = (zRemyPlayerCarry*)manager->GetAction(ezRemyPlayerActions_Carry);
    carry->AddUseTransitionsFrom(table, "UseAttract01");
    carry->AddUseEndTransitionsFrom(table, "UseAttract*");
}

void zRemyPlayerUseAttract::AddInternalTransitions(xAnimTable* table)
{
    xAnimTableNewTransition(table, "UseAttractIn01", "UseAttract01", anStartCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
}

void zRemyPlayerUseAttract::AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags)
{
    AddActionTransition(table, fromStates, "UseAttractIn01", anStartCheck, priority, blend, flags, userFlags);
}

U32 zRemyPlayerUseAttract::StartCheck(xAnimTransition*, xAnimSingle*)
{
    xASSERT_FMT_L(1177, GetCommonPlayer()->carry.grabbed, "Must have an object grabbed to transition to use");
    return player->GetPlayerInput().on.actionMove && zCarryableAttractUseProperty::Is(GetCommonPlayer()->carry.grabbed->GetProperty());
}

void zRemyPlayerUseAttract::Update(F32 dt)
{
    player->DefaultUpdate(dt);

    if (xEntIsMagnetic(GetCommonPlayer()->carry.grabbed)) {
        xDrawSetColor(0, 255, 255);
        xDrawCircle(xEntGetPos(GetCommonPlayer()->carry.grabbed), sREMYUSEATTRACT_RADIUS, 16);
        sREMYUSEATTRACT_RADIUS -= 15.0f * dt;
        if (sREMYUSEATTRACT_RADIUS < 0.0f) {
            sREMYUSEATTRACT_RADIUS = 10.0f;
        }
    }
}

void zRemyPlayerUseAttract::Begin()
{
    sREMYUSEATTRACT_RADIUS = 0.0f;
    xEntSetMagnetic(GetCommonPlayer()->carry.grabbed, true);
    zEntEvent(GetCommonPlayer()->carry.grabbed, eEventPickupUseStartAction);
}

void zRemyPlayerUseAttract::End()
{
    xEntSetMagnetic(GetCommonPlayer()->carry.grabbed, false);
    zEntEvent(GetCommonPlayer()->carry.grabbed, eEventPickupUseStopAction);
}

void zRemyPlayerUseRepel::AddStates(xAnimTable* table)
{
    NewState(table, "UseRepelIn01", AnimState_EndTransition, 0);
    NewState(table, "UseRepelIn01X", AnimState_EndTransition, 0);
    NewState(table, "UseRepel01", AnimState_EndLoop, 0);
    NewState(table, "UseRepel01X", AnimState_EndLoop, 0);
    NewState(table, "UseRepelOut01", AnimState_EndTransition, 0);
    NewState(table, "UseRepelOut01X", AnimState_EndTransition, 0);
}

void zRemyPlayerUseRepel::AddActionTransitions(xAnimTable* table)
{
    zRemyPlayerCarry* carry = (zRemyPlayerCarry*)manager->GetAction(ezRemyPlayerActions_Carry);
    carry->AddUseTransitionsFrom(table, "UseRepel01");
    carry->AddUseEndTransitionsFrom(table, "UseRepel*");
}

void zRemyPlayerUseRepel::AddInternalTransitions(xAnimTable* table)
{
    xAnimTableNewTransition(table, "UseRepelIn01", "UseRepel01", anStartCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
}

void zRemyPlayerUseRepel::AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags)
{
    AddActionTransition(table, fromStates, "UseRepelIn01", anStartCheck, priority, blend, flags, userFlags);
}

U32 zRemyPlayerUseRepel::StartCheck(xAnimTransition*, xAnimSingle*)
{
    xASSERT_FMT_L(1261, GetCommonPlayer()->carry.grabbed, "Must have an object grabbed to transition to use");
    return player->GetPlayerInput().on.actionMove && zCarryableRepelUseProperty::Is(GetCommonPlayer()->carry.grabbed->GetProperty());
}

void zRemyPlayerUseRepel::Update(F32 dt)
{
    player->DefaultUpdate(dt);

    if (xEntIsMagnetic(GetCommonPlayer()->carry.grabbed)) {
        xDrawSetColor(255, 0, 0);
        xDrawCircle(xEntGetPos(GetCommonPlayer()->carry.grabbed), sREMYUSEATTRACT_RADIUS, 16);
        sREMYUSEATTRACT_RADIUS += 15.0f * dt;
        if (sREMYUSEATTRACT_RADIUS > 10.0f) {
            sREMYUSEATTRACT_RADIUS = 0.0f;
        }
    }
}

void zRemyPlayerUseRepel::Begin()
{
    xEntSetMagnetic(GetCommonPlayer()->carry.grabbed, true);
    sREMYUSEATTRACT_RADIUS = 0.0f;
    zEntEvent(GetCommonPlayer()->carry.grabbed, eEventPickupUseStartAction);
}

void zRemyPlayerUseRepel::End()
{
    xEntSetMagnetic(GetCommonPlayer()->carry.grabbed, false);
    zEntEvent(GetCommonPlayer()->carry.grabbed, eEventPickupUseStopAction);
}

xTWEAKABLE F32 REMYGLIDE_JUMPVEL = 12.0f;
xTWEAKABLE F32 REMYGLIDE_GLIDEVEL = -3.1f;
xTWEAKABLE F32 REMYGLIDE_FLYVEL = 5.0f;
xTWEAKABLE F32 REMYGLIDE_ACCEL = 21.0f;
xTWEAKABLE F32 REMYGLIDE_INITVEL = -20.0f;

#if DEBUG || RELEASE
void zRemyPlayerUseGlide::AddTweaks()
{
    const char* prefix = "Player|Glide|";

    xAUTOTWEAK_VAR(prefix, REMYGLIDE_JUMPVEL, 0.01f, 100.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, REMYGLIDE_GLIDEVEL, -100.0f, 100.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, REMYGLIDE_FLYVEL, -100.0f, 100.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, REMYGLIDE_ACCEL, -100.0f, 100.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, REMYGLIDE_INITVEL, -100.0f, 100.0f, NULL, NULL, 0, true);
}
#endif

void zRemyPlayerUseGlide::AddStates(xAnimTable* table)
{
    NewState(table, "UseGlideIn01", AnimState_EndTransition, 0xE);
    NewState(table, "UseGlideIn01X", AnimState_EndTransition, 0xE);
    NewState(table, "UseGlide01", AnimState_EndLoop, 0xE);
    NewState(table, "UseGlide01X", AnimState_EndLoop, 0xE);
    NewState(table, "UseGlideOut01", AnimState_EndTransition, 0xE);
    NewState(table, "UseGlideOut01X", AnimState_EndTransition, 0xE);
}

void zRemyPlayerUseGlide::AddActionTransitions(xAnimTable* table)
{
    zRemyPlayerCarry* carry = (zRemyPlayerCarry*)manager->GetAction(ezRemyPlayerActions_Carry);
    carry->AddUseTransitionsFrom(table, "UseGlide01");
    carry->AddUseEndTransitionsFrom(table, "UseGlide*");
    carry->AddGlideTransitionsFrom(table, "UseGlide*");
    AddActionTransition(table, "UseGlide*", "CarryIdle01", anStopCheck, 1000, 0.15f, 0, 0);
}

void zRemyPlayerUseGlide::AddInternalTransitions(xAnimTable* table)
{
    xAnimTableNewTransition(table, "UseGlideIn01", "UseGlide01", anStartCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
}

void zRemyPlayerUseGlide::AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags)
{
    AddActionTransition(table, fromStates, "UseGlideIn01", anStartCheck, priority, blend, flags, userFlags);
}

U32 zRemyPlayerUseGlide::StartCheck(xAnimTransition*, xAnimSingle*)
{
    xASSERT_FMT_L(1375, GetCommonPlayer()->carry.grabbed, "Must have an object grabbed to transition to use");
    return player->GetPlayerInput().pressed.actionMove && zCarryableGlideUseProperty::Is(GetCommonPlayer()->carry.grabbed->GetProperty()) && GetCommonPlayer()->carry.grabbed->GetTime() > 0.0f;
}

U32 zRemyPlayerUseGlide::StopCheck(xAnimTransition*, xAnimSingle*)
{
    U32 ret = GetCommonPlayer()->carry.grabbed->GetTime() == 0.0f;
    return ret;
}

void zRemyPlayerUseGlide::Update(F32 dt)
{
    player->DefaultUpdate(dt);

    xDrawSetColor(0, 100, 100);
    xVec3 position;
    xVec3Copy(&position, xEntGetPos(GetCommonPlayer()->carry.grabbed));
    xDrawSphere2(&position, 3.0f, 16);

    F32 theTime = GetCommonPlayer()->carry.grabbed->GetTime();
    if (theTime > 0.0f) {
        GetCommonPlayer()->carry.grabbed->SetTime(theTime - dt);
        if (GetCommonPlayer()->carry.grabbed->GetTime() < 0.0f) {
            GetCommonPlayer()->carry.grabbed->SetTime(0.0f);
        }
    }
}

void zRemyPlayerUseGlide::Timestep(F32)
{
    if (GetCommonPlayer()->carry.grabbed && zCarryableGlideUseProperty::Is(GetCommonPlayer()->carry.grabbed->GetProperty())) {
        zCarryableGlideUseProperty* useProperty = (zCarryableGlideUseProperty*)GetCommonPlayer()->carry.grabbed->GetProperty();
        if (player->Get_floor_collision()) {
            GetCommonPlayer()->carry.grabbed->SetTime(useProperty->timer);
        }

        char timerText[32];
        sprintf(timerText, "Time %.1f", GetCommonPlayer()->carry.grabbed->GetTime());
        xVec3 pos;
        xVec3Copy(&pos, xEntGetPos(GetCommonPlayer()->carry.grabbed));
        xDrawText(pos, timerText);
    }
}

void zRemyPlayerUseGlide::Begin()
{
    zCarryableGlideUseProperty* useProperty = (zCarryableGlideUseProperty*)GetCommonPlayer()->carry.grabbed->GetProperty();
    if (player->frame->vel.y < REMYGLIDE_JUMPVEL && player->Get_floor_collision() && useProperty->DirectionOfFlight == HASH_Down) {
        player->frame->vel.y = REMYGLIDE_JUMPVEL;
    }
    if (player->Get_floor_collision()) {
        GetCommonPlayer()->carry.grabbed->SetTime(useProperty->timer);
    }
    player->Clear_floor_collision();
    zEntEvent(GetCommonPlayer()->carry.grabbed, eEventPickupUseStartAction);

    zCamGetDefault()->set_mount_min_offset_tweak(2.2f);
}

void zRemyPlayerUseGlide::Move(xScene* s, F32 dt, xEntFrame* frame)
{
    GetCommonPlayer()->HandleControl(dt);

    F32 glideVel;
    zCarryableGlideUseProperty* useProperty = (zCarryableGlideUseProperty*)GetCommonPlayer()->carry.grabbed->GetProperty();
    if (useProperty->DirectionOfFlight == HASH_Down)
        glideVel = REMYGLIDE_GLIDEVEL;
    else if (useProperty->DirectionOfFlight == HASH_Up)
        glideVel = REMYGLIDE_FLYVEL;
    else
        xASSERT_FMT_L(1461, 0, "zRemyPlayerUseGlide: Unrecognized DirectionOfFlight. New version?");

    if (player->frame->vel.y < glideVel) {
        player->frame->vel.y = MAX(player->frame->vel.y, REMYGLIDE_INITVEL);
        player->frame->vel.y += (-globals.sceneCur->gravity + REMYGLIDE_ACCEL) * dt;
        if (player->frame->vel.y > glideVel) {
            player->frame->vel.y = glideVel;
        }
    }

    GetCommonPlayer()->HandleMovement(s, dt, frame);
    GetCommonPlayer()->DoCollision(dt);
}

void zRemyPlayerUseGlide::End()
{
    zEntEvent(GetCommonPlayer()->carry.grabbed, eEventPickupUseStopAction);
    zCamGetDefault()->set_mount_min_offset_tweak(0.0f);
}

xTWEAKABLE F32 PLAYER_MAX_STICK_SPEED = 6.0f;
xTWEAKABLE F32 PLAYER_TURN_SPEED = 2.0f * M_PI;
xTWEAKABLE F32 PLAYER_COLLISION_DECEL = 50.0f;
xTWEAKABLE F32 PLAYER_MAX_VEL = 11.0f;
xTWEAKABLE F32 PLAYER_FRICTION = 0.015f;
xTWEAKABLE F32 PLAYER_BOUNCE = 1.0f;
xTWEAKABLE F32 PLAYER_ACCEL = 9.0f;

#if DEBUG || RELEASE
void zRemyPlayerUseRoll::AddTweaks()
{
    const char* prefix = "Player|Roll|";

    xAUTOTWEAK_VAR(prefix, PLAYER_TURN_SPEED, 0.0f, 1000.0f, &cb_tweak_convert_degrees, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, PLAYER_MAX_VEL, 0.01f, 100.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, PLAYER_ACCEL, 0.01f, 100.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, PLAYER_FRICTION, 0.0f, 100.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, PLAYER_BOUNCE, 0.01f, 100.0f, NULL, NULL, 0, true);
}
#endif

void zRemyPlayerUseRoll::AddStates(xAnimTable* table)
{
    NewState(table, "UseRollIn01", AnimState_EndTransition, 0xD);
    NewState(table, "UseRollIn01X", AnimState_EndTransition, 0xD);
    NewState(table, "UseRoll01", AnimState_EndLoop, 0xD);
    NewState(table, "UseRoll01X", AnimState_EndLoop, 0xD);
    NewState(table, "UseRollOut01", AnimState_EndTransition, 0xD);
    NewState(table, "UseRollOut01X", AnimState_EndTransition, 0xD);
}

void zRemyPlayerUseRoll::AddActionTransitions(xAnimTable* table)
{
    zRemyPlayerCarry* carry = (zRemyPlayerCarry*)manager->GetAction(ezRemyPlayerActions_Carry);
    carry->AddUseTransitionsFrom(table, "UseRoll01");
    carry->AddUseEndTransitionsFrom(table, "UseRoll*");
}

void zRemyPlayerUseRoll::AddInternalTransitions(xAnimTable* table)
{
    xAnimTableNewTransition(table, "UseRollIn01", "UseRoll01", anStartCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
}

void zRemyPlayerUseRoll::AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags)
{
    AddActionTransition(table, fromStates, "UseRollIn01", anStartCheck, priority, blend, flags, userFlags);
}

U32 zRemyPlayerUseRoll::StartCheck(xAnimTransition*, xAnimSingle*)
{
    xASSERT_FMT_L(1566, GetCommonPlayer()->carry.grabbed, "Must have an object grabbed to transition to use");
    return player->GetPlayerInput().pressed.actionMove && zCarryableRollUseProperty::Is(GetCommonPlayer()->carry.grabbed->GetProperty());
}

void zRemyPlayerUseRoll::Update(F32 dt)
{
    player->DefaultUpdate(dt);
}

void zRemyPlayerUseRoll::Begin()
{
    forces.SetVelocity(player->frame->vel);
    zEntEvent(GetCommonPlayer()->carry.grabbed, eEventPickupUseStartAction);
}

void zRemyPlayerUseRoll::UpdateOrientation(F32 dt)
{
    xVec3 stickVec, worldStickVec;
    F32 angle, mag;
    player->GetPlayerInput().GetAnalog1(stickVec.x, stickVec.y, angle, mag);
    if (xabs(stickVec.x) >= 0.1f || xabs(stickVec.y) >= 0.1f) {
        stickVec.z = 0.0f;

        const xMat4x3& camMat = zCamGetMatrix();
        xMat3x3RMulVec(&worldStickVec, &camMat, &stickVec);

        worldStickVec.y = 0.0f;
        worldStickVec.safe_normalize(xVec3::m_Null);

        F32 angleDiff = GetAngleDiff(&player->frame->mat.at, &worldStickVec);
        ApplyAngleDiff(&player->frame->mat, angleDiff, dt, PLAYER_TURN_SPEED);
    }
}

void zRemyPlayerUseRoll::Move(xScene* s, F32 dt, xEntFrame* frame)
{
    player->Update_Control();
    UpdateOrientation(dt);

    forces.Update(&player->frame->mat, player->GetPlayerInput().stick1.x, player->GetPlayerInput().stick1.y, dt);
    forces.Apply(player->frame, dt);

    GetCommonPlayer()->HandleMovement(s, dt, frame);
    GetCommonPlayer()->DoCollision(dt);
}

static inline void ReflectVector(xVec3& o, const xVec3& v, const xVec3& unitAxis)
{
    xVec3 v_1 = v;
    xVec3SMul(o, unitAxis, 2.0f * xVec3Dot(&unitAxis, &v));
    xVec3SubFrom(o, v_1);
}

bool zRemyPlayerUseRoll::CollisionResponse(const xVec3& currentDir, const SphereCollisionResults& sceneCollide, xVec3& responseDpos)
{
    player->DefaultCollisionResponse(currentDir, sceneCollide, responseDpos);

    xVec3 velocityVector = player->frame->dpos;
    velocityVector.Scale(-(PLAYER_BOUNCE / sTimeElapsed));
    xVec3 bounceVector;
    ReflectVector(bounceVector, velocityVector, sceneCollide.normal);

    forces.SetVelocity(bounceVector);
    return true;
}

void zRemyPlayerUseRoll::End()
{
    zEntEvent(GetCommonPlayer()->carry.grabbed, eEventPickupUseStopAction);
}

void zRemyPlayerGrabWhif::AddStates(xAnimTable* table)
{
    NewState(table, "GrabWhif01", AnimState_EndTransition, 0xD);
}

void zRemyPlayerGrabWhif::AddActionTransitions(xAnimTable* table)
{
    zCommonPlayerActionsNormalTransitions(manager, table, "GrabWhif01", 1000, 0.15f);
    zRemyPlayerCarry* carry = (zRemyPlayerCarry*)manager->GetAction(ezRemyPlayerActions_Carry);
    carry->AddWhifTransitionsFrom(table, "GrabWhif01");
}

void zRemyPlayerGrabWhif::Update(F32 dt)
{
    player->model->Anim->Single->BilinearLerp[0] = 2.0f * GetCommonPlayer()->walkLerp;
    player->DefaultUpdate(dt);
}

void zRemyPlayerGrabWhif::AddStandardTransitionsFrom(xAnimTable* table, const char* fromStates)
{
    AddTransitionsFrom(table, fromStates, 900, 0.15f, 0, 0);
}

void zRemyPlayerGrabWhif::AddPunchTransitionsFrom(xAnimTable* table, const char* fromStates)
{
    AddActionTransition(table, fromStates, "GrabWhif01", anPunchInterruptStartCheck, 900, 0.15f, 0, 0);
}

U32 zRemyPlayerGrabWhif::StartCheck(xAnimTransition*, xAnimSingle*)
{
    return FALSE;
}

void zRemyPlayerGrabWhif::AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags)
{
    AddActionTransition(table, fromStates, "GrabWhif01", anStartCheck, priority, blend, flags, userFlags);
}

void zRemyPlayerIdle::AddActionTransitions(xAnimTable* table)
{
    zPlayerIdle::AddActionTransitions(table);
    manager->AddStandardTransitionsTo(ezRemyPlayerActions_Carry, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezRemyPlayerActions_GrabWhif, table, GetTransitionString());
}

void zRemyPlayerSkidStop::AddActionTransitions(xAnimTable* table)
{
    zPlayerSkidStop::AddActionTransitions(table);
    manager->AddStandardTransitionsTo(ezRemyPlayerActions_Carry, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezRemyPlayerActions_GrabWhif, table, GetTransitionString());
}

void zRemyPlayerSlip::AddActionTransitions(xAnimTable* table)
{
    zPlayerSlip::AddActionTransitions(table);
    manager->AddStandardTransitionsTo(ezRemyPlayerActions_Carry, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezRemyPlayerActions_GrabWhif, table, GetTransitionString());
}

void zRemyPlayerWalk::AddActionTransitions(xAnimTable* table)
{
    zPlayerWalk::AddActionTransitions(table);
    manager->AddStandardTransitionsTo(ezRemyPlayerActions_Carry, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezRemyPlayerActions_GrabWhif, table, GetTransitionString());
}

void zRemyPlayerRun::AddActionTransitions(xAnimTable* table)
{
    zPlayerRun::AddActionTransitions(table);
    manager->AddStandardTransitionsTo(ezRemyPlayerActions_Carry, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezRemyPlayerActions_GrabWhif, table, GetTransitionString());
}

void zRemyPlayerPunch::SetUpgradeLevel(zCombatAttack* attackStates, zCommonPlayerUpgradeLevel level)
{
    attackStates[5].source = zHS_PUNCH_MRI_1_LEVEL1 + level;
    attackStates[4].source = zHS_PUNCH_MRI_2_LEVEL1 + level;
    attackStates[6].source = zHS_PUNCH_MRI_3_LEVEL1 + level;
    attackStates[7].source = zHS_PUNCH_MRI_4_LEVEL1 + level;
    attackStates[1].source = zHS_PUNCH_MRI_1_LEVEL1 + level;
    attackStates[0].source = zHS_PUNCH_MRI_2_LEVEL1 + level;
    attackStates[2].source = zHS_PUNCH_MRI_3_LEVEL1 + level;
    attackStates[3].source = zHS_PUNCH_MRI_4_LEVEL1 + level;

    attackStates[5].damage = szRemyHitPoints_Punch1[level];
    attackStates[4].damage = szRemyHitPoints_Punch2[level];
    attackStates[6].damage = szRemyHitPoints_Punch3[level];
    attackStates[7].damage = szRemyHitPoints_Punch4[level];
    attackStates[1].damage = szRemyHitPoints_Punch1[level];
    attackStates[0].damage = szRemyHitPoints_Punch2[level];
    attackStates[2].damage = szRemyHitPoints_Punch3[level];
    attackStates[3].damage = szRemyHitPoints_Punch4[level];
}

void zRemyPlayerPunch::AddAttacks(zCombatAttack* attackStates, zCombatAttack::hitCallback hitCB)
{
    InitAttackState(&attackStates[5], "AttackPunch1L01", 0.11f, 0.35f, 0.7f, 0x11,
                    zHS_PUNCH_MRI_1_LEVEL1, szRemyHitPoints_Punch1[0]);
    AddEffects(&attackStates[5], zAHE_PUNCH_SMALL, zAE_SIMPLE_STREAK, 0.14f, 0.24f, 0x11, 0xFFFF,
               hitCB);

    InitAttackState(&attackStates[4], "AttackPunch2L01", 0.11f, 0.35f, 0.7f, 0x1C,
                    zHS_PUNCH_MRI_2_LEVEL1, szRemyHitPoints_Punch2[0]);
    AddEffects(&attackStates[4], zAHE_PUNCH_SMALL, zAE_SIMPLE_STREAK, 0.14f, 0.24f, 0x1C, 0xFFFF,
               hitCB);

    InitAttackState(&attackStates[6], "AttackPunch3L01", 0.11f, 0.35f, 0.7f, 0x1C,
                    zHS_PUNCH_MRI_3_LEVEL1, szRemyHitPoints_Punch3[0]);
    AddEffects(&attackStates[6], zAHE_PUNCH_NORMAL, zAE_SIMPLE_STREAK, 0.07f, 0.26f, 0x1C, 0xFFFF,
               hitCB);

    InitAttackState(&attackStates[7], "AttackPunch4L01", 0.11f, 0.35f, 0.7f, 0x1C,
                    zHS_PUNCH_MRI_4_LEVEL1, szRemyHitPoints_Punch4[0]);
    AddEffects(&attackStates[7], zAHE_PUNCH_HUGE, zAE_SIMPLE_STREAK, 0.14f, 0.25f, 0x11, 0xFFFF,
               hitCB);

    InitAttackState(&attackStates[1], "AttackPunch1R01", 0.11f, 0.35f, 0.7f, 0x11,
                    zHS_PUNCH_MRI_1_LEVEL1, szRemyHitPoints_Punch1[0]);
    AddEffects(&attackStates[1], zAHE_PUNCH_SMALL, zAE_SIMPLE_STREAK, 0.07f, 0.14f, 0x11, 0xFFFF,
               hitCB);

    InitAttackState(&attackStates[0], "AttackPunch2R01", 0.11f, 0.35f, 0.7f, 0x11,
                    zHS_PUNCH_MRI_2_LEVEL1, szRemyHitPoints_Punch2[0]);
    AddEffects(&attackStates[0], zAHE_PUNCH_SMALL, zAE_SIMPLE_STREAK, 0.07f, 0.14f, 0x11, 0xFFFF,
               hitCB);

    InitAttackState(&attackStates[2], "AttackPunch3R01", 0.11f, 0.35f, 0.7f, 0x11,
                    zHS_PUNCH_MRI_3_LEVEL1, szRemyHitPoints_Punch3[0]);
    AddEffects(&attackStates[2], zAHE_PUNCH_NORMAL, zAE_SIMPLE_STREAK, 0.07f, 0.26f, 0x1C, 0xFFFF,
               hitCB);

    InitAttackState(&attackStates[3], "AttackPunch4R01", 0.11f, 0.35f, 0.7f, 0x11,
                    zHS_PUNCH_MRI_4_LEVEL1, szRemyHitPoints_Punch4[0]);
    AddEffects(&attackStates[3], zAHE_PUNCH_HUGE, zAE_SIMPLE_STREAK, 0.14f, 0.25f, 0x11, 0xFFFF,
               hitCB);
}

void zRemyPlayerPunch::AddActionTransitions(xAnimTable* table)
{
    zPlayerPunch::AddActionTransitions(table);
    zRemyPlayerCarry* carry = (zRemyPlayerCarry*)manager->GetAction(ezRemyPlayerActions_Carry);
    carry->AddPunchTransitionsFrom(table, GetTransitionString());
    zRemyPlayerGrabWhif* whif = (zRemyPlayerGrabWhif*)manager->GetAction(ezRemyPlayerActions_GrabWhif);
    whif->AddPunchTransitionsFrom(table, GetTransitionString());
}

// UNUSED (reconstruction)
void zRemyPlayerDodge::AddActionTransitions(xAnimTable* table)
{
    zPlayerDodge::AddActionTransitions(table);
    AddActionTransition(table, "Dodge*", "CarryPickup01", anDodgePickupCheck, 1000, 0.2f, 0, 0);
}

// UNUSED (reconstruction)
U32 zRemyPlayerDodge::DodgePickupCheck(xAnimTransition* tran, xAnimSingle* anim)
{
    if (anim->Time < zPlayerDodge_delay) {
        return 0;
    }

    zRemyPlayerCarry* action = (zRemyPlayerCarry*)manager->GetAction(ezRemyPlayerActions_Carry);
    xASSERT_FMT(action, "In order for this transition to exist, there should be a GetCommonPlayer()->carry action");
    return action->GrabCheck(tran, anim);
}

void zBallForces::Update(xMat4x3* directionMat, F32 xInput, F32 zInput, F32 dt)
{
    F32 angle = xatan2(xInput, zInput);
    F32 mag = MAX(xabs(xInput), xabs(zInput));

    F32 accel = dt * (mag * PLAYER_ACCEL);
    stickVec.x = directionMat->at.x * accel;
    stickVec.y = directionMat->at.y * accel;
    stickVec.z = directionMat->at.z * accel;

    F32 len = stickVec.length();
    if (len > PLAYER_MAX_STICK_SPEED) {
        stickVec.normalize();
        stickVec *= PLAYER_MAX_STICK_SPEED;
    }

    velocity.Scale(1.0f - PLAYER_FRICTION);
    velocity += stickVec;

    velocity += collisionVec;
    F32 decel = PLAYER_COLLISION_DECEL * dt;
    collisionVec.x += -(decel * collisionVec.x);
    collisionVec.y += -(decel * collisionVec.y);
    collisionVec.z += -(decel * collisionVec.z);

    F32 vMag = velocity.length();
    if (vMag > PLAYER_MAX_VEL) {
        velocity.Scale(PLAYER_MAX_VEL / vMag);
    }
}

void zBallForces::Apply(xEntFrame* frame, F32 dt)
{
    frame->dpos.x += velocity.x * dt;
    frame->dpos.y += velocity.y * dt;
    frame->dpos.z += velocity.z * dt;
}
