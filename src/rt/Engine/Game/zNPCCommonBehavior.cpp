#include "xCommon.h"
#include "zNPCCommonBehavior.h"

#include "containers.h"
#include "xCam.h"
#include "xEntMotion.h"
#include "xGroup.h"
#include "xHud.h"
#include "xMovePoint.h"
#include "xPtankPool.h"
#include "xRand.h"
#include "zBase.h"
#include "zEvent.h"
#include "zGlobals.h"
#include "zMeshPosition.h"
#include "zNPCCustomAV.h"
#include "zNPCNavigation.h"
#include "zOtherAsset.h"
#include "zScene.h"

namespace zNPC {

void zNPCInterestPointerInit(zNPCInterestPointer* data, zNPCInterestPointerAsset* asset)
{
    xBaseInit(data, asset);
    data->interestPointerAsset = asset;
    data->Release();
}

void zNPCInterestPointer::Init(xBase& data, xDynAsset& asset, size_t asset_size)
{
    xDynAssetValidate_L(41, asset, asset_size, zNPCInterestPointerAsset, "Interest_Pointer");
    zNPCInterestPointerInit((zNPCInterestPointer*)&data, (zNPCInterestPointerAsset*)&asset);
}

bool zNPCInterestPointer::Seize()
{
    if (seized == 0) {
        seized = TRUE;
        return true;
    }

    return false;
}

bool zNPCInterestPointer::Release()
{
    if (seized != 0) {
        seized = FALSE;
        return true;
    }

    return false;
}

void zNPCCommonAnimTest::enterBehavior(const zNPCCommonBehavior*)
{
}

void zNPCCommonAnimTest::updateBehavior(F32)
{
}

void zNPCCommonPlayTaunt::enterBehavior(const zNPCCommonBehavior*)
{
    U32 hash = xStrHash("SA_L_Taunt1");
    if (transientData->contextDataF32[0] == 1.0f)
        hash = xStrHash("SA_L_Taunt2");
    setAnimState(hash, 0.3f, NULL);
    owner->SetRandomAnimSpeed(0.8f, 1.2f);

    F32 timesToPlay = transientData->contextDataF32[1];
    if (timesToPlay <= 1.0f)
        timesToPlay = 1.0f;
    playTimer = owner->model->Anim->Single->CurrentSpeed * (timesToPlay * getAnimDuration());
}

void zNPCCommonPlayTaunt::updateBehavior(F32 dt)
{
    playTimer -= dt;
}

bool zNPCCommonPlayTaunt::isTransientComplete()
{
    if (playTimer <= 0.0f)
        return true;
    return false;
}

void zNPCCommonNukeTransient::create_anim_table(xAnimTable* table)
{
    xAnimTableNewState(table, "NU_L_Nuke", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
}

void zNPCCommonNukeTransient::enterBehavior(const zNPCCommonBehavior*)
{
    if (!inAnimState(xStrHash("NU_L_Nuke"), 0.0f, NULL)) {
        setAnimState(xStrHash("NU_L_Nuke"), 0.3f, NULL);
        owner->SetRandomAnimSpeedAndTime(0.8f, 1.2f);
    }

    F32 inTime = transientData->contextDataF32[0];
    if (inTime > nukeTimer)
        nukeTimer = inTime;
}

void zNPCCommonNukeTransient::updateBehavior(F32 dt)
{
    nukeTimer -= dt;
}

bool zNPCCommonNukeTransient::isTransientComplete()
{
    if (nukeTimer <= 0.0f)
        return true;
    return false;
}

void zNPCCommonMoveToTransient::setup()
{
    zNPCMove::setup();
    closeEnoughToTargetDist = 0.5f;
}

void zNPCCommonMoveToTransient::enterBehavior(const zNPCCommonBehavior*)
{
    U32 animHandle = (U32)transientData->contextDataPtr[0];
    if (!inAnimState(animHandle, 0.0f, NULL)) {
        setAnimState(animHandle, 0.3f, NULL);
        owner->SetRandomAnimTime();
    }
    movingState = 0;
}

void zNPCCommonMoveToTransient::exitBehavior()
{
    if (movingState == 2) {
        movingState = 3;
        if (HasPointer())
            zEntEvent(GetMoveToEnt(), owner, eEventNPCArrivedAtPointer);
        else
            zEntEvent(owner, GetMoveToEnt(), eEventArrive);
    }
}

xEnt* zNPCCommonMoveToTransient::GetMoveToEnt()
{
    xEnt* entDest = NULL;
    xBase* baseDest = (xBase*)transientData->contextDataPtr[2];

    if (baseDest->baseType == eBaseTypeNPC) {
        xASSERT_FMT_L(188, entDest, "NPC %s has been sent a MoveTo with another NPC as a target.  This is a designer bug.", xSTAssetName(owner));
    } else {
        entDest = (xEnt*)transientData->contextDataPtr[2];
    }

    xASSERT_FMT_L(195, entDest, "NPC %s", xSTAssetName(owner));
    return entDest;
}

xVec3* zNPCCommonMoveToTransient::GetMoveToPosition()
{
    xEnt* dest = GetMoveToEnt();
    xVec3* pos = NULL;

    if (((pointer_asset*)dest)->valid() && dest->baseType == eBaseTypeUnknown) {
        pointer_asset* pointerAsset = (pointer_asset*)dest;
        if (pointerAsset->valid())
            pos = &pointerAsset->loc;
    }
    else if (dest->baseType == eBaseTypeMovePoint) {
        xMovePoint* mp = (xMovePoint*)dest;
        pos = mp->pos;
    } else {
        pos = xEntGetPos(dest);
    }

    xASSERT_FMT_L(224, pos, "NPC %s", xSTAssetName(owner));
    return pos;
}

bool zNPCCommonMoveToTransient::HasReachedTarget()
{
    xVec3* pos = GetMoveToPosition();
    F32 closeEnoughToTarget = GetCloseEnoughToTargetDistance();
    xASSERT_FMT_L(233, pos, "NPC %s", xSTAssetName(owner));

    xVec3 pos2d = *pos;
    pos2d.y = 0.0f;

    xVec3 ent2d = *xEntGetPos(owner);
    ent2d.y = 0.0f;

    F32 dist = pos2d.Distance2(ent2d);

    if (dist <= xsqr(closeEnoughToTarget)) {
        return true;
    }
    return false;
}

pointer_asset* zNPCCommonMoveToTransient::HasPointer()
{
    xEnt* entDest = GetMoveToEnt();

    if (((pointer_asset*)entDest)->valid() && entDest->baseType == eBaseTypeUnknown) {
        pointer_asset* pointerAsset = (pointer_asset*)entDest;
        if (pointerAsset->valid()) {
            return pointerAsset;
        }
    }
    return NULL;
}

bool zNPCCommonMoveToTransient::UpdateFacedDirection(F32 dt)
{
    pointer_asset* pointer = HasPointer();
    xVec3 direction = { isin((PI / 180.0f) * pointer->yaw), 0.0f, icos((PI / 180.0f) * pointer->yaw) };
    turn_to_face(&direction, dt);

    F32 COS_FACED_ANGLE = icos((PI / 180.0f) * 1.0f);
    if (direction.dot(owner->frame->mat.at) > COS_FACED_ANGLE) {
        return true;
    }
    return false;
}

void zNPCCommonMoveToTransient::updateBehavior(F32 dt)
{
    xVec3* pos = GetMoveToPosition();
    xASSERT_FMT_L(284, pos, "NPC %s", xSTAssetName(owner));

    switch (movingState) {
    case 0:
        move_to(*pos, dt, false, true, true, xsqr(0.4f));
        if (HasReachedTarget()) {
            if (HasPointer())
                movingState = 1;
            else
                movingState = 2;
        }
        break;
    case 1:
        if (UpdateFacedDirection(dt)) {
            movingState = 2;
        }
        break;
    case 2:
        break;
    default:
        xASSERT_FMT_L(312, !"How did we get here?", "NPC %s", xSTAssetName(owner));
    }
}

bool zNPCCommonMoveToTransient::isTransientComplete()
{
    if (movingState == 2)
        return true;
    return false;
}

void zNPCCommonInterestingIdle::enterBehavior(const zNPCCommonBehavior*)
{
    firstUpdate = true;
    arrivedAtInterestPointer = false;
    timeElapsedInIdle = 0.0f;
    interestPointer = NULL;
    owner->ResetInterestingIdleFX();
}

void zNPCCommonInterestingIdle::exitBehavior()
{
    if (interestPointer) {
        interestPointer->Release();
    }
}

void zNPCCommonInterestingIdle::SetAsNotCurrent()
{
    exitBehavior();
}

void zNPCCommonInterestingIdle::updateBehavior(F32 dt)
{
    if (firstUpdate) {
        interestPointer = PickInterestPointer();
        xASSERT_FMT_L(369, interestPointer, "NPC %s : Can't find Interested pointer for going to Interesting Idle behavior", xSTAssetName(owner));

        idleAnimID = owner->GetInterestingIdleAnimID(interestPointer->interestPointerAsset->interestType);
        movementAnimID = owner->GetInterestingMovementAnimID(interestPointer->interestPointerAsset->interestType);
        timeInIdle = owner->GetInterestingIdleAnimTime(interestPointer->interestPointerAsset->interestType);

        if (interestPointer) {
            move_to(interestPointer->interestPointerAsset->location, dt, false, true, true, xsqr(0.4f));

            if (!have_arrived()) {
                setAnimState(movementAnimID, 0.3f, NULL);
                owner->SetRandomAnimTime();
            } else {
                arrivedAtInterestPointer = true;
                setAnimState(idleAnimID, 0.3f, NULL);
                owner->SetRandomAnimSpeed(0.8f, 1.2f);
            }

            firstUpdate = false;
        }
    }
    else if (interestPointer) {
        owner->InterestingIdleFX(interestPointer->interestPointerAsset->interestType);

        if (!arrivedAtInterestPointer) {
            move_to(interestPointer->interestPointerAsset->location, dt, false, true, true, xsqr(0.4f));
            arrivedAtInterestPointer = have_arrived();

            if (arrivedAtInterestPointer) {
                setAnimState(idleAnimID, 0.3f, NULL);
                owner->SetRandomAnimSpeed(0.8f, 1.2f);
            }
        } else {
            UpdateFacedDirection(dt);

            if (inAnimState(idleAnimID, 0.0f, NULL)) {
                timeElapsedInIdle += dt;

                if ((timeInIdle && timeElapsedInIdle > timeInIdle) || hasAnimEnded(NULL)) {
                    interestPointer->Release();
                    firstUpdate = true;
                    arrivedAtInterestPointer = false;
                    timeElapsedInIdle = 0.0f;
                    owner->ResetInterestingIdleFX();
                }
            }
        }
    }
}

bool zNPCCommonInterestingIdle::UpdateFacedDirection(F32 dt)
{
    xVec3 direction = { isin((PI / 180.0f) * interestPointer->interestPointerAsset->yaw), 0.0f, icos((PI / 180.0f) * interestPointer->interestPointerAsset->yaw) };
    turn_to_face(&direction, dt);

    F32 COS_FACED_ANGLE = icos((PI / 180.0f) * 1.0f);
    if (direction.dot(owner->frame->mat.at) > COS_FACED_ANGLE) {
        return true;
    }
    return false;
}

zNPCInterestPointer* zNPCCommonInterestingIdle::PickInterestPointer()
{
    xGroup* ipGroup = owner->GetInterestPointerGroup();
    xASSERT_FMT_L(461, ipGroup, "NPC %s tried to go to his Interesting Idle behavior but he has no Interest Pointer group", xSTAssetName(owner));

    if (ipGroup) {
        xASSERT_FMT_L(464, ipGroup->baseType == eBaseTypeGroup, "NPC %s tried to go to his Interesting Idle behavior but his Interest Pointer group object was not a Group.", xSTAssetName(owner));

        if (ipGroup->baseType == eBaseTypeGroup) {
            S32 idx;
            do {
                idx = xrand_RandomRange(0, ipGroup->asset->itemCount - 1);
            } while (!((zNPCInterestPointer*)ipGroup->item[idx])->Seize());
            return (zNPCInterestPointer*)ipGroup->item[idx];
        }
    }
    return NULL;
}

void zNPCCommonPlayCustomTransient::setup()
{
    behaviorFlags |= zBEHAVIORFLAG_Jumping;
}

void zNPCCommonPlayCustomTransient::enterBehavior(const zNPCCommonBehavior*)
{
    customAV = (zNPCCustomAV*)transientData->contextDataPtr[0];
    xASSERT_FMT_L(493, customAV, "NPC %s", xSTAssetName(owner));
    exitOntoNavmesh = transientData->contextDataS32[0];

    customAV->Reset();
    customAV->Update(owner, 0.0f);
}

void zNPCCommonPlayCustomTransient::exitBehavior()
{
    if (owner->get_instance()->InSpawnState()) {
        owner->ExitingSpawnState();
    }
}

void zNPCCommonPlayCustomTransient::updateBehavior(F32 dt)
{
    xASSERT_FMT_L(511, customAV, "NPC %s", xSTAssetName(owner));
    customAV->Update(owner, dt);

    if (customAV->TurnToTarget()) {
        xVec3 turnToPos = *xEntGetPos((xEnt*)CURPLAYERS[0]);

        if (customAV->UsePlayerTarget()) {
            xVec3* priorityTargetPos = owner->perception.GetPriorityTargetPos();
            if (priorityTargetPos)
                turnToPos = *priorityTargetPos;
        } else {
            customAV->GetMovePointTargetPos(&turnToPos);
        }

        xVec3 direction;
        direction.Sub(turnToPos, *xEntGetPos(owner));
        turn_to_face(&direction, dt);
    }
}

bool zNPCCommonPlayCustomTransient::isTransientComplete()
{
    xASSERT_FMT_L(540, customAV, "NPC %s", xSTAssetName(owner));
    zNPCCommon* npc = owner;

    if (customAV->HasCompleted()) {
        if (exitOntoNavmesh != 0 && !owner->get_instance()->InSpawnState()) {
            xVec3 npcPos = *xEntGetPos(npc);
            zMeshPosition localMeshPos(npc->navigation_behavior->GetMeshPosition());
            bool result = localMeshPos.UpdatePositionAutoY(npcPos);
            xASSERT_L(565, result);
            xVec3Copy(&npcPos, &localMeshPos.GetPoint());
            *xEntGetPos(npc) = npcPos;
            xASSERT_FMT_L(570, npc->navigation_behavior->HasNavmesh(), "NPC %s exiting CUSTOM AV off the navmesh.", xSceneID2Name(xglobals->sceneCur, npc->id));
        }
        return true;
    }
    return false;
}

}
