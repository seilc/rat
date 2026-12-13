#ifndef ZCOMMONPLAYERACTIONS_H
#define ZCOMMONPLAYERACTIONS_H

#include "zCommonPlayer.h"
#include "zInteraction.h"

// GUESSED NAMES
enum ezCommonPlayerActions
{
    ezCommonPlayerActions_Idle,
    ezCommonPlayerActions_SkidStop,
    ezCommonPlayerActions_Walk,
    ezCommonPlayerActions_Run,
    ezCommonPlayerActions_Slip,
    ezCommonPlayerActions_Jump,
    ezCommonPlayerActions_DoubleJump,
    ezCommonPlayerActions_Fall,
    ezCommonPlayerActions_Land,
    ezCommonPlayerActions_Triggered,
    ezCommonPlayerActions_Dodge,
    ezCommonPlayerActions_Ledge,
    ezCommonPlayerActions_Hit,
    ezCommonPlayerActions_Launch,
    ezCommonPlayerActions_Defeated,
    ezCommonPlayerActions_FallToDeath,
    ezCommonPlayerActions_Punch,
    ezCommonPlayerActions_SwitchLever,
    ezCommonPlayerActions_Tightrope,
    ezCommonPlayerActions_PoleSwing,
    ezCommonPlayerActions_Trampoline,
    ezCommonPlayerActions_BoardLaunch,
    ezCommonPlayerActions_Chargeboard,
    ezCommonPlayerActions_ActionLaunch,
    ezCommonPlayerActions_RopeClimb,
    ezCommonPlayerActions_RopeJump,
    ezCommonPlayerActions_WallRun,
    ezCommonPlayerActions_WallRunJump,
    ezCommonPlayerActions_WallClimb,
    ezCommonPlayerActions_WallClimbJump,
    ezCommonPlayerActions_UseLookoutPoint,
    ezCommonPlayerActions_PushPull,
    ezCommonPlayerActions_Dash,
    ezCommonPlayerActions_WalkStart,
    ezCommonPlayerActions_Cheat
};

class zCommonPlayerAction : public zPlayerAction
{
public:
    zCommonPlayer* GetCommonPlayer() { return (zCommonPlayer*)player; }

    PLAYER_ACTION_DEST_CHECK(zCommonPlayerAction, LandCheck)
    PLAYER_ACTION_DEST_CHECK(zCommonPlayerAction, FallCheck)
    PLAYER_ACTION_DEST_CHECK(zCommonPlayerAction, RunCheck)
    PLAYER_ACTION_DEST_CHECK(zCommonPlayerAction, WalkCheck)
};

class zPlayerIdle : public zCommonPlayerAction
{
public:
    static const char* GetTransitionString() { return "Idle*"; }

    virtual void AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags);
    void AddRunningLandTransitionsFrom(xAnimTable* table, const char* fromStates);
    void AddStartWalkTransitionsFrom(xAnimTable* table, const char* fromStates);
    static void AddTransitionsTo(zPlayerActionManager* manager, xAnimTable* table, const char* state);
    virtual U32 GetID() { return ezCommonPlayerActions_Idle; }
    virtual void AddStates(xAnimTable* table);
    virtual void AddInternalTransitions(xAnimTable* table);
    virtual void AddActionTransitions(xAnimTable* table);
    virtual void Reset();
    virtual void Begin();
    virtual void AddTweaks();

    PLAYER_ACTION_DEST_CHECK(zPlayerIdle, IdleNormalCheck)
    PLAYER_ACTION_DEST_CHECK(zPlayerIdle, IdleEnemyCheck)
    PLAYER_ACTION_DEST_CHECK(zPlayerIdle, InactiveCheck)
    PLAYER_ACTION_CHECK_L(zPlayerIdle, FrontPlayerHitCheck, 108)
    PLAYER_ACTION_CHECK_L(zPlayerIdle, BackPlayerHitCheck, 109)
    PLAYER_ACTION_DEST_CHECK(zPlayerIdle, StartWalkDoneCheck)
    U32 IdleAnyCheck(xAnimTransition* tran, xAnimSingle* anim);
    PLAYER_ACTION_CHECK_L(zPlayerIdle, IdleCB, 112)
    PLAYER_ACTION_CHECK_L(zPlayerIdle, InactiveIdleCB, 113)

    PLAYER_ACTION_BEFORE(zPlayerIdle, IdleBeforeHandler12)
    PLAYER_ACTION_BEFORE(zPlayerIdle, IdleBeforeHandler3)
    PLAYER_ACTION_BEFORE(zPlayerIdle, IdleBeforeHandler4)
    void IdleBeforeHandler(xAnimPlay* play, xAnimState* state, xAnimFile** extras, U32 extraCount);
};

class zPlayerSkidStop : public zCommonPlayerAction
{
public:
    static const char* GetTransitionString() { return "SkidStop#"; }

    virtual void AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags);
    virtual U32 GetID() { return ezCommonPlayerActions_SkidStop; }
    virtual void AddStates(xAnimTable* table);
    virtual void AddActionTransitions(xAnimTable* table);
    virtual void Begin();

    PLAYER_ACTION_DEST_CHECK(zPlayerSkidStop, IdleNormalStopCheck)
    PLAYER_ACTION_DEST_CHECK(zPlayerSkidStop, IdleEnemyStopCheck)
};

class zPlayerWalk : public zCommonPlayerAction
{
public:
    static const char* GetTransitionString() { return "Walk#"; }

    virtual void AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags);
    void AddRunTransitionsFrom(xAnimTable* table, const char* fromStates);
    virtual U32 GetID() { return ezCommonPlayerActions_Walk; }
    virtual void AddStates(xAnimTable* table);
    virtual void AddActionTransitions(xAnimTable* table);
};

class zPlayerWalkStart : public zCommonPlayerAction
{
public:
    static const char* GetTransitionString() { return "StartWalk#"; }

    virtual void AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags);
    void AddRunTransitionsFrom(xAnimTable* table, const char* fromStates); // UNUSED
    virtual U32 GetID() { return ezCommonPlayerActions_WalkStart; }
    virtual void AddStates(xAnimTable* table);
    virtual void AddActionTransitions(xAnimTable* table);
    virtual void Update(F32 dt);
};

class zPlayerRun : public zCommonPlayerAction
{
public:
    static const char* GetTransitionString() { return "Run*"; }

    virtual void AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags);
    void AddWalkTransitionsFrom(xAnimTable* table, const char* fromStates);
    virtual U32 GetID() { return ezCommonPlayerActions_Run; }
    virtual void AddStates(xAnimTable* table);
    virtual void AddInternalTransitions(xAnimTable* table);
    virtual void AddActionTransitions(xAnimTable* table);
    virtual void Update(F32 dt);
    virtual void Begin();
#if DEBUG || RELEASE
    virtual void AddTweaks();
#endif

    PLAYER_ACTION_CHECK_L(zPlayerRun, FastRunCheck, 182)
    PLAYER_ACTION_CHECK_L(zPlayerRun, SlowRunCheck, 183)

protected:
    F32 runTimer;
};

class zPlayerSlip : public zCommonPlayerAction
{
public:
    static const char* GetTransitionString() { return "Slip#"; }

    virtual void AddStandardTransitionsFrom(xAnimTable* table, const char* fromStates);
    virtual void AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags);
    virtual U32 GetID() { return ezCommonPlayerActions_Slip; }
    virtual void AddStates(xAnimTable* table);
    virtual void AddActionTransitions(xAnimTable* table);

    PLAYER_ACTION_DEST_CHECK(zPlayerSlip, SlipCheck)
};

class zPlayerJump : public zCommonPlayerAction
{
public:
    static const char* GetTransitionString() { return "Jump*"; }

    virtual U32 GetID() { return ezCommonPlayerActions_Jump; }
    virtual void AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags);
    void AddRunningTransitionsFrom(xAnimTable* table, const char* fromStates);
    void AddDodgingTransitionsFrom(xAnimTable* table, const char* fromStates); // UNUSED
    virtual void AddStates(xAnimTable* table);
    virtual void AddActionTransitions(xAnimTable* table);
    virtual void Move(xScene* s, F32 dt, xEntFrame* frame);
    virtual void Begin();
#if DEBUG || RELEASE
    virtual void AddTweaks();
#endif

    F32 GetY(F32 t) const;
    F32 PredictY(F32 t) const;
    bool CanLand() const;

    PLAYER_ACTION_DEST_CHECK(zPlayerJump, JumpCheck)

protected:
    F32 time;
    F32 y;
};

class zPlayerDoubleJump : public zPlayerAction
{
public:
    static const char* GetTransitionString() { return "DoubleJump*"; }

    virtual U32 GetID() { return ezCommonPlayerActions_DoubleJump; }
    virtual void AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags);
    void AddMatchedTransitionsFrom(xAnimTable* table, const char* fromStates);
    virtual void AddStates(xAnimTable* table);
    virtual void AddActionTransitions(xAnimTable* table);
    virtual void Reset();
    virtual void Begin();
    virtual void Timestep(F32 dt);
#if DEBUG || RELEASE
    virtual void AddTweaks();
#endif

    PLAYER_ACTION_DEST_CHECK(zPlayerDoubleJump, StartCheck)

protected:
    bool doubleJumped;
};

class zPlayerFall : public zCommonPlayerAction
{
public:
    static const char* GetTransitionString() { return "Fall*"; }

    virtual void AddStandardTransitionsFrom(xAnimTable* table, const char* fromStates);
    virtual void AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags);
    void AddRunningTransitionsFrom(xAnimTable* table, const char* fromStates);
    void AddMatchedTransitionsFrom(xAnimTable* table, const char* fromStates);
    virtual U32 GetID() { return ezCommonPlayerActions_Fall; }
    virtual void AddStates(xAnimTable* table);
    virtual void AddInternalTransitions(xAnimTable* table);
    virtual void AddActionTransitions(xAnimTable* table);
};

class zPlayerLand : public zCommonPlayerAction
{
public:
    virtual U32 GetID() { return ezCommonPlayerActions_Land; }
    static const char* GetTransitionString() { return "Land*"; }

    PLAYER_ACTION_DEST_CHECK(zPlayerLand, LandWalkCheck)
    PLAYER_ACTION_DEST_CHECK(zPlayerLand, LandRunCheck)

    PLAYER_ACTION_BEFORE(zPlayerLand, LandBeforeEnter)

    virtual void AddStandardTransitionsFrom(xAnimTable* table, const char* fromStates);
    virtual void AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags);
    void AddHighTransitionsFrom(xAnimTable* table, const char* fromStates);
    virtual void AddStates(xAnimTable* table);
    virtual void AddInternalTransitions(xAnimTable* table);
    virtual void AddActionTransitions(xAnimTable* table);
    virtual void Reset();
    virtual void Begin();

protected:
    U32 landHint;
};

class zPlayerTriggered : public zPlayerAction
{
public:
    virtual void AddStandardTransitionsFrom(xAnimTable* table, const char* fromStates);
    virtual void AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags);
    virtual U32 GetID() { return ezCommonPlayerActions_Triggered; }
    virtual void AddStates(xAnimTable* table);
    virtual void AddActionTransitions(xAnimTable* table);
    virtual void Reset();
    virtual void End();

    PLAYER_ACTION_DEST_CHECK(zPlayerTriggered, TriggeredAnimCheck)

    void TriggerAnim(S32 index, xBase* sender);

    static const S32 numTriggeredAnims = 4;

protected:
    xAnimState* triggeredAnims[numTriggeredAnims];
    xBase* triggeredAnimSender;
    S32 triggeredAnimIndex;
};

class zPlayerDodge : public zPlayerAction
{
public:
    enum DodgeState
    {
        DODGE_NONE,
        DODGE_START,
        DODGE_EXECUTE
    };

    enum DodgeDir
    {
        DODGE_FRONT,
        DODGE_LEFT,
        DODGE_BACK,
        DODGE_RIGHT
    };

    virtual void AddStandardTransitionsFrom(xAnimTable* table, const char* fromStates);
    virtual void AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags);
    virtual U32 GetID() { return ezCommonPlayerActions_Dodge; }
    virtual void AddStates(xAnimTable* table);
    virtual void AddActionTransitions(xAnimTable* table);
    virtual void Reset();
    virtual void Move(xScene* s, F32 dt, xEntFrame* frame);
    virtual void Begin();
    virtual void End();
    virtual void Timestep(F32 dt);
#if DEBUG || RELEASE
    virtual void AddTweaks();
#endif

    void AddAttacks(zCombatAttack* attackStates, U16 dodgeBone, zCombatAttack::hitCallback hitCB);
    void StartDodgeBlur();
    void StopDodgeBlur();

    PLAYER_ACTION_DEST_CHECK(zPlayerDodge, DodgeFrontCheck)
    PLAYER_ACTION_DEST_CHECK(zPlayerDodge, DodgeLeftCheck)
    PLAYER_ACTION_DEST_CHECK(zPlayerDodge, DodgeBackCheck)
    PLAYER_ACTION_DEST_CHECK(zPlayerDodge, DodgeRightCheck)

    PLAYER_ACTION_STATE_CHECK(zPlayerDodge, DodgeJumpCheck)
    PLAYER_ACTION_STATE_CHECK(zPlayerDodge, DodgeWalkCheck)
    PLAYER_ACTION_STATE_CHECK(zPlayerDodge, DodgeRunCheck)
    PLAYER_ACTION_STATE_CHECK(zPlayerDodge, DodgePunchCheck)

protected:
    DodgeState dodgeState;
    DodgeDir dodgeDir;
    F32 dodgeDRot;
    bool dodgeBlurring;
    F32 dodgeRollVelocity;
    F32 dodgeRunVelocity;
    F32 dodgeTimer;
};

class zPlayerLedge : public zCommonPlayerAction
{
public:
    static const char* GetTransitionString() { return "LedgeLand01"; }

    virtual void AddStandardTransitionsFrom(xAnimTable* table, const char* fromStates);
    virtual void AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags);
    virtual U32 GetID() { return ezCommonPlayerActions_Ledge; }
    virtual void AddStates(xAnimTable* table);
    virtual void AddInternalTransitions(xAnimTable* table);
    virtual void AddActionTransitions(xAnimTable* table);
    virtual void Update(F32 dt);
    virtual void Begin();
    virtual void End();

    PLAYER_ACTION_DEST_CHECK(zPlayerLedge, LedgeGrabCheck)
    PLAYER_ACTION_CHECK_L(zPlayerLedge, LedgeGrabUpCB, 387)

    void AddAttacks(zCombatAttack* attackStates, U16 bone, zCombatAttack::hitCallback hitCB);
};

class zPlayerHit : public zCommonPlayerAction
{
public:
    virtual void AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags);
    virtual U32 GetID() { return ezCommonPlayerActions_Hit; }

    PLAYER_ACTION_DEST_CHECK(zPlayerHit, HitFrontCheck)
    PLAYER_ACTION_DEST_CHECK(zPlayerHit, HitBackCheck)

    virtual void AddStates(xAnimTable* table);
    virtual void AddInternalTransitions(xAnimTable* table);
    virtual void AddActionTransitions(xAnimTable* table);
    virtual void End();
};

class zPlayerLaunch : public zCommonPlayerAction
{
public:
    virtual void AddStandardTransitionsFrom(xAnimTable* table, const char* fromStates);
    virtual void AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags);
    virtual U32 GetID() { return ezCommonPlayerActions_Launch; }

    PLAYER_ACTION_DEST_CHECK(zPlayerLaunch, LaunchFrontCheck)
    PLAYER_ACTION_DEST_CHECK(zPlayerLaunch, LaunchBackCheck)
    PLAYER_ACTION_CHECK_L(zPlayerLaunch, HitLandCB, 417)

    virtual void AddStates(xAnimTable* table);
    virtual void AddInternalTransitions(xAnimTable* table);
    virtual void AddActionTransitions(xAnimTable* table);
    virtual void End();
};

class zPlayerDefeated : public zCommonPlayerAction
{
public:
    virtual void AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags);
    void AddMovingTransitionsFrom(xAnimTable* table, const char* fromStates);
    void AddLandFrontTransitionsFrom(xAnimTable* table, const char* fromStates);
    void AddLandBackTransitionsFrom(xAnimTable* table, const char* fromStates);
    virtual U32 GetID() { return ezCommonPlayerActions_Defeated; }
    virtual void AddStates(xAnimTable* table);
    virtual void AddInternalTransitions(xAnimTable* table);
    virtual void AddActionTransitions(xAnimTable* table);
    virtual void Update(F32 dt);
    virtual void Begin();
    virtual void End();
#if DEBUG || RELEASE
    virtual void AddTweaks();
#endif

    PLAYER_ACTION_DEST_CHECK(zPlayerDefeated, DeathCheck)
    PLAYER_ACTION_DEST_CHECK(zPlayerDefeated, LandDeadCheck)
};

class zPlayerFallToDeath : public zCommonPlayerAction
{
public:
    virtual void AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags);
    virtual U32 GetID() { return ezCommonPlayerActions_FallToDeath; }
    virtual void AddStates(xAnimTable* table);
    virtual void AddInternalTransitions(xAnimTable* table);
    virtual void AddActionTransitions(xAnimTable*) {}
    virtual void Update(F32 dt);
    virtual void Begin();
#if DEBUG || RELEASE
    virtual void AddTweaks();
#endif

    PLAYER_ACTION_DEST_CHECK(zPlayerFallToDeath, StartCheck)

protected:
    F32 timer;
};

class zPlayerCheat : public zPlayerAction
{
public:
    virtual U32 GetID() { return ezCommonPlayerActions_Cheat; }
    virtual void AddStates(xAnimTable* table);
    virtual void AddActionTransitions(xAnimTable* table);
    virtual void AddTransitionsFrom(xAnimTable*, const char*, U16, F32, U32, U32) {}

    PLAYER_ACTION_DEST_CHECK(zPlayerCheat, CheatBeginCheck)

    PLAYER_ACTION_STATE_CHECK(zPlayerCheat, CheatEndCheck)
};

class zPlayerPunch : public zCommonPlayerAction
{
public:
    static const char* GetTransitionString() { return "AttackPunch*"; }
    virtual U32 GetID() { return ezCommonPlayerActions_Punch; }

    virtual void AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags);
    virtual void AddStates(xAnimTable* table);
    virtual void AddInternalTransitions(xAnimTable* table);
    virtual void AddActionTransitions(xAnimTable* table);
    virtual void Update(F32 dt);
    virtual void Begin();
    virtual void End();
#if DEBUG || RELEASE
    virtual void AddTweaks();
#endif
    virtual void SetUpgradeLevel(zCombatAttack*, zCommonPlayerUpgradeLevel) {}

    U32 PunchInterruptCheck(xAnimTransition* tran, xAnimSingle* anim);

    PLAYER_ACTION_CHECK_L(zPlayerPunch, Punch1CB, 507)
    PLAYER_ACTION_CHECK_L(zPlayerPunch, Punch2CB, 508)
    PLAYER_ACTION_CHECK_L(zPlayerPunch, Punch3CB, 509)
    PLAYER_ACTION_CHECK_L(zPlayerPunch, Punch4CB, 510)

    PLAYER_ACTION_DEST_CHECK(zPlayerPunch, PunchButtonCheck)
    PLAYER_ACTION_DEST_CHECK(zPlayerPunch, PunchNoFinishCheck)
    PLAYER_ACTION_DEST_CHECK(zPlayerPunch, PunchFinishCheck)
};

class zPlayerInteraction : public zCommonPlayerAction
{
public:
    virtual void Begin();
    virtual void End();

    PLAYER_ACTION_STATE_CHECK(zPlayerInteraction, NotInteractingCheck)
    U32 StartCheck(zInteractionType type);
};

class zPlayerSwitchLever : public zPlayerInteraction
{
public:
    zPlayerSwitchLever(F32 switchTime) : switchTime(switchTime) {}

    virtual void AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags);
    virtual U32 GetID() { return ezCommonPlayerActions_SwitchLever; }
    virtual void AddStates(xAnimTable* table);
    virtual void AddInternalTransitions(xAnimTable* table);
    virtual void AddActionTransitions(xAnimTable* table);
    virtual void Update(F32 dt);
    virtual void Begin();
    virtual void End();
#if DEBUG || RELEASE
    virtual void AddTweaks();
#endif

    PLAYER_ACTION_CHECK_L(zPlayerSwitchLever, LandCB, 550)
    U32 TurnCheck(zSwitchLeverState state);
    PLAYER_ACTION_DEST_CHECK(zPlayerSwitchLever, TurnOffCheck)
    PLAYER_ACTION_DEST_CHECK(zPlayerSwitchLever, TurnOnCheck)

protected:
    F32 switchTime;
    bool started;
};

class zCommonPlayerDash : public zCommonPlayerAction
{
public:
    static const char* GetTransitionString() { return "Dash*"; }

    virtual void AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags);
    virtual U32 GetID() { return ezCommonPlayerActions_Dash; }
    virtual void AddStates(xAnimTable* table);
    virtual void AddInternalTransitions(xAnimTable* table);
    virtual void AddActionTransitions(xAnimTable* table);
    virtual void Reset();
    virtual void Timestep(F32 dt);
#if DEBUG || RELEASE
    virtual void AddTweaks();
#endif

    PLAYER_ACTION_DEST_CHECK(zCommonPlayerDash, StartCheck)
    PLAYER_ACTION_CHECK_L(zCommonPlayerDash, EndCheck, 575)

protected:
    F32 dashAmount;
};

extern F32 zPlayerDodge_delay;

void zCommonPlayerActionsNormalTransitions(zPlayerActionManager* manager, xAnimTable* table, const char* fromState, U16 priority, F32 blend, U32 flags = 0, U32 userFlags = 0);
void zCommonPlayerActionsAirTransitions(zPlayerActionManager* manager, xAnimTable* table, const char* transitionString);

#endif
