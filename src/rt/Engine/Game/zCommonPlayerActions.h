#ifndef ZCOMMONPLAYERACTIONS_H
#define ZCOMMONPLAYERACTIONS_H

#include "zCommonPlayer.h"
#include "zInteraction.h"

class zCommonPlayerAction : public zPlayerAction
{
public:
    zCommonPlayer* GetCommonPlayer() { return (zCommonPlayer*)player; }

    PLAYER_ACTION_DEST_CHECK(zCommonPlayerAction, LandCheck)
};

class zPlayerInteraction : public zCommonPlayerAction
{
public:
    virtual void Begin();
    virtual void End();

    U32 NotInteractingCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 StartCheck(zInteractionType type);
};

class zPlayerIdle : public zCommonPlayerAction
{
public:
    virtual void AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags);
    virtual U32 GetID() { return 0x0; }
    virtual void AddStates(xAnimTable* table);
    virtual void AddInternalTransitions(xAnimTable* table);
    virtual void AddActionTransitions(xAnimTable* table);
    virtual void Reset();
    virtual void Begin();
#if DEBUG || RELEASE
    virtual void AddTweaks();
#endif
};

class zPlayerSkidStop : public zCommonPlayerAction
{
public:
    virtual void AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags);
    virtual U32 GetID() { return 0x1; }
    virtual void AddStates(xAnimTable* table);
    virtual void AddActionTransitions(xAnimTable* table);
    virtual void Begin();
};

class zPlayerWalkStart : public zCommonPlayerAction
{
public:
    virtual void AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags);
    virtual U32 GetID() { return 0x21; }
    virtual void AddStates(xAnimTable* table);
    virtual void AddActionTransitions(xAnimTable* table);
    virtual void Update(F32 dt);
};

class zPlayerWalk : public zCommonPlayerAction
{
public:
    virtual void AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags);
    virtual U32 GetID() { return 0x2; }
    virtual void AddStates(xAnimTable* table);
    virtual void AddActionTransitions(xAnimTable* table);
};

class zPlayerRun : public zCommonPlayerAction
{
public:
    virtual void AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags);
    virtual U32 GetID() { return 0x3; }
    virtual void AddStates(xAnimTable* table);
    virtual void AddInternalTransitions(xAnimTable* table);
    virtual void AddActionTransitions(xAnimTable* table);
    virtual void Update(F32 dt);
    virtual void Begin();
#if DEBUG || RELEASE
    virtual void AddTweaks();
#endif

protected:
    F32 runTimer;
};

class zPlayerSlip : public zCommonPlayerAction
{
public:
    virtual void AddStandardTransitionsFrom(xAnimTable* table, const char* fromStates);
    virtual void AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags);
    virtual U32 GetID() { return 0x4; }
    virtual void AddStates(xAnimTable* table);
    virtual void AddActionTransitions(xAnimTable* table);
};

class zPlayerJump : public zCommonPlayerAction
{
public:
    virtual void AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags);
    virtual U32 GetID() { return 0x5; }
    virtual void AddStates(xAnimTable* table);
    virtual void AddActionTransitions(xAnimTable* table);
    virtual void Move(xScene* s, F32 dt, xEntFrame* frame);
    virtual void Begin();
#if DEBUG || RELEASE
    virtual void AddTweaks();
#endif

protected:
    F32 time;
    F32 y;
};

class zPlayerDoubleJump : public zPlayerAction
{
public:
    virtual void AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags);
    virtual U32 GetID() { return 0x6; }
    virtual void AddStates(xAnimTable* table);
    virtual void AddActionTransitions(xAnimTable* table);
    virtual void Reset();
    virtual void Begin();
    virtual void Timestep(F32 dt);
#if DEBUG || RELEASE
    virtual void AddTweaks();
#endif

protected:
    bool doubleJumped;
};

class zPlayerFall : public zCommonPlayerAction
{
public:
    virtual void AddStandardTransitionsFrom(xAnimTable* table, const char* fromStates);
    virtual void AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags);
    virtual U32 GetID() { return 0x7; }
    virtual void AddStates(xAnimTable* table);
    virtual void AddInternalTransitions(xAnimTable* table);
    virtual void AddActionTransitions(xAnimTable* table);
};

class zPlayerLand : public zCommonPlayerAction
{
public:
    virtual void AddStandardTransitionsFrom(xAnimTable* table, const char* fromStates);
    virtual void AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags);
    virtual U32 GetID() { return 0x8; }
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
    virtual U32 GetID() { return 0x9; }
    virtual void AddStates(xAnimTable* table);
    virtual void AddActionTransitions(xAnimTable* table);
    virtual void Reset();
    virtual void End();

    static S32 numTriggeredAnims;

protected:
    xAnimState* triggeredAnims[4];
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
    virtual U32 GetID() { return 0xA; }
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
    virtual void AddStandardTransitionsFrom(xAnimTable* table, const char* fromStates);
    virtual void AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags);
    virtual U32 GetID() { return 0xB; }
    virtual void AddStates(xAnimTable* table);
    virtual void AddInternalTransitions(xAnimTable* table);
    virtual void AddActionTransitions(xAnimTable* table);
    virtual void Update(F32 dt);
    virtual void Begin();
    virtual void End();

    void AddAttacks(zCombatAttack* attackStates, U16 bone, zCombatAttack::hitCallback hitCB);
};

class zPlayerHit : public zCommonPlayerAction
{
public:
    virtual void AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags);
    virtual U32 GetID() { return 0xC; }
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
    virtual U32 GetID() { return 0xD; }
    virtual void AddStates(xAnimTable* table);
    virtual void AddInternalTransitions(xAnimTable* table);
    virtual void AddActionTransitions(xAnimTable* table);
    virtual void End();
};

class zPlayerDefeated : public zCommonPlayerAction
{
public:
    virtual void AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags);
    virtual U32 GetID() { return 0xE; }
    virtual void AddStates(xAnimTable* table);
    virtual void AddInternalTransitions(xAnimTable* table);
    virtual void AddActionTransitions(xAnimTable* table);
    virtual void Update(F32 dt);
    virtual void Begin();
    virtual void End();
#if DEBUG || RELEASE
    virtual void AddTweaks();
#endif
};

class zPlayerFallToDeath : public zCommonPlayerAction
{
public:
    virtual void AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags);
    virtual U32 GetID() { return 0xF; }
    virtual void AddStates(xAnimTable* table);
    virtual void AddInternalTransitions(xAnimTable* table);
    virtual void AddActionTransitions(xAnimTable*) {}
    virtual void Update(F32 dt);
    virtual void Begin();
#if DEBUG || RELEASE
    virtual void AddTweaks();
#endif

protected:
    F32 timer;
};

class zPlayerCheat : public zPlayerAction
{
public:
    virtual void AddTransitionsFrom(xAnimTable*, const char*, U16, F32, U32, U32) {}
    virtual U32 GetID() { return 0x22; }
    virtual void AddStates(xAnimTable* table);
    virtual void AddActionTransitions(xAnimTable* table);
};

class zPlayerPunch : public zCommonPlayerAction
{
public:
    virtual void AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags);
    virtual U32 GetID() { return 0x10; }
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
};

class zPlayerSwitchLever : public zPlayerInteraction
{
public:
    zPlayerSwitchLever(F32 switchTime) : switchTime(switchTime) {}

    virtual void AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags);
    virtual U32 GetID() { return 0x11; }
    virtual void AddStates(xAnimTable* table);
    virtual void AddInternalTransitions(xAnimTable* table);
    virtual void AddActionTransitions(xAnimTable* table);
    virtual void Update(F32 dt);
    virtual void Begin();
    virtual void End();
#if DEBUG || RELEASE
    virtual void AddTweaks();
#endif

protected:
    F32 switchTime;
    bool started;
};

class zCommonPlayerDash : public zCommonPlayerAction
{
public:
    virtual void AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags);
    virtual U32 GetID() { return 0x20; }
    virtual void AddStates(xAnimTable* table);
    virtual void AddInternalTransitions(xAnimTable* table);
    virtual void AddActionTransitions(xAnimTable* table);
    virtual void Reset();
    virtual void Timestep(F32 dt);
#if DEBUG || RELEASE
    virtual void AddTweaks();
#endif

protected:
    F32 dashAmount;
};

void zCommonPlayerActionsNormalTransitions(zPlayerActionManager* manager, xAnimTable* table, const char* fromState, U16 priority, F32 blend, U32 flags = 0, U32 userFlags = 0);
void zCommonPlayerActionsAirTransitions(zPlayerActionManager* manager, xAnimTable* table, const char* transitionString);

#endif
