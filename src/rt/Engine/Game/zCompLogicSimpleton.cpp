#include "xCommon.h"
#include "zCompLogicSimpleton.h"

#include "xEvent.h"
#include "xGrid.h"
#include "xMovePoint.h"
#include "xstransvc.h"
#include "zAnimCustom.h"
#include "zAnimListAsset.h"
#include "zCompSteeringBasic.h"
#include "zEvent.h"
#include "zICompNPCEntity.h"
#include "zINPC.h"
#include "zPlayer.h"

// GUESSED NAMES
enum eSimpletonState
{
    eSimpletonState_MoveTo,
    eSimpletonState_Idle,
    eSimpletonState_Patrol,
    eSimpletonState_PlayCustomAnim
};

static zCompSteeringBasicParams gSimpletonMoveToSteeringParams;

static zCompStateMachineTable gSimpletonStateMachineTable[] = {
    { eSimpletonState_MoveTo, zCompState_New<zSimpletonMoveTo> },
    { eSimpletonState_Idle, zCompState_New<zSimpletonIdle> },
    { eSimpletonState_Patrol, zCompState_New<zSimpletonPatrol> },
    { eSimpletonState_PlayCustomAnim, zCompState_New<zSimpletonPlayCustomAnim> },
    { -1, NULL }
};

#if (DEBUG || RELEASE) && !RT_FIRST_PLAYABLE
void zCompLogicSimpleton::AddStaticTweaks()
{
    zSimpletonMoveTo::AddStaticTweaks("NPC|Simpleton|Move To");
    zSimpletonIdle::AddStaticTweaks("NPC|Simpleton|Idle");
    zSimpletonPatrol::AddStaticTweaks("NPC|Simpleton|Patrol");
}
#endif

bool zCompLogicSimpleton::SystemEvent(xBase* from, xBase* to, U32 to_event, const F32* to_param, xBase* to_param_widget, U32 to_param_widget_id)
{
    switch (to_event) {
    case eEventNPCMoveTo:
    {
        xASSERT_L(RT_FIRST_PLAYABLE ? 71 : 81, to_param_widget->baseType == eBaseTypeMovePoint);
        PushStateOnLast(eSimpletonState_MoveTo);

        zSimpletonMoveTo* moveState = (zSimpletonMoveTo*)GetState(eSimpletonState_MoveTo);
        moveState->SetMovePoint((xMovePoint*)to_param_widget);
        if ((to_param && to_param[0] == 0.0f) || !to_param) {
            gSimpletonMoveToSteeringParams.maxSpeed = 8.0f;
        } else {
            gSimpletonMoveToSteeringParams.maxSpeed = to_param[0];
        }

        return false;
    }
    case eEventNPCPatrol:
    {
        xASSERT_L(RT_FIRST_PLAYABLE ? 89 : 99, to_param_widget->baseType == eBaseTypeMovePoint);
        SwitchLastState(eSimpletonState_Patrol);
        zSimpletonPatrol* patrolState = (zSimpletonPatrol*)GetState(eSimpletonState_Patrol);
        patrolState->SetMovePoint((xMovePoint*)to_param_widget);
        if ((to_param && to_param[0] == 0.0f) || !to_param) {
            gSimpletonMoveToSteeringParams.maxSpeed = 8.0f;
        } else {
            gSimpletonMoveToSteeringParams.maxSpeed = to_param[0];
        }

        return false;
    }
    case eEventSetBoundAvoidance:
        xASSERT_L(RT_FIRST_PLAYABLE ? 105 : 115, to_param);
        gSimpletonMoveToSteeringParams.sphereAvoidenceOn = to_param[0] != 0.0f;
        return false;
    case eEventSetBoundSize:
    {
        xASSERT_L(RT_FIRST_PLAYABLE ? 111 : 121, to_param);
        zICompNPCEntity* compNPCEntity = owner->GetEntityComponent();
        compNPCEntity->bound.sph.r = to_param[0];
        return false;
    }
    case eEventAnimPlay:
    {
        xASSERT_L(RT_FIRST_PLAYABLE ? 118 : 128, to_param);
        zSimpletonPlayCustomAnim* animState = (zSimpletonPlayCustomAnim*)GetState(eSimpletonState_PlayCustomAnim);
        U32 animId = to_param[0];

        animId--;
        animState->SetCustomAnimId(animId, FALSE);
        SwitchState(GetCurrentStateEnum(), eSimpletonState_PlayCustomAnim);
        return false;
    }
    case eEventAnimPlayLoop:
    {
        xASSERT_L(RT_FIRST_PLAYABLE ? 132 : 142, to_param);
        zSimpletonPlayCustomAnim* animState = (zSimpletonPlayCustomAnim*)GetState(eSimpletonState_PlayCustomAnim);
        U32 animId = to_param[0];

        animId--;
        animState->SetCustomAnimId(animId, TRUE);
        SwitchState(GetCurrentStateEnum(), eSimpletonState_PlayCustomAnim);
        return false;
    }
    }

    return zCompStateMachine::SystemEvent(from, to, to_event, to_param, to_param_widget, to_param_widget_id);
}

void zCompLogicSimpleton::CreateAnimTable(xAnimTable* table)
{
    xAnimTableNewState(table, "SIMPLETON_L_MOVE01", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "SIMPLETON_L_IDLE01", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);

    zICompLogic::CreateAnimTable(table);
}

void zCompLogicSimpleton::SetupStateTranstitionTests()
{
}

S32 zCompLogicSimpleton::GetInitialStateEnum()
{
    return eSimpletonState_Idle;
}

zCompStateMachineTable* zCompLogicSimpleton::GetStateTable()
{
    return gSimpletonStateMachineTable;
}

#if (DEBUG || RELEASE) && !RT_FIRST_PLAYABLE
void zSimpletonMoveTo::AddStaticTweaks(const char* name)
{
    gSimpletonMoveToSteeringParams.AddTweaks(name);
}
#endif

zSimpletonMoveTo::zSimpletonMoveTo()
{
    gSimpletonMoveToSteeringParams.maxSpeed = 8.0f;

    curMovePoint = NULL;
}

void zSimpletonMoveTo::Update(zNPCBase* owner, F32 dt)
{
    if (isPaused) {
        return;
    }

    zICompSteering* compSteering = owner->GetSteeringComponent();
    zICompNPCEntity* compNPCEntity = owner->GetEntityComponent();

    zCompLogicSimpleton* compLogic = (zCompLogicSimpleton*)owner->GetLogicComponent();

    const xVec3* movePointPos = GetMovePoint()->pos;
    xVec3* NPCPos = &compNPCEntity->frame->mat.pos;

    zCompSteeringBasic* steering = (zCompSteeringBasic*)owner->GetSteeringComponent();

    F32 boundRadius = compNPCEntity->bound.sph.r;
    xVec3 distanceVec;
    distanceVec.Sub(*NPCPos, *movePointPos);
    distanceVec.y = 0.0f;

    if (distanceVec.length2() < xsqr(boundRadius)) {
        compLogic->PopState(eSimpletonState_MoveTo);
        zEntEvent(owner, GetMovePoint(), eEventArrive);
    }

    if (compSteering && compNPCEntity) {
        compSteering->ApplySteering(compNPCEntity, dt);
    }
}

void zSimpletonMoveTo::DebugRender(zNPCBase* owner)
{
    zICompNPCEntity* compNPCEntity = owner->GetEntityComponent();
    if (compNPCEntity && curMovePoint) {
        const xVec3* curPos = compNPCEntity->GetPosition();
    }
}

void zSimpletonMoveTo::Enter(zNPCBase* owner)
{
    Resume(owner);
}

void zSimpletonMoveTo::Resume(zNPCBase* owner)
{
    isPaused = FALSE;

    zICompNPCEntity* compNPCEntity = owner->GetEntityComponent();
    if (compNPCEntity) {
        compNPCEntity->SetAnimState("SIMPLETON_L_MOVE01");
    }

    zICompSteering* compSteering = owner->GetSteeringComponent();

    xASSERT_L(RT_FIRST_PLAYABLE ? 266 : 284, curMovePoint);
    if (compSteering) {
        compSteering->SetParameters(&gSimpletonMoveToSteeringParams);
        compSteering->SetArriverV(curMovePoint->pos);
    }
}

bool zSimpletonMoveTo::SystemEvent(xBase*, xBase* to, U32 to_event, const F32*, xBase*, U32)
{
    switch (to_event) {
    case eEventStop:
        PopState();
        return false;
    case eEventPause:
        if (!isPaused) {
            xASSERT_L(RT_FIRST_PLAYABLE ? 288 : 306, zINPC::IsNPCBase(to));
            isPaused = TRUE;
            zICompNPCEntity* compNPCEntity = ((zNPCBase*)to)->GetEntityComponent();
            if (compNPCEntity) {
                compNPCEntity->SetAnimState("SIMPLETON_L_IDLE01");
            }
        }
        return false;
    case eEventUnpause:
        if (isPaused) {
            xASSERT_L(RT_FIRST_PLAYABLE ? 302 : 320, zINPC::IsNPCBase(to));
            isPaused = FALSE;
            zICompNPCEntity* compNPCEntity = ((zNPCBase*)to)->GetEntityComponent();
            if (compNPCEntity) {
                compNPCEntity->SetAnimState("SIMPLETON_L_MOVE01");
            }
        }
        return false;
    }

    return false;
}

#if (DEBUG || RELEASE) && !RT_FIRST_PLAYABLE
void zSimpletonPatrol::AddStaticTweaks(const char*)
{
}
#endif

zSimpletonPatrol::zSimpletonPatrol()
{
    curMovePoint = NULL;
    prevMovePoint = NULL;

    gSimpletonMoveToSteeringParams.maxSpeed = 8.0f;
}

void zSimpletonPatrol::Update(zNPCBase* owner, F32 dt)
{
    if (isPaused) {
        return;
    }

    zICompSteering* compSteering = owner->GetSteeringComponent();
    zICompNPCEntity* compNPCEntity = owner->GetEntityComponent();

    zCompLogicSimpleton* compLogic = (zCompLogicSimpleton*)owner->GetLogicComponent();

    const xVec3* movePointPos = GetMovePoint()->pos;
    xVec3* NPCPos = &compNPCEntity->frame->mat.pos;

    zCompSteeringBasic* steering = (zCompSteeringBasic*)owner->GetSteeringComponent();
    F32 boundRadius = compNPCEntity->bound.sph.r;

    xVec3 distanceVec;
    distanceVec.Sub(*NPCPos, *movePointPos);
    distanceVec.y = 0.0f;

    if (distanceVec.length2() < xsqr(boundRadius)) {
        zEntEvent(owner, GetMovePoint(), eEventArrive);

        xMovePoint* newMovePoint;
        xMovePointGetNext(curMovePoint, prevMovePoint, &newMovePoint, NULL);
        prevMovePoint = curMovePoint;
        curMovePoint = newMovePoint;

        if (!curMovePoint) {
            SwitchState(eSimpletonState_Idle);
            return;
        }

        if (steering) {
            steering->SetParameters(&gSimpletonMoveToSteeringParams);
            steering->SetArriverV(curMovePoint->pos);
        }
    }

    if (compSteering && compNPCEntity) {
        compSteering->ApplySteering(compNPCEntity, dt);
    }
}

void zSimpletonPatrol::DebugRender(zNPCBase* owner)
{
    zICompNPCEntity* compNPCEntity = owner->GetEntityComponent();
    if (compNPCEntity && curMovePoint) {
        const xVec3* curPos = compNPCEntity->GetPosition();
    }
}

void zSimpletonPatrol::Enter(zNPCBase* owner)
{
    Resume(owner);
}

void zSimpletonPatrol::Resume(zNPCBase* owner)
{
    isPaused = FALSE;

    zICompNPCEntity* compNPCEntity = owner->GetEntityComponent();
    if (compNPCEntity) {
        compNPCEntity->SetAnimState("SIMPLETON_L_MOVE01");
    }

    zICompSteering* compSteering = owner->GetSteeringComponent();

    xASSERT_L(RT_FIRST_PLAYABLE ? 416 : 441, curMovePoint);
    if (compSteering) {
        compSteering->SetParameters(&gSimpletonMoveToSteeringParams);
        compSteering->SetArriverV(curMovePoint->pos);
    }
}

bool zSimpletonPatrol::SystemEvent(xBase*, xBase* to, U32 to_event, const F32*, xBase*, U32)
{
    switch (to_event) {
    case eEventStop:
        SwitchState(eSimpletonState_Idle);
        return false;
    case eEventPause:
        if (!isPaused) {
            xASSERT_L(RT_FIRST_PLAYABLE ? 439 : 464, zINPC::IsNPCBase(to));
            isPaused = TRUE;
            zICompNPCEntity* compNPCEntity = ((zNPCBase*)to)->GetEntityComponent();
            if (compNPCEntity) {
                compNPCEntity->SetAnimState("SIMPLETON_L_IDLE01");
            }
        }
        return false;
    case eEventUnpause:
        if (isPaused) {
            xASSERT_L(RT_FIRST_PLAYABLE ? 453 : 478, zINPC::IsNPCBase(to));
            isPaused = FALSE;
            zICompNPCEntity* compNPCEntity = ((zNPCBase*)to)->GetEntityComponent();
            if (compNPCEntity) {
                compNPCEntity->SetAnimState("SIMPLETON_L_MOVE01");
            }
        }
        return false;
    }

    return false;
}

#if (DEBUG || RELEASE) && !RT_FIRST_PLAYABLE
void zSimpletonIdle::AddStaticTweaks(const char*)
{
}
#endif

zSimpletonIdle::zSimpletonIdle()
{
}

void zSimpletonIdle::Update(zNPCBase*, F32)
{
}

void zSimpletonIdle::Enter(zNPCBase* owner)
{
    Resume(owner);
}

void zSimpletonIdle::Resume(zNPCBase* owner)
{
    zICompNPCEntity* compNPCEntity = owner->GetEntityComponent();
    if (compNPCEntity) {
        compNPCEntity->SetAnimState("SIMPLETON_L_IDLE01");
    }
}

zSimpletonPlayCustomAnim::zSimpletonPlayCustomAnim() : animListAsset(NULL)
{
}

void zSimpletonPlayCustomAnim::Update(zNPCBase* owner, F32 dt)
{
    zICompNPCEntity* compNPCEntity = owner->GetEntityComponent();
    xASSERT_L(RT_FIRST_PLAYABLE ? 522 : 564, compNPCEntity);

    xAnimState* astate = compNPCEntity->model->Anim->Single->State;
    F32 duration = astate->Data->Duration;
    if (!looped && compNPCEntity->model->Anim->Single->Time + dt >= duration) {
        SwitchState(eSimpletonState_Idle);
    }
}

void zSimpletonPlayCustomAnim::Enter(zNPCBase* owner)
{
    Resume(owner);
}

void zSimpletonPlayCustomAnim::Resume(zNPCBase* owner)
{
    zICompNPCEntity* compNPCEntity = owner->GetEntityComponent();

    if (!animListAsset) {
        animListAsset = (zAnimListAsset*)xSTFindAsset(compNPCEntity->asset->animListID);
    }

    xASSERT_L(RT_FIRST_PLAYABLE ? 550 : 592, animListAsset);
    xASSERT_L(RT_FIRST_PLAYABLE ? 551 : 593, compNPCEntity);
    xASSERT_L(RT_FIRST_PLAYABLE ? 552 : 594, animListAsset->stateHashes[animID]);

    bool loopThatAnim = looped != 0;

    zAnimCustomPlay(animListAsset->stateHashes[animID], compNPCEntity->model, 0, loopThatAnim, 0.3f, 0.3f, 1.0f);
}
