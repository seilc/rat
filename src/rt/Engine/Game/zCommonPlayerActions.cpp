#include "xCommon.h"
#include "zCommonPlayerActions.h"

#include "xCutsceneMgr.h"
#include "xFX.h"
#include "zCombo.h"
#include "zEvent.h"
#include "zHashes.h"
#include "zOneLinerSystem.h"
#include "zPlayerActionRopeClimb.h"
#include "zScene.h"
#include "zSurface.h"

void zCommonPlayerActionsNormalTransitions(zPlayerActionManager* manager, xAnimTable* table, const char* fromState, U16 priority, F32 blend, U32 flags, U32 userFlags)
{
    manager->AddTransitionsTo(ezCommonPlayerActions_Idle, table, fromState, priority, blend, flags | AnimTransition_Default, userFlags);
    manager->AddTransitionsTo(ezCommonPlayerActions_Walk, table, fromState, priority, blend, flags | AnimTransition_Default, userFlags);
    manager->AddTransitionsTo(ezCommonPlayerActions_Run, table, fromState, priority, blend, flags | AnimTransition_Default, userFlags);
    manager->AddTransitionsTo(ezCommonPlayerActions_Slip, table, fromState, priority + 100, blend, flags | AnimTransition_Default, userFlags);
}

void zCommonPlayerActionsAirTransitions(zPlayerActionManager* manager, xAnimTable* table, const char* transitionString)
{
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Land, table, transitionString);
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Ledge, table, transitionString);
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Hit, table, transitionString);
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Launch, table, transitionString);
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Defeated, table, transitionString);
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_PoleSwing, table, transitionString);
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Tightrope, table, transitionString);
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_BoardLaunch, table, transitionString);
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_RopeClimb, table, transitionString);
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_WallClimb, table, transitionString);
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_DoubleJump, table, transitionString);
    manager->AddTransitionsTo(ezCommonPlayerActions_Fall, table, transitionString, 1000, 0.15f, AnimTransition_Default, 0);
}

U32 zCommonPlayerAction::LandCheck(xAnimTransition*, xAnimSingle*)
{
    if (player->actionManager.GetCurrentActionID() == ezCommonPlayerActions_Jump &&
        !((zPlayerJump*)player->actionManager.GetAction(ezCommonPlayerActions_Jump))->CanLand())
        return 0;
    return (player->Get_floor_collision() && !player->Get_floor_is_npc()) && player->frame->vel.y <= 0.01f;
}

U32 zCommonPlayerAction::FallCheck(xAnimTransition*, xAnimSingle*)
{
    return (!player->Get_floor_collision() || player->Get_floor_is_npc()) && player->GetFallingTime() > 0.2f;
}

U32 zCommonPlayerAction::WalkCheck(xAnimTransition*, xAnimSingle*)
{
    return GetCommonPlayer()->GetSpeed() == k_ZPLAYER_SPEED_WALK;
}

U32 zCommonPlayerAction::RunCheck(xAnimTransition*, xAnimSingle*)
{
    return GetCommonPlayer()->GetSpeed() == k_ZPLAYER_SPEED_RUN && GetCommonPlayer()->GetSurfSlickRatio() == 0.0f;
}

xTWEAKABLE F32 PLAYER_WALK_MIN_TIME = 0.2f;

void zPlayerIdle::AddTweaks()
{
    const char* prefix = "Player|Walk|";
    xAUTOTWEAK_VAR(prefix, PLAYER_WALK_MIN_TIME, 0.0f, 10.0f, NULL, NULL, 0, true);
}

void zPlayerIdle::Reset()
{
    xAnimPlaySetState(player->model->Anim->Single, xAnimTableGetState(player->model->Anim->Table, "Idle01"));
    manager->SetCurrentAction(this);
}

void zPlayerIdle::AddStates(xAnimTable* table)
{
    NewStateMany(table, "Idle01", 2, AnimState_EndTranToSelf, PLAYERANIM_IDLE, 1.0f, NULL, NULL, 0.0f, NULL, anIdleBeforeHandler12);
    NewState(table, "Idle03", AnimState_EndTransition, PLAYERANIM_IDLE, 1.0f, NULL, NULL, 0.0f, NULL, anIdleBeforeHandler3);
    NewState(table, "Idle04", AnimState_EndTransition, PLAYERANIM_IDLE, 1.0f, NULL, NULL, 0.0f, NULL, anIdleBeforeHandler4);
    NewState(table, "IdlePlayerHitF01", AnimState_EndTransition, PLAYERANIM_IDLE);
    NewState(table, "IdlePlayerHitB01", AnimState_EndTransition, PLAYERANIM_IDLE);
}

void zPlayerIdle::Begin()
{
    IdleCB(NULL, NULL);
}

void zPlayerIdle::AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags)
{
    AddActionTransition(table, fromStates, "Idle01", anIdleNormalCheck, priority, blend, flags, userFlags);
    AddActionTransition(table, fromStates, "Idle02", anIdleEnemyCheck, priority, blend, flags, userFlags);
}

void zPlayerIdle::AddRunningLandTransitionsFrom(xAnimTable* table, const char* fromStates)
{
    AddActionTransition(table, fromStates, "Idle01", anIdleNormalCheck, 900, 0.08f, 0, 0);
}

void zPlayerIdle::AddStartWalkTransitionsFrom(xAnimTable* table, const char* fromStates)
{
    AddActionTransition(table, fromStates, "Idle01", anStartWalkDoneCheck, 1100, 0.0f, 0, 0);
}

void zPlayerIdle::AddInternalTransitions(xAnimTable* table)
{
    xAnimTableNewTransition(table, "Idle01", "Idle01", NULL, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "Idle02", "Idle02", NULL, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);

    xAnimTableNewTransition(table, "Idle01", "Idle03", anInactiveCheck, anInactiveIdleCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "Idle02", "Idle04", anInactiveCheck, anInactiveIdleCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "Idle02", "Idle01", anIdleNormalCheck, anIdleCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "Idle01", "Idle02", anIdleEnemyCheck, anIdleCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "Idle03", "Idle01", NULL, anIdleCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "Idle04", "Idle02", NULL, anIdleCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.15f);

    xAnimTableNewTransition(table, "Idle#", "IdlePlayerHitF01", anFrontPlayerHitCheck, anIdleCB, 0, 0, 0.0f, 0.0f, 1010, 0, 0.15f);
    xAnimTableNewTransition(table, "Idle#", "IdlePlayerHitB01", anBackPlayerHitCheck, anIdleCB, 0, 0, 0.0f, 0.0f, 1010, 0, 0.15f);
    xAnimTableNewTransition(table, "IdlePlayerHit*", "Idle01", anIdleNormalCheck, anIdleCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "IdlePlayerHit*", "Idle02", anIdleEnemyCheck, anIdleCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
}

void zPlayerIdle::AddTransitionsTo(zPlayerActionManager* manager, xAnimTable* table, const char* state)
{
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_WalkStart, table, state);

    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Run, table, state);
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Slip, table, state);
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Jump, table, state);
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Triggered, table, state);
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Dodge, table, state);
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Hit, table, state);
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Launch, table, state);
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Defeated, table, state);
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Punch, table, state);
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_SwitchLever, table, state);
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Fall, table, state);
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_ActionLaunch, table, state);
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Chargeboard, table, state);
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_UseLookoutPoint, table, state);
}

void zPlayerIdle::AddActionTransitions(xAnimTable* table)
{
    AddTransitionsTo(manager, table, GetTransitionString());
}

U32 zPlayerIdle::InactiveIdleCB(xAnimTransition* tran, xAnimSingle* anim)
{
    zOneLinerSystemPlay(player, (zOneLinerTypes)8);
    return IdleCB(tran, anim);
}

U32 zPlayerIdle::IdleCB(xAnimTransition*, xAnimSingle*)
{
    if (GetCommonPlayer()->currentHitType == zCommonPlayer::eHitType_FrontPlayerHit ||
        GetCommonPlayer()->currentHitType == zCommonPlayer::eHitType_BackPlayerHit) {
        GetCommonPlayer()->currentHitType = zCommonPlayer::eHitType_None;
    }
    GetCommonPlayer()->extraIdleTimer = 0.0f;
    return 0;
}

U32 zPlayerIdle::FrontPlayerHitCheck(xAnimTransition*, xAnimSingle*)
{
    return GetCommonPlayer()->currentHitType == zCommonPlayer::eHitType_FrontPlayerHit;
}

U32 zPlayerIdle::BackPlayerHitCheck(xAnimTransition*, xAnimSingle*)
{
    return GetCommonPlayer()->currentHitType == zCommonPlayer::eHitType_BackPlayerHit;
}

U32 zPlayerIdle::IdleAnyCheck(xAnimTransition*, xAnimSingle*)
{
    return GetCommonPlayer()->GetSpeed() == k_ZPLAYER_SPEED_IDLE;
}

U32 zPlayerIdle::IdleNormalCheck(xAnimTransition* tran, xAnimSingle* anim)
{
    return (IdleAnyCheck(tran, anim) && !player->Get_nearEnemy()) &&
           ((!GetCommonPlayer()->Get_stopping() || GetCommonPlayer()->GetRunTimer() <= GetCommonPlayer()->GetMinimumRunTime()) ||
            GetCommonPlayer()->GetMinimumRunTime() < 0.0f);
}
U32 zPlayerIdle::IdleEnemyCheck(xAnimTransition* tran, xAnimSingle* anim)
{
    return (IdleAnyCheck(tran, anim) && player->Get_nearEnemy()) &&
           ((!GetCommonPlayer()->Get_stopping() || GetCommonPlayer()->GetRunTimer() <= GetCommonPlayer()->GetMinimumRunTime()) ||
            GetCommonPlayer()->GetMinimumRunTime() < 0.0f);
}

U32 zPlayerIdle::InactiveCheck(xAnimTransition*, xAnimSingle*)
{
    return !GetCommonPlayer()->IsBadlyHurt() && GetCommonPlayer()->extraIdleTimer >= xglobals->sceneCur->parameters->extraIdleDelay;
}

void zPlayerIdle::IdleBeforeHandler12(xAnimPlay*, xAnimState* state)
{
    if (state->MultiFile) {
        U32 ID = GetCommonPlayer()->IsBadlyHurt() ? HASH_HURT : HASH_NORMAL;
        for (U32 i = 0; i < state->MultiFile->Count; i++) {
            if (state->MultiFile->Files[i].ID == ID) {
                state->Data = state->MultiFile->Files[i].File;
                return;
            }
        }
    }
}

void zPlayerIdle::IdleBeforeHandler3(xAnimPlay* play, xAnimState* state)
{
    IdleBeforeHandler(play, state, globals.sceneCur->parameters->idle03Extras, globals.sceneCur->parameters->idle03ExtraCount);
}

void zPlayerIdle::IdleBeforeHandler4(xAnimPlay* play, xAnimState* state)
{
    IdleBeforeHandler(play, state, globals.sceneCur->parameters->idle04Extras, globals.sceneCur->parameters->idle04ExtraCount);
}

void zPlayerIdle::IdleBeforeHandler(xAnimPlay*, xAnimState* state, xAnimFile** extras, U32 extraCount)
{
    xAnimFile* idles[32];
    U32 idleCount = 0;

    for (U32 i = 0; i < extraCount; i++)
        idles[idleCount++] = extras[i];

    if (idleCount == 0 && state->MultiFile) {
        for (U32 i = 0; i < state->MultiFile->Count; i++)
            idles[idleCount++] = state->MultiFile->Files[i].File;
    }

    if (idleCount)
        state->Data = idles[xrand_RandomInt32() % idleCount];
}

U32 zPlayerIdle::StartWalkDoneCheck(xAnimTransition* tran, xAnimSingle* anim)
{
    return IdleAnyCheck(tran, anim) && anim->Time > PLAYER_WALK_MIN_TIME;
}

void zPlayerSkidStop::AddStates(xAnimTable* table)
{
    NewStateMany(table, "SkidStop01", 2, AnimState_EndTransition, PLAYERANIM_MOVE_SKID, 1.0f, NULL, NULL, 0.0f, NULL, xAnimDefaultBeforeEnter);
}

void zPlayerSkidStop::AddActionTransitions(xAnimTable* table)
{
    manager->AddTransitionsTo(ezCommonPlayerActions_Idle, table, GetTransitionString(), 1000, 0.15f, AnimTransition_Default, 0);

    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Walk, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Run, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Slip, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Jump, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Triggered, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Dodge, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Hit, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Launch, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Defeated, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Punch, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_SwitchLever, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_ActionLaunch, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_UseLookoutPoint, table, GetTransitionString());
}

void zPlayerSkidStop::AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags)
{
    AddActionTransition(table, fromStates, "SkidStop01", anIdleNormalStopCheck, priority, blend, flags, userFlags);
    AddActionTransition(table, fromStates, "SkidStop02", anIdleEnemyStopCheck, priority, blend, flags, userFlags);
}

void zPlayerSkidStop::Begin()
{
    GetCommonPlayer()->EmitDust();
}

U32 zPlayerSkidStop::IdleNormalStopCheck(xAnimTransition*, xAnimSingle*)
{
    return ((GetCommonPlayer()->Get_stopping() && !player->Get_nearEnemy()) && GetCommonPlayer()->GetMinimumRunTime() >= 0.0f) &&
           GetCommonPlayer()->GetRunTimer() > GetCommonPlayer()->GetMinimumRunTime();
}
U32 zPlayerSkidStop::IdleEnemyStopCheck(xAnimTransition*, xAnimSingle*)
{
    return ((GetCommonPlayer()->Get_stopping() && player->Get_nearEnemy()) && GetCommonPlayer()->GetMinimumRunTime() >= 0.0f) &&
           GetCommonPlayer()->GetRunTimer() > GetCommonPlayer()->GetMinimumRunTime();
}

void zPlayerWalkStart::AddStates(xAnimTable* table)
{
    NewState(table, "StartWalk01", AnimState_EndTransition, PLAYERANIM_MOVE_GENERIC, 1.0f, NULL, NULL, 0.0f, NULL, xAnimDefaultBeforeEnter);
}
void zPlayerWalkStart::AddActionTransitions(xAnimTable* table)
{
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_SkidStop, table, GetTransitionString());

    manager->AddTransitionsTo(ezCommonPlayerActions_Idle, table, GetTransitionString(), 1000, 0.15f, AnimTransition_Default, 0);

    zPlayerIdle* idle = (zPlayerIdle*)manager->GetAction(ezCommonPlayerActions_Idle);
    idle->AddStartWalkTransitionsFrom(table, "StartWalk01");

    manager->AddTransitionsTo(ezCommonPlayerActions_Walk, table, GetTransitionString(), 1000, 0.15f, AnimTransition_Default, 0);

    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Run, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Slip, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Jump, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Fall, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Triggered, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Dodge, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Hit, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Launch, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Punch, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_SwitchLever, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_ActionLaunch, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Chargeboard, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_UseLookoutPoint, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_WallClimb, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_PushPull, table, GetTransitionString());

    zPlayerDefeated* defeated = (zPlayerDefeated*)manager->GetAction(ezCommonPlayerActions_Defeated);
    defeated->AddMovingTransitionsFrom(table, GetTransitionString());

    AddStandardTransitionsFrom(table, GetTransitionString());
}

void zPlayerWalkStart::AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32, U32 flags, U32 userFlags)
{
    AddActionTransition(table, fromStates, "StartWalk01", anWalkCheck, priority, 0.05f, flags, userFlags);
}

void zPlayerWalkStart::Update(F32 dt)
{
    zPlayerAction::Update(dt);
    player->model->Anim->Single->CurrentSpeed = 1.0f;
}

void zPlayerWalk::AddStates(xAnimTable* table)
{
    NewState(table, "Walk01", AnimState_EndLoop, PLAYERANIM_LEAN | PLAYERANIM_MOVE_WALK, 1.0f, NULL, NULL, 0.0f, NULL, xAnimDefaultBeforeEnter);
}
void zPlayerWalk::AddActionTransitions(xAnimTable* table)
{
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Idle, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_SkidStop, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Run, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Slip, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Jump, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Fall, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Triggered, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Dodge, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Hit, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Launch, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Punch, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_SwitchLever, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_ActionLaunch, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Chargeboard, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_UseLookoutPoint, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_WallClimb, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_PushPull, table, GetTransitionString());

    zPlayerDefeated* defeated = (zPlayerDefeated*)manager->GetAction(ezCommonPlayerActions_Defeated);
    defeated->AddMovingTransitionsFrom(table, GetTransitionString());

    zPlayerRun* run = (zPlayerRun*)manager->GetAction(ezCommonPlayerActions_Run);
    run->AddWalkTransitionsFrom(table, "Walk01");

    AddStandardTransitionsFrom(table, GetTransitionString());
}

void zPlayerWalk::AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags)
{
    AddActionTransition(table, fromStates, "Walk01", anWalkCheck, priority, blend, flags, userFlags);
}

void zPlayerWalk::AddRunTransitionsFrom(xAnimTable* table, const char* fromStates)
{
    xAnimTableNewTransition(table, fromStates, "Walk01", anWalkCheck, NULL, AnimTransition_TimeKeep, 0, 0.0f, 0.0f, 1100, 0, 0.0f);
}

namespace
{
    xTWEAKABLE U32 FAST_RUN_ENABLE = FALSE;
    xTWEAKABLE F32 FAST_RUN_STICK_THRESHOLD = 0.95f;
    xTWEAKABLE F32 FAST_RUN_TIME = 5.0f;
}

#if DEBUG || RELEASE
void zPlayerRun::AddTweaks()
{
    const char* prefix = "Player|Run|";
    xAUTOTWEAK_VAR(prefix, FAST_RUN_STICK_THRESHOLD, 0.0f, 1.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, FAST_RUN_TIME, 0.0f, 1000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, FAST_RUN_ENABLE, 0, 1, NULL, NULL, 0, true);
}
#endif

void zPlayerRun::AddStates(xAnimTable* table)
{
    NewState(table, "Run01", AnimState_EndLoop, PLAYERANIM_LEAN | PLAYERANIM_MOVE_RUN, 1.0f, NULL, NULL, 0.0f, NULL, xAnimDefaultBeforeEnter);
    NewState(table, "RunFastStart01", AnimState_EndTransition, PLAYERANIM_LEAN | PLAYERANIM_MOVE_RUN, 1.0f, NULL, NULL, 0.0f, NULL, xAnimDefaultBeforeEnter);
    NewState(table, "RunFastCycle01", AnimState_EndLoop, PLAYERANIM_LEAN | PLAYERANIM_MOVE_RUN_FAST, 1.0f, NULL, NULL, 0.0f, NULL, xAnimDefaultBeforeEnter);
    NewState(table, "RunFastEnd01", AnimState_EndTransition, PLAYERANIM_LEAN | PLAYERANIM_MOVE_RUN_FAST, 1.0f, NULL, NULL, 0.0f, NULL, xAnimDefaultBeforeEnter);
}

void zPlayerRun::AddInternalTransitions(xAnimTable* table)
{
    xAnimTableNewTransition(table, "Run#", "RunFastStart01", anFastRunCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "RunFastStart01", "RunFastCycle01", NULL, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "RunFastCycle01", "RunFastEnd01", anSlowRunCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "RunFastEnd01", "Run01", NULL, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
}

void zPlayerRun::AddActionTransitions(xAnimTable* table)
{
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Idle, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_SkidStop, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Walk, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Slip, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Triggered, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Dodge, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Hit, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Launch, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Punch, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_SwitchLever, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_ActionLaunch, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Chargeboard, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_WallRun, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_UseLookoutPoint, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_WallClimb, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_PushPull, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Dash, table, GetTransitionString());

    zPlayerJump* jump = (zPlayerJump*)manager->GetAction(ezCommonPlayerActions_Jump);
    jump->AddRunningTransitionsFrom(table, GetTransitionString());

    zPlayerFall* fall = (zPlayerFall*)manager->GetAction(ezCommonPlayerActions_Fall);
    fall->AddRunningTransitionsFrom(table, GetTransitionString());

    zPlayerDefeated* defeated = (zPlayerDefeated*)manager->GetAction(ezCommonPlayerActions_Defeated);
    defeated->AddMovingTransitionsFrom(table, GetTransitionString());

    zPlayerWalk* walk = (zPlayerWalk*)manager->GetAction(ezCommonPlayerActions_Walk);
    walk->AddRunTransitionsFrom(table, "Run01");
}

void zPlayerRun::AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags)
{
    AddActionTransition(table, fromStates, "Run01", anRunCheck, priority, blend, flags, userFlags);
}

void zPlayerRun::AddWalkTransitionsFrom(xAnimTable* table, const char* fromStates)
{
    AddActionTransition(table, fromStates, "Run01", anRunCheck, 1100, 0.0f, AnimTransition_TimeKeep, 0);
}

void zPlayerRun::Begin()
{
    runTimer = 0.0f;
}

void zPlayerRun::Update(F32 dt)
{
    const zPlayerInput::AnalogStick& stick1 = player->GetPlayerInput().stick1;
    F32 mag = MAX(xabs(stick1.x), xabs(stick1.y));
    if (mag >= FAST_RUN_STICK_THRESHOLD) {
        runTimer += dt;
    } else {
        runTimer = 0.0f;
    }
    player->DefaultUpdate(dt);
}

U32 zPlayerRun::FastRunCheck(xAnimTransition*, xAnimSingle*)
{
    return FAST_RUN_ENABLE && runTimer >= FAST_RUN_TIME;
}

U32 zPlayerRun::SlowRunCheck(xAnimTransition*, xAnimSingle*)
{
    return runTimer < FAST_RUN_TIME;
}

void zPlayerSlip::AddStates(xAnimTable* table)
{
    NewState(table, "Slip01", AnimState_EndLoop, PLAYERANIM_MOVE_WALK, 1.0f, NULL, NULL, 0.0f, NULL, xAnimDefaultBeforeEnter);
}
void zPlayerSlip::AddActionTransitions(xAnimTable* table)
{
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Idle, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Walk, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Run, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Fall, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Triggered, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Dodge, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Hit, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Launch, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Punch, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_SwitchLever, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_ActionLaunch, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_UseLookoutPoint, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Chargeboard, table, GetTransitionString());

    zPlayerDefeated* defeated = (zPlayerDefeated*)manager->GetAction(ezCommonPlayerActions_Defeated);
    defeated->AddMovingTransitionsFrom(table, GetTransitionString());
}

void zPlayerSlip::AddStandardTransitionsFrom(xAnimTable* table, const char* fromStates)
{
    AddTransitionsFrom(table, fromStates, 1100, 0.15f, 0, 0);
}

void zPlayerSlip::AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags)
{
    AddActionTransition(table, fromStates, "Slip01", anSlipCheck, priority, blend, flags, userFlags);
}

U32 zPlayerSlip::SlipCheck(xAnimTransition*, xAnimSingle*)
{
    return GetCommonPlayer()->GetSpeed() > k_ZPLAYER_SPEED_IDLE && GetCommonPlayer()->GetSurfSlickRatio() != 0.0f;
}

namespace
{
    const char* JUMP_START_DEFAULT_STATE = "JumpStart01";
    xTWEAKABLE F32 JUMP_TIME_TOTAL = 0.3f;
    xTWEAKABLE F32 JUMP_TIME_DECEL = 0.1f;
    xTWEAKABLE F32 JUMP_TIME_CONST = JUMP_TIME_TOTAL - JUMP_TIME_DECEL;
#if RT_FIRST_PLAYABLE
    xTWEAKABLE F32 JUMP_HEIGHT = 3.2f;
#else
    xTWEAKABLE F32 JUMP_HEIGHT = 3.15f;
#endif
    xTWEAKABLE F32 JUMP_VELOCITY = JUMP_HEIGHT / (JUMP_TIME_TOTAL - 0.5f * JUMP_TIME_DECEL);
    xTWEAKABLE F32 JUMP_DECEL = JUMP_VELOCITY / JUMP_TIME_DECEL;
#if RT_FIRST_PLAYABLE
    xTWEAKABLE F32 JUMP_FLOAT = 10.0f;
    xTWEAKABLE F32 JUMP_DECEL_F = 0.5f;
#else
    xTWEAKABLE F32 JUMP_FLOAT = 4.5f;
#endif

#if DEBUG || RELEASE
    void RecalcJumpParams(const tweak_info&)
    {
        JUMP_VELOCITY = JUMP_HEIGHT / (JUMP_TIME_TOTAL - 0.5f * JUMP_TIME_DECEL);
        JUMP_TIME_CONST = JUMP_TIME_TOTAL - JUMP_TIME_DECEL;
        JUMP_DECEL = JUMP_VELOCITY / JUMP_TIME_DECEL;
    }
#endif
}

#if DEBUG || RELEASE
void zPlayerJump::AddTweaks()
{
    static const tweak_callback recalcJumpParamsCB = { RecalcJumpParams };
    const char* prefix = "Player|Jump|";
    xAUTOTWEAK_VAR(prefix, JUMP_TIME_TOTAL, 0.0f, 1000.0f, &recalcJumpParamsCB, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, JUMP_TIME_DECEL, 0.0f, 1000.0f, &recalcJumpParamsCB, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, JUMP_DECEL, 0.0f, 1000.0f, &recalcJumpParamsCB, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, JUMP_HEIGHT, 0.0f, 1000.0f, &recalcJumpParamsCB, NULL, 0, true);
#if RT_FIRST_PLAYABLE
    xAUTOTWEAK_VAR(prefix, JUMP_FLOAT, 0.0f, 1000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, JUMP_DECEL_F, 0.0f, 1000.0f, NULL, NULL, 0, true);
#else
    xAUTOTWEAK_VAR(prefix, JUMP_FLOAT, 0.0f, 1000.0f, &recalcJumpParamsCB, NULL, 0, true);
#endif
}
#endif

void zPlayerJump::AddStates(xAnimTable* table)
{
    NewStateMany(table, JUMP_START_DEFAULT_STATE, 2, AnimState_EndTransition, PLAYERANIM_MOVE_AIR, 1.0f, NULL, NULL, 0.0f, NULL, NULL);
}

void zPlayerJump::AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags)
{
    AddActionTransition(table, fromStates, JUMP_START_DEFAULT_STATE, anJumpCheck, priority, blend, flags, userFlags);
}

void zPlayerJump::AddActionTransitions(xAnimTable* table)
{
    zPlayerFall* fall = (zPlayerFall*)manager->GetAction(ezCommonPlayerActions_Fall);
    fall->AddMatchedTransitionsFrom(table, "JumpStart{#}");

    zPlayerDoubleJump* doubleJump = (zPlayerDoubleJump*)manager->GetAction(ezCommonPlayerActions_DoubleJump);
    doubleJump->AddMatchedTransitionsFrom(table, "JumpStart{#}");

    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Land, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Ledge, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Hit, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Launch, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Defeated, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_PoleSwing, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Tightrope, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_BoardLaunch, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_RopeClimb, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_WallClimb, table, GetTransitionString());
}

void zPlayerJump::AddRunningTransitionsFrom(xAnimTable* table, const char* fromStates)
{
    AddActionTransition(table, fromStates, "JumpStart02", anJumpCheck, 1000, 0.15f, 0, 0);
}

U32 zPlayerJump::JumpCheck(xAnimTransition*, xAnimSingle*)
{
    return (player->GetPlayerInput().pressed.jump &&
            ((player->Get_floor_collision() || manager->GetCurrentActionID() == ezCommonPlayerActions_Tightrope) ||
             (player->GetFallingTime() < 0.2f && !player->Get_floor_is_npc()))) &&
           (!player->GetFloorEntity() || player->GetFloorEntity()->baseType != eBaseTypeNPC);
}

void zPlayerJump::Begin()
{
    time = 0.0f;
    y = player->frame->mat.pos.y;
}

void zPlayerJump::Move(xScene* s, F32 dt, xEntFrame* frame)
{
    GetCommonPlayer()->HandleControl(dt);
    time += dt;

    if (time < JUMP_TIME_TOTAL) {
        frame->dpos.y += GetY(time) - frame->mat.pos.y;
        player->Set_gravityDisabled();
    } else {
#if RT_FIRST_PLAYABLE
        F32 fallTime = time - JUMP_TIME_TOTAL;
        if (fallTime > 1.0f) { // FAKEMATCH: invented condition
            fallTime = 1.0f; // FAKEMATCH: dead store
        }
        frame->dpos.y += JUMP_FLOAT * (time - JUMP_TIME_TOTAL) * dt;
#else
        frame->dpos.y += JUMP_FLOAT * dt;
#endif
    }
    GetCommonPlayer()->HandleMovement(s, dt, frame);
    GetCommonPlayer()->DoCollision(dt);
}

F32 zPlayerJump::GetY(F32 t) const
{
    xASSERT_FMT_L(RT_FIRST_PLAYABLE ? 859 : 853, t <= JUMP_TIME_TOTAL, "The Y value generated for this function is only valid for the jump");
    F32 yVal = y + t * JUMP_VELOCITY;
    if (t >= JUMP_TIME_CONST) {
        F32 decelTime = t - JUMP_TIME_CONST;
#if RT_FIRST_PLAYABLE
        yVal -= JUMP_DECEL_F * JUMP_DECEL * xsqr(decelTime);
#else
        yVal -= 0.5f * JUMP_DECEL * xsqr(decelTime);
#endif
    }
    return yVal;
}

F32 zPlayerJump::PredictY(F32 t) const
{
    if (t > JUMP_TIME_TOTAL) {
        F32 fallTime = t - JUMP_TIME_TOTAL;
        return GetY(JUMP_TIME_TOTAL) + 0.5f * globals.sceneCur->gravity * xsqr(fallTime);
    }

    return GetY(t);
}

bool zPlayerJump::CanLand() const
{
    return time > JUMP_TIME_TOTAL;
}

namespace
{
    xTWEAKABLE F32 DOUBLE_JUMP_HEIGHT = 1.5f;
}

#if DEBUG || RELEASE
void zPlayerDoubleJump::AddTweaks()
{
    const char* prefix = "Player|Jump|Double|";
    xAUTOTWEAK_VAR(prefix, DOUBLE_JUMP_HEIGHT, 0.0f, 1000.0f, NULL, NULL, 0, true);
}
#endif

void zPlayerDoubleJump::AddStates(xAnimTable* table)
{
    NewStateMany(table, "DoubleJump01", 2, AnimState_EndTransition, PLAYERANIM_MOVE_AIR, 1.0f, NULL, NULL, 0.0f, NULL, NULL);
}

void zPlayerDoubleJump::AddActionTransitions(xAnimTable* table)
{
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Land, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Ledge, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Hit, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Launch, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Defeated, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_PoleSwing, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Tightrope, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_RopeClimb, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_BoardLaunch, table, GetTransitionString());

    zPlayerFall* fall = (zPlayerFall*)manager->GetAction(ezCommonPlayerActions_Fall);
    fall->AddMatchedTransitionsFrom(table, "DoubleJump{#}");
}

void zPlayerDoubleJump::Begin()
{
    doubleJumped = true;
    player->frame->vel.y = xsqrt(2.0f * DOUBLE_JUMP_HEIGHT * -globals.sceneCur->gravity);
}

void zPlayerDoubleJump::AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags)
{
    AddActionTransition(table, fromStates, "DoubleJump01", anStartCheck, priority, blend, flags, userFlags);
}

void zPlayerDoubleJump::AddMatchedTransitionsFrom(xAnimTable* table, const char* fromStates)
{
    AddActionTransition(table, fromStates, "DoubleJump~", anStartCheck, 1000, 0.15f, 0, 0);
}

U32 zPlayerDoubleJump::StartCheck(xAnimTransition*, xAnimSingle*)
{
    return !doubleJumped && player->GetPlayerInput().pressed.jump;
}

void zPlayerDoubleJump::Reset()
{
    doubleJumped = false;
}

void zPlayerDoubleJump::Timestep(F32)
{
    if (doubleJumped && manager->GetCurrentActionID() != ezCommonPlayerActions_Fall && manager->GetCurrentActionID() != ezCommonPlayerActions_Jump &&
        manager->GetCurrentActionID() != ezCommonPlayerActions_DoubleJump) {
        doubleJumped = false;
    }
}

void zPlayerFall::AddStates(xAnimTable* table)
{
    NewStateMany(table, "Fall01", 2, AnimState_EndTransition, PLAYERANIM_MOVE_AIR, 1.0f, NULL, NULL, 0.0f, NULL, NULL);
    NewStateMany(table, "FallHigh01", 2, AnimState_EndLoop, PLAYERANIM_MOVE_AIR, 1.0f, NULL, NULL, 0.0f, NULL, NULL);
}

void zPlayerFall::AddInternalTransitions(xAnimTable* table)
{
    xAnimTableNewTransition(table, "Fall{#}", "FallHigh@", NULL, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.1f);
}

void zPlayerFall::AddActionTransitions(xAnimTable* table)
{
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Ledge, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Hit, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Launch, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Tightrope, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_RopeClimb, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_PoleSwing, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_FallToDeath, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_BoardLaunch, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_WallClimb, table, GetTransitionString());

    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Land, table, "Fall#");
    zPlayerLand* land = (zPlayerLand*)manager->GetAction(ezCommonPlayerActions_Land);
    land->AddHighTransitionsFrom(table, "FallHigh#");

    zPlayerDoubleJump* doubleJump = (zPlayerDoubleJump*)manager->GetAction(ezCommonPlayerActions_DoubleJump);
    doubleJump->AddMatchedTransitionsFrom(table, "Fall{#}");
}

void zPlayerFall::AddStandardTransitionsFrom(xAnimTable* table, const char* fromStates)
{
    AddTransitionsFrom(table, fromStates, 1000, 0.1f, 0, 0);
}

void zPlayerFall::AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags)
{
    AddActionTransition(table, fromStates, "Fall01", anFallCheck, priority, blend, flags, userFlags);
}

void zPlayerFall::AddRunningTransitionsFrom(xAnimTable* table, const char* fromStates)
{
    AddActionTransition(table, fromStates, "Fall02", anFallCheck, 1000, 0.1f, 0, 0);
}

void zPlayerFall::AddMatchedTransitionsFrom(xAnimTable* table, const char* fromStates)
{
    AddActionTransition(table, fromStates, "Fall~", NULL, 1000, RT_FIRST_PLAYABLE ? 0.5f : 0.0f, AnimTransition_Default, 0);
}

void zPlayerLand::AddStates(xAnimTable* table)
{
    NewState(table, "Land01", AnimState_EndTransition, PLAYERANIM_MOVE_LAND_WALK, 1.0f, NULL, NULL, 0.0f, NULL, anLandBeforeEnter);
    NewState(table, "Land02", AnimState_EndTransition, PLAYERANIM_MOVE_LAND_RUN, 1.0f, NULL, NULL, 0.0f, NULL, anLandBeforeEnter);

    NewState(table, "LandHigh01", AnimState_EndTransition, PLAYERANIM_NO_TURN);
    NewState(table, "LandHigh02", AnimState_EndTransition, PLAYERANIM_NO_TURN);
}

void zPlayerLand::AddInternalTransitions(xAnimTable* table)
{
    xAnimTableNewTransition(table, "LandHigh01", "LandHigh02", NULL, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
}

void zPlayerLand::AddActionTransitions(xAnimTable* table)
{
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Jump, table, "Land01 LandHigh02");
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Dodge, table, "Land01 LandHigh#");

    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Walk, table, "Land01 LandHigh02");
    manager->AddTransitionsTo(ezCommonPlayerActions_Walk, table, "Land02 LandHigh01", 1000, 0.15f, AnimTransition_Default, 0);
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Run, table, "Land01 LandHigh02");
    manager->AddTransitionsTo(ezCommonPlayerActions_Run, table, "Land02 LandHigh01", 1000, 0.15f, AnimTransition_Default, 0);

    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Hit, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Launch, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Defeated, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Punch, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_SwitchLever, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_ActionLaunch, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_UseLookoutPoint, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Chargeboard, table, GetTransitionString());

    manager->AddTransitionsTo(ezCommonPlayerActions_Run, table, "Land# LandHigh02", 1000, 0.15f, AnimTransition_Default, 0);

    zPlayerIdle* idle = (zPlayerIdle*)manager->GetAction(ezCommonPlayerActions_Idle);
    idle->AddRunningLandTransitionsFrom(table, "Land02");

    zPlayerJump* jump = (zPlayerJump*)manager->GetAction(ezCommonPlayerActions_Jump);
    jump->AddRunningTransitionsFrom(table, "Land02");

    zCommonPlayerActionsNormalTransitions(manager, table, "Land# LandHigh02", 1000, 0.0f);

    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Dash, table, GetTransitionString());
}

void zPlayerLand::AddStandardTransitionsFrom(xAnimTable* table, const char* fromStates)
{
    AddTransitionsFrom(table, fromStates, 1000, 0.05f, 0, 0);
}

void zPlayerLand::AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags)
{
    AddActionTransition(table, fromStates, "Land01", anLandWalkCheck, priority, blend, flags, userFlags);
    AddActionTransition(table, fromStates, "Land02", anLandRunCheck, priority, blend, flags, userFlags);
}

void zPlayerLand::AddHighTransitionsFrom(xAnimTable* table, const char* fromStates)
{
    AddActionTransition(table, fromStates, "LandHigh01", anLandCheck, 1000, 0.0f, 0, 0);
}

void zPlayerLand::Begin()
{
    GetCommonPlayer()->EmitDust();
}

U32 zPlayerLand::LandWalkCheck(xAnimTransition* tran, xAnimSingle* anim)
{
    return LandCheck(tran, anim) && GetCommonPlayer()->GetSpeed() < k_ZPLAYER_SPEED_RUN;
}

U32 zPlayerLand::LandRunCheck(xAnimTransition* tran, xAnimSingle* anim)
{
    return LandCheck(tran, anim) && GetCommonPlayer()->GetSpeed() >= k_ZPLAYER_SPEED_RUN;
}

void zPlayerLand::LandBeforeEnter(xAnimPlay*, xAnimState* state)
{
    if (state->MultiFile) {
        if (!landHint)
            landHint = IDTAG('D','F','L','T');

        for (U32 i = 0; i < state->MultiFile->Count; i++) {
            if (state->MultiFile->Files[i].ID == landHint)
                state->Data = state->MultiFile->Files[i].File;
        }
    }

    landHint = 0;
}

void zPlayerLand::Reset()
{
    landHint = 0;
}

void zPlayerTriggered::AddStates(xAnimTable* table)
{
    triggeredAnims[0] = NewState(table, "Triggered01", AnimState_EndTransition, PLAYERANIM_NO_TURN);
    triggeredAnims[1] = NewState(table, "Triggered02", AnimState_EndTransition, PLAYERANIM_NO_TURN);
    triggeredAnims[2] = NewState(table, "Triggered03", AnimState_EndTransition, PLAYERANIM_NO_TURN);
    triggeredAnims[3] = NewState(table, "Triggered04", AnimState_EndTransition, PLAYERANIM_NO_TURN);
}

void zPlayerTriggered::AddActionTransitions(xAnimTable* table)
{
    manager->AddTransitionsTo(ezCommonPlayerActions_Idle, table, "Triggered#", 2000, 0.15f, AnimTransition_Default, 0);
}

void zPlayerTriggered::AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags)
{
    AddActionTransition(table, fromStates, "Triggered01", anTriggeredAnimCheck, priority, blend, flags, userFlags);
    AddActionTransition(table, fromStates, "Triggered02", anTriggeredAnimCheck, priority, blend, flags, userFlags);
    AddActionTransition(table, fromStates, "Triggered03", anTriggeredAnimCheck, priority, blend, flags, userFlags);
    AddActionTransition(table, fromStates, "Triggered04", anTriggeredAnimCheck, priority, blend, flags, userFlags);
}

void zPlayerTriggered::AddStandardTransitionsFrom(xAnimTable* table, const char* fromStates)
{
    AddTransitionsFrom(table, fromStates, 200, 0.15f, 0, 0);
}

U32 zPlayerTriggered::TriggeredAnimCheck(xAnimTransition* tran, xAnimSingle*)
{
    return triggeredAnimIndex < numTriggeredAnims && tran->Dest == triggeredAnims[triggeredAnimIndex];
}

void zPlayerTriggered::End()
{
    F32 parms[4] = { triggeredAnimIndex };
    zEntEvent(triggeredAnimSender, player, eEventTriggeredAnimDone, parms);
    triggeredAnimIndex = numTriggeredAnims;
}

void zPlayerTriggered::Reset()
{
    triggeredAnimIndex = numTriggeredAnims;
}

void zPlayerTriggered::TriggerAnim(S32 index, xBase* sender)
{
    triggeredAnimIndex = index;
    triggeredAnimSender = sender;
}

F32 zPlayerDodge_delay = 0.4f;

namespace
{
    xTWEAKABLE F32 CROUCHCOMBODELAY = 0.4f;
    xTWEAKABLE F32 DODGE_BLUR_ALPHA = 0.2f;
    xTWEAKABLE F32 DODGE_BLUR_LIFE = 0.07f;
    xTWEAKABLE F32 DODGE_BLUR_FADE_IN_TIME = 0.1f;
    xTWEAKABLE F32 DODGE_BLUR_FADE_OUT_TIME = 0.1f;

    void InitializeDodgeAttack(zCombatAttack* attack, U32 stateID, U16 dodgeBone, zCombatAttack::hitCallback hitCB)
    {
        attack->state = stateID;
        attack->attackStart = 0.0f;
        attack->attackEnd = 3.0f;
        attack->attackRadius = 1.0f;
        attack->hitBones[0].bone = dodgeBone;
        attack->source = zHS_DODGE_ROLL_LEVEL1;
        attack->damage = 5;

        attack->hitCB = hitCB;
    }
}

void zPlayerDodge::AddStates(xAnimTable* table)
{
    NewState(table, "DodgeLeft01", AnimState_EndTransition, COMBATANIM_ATTACK | PLAYERANIM_NO_TURN | PLAYERANIM_MOVE_DODGE);
    NewState(table, "DodgeRight01", AnimState_EndTransition, COMBATANIM_ATTACK | PLAYERANIM_NO_TURN | PLAYERANIM_MOVE_DODGE);
    NewState(table, "DodgeBack01", AnimState_EndTransition, COMBATANIM_ATTACK | PLAYERANIM_NO_TURN | PLAYERANIM_MOVE_DODGE);
    NewState(table, "DodgeFront01", AnimState_EndTransition, COMBATANIM_ATTACK | PLAYERANIM_NO_TURN | PLAYERANIM_MOVE_DODGE);
}
void zPlayerDodge::AddActionTransitions(xAnimTable* table)
{
    zCommonPlayerActionsNormalTransitions(manager, table, "Dodge*", 1000, 0.15f);
    AddActionTransition(table, "Dodge*", JUMP_START_DEFAULT_STATE, anDodgeJumpCheck, 1000, 0.1f, 0, 0);
    AddActionTransition(table, "Dodge*", "Walk01", anDodgeWalkCheck, 1000, 0.2f, 0, 0);
    AddActionTransition(table, "Dodge*", "Run01", anDodgeRunCheck, 1000, 0.2f, 0, 0);
    AddActionTransition(table, "Dodge*", "AttackPunch1L01", anDodgePunchCheck, 1000, 0.1f, 0, 0);

    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Launch, table, "Dodge*");
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Defeated, table, "Dodge*");
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Hit, table, "Dodge*");
}

void zPlayerDodge::AddStandardTransitionsFrom(xAnimTable* table, const char* fromStates)
{
    AddTransitionsFrom(table, fromStates, 1100, 0.0f, 0, 0);
}

void zPlayerDodge::AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags)
{
    AddActionTransition(table, fromStates, "DodgeFront01", anDodgeFrontCheck, priority, blend, flags, userFlags);
    AddActionTransition(table, fromStates, "DodgeBack01", anDodgeBackCheck, priority, blend, flags, userFlags);
    AddActionTransition(table, fromStates, "DodgeRight01", anDodgeRightCheck, priority, blend, flags, userFlags);
    AddActionTransition(table, fromStates, "DodgeLeft01", anDodgeLeftCheck, priority, blend, flags, userFlags);
}

void zPlayerDodge::AddAttacks(zCombatAttack* attackStates, U16 dodgeBone, zCombatAttack::hitCallback hitCB)
{
    InitializeDodgeAttack(&attackStates[8], HASH_DodgeFront01, dodgeBone, hitCB);
    InitializeDodgeAttack(&attackStates[9], HASH_DodgeBack01, dodgeBone, hitCB);
    InitializeDodgeAttack(&attackStates[10], HASH_DodgeLeft01, dodgeBone, hitCB);
    InitializeDodgeAttack(&attackStates[11], HASH_DodgeRight01, dodgeBone, hitCB);
}

void zPlayerDodge::Move(xScene* s, F32 dt, xEntFrame* frame)
{
    if (dodgeState == DODGE_EXECUTE) {
        frame->drot.angle = dodgeDRot;
        frame->mode |= k_XENT_SET_DROT;

        dodgeState = DODGE_NONE;
    }
    player->DefaultMove(s, dt, frame);
}

U32 zPlayerDodge::DodgeFrontCheck(xAnimTransition*, xAnimSingle*)
{
    return dodgeState == DODGE_START && dodgeDir == DODGE_FRONT;
}

U32 zPlayerDodge::DodgeLeftCheck(xAnimTransition*, xAnimSingle*)
{
    return dodgeState == DODGE_START && dodgeDir == DODGE_LEFT;
}

U32 zPlayerDodge::DodgeBackCheck(xAnimTransition*, xAnimSingle*)
{
    return dodgeState == DODGE_START && dodgeDir == DODGE_BACK;
}

U32 zPlayerDodge::DodgeRightCheck(xAnimTransition*, xAnimSingle*)
{
    return dodgeState == DODGE_START && dodgeDir == DODGE_RIGHT;
}

void zPlayerDodge::Begin()
{
    dodgeState = DODGE_EXECUTE;
    StartDodgeBlur();
    zCombo_Add(0.0f, eComboType_CrouchRoll);

    xAnimState* astate = player->model->Anim->Single->State;
    xASSERT_L(RT_FIRST_PLAYABLE ? 1307 : 1301, astate);
    dodgeTimer = astate->Data->Duration * player->model->Anim->Single->CurrentSpeed;
    zOneLinerSystemPlay(player, (zOneLinerTypes)4);
}

void zPlayerDodge::End()
{
    StopDodgeBlur();
}

void zPlayerDodge::Timestep(F32)
{
}

void zPlayerDodge::Reset()
{
    dodgeBlurring = false;
}

void zPlayerDodge::StartDodgeBlur()
{
    if (DODGE_BLUR_ALPHA <= 0.0f || DODGE_BLUR_LIFE <= 0.0f)
        return;
    if (!player->mblur_active()) {
        if (!player->mblur_activate(0.0f, 0.0f))
            return;
    }
    dodgeBlurring = true;
    player->mblur_set_lifetime(DODGE_BLUR_LIFE, DODGE_BLUR_FADE_IN_TIME);
    player->mblur_set_alpha(DODGE_BLUR_ALPHA, DODGE_BLUR_FADE_IN_TIME);
}

void zPlayerDodge::StopDodgeBlur()
{
    if (dodgeBlurring && player->mblur_active()) {
        player->mblur_set_lifetime(0.0f, DODGE_BLUR_FADE_OUT_TIME);
        player->mblur_set_alpha(0.0f, DODGE_BLUR_FADE_OUT_TIME);
    }
    dodgeBlurring = false;
}

U32 zPlayerDodge::DodgeJumpCheck(xAnimTransition* tran, xAnimSingle* anim)
{
    if (anim->Time < CROUCHCOMBODELAY)
        return 0;

    zPlayerJump* jump = (zPlayerJump*)manager->GetAction(ezCommonPlayerActions_Jump);
    xASSERT_FMT_L(RT_FIRST_PLAYABLE ? 1424 : 1418, jump, "In order for this transition to exist, there should be a jump");
    return jump->JumpCheck(tran, anim);
}

U32 zPlayerDodge::DodgeWalkCheck(xAnimTransition* tran, xAnimSingle* anim)
{
    if (anim->Time < zPlayerDodge_delay)
        return 0;

    zPlayerWalk* action = (zPlayerWalk*)manager->GetAction(ezCommonPlayerActions_Walk);
    xASSERT_FMT_L(RT_FIRST_PLAYABLE ? 1438 : 1432, action, "In order for this transition to exist, there should be a walk");
    return action->WalkCheck(tran, anim);
}

U32 zPlayerDodge::DodgeRunCheck(xAnimTransition* tran, xAnimSingle* anim)
{
    if (anim->Time < zPlayerDodge_delay)
        return 0;

    zPlayerRun* action = (zPlayerRun*)manager->GetAction(ezCommonPlayerActions_Run);
    xASSERT_FMT_L(RT_FIRST_PLAYABLE ? 1452 : 1446, action, "In order for this transition to exist, there should be a run");
    return action->RunCheck(tran, anim);
}

U32 zPlayerDodge::DodgePunchCheck(xAnimTransition* tran, xAnimSingle* anim)
{
    if (anim->Time < zPlayerDodge_delay)
        return 0;

    zPlayerPunch* action = (zPlayerPunch*)manager->GetAction(ezCommonPlayerActions_Punch);
    xASSERT_FMT_L(RT_FIRST_PLAYABLE ? 1466 : 1460, action, "In order for this transition to exist, there should be a punch");
    return action->PunchButtonCheck(tran, anim);
}

#if DEBUG || RELEASE
void zPlayerDodge::AddTweaks()
{
    const char* prefix = "Player|Dodge|";
    xAUTOTWEAK_VAR(prefix, CROUCHCOMBODELAY, 0.0f, 1000000000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, DODGE_BLUR_ALPHA, 0.0f, 100.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, DODGE_BLUR_LIFE, 0.0f, 100.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, DODGE_BLUR_FADE_IN_TIME, 0.0f, 100.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, DODGE_BLUR_FADE_OUT_TIME, 0.0f, 100.0f, NULL, NULL, 0, true);
    xTWEAK("Player|Dodge|Transition Delay", &zPlayerDodge_delay, 0.0f, 100.0f, NULL, NULL, 0);
}
#endif

void zPlayerLedge::AddStates(xAnimTable* table)
{
    NewState(table, "LedgeGrab01", AnimState_EndTransition, PLAYERANIM_LEDGE);
    NewState(table, "LedgeUp01", AnimState_EndTransition, COMBATANIM_ATTACK | PLAYERANIM_LEDGE | PLAYERANIM_NO_TURN);
    NewState(table, "LedgeLand01", AnimState_EndTransition, PLAYERANIM_NO_TURN);
}

void zPlayerLedge::AddInternalTransitions(xAnimTable* table)
{
    xAnimTableNewTransition(table, "LedgeGrab01", "LedgeUp01", NULL, anLedgeGrabUpCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1001, 0, 0.1f);
    xAnimTableNewTransition(table, "LedgeUp01", "LedgeLand01", NULL, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1001, 0, 0.15f);
}

void zPlayerLedge::AddAttacks(zCombatAttack* attackStates, U16 bone, zCombatAttack::hitCallback hitCB)
{
    attackStates[12].state = HASH_LedgeUp01;
    attackStates[12].attackStart = 0.0f;
    attackStates[12].attackEnd = 3.0f;
    attackStates[12].attackRadius = 1.0f;
    attackStates[12].source = zHS_LEDGE_UP;
    attackStates[12].hitBones[0].bone = bone;
    attackStates[12].damage = 5;

    attackStates[12].hitCB = hitCB;
}

void zPlayerLedge::AddActionTransitions(xAnimTable* table)
{
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Launch, table, "Ledge*");

    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Walk, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Run, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Jump, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Dodge, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Hit, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Defeated, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Punch, table, GetTransitionString());

    zCommonPlayerActionsNormalTransitions(manager, table, GetTransitionString(), 1000, 0.1f);
}

void zPlayerLedge::AddStandardTransitionsFrom(xAnimTable* table, const char* fromStates)
{
    AddTransitionsFrom(table, fromStates, 1000, 0.1f, 0, 0);
}

void zPlayerLedge::AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags)
{
    AddActionTransition(table, fromStates, "LedgeGrab01", anLedgeGrabCheck, priority, blend, flags, userFlags);
}

U32 zPlayerLedge::LedgeGrabCheck(xAnimTransition*, xAnimSingle*)
{
    return GetCommonPlayer()->ledge.state == zCommonPlayer::LedgeState_Grab;
}

void zPlayerLedge::Begin()
{
    player->Clear_collisionOn();
    player->Set_gravityDisabled();
    player->frame->vel.assign(0.0f);

    if (!GetCommonPlayer()->ledge.flags.hasGrabbedLedge)
        zEntEvent(player, eEventFirstLedgeGrab);
}

void zPlayerLedge::End()
{
    GetCommonPlayer()->extraIdleTimer = 0.0f;
    GetCommonPlayer()->ledge.state = zCommonPlayer::LedgeState_None;
    player->Set_collisionOn();
    player->Clear_gravityDisabled();
}

U32 zPlayerLedge::LedgeGrabUpCB(xAnimTransition*, xAnimSingle*)
{
    GetCommonPlayer()->ledge.state = zCommonPlayer::LedgeState_None;
    GetCommonPlayer()->ledge.delay = 1.0f;
    return 0;
}

void zPlayerLedge::Update(F32 dt)
{
    zPlayerAction::Update(dt);
    if (xEntGetAnimFlags(player) & COMBATANIM_ATTACK) {
        if (player->model->Anim->Single->Time / player->model->Anim->Single->State->Data->Duration >= 0.85f) {
            player->Set_collisionOn();
            player->Clear_gravityDisabled();
        }
    }
}

void zPlayerHit::AddStates(xAnimTable* table)
{
    NewState(table, "HitFront01", AnimState_EndTransition, PLAYERANIM_HIT | PLAYERANIM_NO_TURN);
    NewState(table, "HitBack01", AnimState_EndTransition, PLAYERANIM_HIT | PLAYERANIM_NO_TURN);
}
void zPlayerHit::AddInternalTransitions(xAnimTable* table)
{
    xAnimTableNewTransition(table, "HitBack01", "HitFront01", anHitFrontCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "HitFront01", "HitBack01", anHitBackCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
}

void zPlayerHit::AddActionTransitions(xAnimTable* table)
{
    zCommonPlayerActionsNormalTransitions(manager, table, "Hit*", 1000, 0.0f);
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Defeated, table, "Hit*");
}

void zPlayerHit::End()
{
    GetCommonPlayer()->currentHitType = zCommonPlayer::eHitType_None;
    GetCommonPlayer()->ResetInvincibilityTimer();
}

void zPlayerHit::AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags)
{
    AddActionTransition(table, fromStates, "HitFront01", anHitFrontCheck, priority, blend, flags, userFlags);
    AddActionTransition(table, fromStates, "HitBack01", anHitBackCheck, priority, blend, flags, userFlags);
}

U32 zPlayerHit::HitFrontCheck(xAnimTransition*, xAnimSingle*)
{
    return GetCommonPlayer()->currentHitType == zCommonPlayer::eHitType_FrontGround && !player->IsDead();
}

U32 zPlayerHit::HitBackCheck(xAnimTransition*, xAnimSingle*)
{
    return GetCommonPlayer()->currentHitType == zCommonPlayer::eHitType_BackGround && !player->IsDead();
}

void zPlayerLaunch::AddStates(xAnimTable* table)
{
    NewState(table, "LaunchFront01", AnimState_EndLoop, PLAYERANIM_HIT | PLAYERANIM_NO_TURN);
    NewState(table, "LaunchBack01", AnimState_EndLoop, PLAYERANIM_HIT | PLAYERANIM_NO_TURN);
    NewState(table, "LaunchLandFront01", AnimState_EndTransition, PLAYERANIM_HIT | PLAYERANIM_NO_TURN);
    NewState(table, "LaunchLandBack01", AnimState_EndTransition, PLAYERANIM_HIT | PLAYERANIM_NO_TURN);
}

void zPlayerLaunch::AddInternalTransitions(xAnimTable* table)
{
    xAnimTableNewTransition(table, "LaunchBack01", "LaunchFront01", anLaunchFrontCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "LaunchFront01", "LaunchBack01", anLaunchBackCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "LaunchFront01", "LaunchLandFront01", anLandCheck, anHitLandCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
    xAnimTableNewTransition(table, "LaunchBack01", "LaunchLandBack01", anLandCheck, anHitLandCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
}

void zPlayerLaunch::AddActionTransitions(xAnimTable* table)
{
    zCommonPlayerActionsNormalTransitions(manager, table, "LaunchLand*", 1000, 0.0f);

    zPlayerDefeated* defeated = (zPlayerDefeated*)manager->GetAction(ezCommonPlayerActions_Defeated);
    defeated->AddLandFrontTransitionsFrom(table, "LaunchFront01");
    defeated->AddLandBackTransitionsFrom(table, "LaunchBack01");

    manager->AddStandardTransitionsTo(ezCommonPlayerActions_FallToDeath, table, "Launch*");
}

void zPlayerLaunch::End()
{
    xVec3Init(&player->frame->vel, 0.0f, 0.0f, 0.0f);

    GetCommonPlayer()->currentHitType = zCommonPlayer::eHitType_None;
    GetCommonPlayer()->ResetInvincibilityTimer();
}

U32 zPlayerLaunch::HitLandCB(xAnimTransition*, xAnimSingle*)
{
    xVec3Init(&player->frame->vel, 0.0f, 0.0f, 0.0f);
    return 0;
}

void zPlayerLaunch::AddStandardTransitionsFrom(xAnimTable* table, const char* fromStates)
{
    AddTransitionsFrom(table, fromStates, 1100, 0.15f, 0, 0);
}

void zPlayerLaunch::AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags)
{
    AddActionTransition(table, fromStates, "LaunchFront01", anLaunchFrontCheck, priority, blend, flags, userFlags);
    AddActionTransition(table, fromStates, "LaunchBack01", anLaunchBackCheck, priority, blend, flags, userFlags);
}

U32 zPlayerLaunch::LaunchFrontCheck(xAnimTransition*, xAnimSingle*)
{
    return GetCommonPlayer()->currentHitType == zCommonPlayer::eHitType_FrontAir;
}

U32 zPlayerLaunch::LaunchBackCheck(xAnimTransition*, xAnimSingle*)
{
    return GetCommonPlayer()->currentHitType == zCommonPlayer::eHitType_BackAir;
}

#if DEBUG || RELEASE
void zPlayerDefeated::AddTweaks()
{
}
#endif

void zPlayerDefeated::Begin()
{
    zOneLinerSystemPlay(player, (zOneLinerTypes)6);
    player->playStats.timesDefeated++;
    player->Set_defeated(true);
}

void zPlayerDefeated::AddStates(xAnimTable* table)
{
    NewState(table, "DefeatedBeginStand01", AnimState_EndStop, PLAYERANIM_NO_TURN);
    NewState(table, "DefeatedBeginMove01", AnimState_EndStop, PLAYERANIM_NO_TURN);
    NewState(table, "DefeatedBeginLandBack01", AnimState_EndStop, PLAYERANIM_NO_TURN);
    NewState(table, "DefeatedBeginLandFront01", AnimState_EndStop, PLAYERANIM_NO_TURN);
}

U32 zPlayerDefeated::DeathCheck(xAnimTransition*, xAnimSingle*)
{
    return player->IsDead();
}

U32 zPlayerDefeated::LandDeadCheck(xAnimTransition* tran, xAnimSingle* anim)
{
    return LandCheck(tran, anim) && player->IsDead();
}

void zPlayerDefeated::Update(F32 dt)
{
    player->DefaultUpdate(dt);

    xAnimSingle* single = player->model->Anim->Single;
    if (single->Time >= single->State->Data->Duration)
        zSceneBlastDoorReset();
}

void zPlayerDefeated::AddInternalTransitions(xAnimTable*)
{
}

void zPlayerDefeated::End()
{
}

void zPlayerDefeated::AddActionTransitions(xAnimTable*)
{
}

void zPlayerDefeated::AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags)
{
    AddActionTransition(table, fromStates, "DefeatedBeginStand01", anDeathCheck, priority, blend, flags, userFlags);
}

void zPlayerDefeated::AddMovingTransitionsFrom(xAnimTable* table, const char* fromStates)
{
    AddActionTransition(table, fromStates, "DefeatedBeginMove01", anDeathCheck, 1000, 0.0f, 0, 0);
}

void zPlayerDefeated::AddLandFrontTransitionsFrom(xAnimTable* table, const char* fromStates)
{
    AddActionTransition(table, fromStates, "DefeatedBeginLandFront01", anLandDeadCheck, 1001, 0.0f, 0, 0);
}

void zPlayerDefeated::AddLandBackTransitionsFrom(xAnimTable* table, const char* fromStates)
{
    AddActionTransition(table, fromStates, "DefeatedBeginLandBack01", anLandDeadCheck, 1001, 0.0f, 0, 0);
}

namespace
{
    xTWEAKABLE F32 FALL_DISTANCE_LIMIT = 100.0f;
    xTWEAKABLE F32 FALL_TIMER = 0.5f;
}

#if DEBUG || RELEASE
void zPlayerFallToDeath::AddTweaks()
{
    const char* prefix = "Player|Fall To Death|";
    xAUTOTWEAK_VAR(prefix, FALL_DISTANCE_LIMIT, 0.0f, 1000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, FALL_TIMER, 0.0f, 1000.0f, NULL, NULL, 0, true);
}
#endif

void zPlayerFallToDeath::Begin()
{
    player->Damage(zCombatDamageInfo(NULL, player->GetCurrentHitPoints(), zHS_INFINITE_FALL, zHT_GENERAL, xVec3::m_Null, xVec3::m_Null, xVec3::m_Null, k_ZCOMBATDAMAGEINFO_FORCE_DAMAGE | k_ZCOMBATDAMAGEINFO_NO_RUMBLE | k_ZCOMBATDAMAGEINFO_NO_HIT_REACTION));

    zOneLinerSystemPlay(player, (zOneLinerTypes)6);
    player->playStats.timesDefeated++;
    player->Set_defeated(true);
    timer = 0.0f;
}

void zPlayerFallToDeath::AddStates(xAnimTable* table)
{
    NewState(table, "FallToDeathFall01", AnimState_EndLoop, 0);
    NewState(table, "FallToDeathImpact01", AnimState_EndStop, 0);
}

void zPlayerFallToDeath::AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags)
{
    AddActionTransition(table, fromStates, "FallToDeathFall01", anStartCheck, priority, blend, flags, userFlags);
}

void zPlayerFallToDeath::AddInternalTransitions(xAnimTable* table)
{
    xAnimTableNewTransition(table, "FallToDeathFall01", "FallToDeathImpact01", anLandCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
}

U32 zPlayerFallToDeath::StartCheck(xAnimTransition*, xAnimSingle*)
{
    return GetCommonPlayer()->currentHitType == zCommonPlayer::eHitType_InfiniteFall ||
           player->GetFloorPosition()->y - FALL_DISTANCE_LIMIT >= player->frame->mat.pos.y;
}

void zPlayerFallToDeath::Update(F32 dt)
{
    timer += dt;
    if (timer >= FALL_TIMER)
        zSceneBlastDoorReset();
    player->DefaultUpdate(dt);
}

void zPlayerCheat::AddStates(xAnimTable* table)
{
    NewState(table, "Cheat01", AnimState_EndLoop, PLAYERANIM_MOVE_WALK, 1.0f, NULL, NULL, 0.0f, NULL, xAnimDefaultBeforeEnter);
}
void zPlayerCheat::AddActionTransitions(xAnimTable* table)
{
    AddActionTransition(table, "*", "Cheat01", anCheatBeginCheck, 64000, 0.0f, 0, 0);

    AddActionTransition(table, "Cheat01", "Idle01", anCheatEndCheck, 64000, 0.0f, 0, 0);
}

U32 zPlayerCheat::CheatBeginCheck(xAnimTransition*, xAnimSingle*)
{
    return player->IsCheating();
}

U32 zPlayerCheat::CheatEndCheck(xAnimTransition*, xAnimSingle*)
{
    return !player->IsCheating();
}

xTWEAKABLE F32 zPlayerPunchInterruptTime = 0.275f;
xTWEAKABLE bool zPlayerPunchForceFinishingMoves = false;
xTWEAKABLE F32 zPlayerPunchStartLerp = 0.7f;

void zPlayerPunch::AddStates(xAnimTable* table)
{
    NewState(table, "AttackPunch1L01", AnimState_EndTransition, COMBATANIM_ATTACK | PLAYERANIM_MOVE_ATTACK, 1.0f, NULL, NULL, 0.0f, NULL, xAnimDefaultBeforeEnter);
    NewState(table, "AttackPunch2L01", AnimState_EndTransition, COMBATANIM_ATTACK | PLAYERANIM_MOVE_ATTACK, 1.0f, NULL, NULL, 0.0f, NULL, xAnimDefaultBeforeEnter);
    NewState(table, "AttackPunch3L01", AnimState_EndTransition, COMBATANIM_ATTACK | PLAYERANIM_MOVE_ATTACK, 1.0f, NULL, NULL, 0.0f, NULL, xAnimDefaultBeforeEnter);
    NewState(table, "AttackPunch4L01", AnimState_EndTransition, COMBATANIM_ATTACK | PLAYERANIM_MOVE_ATTACK, 1.0f, NULL, NULL, 0.0f, NULL, xAnimDefaultBeforeEnter);
    NewState(table, "AttackPunch1R01", AnimState_EndTransition, COMBATANIM_ATTACK | PLAYERANIM_MOVE_ATTACK, 1.0f, NULL, NULL, 0.0f, NULL, xAnimDefaultBeforeEnter);
    NewState(table, "AttackPunch2R01", AnimState_EndTransition, COMBATANIM_ATTACK | PLAYERANIM_MOVE_ATTACK, 1.0f, NULL, NULL, 0.0f, NULL, xAnimDefaultBeforeEnter);
    NewState(table, "AttackPunch3R01", AnimState_EndTransition, COMBATANIM_ATTACK | PLAYERANIM_MOVE_ATTACK, 1.0f, NULL, NULL, 0.0f, NULL, xAnimDefaultBeforeEnter);
    NewState(table, "AttackPunch4R01", AnimState_EndTransition, COMBATANIM_ATTACK | PLAYERANIM_MOVE_ATTACK, 1.0f, NULL, NULL, 0.0f, NULL, xAnimDefaultBeforeEnter);
}
void zPlayerPunch::AddActionTransitions(xAnimTable* table)
{
    zCommonPlayerActionsNormalTransitions(manager, table, GetTransitionString(), 1000, 0.15f);
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Jump, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Slip, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Hit, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Launch, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Defeated, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Dodge, table, GetTransitionString());
}

void zPlayerPunch::AddInternalTransitions(xAnimTable* table)
{
    xAnimTableNewTransition(table, "AttackPunch1L01", "AttackPunch2R01", anPunchFinishCheck, anPunch2CB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.08f);
    xAnimTableNewTransition(table, "AttackPunch1L01", "AttackPunch1R01", anPunchNoFinishCheck, anPunch1CB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.08f);

    xAnimTableNewTransition(table, "AttackPunch1R01", "AttackPunch2L01", anPunchFinishCheck, anPunch2CB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.08f);
    xAnimTableNewTransition(table, "AttackPunch1R01", "AttackPunch1L01", anPunchNoFinishCheck, anPunch1CB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.08f);

    xAnimTableNewTransition(table, "AttackPunch2L01", "AttackPunch3R01", anPunchFinishCheck, anPunch3CB, 0, 0, 0.0f, 0.0f, 1010, 0, 0.08f);
    xAnimTableNewTransition(table, "AttackPunch2L01", "AttackPunch1R01", anPunchNoFinishCheck, anPunch1CB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.08f);

    xAnimTableNewTransition(table, "AttackPunch2R01", "AttackPunch3L01", anPunchFinishCheck, anPunch3CB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.08f);
    xAnimTableNewTransition(table, "AttackPunch2R01", "AttackPunch1L01", anPunchNoFinishCheck, anPunch1CB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.08f);

    xAnimTableNewTransition(table, "AttackPunch3L01", "AttackPunch4R01", anPunchFinishCheck, anPunch4CB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.08f);
    xAnimTableNewTransition(table, "AttackPunch3L01", "AttackPunch1R01", anPunchNoFinishCheck, anPunch1CB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.08f);

    xAnimTableNewTransition(table, "AttackPunch3R01", "AttackPunch4L01", anPunchFinishCheck, anPunch4CB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.08f);
    xAnimTableNewTransition(table, "AttackPunch3R01", "AttackPunch1L01", anPunchNoFinishCheck, anPunch1CB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.08f);

    xAnimTableNewTransition(table, "AttackPunch4L01", "AttackPunch1R01", anPunchNoFinishCheck, anPunch1CB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.08f);

    xAnimTableNewTransition(table, "AttackPunch4R01", "AttackPunch1L01", anPunchNoFinishCheck, anPunch1CB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.08f);
}

void zPlayerPunch::Begin()
{
    Punch1CB(NULL, NULL);
    GetCommonPlayer()->lastHitNPC = NULL;
}
void zPlayerPunch::End()
{
}

void zPlayerPunch::AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags)
{
    AddActionTransition(table, fromStates, "AttackPunch1L01", anPunchButtonCheck, priority, blend, flags, userFlags);
}

U32 zPlayerPunch::PunchButtonCheck(xAnimTransition*, xAnimSingle*)
{
    return player->GetPlayerInput().pressed.actionMove;
}

U32 zPlayerPunch::PunchNoFinishCheck(xAnimTransition*, xAnimSingle* anim)
{
    if (anim->Time < zPlayerPunchInterruptTime)
        return 0;
    if (GetCommonPlayer()->finishingMove)
        return 0;
    return player->GetPlayerInput().pressed.actionMove;
}

U32 zPlayerPunch::PunchInterruptCheck(xAnimTransition*, xAnimSingle* anim)
{
    return anim->Time >= zPlayerPunchInterruptTime;
}

U32 zPlayerPunch::PunchFinishCheck(xAnimTransition*, xAnimSingle* anim)
{
    if (anim->Time < zPlayerPunchInterruptTime)
        return 0;

    return player->GetPlayerInput().pressed.actionMove && (GetCommonPlayer()->finishingMove || zPlayerPunchForceFinishingMoves);
}

U32 zPlayerPunch::Punch1CB(xAnimTransition*, xAnimSingle*)
{
    GetCommonPlayer()->finishingMove = FALSE;
    zOneLinerSystemPlay(player, (zOneLinerTypes)0);
    return 0;
}
U32 zPlayerPunch::Punch2CB(xAnimTransition*, xAnimSingle*)
{
    GetCommonPlayer()->finishingMove = FALSE;
    zOneLinerSystemPlay(player, (zOneLinerTypes)0);
    return 0;
}
U32 zPlayerPunch::Punch3CB(xAnimTransition*, xAnimSingle*)
{
    GetCommonPlayer()->finishingMove = FALSE;
    zOneLinerSystemPlay(player, (zOneLinerTypes)1);
    return 0;
}
U32 zPlayerPunch::Punch4CB(xAnimTransition*, xAnimSingle*)
{
    GetCommonPlayer()->finishingMove = FALSE;
    zOneLinerSystemPlay(player, (zOneLinerTypes)2);
    return 0;
}

void zPlayerPunch::Update(F32 dt)
{
    F32 lerp = 0.0f;
    switch (GetCommonPlayer()->GetSpeed()) {
    case k_ZPLAYER_SPEED_IDLE:
        lerp = 0.0f;
        break;
    case k_ZPLAYER_SPEED_WALK:
    case k_ZPLAYER_SPEED_RUN:
        lerp = (2.0f - zPlayerPunchStartLerp) * GetCommonPlayer()->walkLerp + zPlayerPunchStartLerp;
        break;
    default:
        xASSERT_L(RT_FIRST_PLAYABLE ? 2077 : 2071, 0);
        break;
    }
    player->model->Anim->Single->BilinearLerp[0] = lerp;
    player->DefaultUpdate(dt);
}

#if DEBUG || RELEASE
void zPlayerPunch::AddTweaks()
{
    xTWEAK("Player|Melee|Punch Delay", &zPlayerPunchInterruptTime, 0.0f, 10.0f, NULL, NULL, 0);
    xTWEAK_BOOL("Player|Melee|Force Finishing Moves", &zPlayerPunchForceFinishingMoves, NULL, NULL, 0);
    xTWEAK("Player|Melee|Start Lerp", &zPlayerPunchStartLerp, 0.1f, 1.0f, NULL, NULL, 0);
}
#endif

void zPlayerInteraction::Begin()
{
    player->TurnControlOn(CONTROL_OWNER_INTERACTION);
}

void zPlayerInteraction::End()
{
    if (GetCommonPlayer()->currAction) {
        zEntEvent(GetCommonPlayer()->currAction, eEventStop);
        GetCommonPlayer()->currAction = NULL;
    }
}

U32 zPlayerInteraction::NotInteractingCheck(xAnimTransition*, xAnimSingle*)
{
    return !GetCommonPlayer()->IsInteractioning();
}

U32 zPlayerInteraction::StartCheck(zInteractionType type)
{
    if (!GetCommonPlayer()->IsInteractioning())
        return 0;
    if (type != GetCommonPlayer()->currAction->GetType())
        return 0;
    return GetCommonPlayer()->autoMoveMode == zCommonPlayer::eAutoMoveOff;
}

#if DEBUG || RELEASE
void zPlayerSwitchLever::AddTweaks()
{
    char prefix[256];
    sprintf(prefix, "Player|%s|SwitchLever|", xSceneID2Name(xglobals->sceneCur, player->id));
    xAUTOTWEAK_VAR(prefix, switchTime, 0.0f, 100.0f, NULL, NULL, 0, true);
}
#endif

void zPlayerSwitchLever::AddStates(xAnimTable* table)
{
    NewState(table, "SwitchLeverOff01", AnimState_EndTransition, PLAYERANIM_NO_MOVE | PLAYERANIM_NO_TURN);
    NewState(table, "SwitchLeverOn01", AnimState_EndTransition, PLAYERANIM_NO_MOVE | PLAYERANIM_NO_TURN);
    NewState(table, "SwitchLeverOnLand01", AnimState_EndTransition, PLAYERANIM_NO_MOVE | PLAYERANIM_NO_TURN);
}

void zPlayerSwitchLever::AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags)
{
    AddActionTransition(table, fromStates, "SwitchLeverOff01", anTurnOffCheck, priority, blend, flags, userFlags);
    AddActionTransition(table, fromStates, "SwitchLeverOn01", anTurnOnCheck, priority, blend, flags, userFlags);
}

void zPlayerSwitchLever::AddInternalTransitions(xAnimTable* table)
{
    xAnimTableNewTransition(table, "SwitchLeverOn01", "SwitchLeverOnLand01", NULL, anLandCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.0f);
}

void zPlayerSwitchLever::AddActionTransitions(xAnimTable* table)
{
    zCommonPlayerActionsNormalTransitions(manager, table, "SwitchLeverOff01 SwitchLeverOnLand01", 1000, 0.15f);

    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Launch, table, "SwitchLever*");
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Hit, table, "SwitchLever*");

    AddActionTransition(table, "SwitchLever*", "Idle01", anNotInteractingCheck, 1000, 0.15f, 0, 0);
}

U32 zPlayerSwitchLever::LandCB(xAnimTransition*, xAnimSingle*)
{
    GetCommonPlayer()->Clear_Invincibility();
    return 0;
}

U32 zPlayerSwitchLever::TurnCheck(zSwitchLeverState state)
{
    if (StartCheck(eInteractionTypeSwitchLever)) {
        zSwitchLever* switchLever = (zSwitchLever*)GetCommonPlayer()->currAction;
        return switchLever->GetState() == state;
    }

    return 0;
}

U32 zPlayerSwitchLever::TurnOnCheck(xAnimTransition*, xAnimSingle*)
{
    return TurnCheck(eSwitchLeverOff);
}

U32 zPlayerSwitchLever::TurnOffCheck(xAnimTransition*, xAnimSingle*)
{
    return TurnCheck(eSwitchLeverOn);
}

void zPlayerSwitchLever::Update(F32 dt)
{
    player->DefaultUpdate(dt);
    if (GetCommonPlayer()->currAction && !started && player->model->Anim->Single->Time >= switchTime) {
        started = true;
        GetCommonPlayer()->Set_Invincibility();
        GetCommonPlayer()->currAction->Ready();
    }
}

void zPlayerSwitchLever::Begin()
{
    zOneLinerSystemPlay(player, (zOneLinerTypes)0xA);
    zPlayerInteraction::Begin();
    started = false;
    xMat4x3Copy((xMat4x3*)player->model->Mat, (xMat4x3*)GetCommonPlayer()->currAction->GetObject()->model->Mat);
}

void zPlayerSwitchLever::End()
{
    zPlayerInteraction::End();
    GetCommonPlayer()->Clear_Invincibility();
}

namespace
{
    xTWEAKABLE F32 FILL_RATE = 1.0f;
    xTWEAKABLE F32 DASH_TIME = 2.0f;
    xTWEAKABLE F32 DASH_THRESHOLD = 0.5f;
    xTWEAKABLE U32 DASH_AUTO = FALSE;
    xTWEAKABLE U32 DASH_USE_FILLRATE = FALSE;
}

#if DEBUG || RELEASE
void zCommonPlayerDash::AddTweaks()
{
    const char* prefix = "Player|Dash|";
    xAUTOTWEAK_VAR(prefix, FILL_RATE, 0.0f, 1000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, DASH_TIME, 0.0f, 1000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, DASH_THRESHOLD, 0.0f, 1.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, DASH_AUTO, 0, 1, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, DASH_USE_FILLRATE, 0, 1, NULL, NULL, 0, true);
}
#endif

void zCommonPlayerDash::AddStates(xAnimTable* table)
{
    NewState(table, "DashStart01", AnimState_EndTransition, PLAYERANIM_LEAN | PLAYERANIM_MOVE_RUN, 1.0f, NULL, NULL, 0.0f, NULL, xAnimDefaultBeforeEnter);
    NewState(table, "DashCycle01", AnimState_EndLoop, PLAYERANIM_LEAN | PLAYERANIM_MOVE_RUN_FAST, 1.0f, NULL, NULL, 0.0f, NULL, xAnimDefaultBeforeEnter);
    NewState(table, "DashEnd01", AnimState_EndTransition, PLAYERANIM_LEAN | PLAYERANIM_MOVE_RUN_FAST, 1.0f, NULL, NULL, 0.0f, NULL, xAnimDefaultBeforeEnter);
}

void zCommonPlayerDash::Reset()
{
    dashAmount = 1.0f;
}

void zCommonPlayerDash::Timestep(F32 dt)
{
    if (DASH_USE_FILLRATE) {
        if (manager->GetCurrentActionID() == GetID()) {
            dashAmount = MAX(dashAmount - dt / DASH_TIME, 0.0f);
        } else {
            dashAmount = MIN(dashAmount + FILL_RATE * dt, 1.0f);
        }
    }
}

void zCommonPlayerDash::AddInternalTransitions(xAnimTable* table)
{
    xAnimTableNewTransition(table, "DashStart01", "DashCycle01", NULL, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "DashCycle01", "DashEnd01", anEndCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
}

void zCommonPlayerDash::AddActionTransitions(xAnimTable* table)
{
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Triggered, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Dodge, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Hit, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Launch, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_SwitchLever, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_ActionLaunch, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Chargeboard, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_WallRun, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_WallClimb, table, GetTransitionString());
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_PushPull, table, GetTransitionString());

    zPlayerJump* jump = (zPlayerJump*)manager->GetAction(ezCommonPlayerActions_Jump);
    jump->AddRunningTransitionsFrom(table, GetTransitionString());

    zPlayerFall* fall = (zPlayerFall*)manager->GetAction(ezCommonPlayerActions_Fall);
    fall->AddRunningTransitionsFrom(table, GetTransitionString());

    zPlayerDefeated* defeated = (zPlayerDefeated*)manager->GetAction(ezCommonPlayerActions_Defeated);
    defeated->AddMovingTransitionsFrom(table, GetTransitionString());

    zCommonPlayerActionsNormalTransitions(manager, table, "DashEnd01", 1000, 0.15f);
}

void zCommonPlayerDash::AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags)
{
    AddActionTransition(table, fromStates, "DashStart01", anStartCheck, priority, blend, flags, userFlags);
}

U32 zCommonPlayerDash::StartCheck(xAnimTransition*, xAnimSingle*)
{
    return player->GetPlayerInput().on.otherMove && dashAmount >= DASH_THRESHOLD;
}

U32 zCommonPlayerDash::EndCheck(xAnimTransition*, xAnimSingle*)
{
    U32 endIt = FALSE;
    if (DASH_USE_FILLRATE)
        endIt = !player->GetPlayerInput().on.otherMove || dashAmount <= 0.0f;
    else
        endIt = !player->GetPlayerInput().on.otherMove;
    return endIt;
}
