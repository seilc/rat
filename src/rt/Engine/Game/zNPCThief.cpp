#include "xCommon.h"
#include "zNPCThief.h"

#include "xDebugTweak.h"
#include "xEntMotion.h"
#include "xGlobals.h"
#include "xGroup.h"
#include "xHud.h"
#include "xMovePoint.h"
#include "zCarryableObject.h"
#include "zCompCombat.h"
#include "zComponentPool.h"
#include "zCommonPlayer.h"
#include "zCompSteeringBasic.h"
#include "zGlobals.h"
#include "zICompNPCEntity.h"
#include "zNPCAssetThief.h"
#include "zPlayer.h"
#include "zScene.h"

#include <float.h>
#include <stdio.h>

// GUESSED NAMES
enum eThiefState
{
    eThiefState_Patrol,
    eThiefState_Alert,
    eThiefState_Chase,
    eThiefState_TagPlayer,
    eThiefState_PickUp,
    eThiefState_RunAway,
    eThiefState_Drop,
    eThiefState_Confused
};

static zICompNPCEntityParams gThiefEntParameters;
static zCompSteeringBasicParams gThiefSteeringParams;
static zCompCombatParams gThiefCombatParams;
static xMat3x3 gThiefPickUpObjOrient = g_I3;
static const xVec3 gThiefPickUpObjOffset = { 0.0f, 1.25f, 0.25f };
static zCombatAttack sThiefCombatAttack[1];

static xHierarchyBoundInitData sThiefCharacterBounds[] = {
    { 1, 2.5f, 1 },
    { 2, 1.75f, 7 },
    { 3, 0.5f, 1 },
    { 4, 0.5f, 1 },
    { 5, 0.5f, 1 },
    { 6, 0.5f, 1 },
    { 7, 0.5f, 1 },
    { 8, 0.5f, 1 },
    { -2, 0.0f, 0 }
};

#if (DEBUG || RELEASE) && !RT_FIRST_PLAYABLE
static S32 tolga = 5;
#endif

static zCompStateMachineTable gThiefStateMachineTable[] = {
    { eThiefState_Patrol, zCompState_New<zThiefPatrol> },
    { eThiefState_Alert, zCompState_New<zThiefAlert> },
    { eThiefState_Chase, zCompState_New<zThiefChase> },
    { eThiefState_TagPlayer, zCompState_New<zThiefTagPlayer> },
    { eThiefState_PickUp, zCompState_New<zThiefPickUp> },
    { eThiefState_RunAway, zCompState_New<zThiefRunAway> },
    { eThiefState_Drop, zCompState_New<zThiefDrop> },
    { eThiefState_Confused, zCompState_New<zThiefConfused> },
    { -1, NULL }
};

#if (DEBUG || RELEASE) && !RT_FIRST_PLAYABLE
void zNPCThief::AddTweaks(const char* branchString)
{
    char buffer[256];

    sprintf(buffer, "%s|tolga", branchString);
    xTWEAK(buffer, &tolga, 0, 10, NULL, NULL, 2);
}
#endif

void zNPCThief::CreateAnimTable(xAnimTable* table)
{
    xAnimTableNewState(table, "THIEF_L_ATTACK01", AnimState_EndStop, 0x4000000, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "THIEF_L_IDLE01", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "THIEF_L_MOVE01", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "THIEF_L_MOVEALERT01", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "THIEF_L_NOTICE01", AnimState_EndStop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "THIEF_L_STUN01", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);

    zICompLogic::CreateAnimTable(table);
}

void zNPCThief::InitCombatDamage()
{
    sThiefCombatAttack[0].state = xStrHash("THIEF_L_ATTACK01");
    sThiefCombatAttack[0].attackStart = 0.0f;
    sThiefCombatAttack[0].attackEnd = 10.0f;
    sThiefCombatAttack[0].attackRadius = 1.0f;
    sThiefCombatAttack[0].damage = 0;
    sThiefCombatAttack[0].source = zHS_KNOCKBACK;
    sThiefCombatAttack[0].velocityAway = 10.0f;
    sThiefCombatAttack[0].velocityUp = 1.0f;
    sThiefCombatAttack[0].hitBones[0].bone = 8;
    sThiefCombatAttack[0].hitBones[0].boneOffset.assign(0.0f, 0.0f, 0.0f);
}

bool zNPCThief::Activate()
{
    gThiefEntParameters.boundScale = 0.5f;

    gThiefCombatParams.hierarchy = sThiefCharacterBounds;
    gThiefCombatParams.masterRadius = 2.0f;
    gThiefCombatParams.attackTableStates = sThiefCombatAttack;
    gThiefCombatParams.stateCount = ARRAY_LENGTH(sThiefCombatAttack);

    npcLogicComp = zComponentPool<zCompLogicThief, zICompLogic, zNPCBase>::AttachComponent(this, NULL);
    npcEntityComp = zComponentPool<zICompNPCEntity, zICompNPCEntity, zNPCBase>::AttachComponent(this, &gThiefEntParameters);
    npcSteeringComp = zComponentPool<zCompSteeringBasic, zICompSteering, zNPCBase>::AttachComponent(this, NULL);
    npcCombatComp = zComponentPool<zCompCombat, zICompCombat, zNPCBase>::AttachComponent(this, &gThiefCombatParams);

    if (npcLogicComp == NULL || npcEntityComp == NULL || npcSteeringComp == NULL || npcCombatComp == NULL) {
        Deactivate();
        return false;
    }

    return true;
}

#if !RT_FIRST_PLAYABLE
void zNPCThief::Deactivate()
{
    DetachAllComponents();
}
#endif

void zNPCThief::Update(xScene* xscn, F32 dt)
{
    PreUpdateAllComponents(xscn, dt);

    zICompLogic* logicComponent = GetLogicComponent();
    if (logicComponent) {
        logicComponent->Update(xscn, dt);
    }
    PostUpdateAllComponents(xscn, dt);
}

void zNPCThief::Render()
{
    zICompNPCEntity* compNPCEntity = GetEntityComponent();
    if (compNPCEntity) {
        compNPCEntity->Render();
    }
    DebugRenderAllComponents();
}

#if (DEBUG || RELEASE) && !RT_FIRST_PLAYABLE
void zCompLogicThief::AddStaticTweaks()
{
    gThiefSteeringParams.AddTweaks("NPC|Thief");
}
#endif

void zCompLogicThief::SetupStateTranstitionTests()
{
}

S32 zCompLogicThief::GetInitialStateEnum()
{
    return eThiefState_Patrol;
}

zCompStateMachineTable* zCompLogicThief::GetStateTable()
{
    return gThiefStateMachineTable;
}

void zCompLogicThief::Attached()
{
    objectUnderControl = true;

    zNPCThief* npcThief = (zNPCThief*)owner;
    zNPCAssetThief* npcassThief = (zNPCAssetThief*)npcThief->GetNPCAsset();
    if (npcassThief->attractor == 0) {
        xFAIL_FMT_L(RT_FIRST_PLAYABLE ? 229 : 256, "Thief NPC %s has no attractor attached to it. He will just wander.", xSceneID2Name(xglobals->sceneCur, npcThief->id));
        attractor = NULL;
    } else {
        attractor = (zCarryableObject*)zSceneFindObject(npcassThief->attractor);
    }

    zCompStateMachine::Attached();
}

void zCompLogicThief::Detached()
{
    if (GetCurrentStateEnum() == eThiefState_RunAway || GetCurrentStateEnum() == eThiefState_PickUp) {
        zCompLogicThief* compLogic = (zCompLogicThief*)owner->GetLogicComponent();
        compLogic->attractor->Drop();
        compLogic->objectUnderControl = false;
    }

    zCompStateMachine::Detached();
}

void zCompLogicThief::AllAttached()
{
    zICompNPCEntity* compNPCEntity = owner->GetEntityComponent();
    zoneCenter = *compNPCEntity->GetPosition();
    zCompStateMachine::AllAttached();
}

void zCompLogicThief::NPCGetsDamage(const zCombatDamageInfo&)
{
    if (GetCurrentStateEnum() == eThiefState_RunAway) {
        zThiefRunAway* runAwayState = (zThiefRunAway*)GetCurrentState();
        runAwayState->PlayerTagSuccessful();
    }
}

void zCompLogicThief::NPCGivesDamage(xEnt*, const zCombatDamageInfo&)
{
    if (GetCurrentStateEnum() == eThiefState_TagPlayer) {
        zThiefTagPlayer* tagPlayerState = (zThiefTagPlayer*)GetCurrentState();
        tagPlayerState->TagSuccessful();
    }
}

void zCompLogicThief::StopNPC(F32 StopForceMag, F32 dt)
{
    zICompNPCEntity* compNPCEntity = owner->GetEntityComponent();
    if (!compNPCEntity) {
        return;
    }
    xEntFrame* entFrame = compNPCEntity->GetFrame();
    xVec3* entVel = &entFrame->vel;
    xVec3* entOldVel = &entFrame->oldvel;
    F32 oldSpeed = entOldVel->length();
    if (oldSpeed < EPSILON) {
        return;
    }

    F32 accMag = StopForceMag;

    if (dt > oldSpeed / accMag) {
        *entVel = xVec3::m_Null;
        oldAcc = xVec3::m_Null;
        acc = xVec3::m_Null;
    } else {
        xVec3 VelocityDir = *entOldVel;
        VelocityDir.Scale(1.0f / oldSpeed);

        acc.Scale(VelocityDir, -accMag);

        xVec3 dAcc;
        dAcc.Scale(acc, dt);

        xVec3Add(entVel, &dAcc, entOldVel);
    }

    oldAcc = acc;
}

zThiefPatrol::zThiefPatrol()
{
    curPatrolPoint = NULL;
}

void zThiefPatrol::Update(zNPCBase* owner, F32 dt)
{
    zICompSteering* compSteering = NULL;
    compSteering = owner->GetSteeringComponent();
    zICompNPCEntity* compNPCEntity = owner->GetEntityComponent();

    if (compSteering && compNPCEntity) {
        compSteering->ApplySteering(compNPCEntity, dt);
    }

    if (compNPCEntity && curPatrolPoint) {
        const xVec3* curPos = compNPCEntity->GetPosition();

        F32 mpArriveDistance = curPatrolPoint->asset->zoneRadius;
        if (mpArriveDistance == -1.0f) {
            mpArriveDistance = compNPCEntity->bound.sph.r;
        }

        if (curPatrolPoint->pos->Distance2(*curPos) < xsqr(mpArriveDistance)) {
            xMovePoint* nextPatrolPoint;
            xMovePointGetNext(curPatrolPoint, NULL, &nextPatrolPoint, NULL);

            if (!nextPatrolPoint) {
                xASSERT_DESIGN_L(RT_FIRST_PLAYABLE ? 483 : 510, nextPatrolPoint, "Thief NPC %s has arrived its last move point. He will just wander around it.", xSceneID2Name(xglobals->sceneCur, owner->id));
                return;
            }

            curPatrolPoint = nextPatrolPoint;
            compSteering->SetAttractorV(curPatrolPoint->pos);
        }
    }

    CheckTranstitions(owner);
}

void zThiefPatrol::CheckTranstitions(zNPCBase* owner)
{
    zCompLogicThief* compLogic = (zCompLogicThief*)owner->GetLogicComponent();
    zCommonPlayer* player = (zCommonPlayer*)CURPLAYERS[0];

    if (!compLogic->attractor) {
        return;
    }
    if (compLogic->objectUnderControl) {
        if (player->carry.grabbed == compLogic->attractor) {
            compLogic->objectUnderControl = false;
            PushState(eThiefState_Alert);
        }
    } else {
        zICompNPCEntity* compNPCEntity = owner->GetEntityComponent();
        xVec3* playerPos = &player->frame->mat.pos;

        if (compLogic->zoneCenter.Distance2(*playerPos) < xsqr(40.0f))
            PushState(eThiefState_Alert);
    }
}

void zThiefPatrol::DebugRender(zNPCBase* owner)
{
    zICompNPCEntity* compNPCEntity = owner->GetEntityComponent();
    if (compNPCEntity && curPatrolPoint) {
        const xVec3* curPos = compNPCEntity->GetPosition();
    }
}

void zThiefPatrol::Enter(zNPCBase* owner)
{
    zNPCThief* npcThief = (zNPCThief*)owner;
    zNPCAssetThief* npcassThief = (zNPCAssetThief*)npcThief->GetNPCAsset();
    if (npcassThief->firstMovePoint == 0) {
        xFAIL_FMT_L(RT_FIRST_PLAYABLE ? 550 : 577, "Thief NPC %s has no movepoints attached to it. He will just wander.", xSceneID2Name(xglobals->sceneCur, npcThief->id));
        curPatrolPoint = NULL;
    } else {
        curPatrolPoint = (xMovePoint*)zSceneFindObject(npcassThief->firstMovePoint);
    }

    Resume(owner);
}

void zThiefPatrol::Resume(zNPCBase* owner)
{
    gThiefSteeringParams.SetDefaults();
    gThiefSteeringParams.maxSpeed = 8.0f;

    gThiefSteeringParams.seekMultiplier = 3.2f;
    gThiefSteeringParams.fleeMultiplier = 0.0f;
    gThiefSteeringParams.sphereAvoidenceMultiplier = 3.0f;
    gThiefSteeringParams.sphereAvoidenceBreakRatio = 0.0f;
    gThiefSteeringParams.sphereAvoidenceRange = 8.0f;
    gThiefSteeringParams.wanderMultiplier = 3.0f;

    zICompNPCEntity* compNPCEntity = owner->GetEntityComponent();
    if (compNPCEntity) {
        compNPCEntity->SetAnimState("THIEF_L_MOVE01");
    }

    zICompSteering* compSteering = owner->GetSteeringComponent();
    if (compSteering) {
        compSteering->SetParameters(&gThiefSteeringParams);
        if (curPatrolPoint)
            compSteering->SetAttractorV(curPatrolPoint->pos);
    }
}

zThiefAlert::zThiefAlert()
{}

void zThiefAlert::Update(zNPCBase* owner, F32 dt)
{
    zICompSteering* compSteering = owner->GetSteeringComponent();
    zICompNPCEntity* compNPCEntity = owner->GetEntityComponent();
    zCompLogicThief* compLogic = (zCompLogicThief*)owner->GetLogicComponent();

    if (compSteering && compNPCEntity) {
        compSteering->ApplySteering(compNPCEntity, dt);
    }

    CheckTranstitions(owner);
}

void zThiefAlert::CheckTranstitions(zNPCBase* owner)
{
    zICompNPCEntity* compNPCEntity = owner->GetEntityComponent();
    if (compNPCEntity->IsAnimationStopped(0)) {
        SwitchState(eThiefState_Chase);
    }
}

void zThiefAlert::Resume(zNPCBase* owner)
{
    zCompLogicThief* compLogic = (zCompLogicThief*)owner->GetLogicComponent();

    gThiefSteeringParams.SetDefaults();

    gThiefSteeringParams.sphereAvoidenceOn = false;
    gThiefSteeringParams.wanderOn = false;
    gThiefSteeringParams.seekOn = false;
    gThiefSteeringParams.fleeOn = false;
    gThiefSteeringParams.arriveOn = false;
    gThiefSteeringParams.frictionOn = true;

    gThiefSteeringParams.lookAtPosition = true;
    gThiefSteeringParams.lookPosition = &compLogic->attractor->frame->mat.pos;
    gThiefSteeringParams.frictionK = 20.0f;

    zICompNPCEntity* compNPCEntity = owner->GetEntityComponent();
    if (compNPCEntity) {
        compNPCEntity->SetAnimState("THIEF_L_NOTICE01");
    }

    zICompSteering* compSteering = owner->GetSteeringComponent();
    if (compSteering) {
        compSteering->SetParameters(&gThiefSteeringParams);
    }
}

zThiefChase::zThiefChase()
{}

void zThiefChase::Update(zNPCBase* owner, F32 dt)
{
    zICompSteering* compSteering = owner->GetSteeringComponent();
    zICompNPCEntity* compNPCEntity = owner->GetEntityComponent();

    if (compSteering && compNPCEntity) {
        compSteering->ApplySteering(compNPCEntity, dt);
    }

    CheckTranstitions(owner);
}

void zThiefChase::CheckTranstitions(zNPCBase* owner)
{
    zICompNPCEntity* compNPCEntity = owner->GetEntityComponent();
    zCompLogicThief* compLogic = (zCompLogicThief*)owner->GetLogicComponent();

    xVec3* carryPos = &compLogic->attractor->frame->mat.pos;
    xVec3* NPCPos = &compNPCEntity->frame->mat.pos;

    if (NPCPos->Distance2(*carryPos) > xsqr(5.0f)) {
        return;
    }
    zCommonPlayer* player = (zCommonPlayer*)CURPLAYERS[0];

    if (player->carry.grabbed == compLogic->attractor) {
        SwitchState(eThiefState_TagPlayer);
    } else {
        SwitchState(eThiefState_PickUp);
    }
}

void zThiefChase::Enter(zNPCBase* owner)
{
    Resume(owner);
}

void zThiefChase::Resume(zNPCBase* owner)
{
    gThiefSteeringParams.SetDefaults();
    gThiefSteeringParams.maxSpeed = 12.0f;

    gThiefSteeringParams.seekMultiplier = 4.0f;
    gThiefSteeringParams.fleeMultiplier = 0.0f;
    gThiefSteeringParams.sphereAvoidenceMultiplier = 3.0f;
    gThiefSteeringParams.sphereAvoidenceBreakRatio = 0.0f;
    gThiefSteeringParams.sphereAvoidenceRange = 8.0f;
    gThiefSteeringParams.wanderMultiplier = 3.0f;

    zICompNPCEntity* compNPCEntity = owner->GetEntityComponent();
    if (compNPCEntity) {
        compNPCEntity->SetAnimState("THIEF_L_MOVEALERT01");
    }

    zICompSteering* compSteering = owner->GetSteeringComponent();
    if (compSteering) {
        zCompLogicThief* compLogic = (zCompLogicThief*)owner->GetLogicComponent();

        compSteering->SetParameters(&gThiefSteeringParams);
        compSteering->SetAttractor(compLogic->attractor);
    }
}

void zThiefTagPlayer::Enter(zNPCBase* owner)
{
    Resume(owner);
}

void zThiefTagPlayer::Exit(zNPCBase*)
{
}

void zThiefTagPlayer::Resume(zNPCBase* owner)
{
    tagSuccessful = false;

    gThiefSteeringParams.SetDefaults();
    gThiefSteeringParams.maxSpeed = 12.0f;

    gThiefSteeringParams.seekMultiplier = 4.0f;
    gThiefSteeringParams.fleeMultiplier = 0.0f;
    gThiefSteeringParams.sphereAvoidenceMultiplier = 0.0f;
    gThiefSteeringParams.sphereAvoidenceBreakRatio = 0.0f;
    gThiefSteeringParams.sphereAvoidenceRange = 8.0f;
    gThiefSteeringParams.wanderMultiplier = 3.0f;

    zICompNPCEntity* compNPCEntity = owner->GetEntityComponent();
    if (compNPCEntity) {
        compNPCEntity->SetAnimState("THIEF_L_ATTACK01");
    }

    zICompSteering* compSteering = owner->GetSteeringComponent();
    if (compSteering) {
        zCompLogicThief* compLogic = (zCompLogicThief*)owner->GetLogicComponent();
        compSteering->SetParameters(&gThiefSteeringParams);
        compSteering->SetAttractor(compLogic->attractor);
    }
}

void zThiefTagPlayer::Update(zNPCBase* owner, F32 dt)
{
    zICompSteering* compSteering = owner->GetSteeringComponent();
    zICompNPCEntity* compNPCEntity = owner->GetEntityComponent();

    xASSERT_L(RT_FIRST_PLAYABLE ? 831 : 858, compSteering);
    xASSERT_L(RT_FIRST_PLAYABLE ? 832 : 859, compNPCEntity);

    compSteering->ApplySteering(compNPCEntity, dt);

    if (compNPCEntity->IsAnimationStopped(0)) {
        if (tagSuccessful) {
            zCompStateMachine* stateMachine = (zCompStateMachine*)owner->GetLogicComponent();
            SwitchState(eThiefState_PickUp);
        } else {
            zCommonPlayer* player = (zCommonPlayer*)CURPLAYERS[0];
            zCompLogicThief* compLogic = (zCompLogicThief*)owner->GetLogicComponent();
            if (player->carry.grabbed != compLogic->attractor) {
                SwitchState(eThiefState_PickUp);
            } else {
                compNPCEntity->SetAnimState("THIEF_L_ATTACK01");
            }
        }
    }
}

zThiefPickUp::zThiefPickUp()
{
}

void zThiefPickUp::Update(zNPCBase* owner, F32 dt)
{
    if (!readyToPickupObj) {
        readyToPickupObj = MoveThiefForPickup(owner, dt);
    }

    if (readyToPickupObj) {
        if (PickUpObj(owner, dt)) {
            SwitchState(eThiefState_RunAway);
        }
    }
}

bool zThiefPickUp::PickUpObj(zNPCBase* owner, F32 dt)
{
    bool pickedUp = false;

    zICompNPCEntity* compNPCEntity = owner->GetEntityComponent();
    zCompLogicThief* compLogic = (zCompLogicThief*)owner->GetLogicComponent();

    const xMat4x3* npcMat = compNPCEntity->GetFrameMat();
    xMat4x3* objMat = (xMat4x3*)compLogic->attractor->model->Mat;

    xVec3 curObjEuler, curObjPos, destObjEuler, destObjPos, worldPickUpOffset;

    destObjEuler.x = initialObjEuler.x;

    if (initialObjEuler.y > M_PI)
        destObjEuler.y = 2.0f * M_PI;
    else if (initialObjEuler.y < -M_PI)
        destObjEuler.y = -2.0f * M_PI;
    else
        destObjEuler.y = 0.0f;

    if (initialObjEuler.z > M_PI)
        destObjEuler.z = 2.0f * M_PI;
    else if (initialObjEuler.z < -M_PI)
        destObjEuler.z = -2.0f * M_PI;
    else
        destObjEuler.z = 0.0f;

    compNPCEntity->RotateNPCLocalToWorld(worldPickUpOffset, gThiefPickUpObjOffset);

    destObjPos = npcMat->pos;
    destObjPos += worldPickUpOffset;

    interpolationTime += dt;
    F32 interpPercent = interpolationTime / 0.4f;
    if (interpPercent > 1.0f) {
        pickedUp = true;
        interpPercent = 1.0f;
    }

    curObjEuler.Lerp(initialObjEuler, destObjEuler, interpPercent);
    curObjPos.Lerp(initialObjPos, destObjPos, interpPercent);

    objMat->pos = curObjPos;
    xMat3x3Euler(objMat, &curObjEuler);

    return pickedUp;
}

bool zThiefPickUp::MoveThiefForPickup(zNPCBase* owner, F32 dt)
{
    zICompNPCEntity* compNPCEntity = owner->GetEntityComponent();
    zCompLogicThief* compLogic = (zCompLogicThief*)owner->GetLogicComponent();

    xVec3* objPos = &compLogic->attractor->frame->mat.pos;
    const xVec3* npcPos = compNPCEntity->GetPosition();

    compNPCEntity->KillVelocity();

    xVec3 objDir;
    objDir.Sub(*objPos, *npcPos);
    objDir.y = 0.0f;
    objDir.right_normalize();

    bool aligned = compNPCEntity->TurnToFaceXZ(&objDir, dt, 10.0f);

    bool inDistance = false;
    F32 objDistance = npcPos->DistanceXZ(*objPos);

    if (objDistance < 1.9f) {
        F32 distWithChaseSpeed = 12.0f * dt;

        if (objDistance + distWithChaseSpeed > 2.1f) {
            distWithChaseSpeed = 2.0f - objDistance;
        }

        compNPCEntity->frame->dpos.Scale(objDir, -distWithChaseSpeed);

        compNPCEntity->Update(globals.sceneCur, dt);
    }
    else if (objDistance > 2.1f) {
        F32 distWithChaseSpeed = 12.0f * dt;

        if (objDistance - distWithChaseSpeed < 1.9f) {
            distWithChaseSpeed = objDistance - 2.0f;
        }

        compNPCEntity->frame->dpos.Scale(objDir, distWithChaseSpeed);

        compNPCEntity->Update(globals.sceneCur, dt);
    } else {
        inDistance = true;
    }

    return aligned && inDistance;
}

void zThiefPickUp::Resume(zNPCBase* owner)
{
    readyToPickupObj = false;

    zICompNPCEntity* compNPCEntity = owner->GetEntityComponent();
    zCompLogicThief* compLogic = (zCompLogicThief*)owner->GetLogicComponent();
    compLogic->attractor->Picked(compNPCEntity);

    compNPCEntity->SetAnimState("THIEF_L_ATTACK01");

    compLogic->objectUnderControl = true;

    xMat4x3* objMat = (xMat4x3*)compLogic->attractor->model->Mat;
    xMat3x3GetEuler(objMat, &initialObjEuler);
    initialObjPos = objMat->pos;

    interpolationTime = 0.0f;
}

zThiefRunAway::zThiefRunAway()
{
    hideCirclesGroup = NULL;
}

void zThiefRunAway::Update(zNPCBase* owner, F32 dt)
{
    UpdateHideBehavior(owner);

    if (burstTimer < 5.0f) {
        gThiefSteeringParams.maxSpeed = 12.0f;
    } else {
        gThiefSteeringParams.maxSpeed = 6.0f;
    }

    zICompSteering* compSteering = owner->GetSteeringComponent();
    zICompNPCEntity* compNPCEntity = owner->GetEntityComponent();

    if (compSteering && compNPCEntity) {
        compSteering->ApplySteering(compNPCEntity, dt);
    }

    zCompLogicThief* compLogic = (zCompLogicThief*)owner->GetLogicComponent();
    const xMat4x3* npcMat = compNPCEntity->GetFrameMat();
    xMat4x3* objMat = (xMat4x3*)compLogic->attractor->model->Mat;

    xVec3 worldPickUpOffset;
    compNPCEntity->RotateNPCLocalToWorld(worldPickUpOffset, gThiefPickUpObjOffset);

    objMat->pos = npcMat->pos;
    objMat->pos += worldPickUpOffset;

    F32 curNPCYaw = xatan2(npcMat->at.x, npcMat->at.z);
    F32 yawDiff = curNPCYaw - initialNPCYaw;

    xVec3 curObjEuler;
    curObjEuler.x = initialObjYaw + yawDiff;
    curObjEuler.y = 0.0f;
    curObjEuler.z = 0.0f;
    xMat3x3Euler(objMat, &curObjEuler);

    if (playerTagSuccessful) {
        SwitchState(eThiefState_Drop);
    }

    burstTimer += dt;
    hideUpdateTimer -= dt;
}

void zThiefRunAway::Enter(zNPCBase* owner)
{
    Resume(owner);
}

void zThiefRunAway::Resume(zNPCBase* owner)
{
    playerTagSuccessful = false;
    burstTimer = 0.0f;
    hideUpdateTimer = 0.0f;

    gThiefSteeringParams.SetDefaults();
    gThiefSteeringParams.maxSpeed = 12.0f;

    gThiefSteeringParams.wallFeelerLength = 3.0f;
    gThiefSteeringParams.wallAvoidenceMultiplier = 5.0f;
    gThiefSteeringParams.wallAvoidenceForceMax = 80.0f;
    gThiefSteeringParams.seekMultiplier = 2.0f;
    gThiefSteeringParams.fleeMultiplier = 1.0f;
    gThiefSteeringParams.fleeRadius = 15.0f;
    gThiefSteeringParams.sphereAvoidenceMultiplier = 3.0f;
    gThiefSteeringParams.sphereAvoidenceBreakRatio = 0.0f;
    gThiefSteeringParams.sphereAvoidenceRange = 8.0f;
    gThiefSteeringParams.wanderMultiplier = 1.0f;

    zICompNPCEntity* compNPCEntity = owner->GetEntityComponent();
    if (compNPCEntity) {
        compNPCEntity->SetAnimState("THIEF_L_MOVE01");
    }

    zICompSteering* compSteering = owner->GetSteeringComponent();
    if (compSteering) {
        compSteering->SetParameters(&gThiefSteeringParams);
        compSteering->SetRepeller(CURPLAYERS[0]);
    }

    zCompLogicThief* compLogic = (zCompLogicThief*)owner->GetLogicComponent();
    xMat4x3* objMat = (xMat4x3*)compLogic->attractor->model->Mat;
    initialObjYaw = xatan2(objMat->at.x, objMat->at.z);

    const xMat4x3* npcMat = compNPCEntity->GetFrameMat();
    initialNPCYaw = xatan2(npcMat->at.x, npcMat->at.z);

    hidingPointActive = false;
    hideCirclesGroup = FindHideCirclesGroup(owner);
}

xGroup* zThiefRunAway::FindHideCirclesGroup(zNPCBase* owner)
{
    zNPCThief* npcThief = (zNPCThief*)owner;
    zNPCAssetThief* npcassThief = (zNPCAssetThief*)npcThief->GetNPCAsset();
    U32 groupAssetId = npcassThief->hideCirclesGroup;
    xGroup* hideCirclesGroup = NULL;

    if (!groupAssetId) {
        xFAIL_FMT_L(RT_FIRST_PLAYABLE ? 1194 : 1221,
                    "Thief NPC %s has no hideCirclesGroup attached to it. He will just run away from player.", xSceneID2Name(xglobals->sceneCur, npcThief->id));
        return NULL;
    }

    xBase* b = zSceneFindObject(groupAssetId);

    if (!b || b->baseType != eBaseTypeGroup) {
        xFAIL_FMT_L(RT_FIRST_PLAYABLE ? 1204 : 1231,
                    "The hide circles attached to the thief NPC %s is not valid! Ignoring it.", xSceneID2Name(xglobals->sceneCur, npcThief->id));
        return NULL;
    }

    hideCirclesGroup = (xGroup*)b;

    U32 numberOfHidingCircles = xGroupGetCount(hideCirclesGroup);
    bool validGroup = true;
    for (U32 i = 0; i < numberOfHidingCircles; i++) {
        xBase* b = xGroupGetItemPtr(hideCirclesGroup, i);

        if (!b || b->baseType != eBaseTypeMovePoint) {
            xFAIL_FMT_L(RT_FIRST_PLAYABLE ? 1222 : 1249,
                        "The hiding circles group for this thief NPC %s contains a non move point.", xSceneID2Name(xglobals->sceneCur, npcThief->id));
            validGroup = false;
        }
    }

    if (!validGroup) {
        return NULL;
    }

    return hideCirclesGroup;
}

void zThiefRunAway::UpdateHideBehavior(zNPCBase* owner)
{
    zICompSteering* compSteering = owner->GetSteeringComponent();
    zICompNPCEntity* compNPCEntity = owner->GetEntityComponent();

    xVec3* playerPos = &CURPLAYERS[0]->frame->mat.pos;
    xVec3* NPCPos = &compNPCEntity->frame->mat.pos;

    if (NPCPos->Distance2(*playerPos) < xsqr(15.0f)) {
        if (burstTimer > 20.0f) {
            burstTimer = 0.0f;
        }
    }

    if (hideUpdateTimer <= 0.0f) {
        hideUpdateTimer = 1.0f;
        UpdateHidePoint(owner);
    }

    if (hidingPointActive) {
        compSteering->SetAttractorV(&currentHidePoint);
    } else {
        compSteering->SetAttractorV(NULL);
    }
}

void zThiefRunAway::UpdateHidePoint(zNPCBase* owner)
{
    hidingPointActive = false;
    if (hideCirclesGroup) {
        zICompNPCEntity* compNPCEntity = owner->GetEntityComponent();
        xVec3* playerPos = &CURPLAYERS[0]->frame->mat.pos;
        xVec3* NPCPos = &compNPCEntity->frame->mat.pos;

        F32 closestHidingPointDistance2 = FLT_MAX;

        U32 numberOfHidingCircles = xGroupGetCount(hideCirclesGroup);

        for (U32 i = 0; i < numberOfHidingCircles; i++) {
            xMovePoint* mp = (xMovePoint*)xGroupGetItemPtr(hideCirclesGroup, i);
            xVec3* circleCenter = mp->pos;
            F32 circleRadius = xMovePointGetArenaRadius(mp);

            xVec3 circleHidePos;
            circleHidePos.Sub(*circleCenter, *playerPos);
            circleHidePos.y = 0.0f;
            circleHidePos.right_normalize();

            circleHidePos.Scale(circleRadius);
            circleHidePos.Add(*circleCenter);

            if (playerPos->Distance2(circleHidePos) < xsqr(15.0f)) {
                continue;
            }

            F32 npcDistance2 = NPCPos->Distance2(circleHidePos);
            if (closestHidingPointDistance2 > npcDistance2) {
                hidingPointActive = true;
                closestHidingPointDistance2 = npcDistance2;

                currentHidePoint = circleHidePos;
            }
        }
    }
}

void zThiefRunAway::DebugRender(zNPCBase* owner)
{
    if (hidingPointActive) {
        zICompNPCEntity* compNPCEntity = owner->GetEntityComponent();
        const xVec3* curPos = compNPCEntity->GetPosition();
    }
}

zThiefDrop::zThiefDrop()
{}

void zThiefDrop::Update(zNPCBase* owner, F32 dt)
{
    zICompSteering* compSteering = owner->GetSteeringComponent();
    zICompNPCEntity* compNPCEntity = owner->GetEntityComponent();

    if (compSteering && compNPCEntity) {
        compSteering->ApplySteering(compNPCEntity, dt);
    }

    stateTime += dt;
    if (stateTime > 1.0f) {
        SwitchState(eThiefState_Confused);
    }
}

void zThiefDrop::Enter(zNPCBase* owner)
{
    Resume(owner);
}

void zThiefDrop::Resume(zNPCBase* owner)
{
    stateTime = 0.0f;

    gThiefSteeringParams.SetDefaults();
    gThiefSteeringParams.maxSpeed = 12.0f;

    gThiefSteeringParams.wallFeelerLength = 3.0f;
    gThiefSteeringParams.wallAvoidenceMultiplier = 5.0f;
    gThiefSteeringParams.wallAvoidenceForceMax = 80.0f;
    gThiefSteeringParams.seekMultiplier = 0.0f;
    gThiefSteeringParams.fleeMultiplier = 1.0f;
    gThiefSteeringParams.fleeRadius = 40.0f;
    gThiefSteeringParams.sphereAvoidenceMultiplier = 3.0f;
    gThiefSteeringParams.sphereAvoidenceBreakRatio = 0.0f;
    gThiefSteeringParams.sphereAvoidenceRange = 8.0f;
    gThiefSteeringParams.wanderMultiplier = 1.0f;

    zICompNPCEntity* compNPCEntity = owner->GetEntityComponent();
    if (compNPCEntity) {
        compNPCEntity->SetAnimState("THIEF_L_MOVE01");
    }

    zICompSteering* compSteering = owner->GetSteeringComponent();
    zCompLogicThief* compLogic = (zCompLogicThief*)owner->GetLogicComponent();

    if (compSteering) {
        compSteering->SetParameters(&gThiefSteeringParams);

        compSteering->SetRepeller(compLogic->attractor);
    }

    compLogic->attractor->Drop();

    compLogic->objectUnderControl = false;
}

void zThiefConfused::Resume(zNPCBase* owner)
{
    stateTime = 0.0f;
    zICompNPCEntity* compNPCEntity = owner->GetEntityComponent();
    if (compNPCEntity) {
        compNPCEntity->SetAnimState("THIEF_L_STUN01");
    }
}

void zThiefConfused::Update(zNPCBase* owner, F32 dt)
{
    zCompLogicThief* compLogic = (zCompLogicThief*)owner->GetLogicComponent();

    if (compLogic) {
        compLogic->StopNPC(20.0f, dt);
    }
    stateTime += dt;
    if (stateTime > 5.0f) {
        SwitchState(eThiefState_Chase);
    }
}
