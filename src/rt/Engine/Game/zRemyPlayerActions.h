#ifndef ZREMYPLAYERACTIONS_H
#define ZREMYPLAYERACTIONS_H

#include "zCommonPlayerActions.h"

enum ezRemyPlayerActions // GUESSED NAME
{
    ezRemyPlayerActions_Carry = 0x23,
    // GUESSED NAMES
    ezRemyPlayerActions_GrabWhif,
    ezRemyPlayerActions_UseGeneric,
    ezRemyPlayerActions_UseAttract,
    ezRemyPlayerActions_UseRepel,
    ezRemyPlayerActions_UseSwipe,
    ezRemyPlayerActions_UseHide,
    ezRemyPlayerActions_UseGlide,
    ezRemyPlayerActions_UseRoll,
    ezRemyPlayerActions_Count
};

class zBallForces
{
public:
    void Update(xMat4x3* directionMat, F32 xInput, F32 zInput, F32 dt);
    void Apply(xEntFrame* frame, F32 dt);
    void Reset(); // UNUSED
    void SetCollisionVec(xVec3 col); // UNUSED
    void SetVelocity(xVec3 v) { velocity = v; }

protected:
    xVec3 velocity;
    xVec3 stickVec;
    xVec3 turboVec;
    xVec3 collisionVec;
    zPlayer* ourPlayer;
};

// xAnimState::UserFlags
#define PLAYERANIM_CARRY_DROP 0x4000 // GUESSED NAME

class zRemyPlayerCarry : public zCommonPlayerAction
{
public:
    virtual void AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags);
    virtual U32 GetID() { return ezRemyPlayerActions_Carry; }
    virtual void AddStates(xAnimTable* table);
    virtual void AddInternalTransitions(xAnimTable* table);
    virtual void AddActionTransitions(xAnimTable* table);
    virtual void Reset();
    virtual void Move(xScene* s, F32 dt, xEntFrame* frame);
    virtual void Setup();
    virtual void Begin();
    virtual void End();
#if DEBUG || RELEASE
    virtual void AddTweaks();
#endif

    bool Carrying() { return GetCommonPlayer()->carry.grabbed != NULL; }
    void BreakGrab() { GetCommonPlayer()->carry.grabbed = NULL; }
    void AddUseTransitionsFrom(xAnimTable* table, const char* fromStates);
    void AddUseEndTransitionsFrom(xAnimTable* table, const char* fromStates);
    void AddGlideTransitionsFrom(xAnimTable* table, const char* fromStates);
    void AddWhifTransitionsFrom(xAnimTable* table, const char* fromStates);
    void AddPunchTransitionsFrom(xAnimTable* table, const char* fromStates);
    void GetCarryBound(xSphere* sphere);
    bool GrabbedObjectKilled();
    bool ExtraCarrySphere();
    U32 GetAnimCode();
    void UpdateCarryAnimCode();
    void TryGrab();
    U32 CarriedObjectDestroyed(xAnimTransition*, xAnimSingle*); // UNUSED
    void DoDestroyGrab(); // UNUSED

    PLAYER_ACTION_BEFORE(zRemyPlayerCarry, GrabCarryBeforeEnter)

    PLAYER_ACTION_DEST_CHECK(zRemyPlayerCarry, GrabCheck)
    PLAYER_ACTION_DEST_CHECK(zRemyPlayerCarry, WhifCheck)
    PLAYER_ACTION_DEST_CHECK(zRemyPlayerCarry, AnyMoveCheck)
    PLAYER_ACTION_DEST_CHECK(zRemyPlayerCarry, NotUsingCheck)
    PLAYER_ACTION_DEST_CHECK(zRemyPlayerCarry, AnyMoveNotUsingCheck)
    PLAYER_ACTION_DEST_CHECK(zRemyPlayerCarry, AnyMoveLandingCheck)
    PLAYER_ACTION_DEST_CHECK(zRemyPlayerCarry, LandingCheck)

    PLAYER_ACTION_CHECK_L(zRemyPlayerCarry, AnyStopCheck, 145)
    PLAYER_ACTION_CHECK_L(zRemyPlayerCarry, DropCheck, 146)

    PLAYER_ACTION_STATE_CHECK(zRemyPlayerCarry, GrabKillWalkCheck)
    PLAYER_ACTION_STATE_CHECK(zRemyPlayerCarry, GrabKillRunCheck)
    PLAYER_ACTION_STATE_CHECK(zRemyPlayerCarry, GrabKillIdleNormalCheck)
    PLAYER_ACTION_STATE_CHECK(zRemyPlayerCarry, GrabKillIdleEnemyCheck)
    PLAYER_ACTION_STATE_CHECK(zRemyPlayerCarry, ControlOffCheck)

    PLAYER_ACTION_CHECK_L(zRemyPlayerCarry, PickedUpCB, 158)
    static inline U32 anGrabCB(xAnimTransition* tran, xAnimSingle* anim, void*);
    static inline U32 anGrabDestroyCB(xAnimTransition* tran, xAnimSingle* anim, void*);
    static inline U32 anGrabDoneCB(xAnimTransition* tran, xAnimSingle* anim, void*);
    static inline U32 anGrabFailed(xAnimTransition* tran, xAnimSingle* anim, void*); // GUESSED NAME
    static inline U32 anGrabKillCB(xAnimTransition* tran, xAnimSingle* anim, void*);
    static inline U32 anGrabThrowLight(xAnimTransition* tran, xAnimSingle* anim, void*);

    PLAYER_ACTION_PUNCH_INTERRUPT_CHECK(zRemyPlayerCarry, GrabCheck)

protected:
    zCarryableObject* grabFound;
    xEnt* tossObject;
    bool grabFailed;
    bool grabHolding;
    S32 grabRemyBone;
    xVec3 grabRemyOffset;
    xVec3 grabTransPerSec;
    F32 grabRotPerSec;
    S32 grabNPCBone;
    xVec3 grabNPCOffset;
    zShrapnelAsset* grabBadGuyShrap;
    F32 total_grab_dust_time;
    U32 prevAnimFlags;
    xSndGroupHandle pickupSmall;
    xSndGroupHandle throwSmall;
    xSndGroupHandle pickupMed;
    xSndGroupHandle throwMed;
    xSndGroupHandle pickupLarge;
    xSndGroupHandle throwLarge;
};

class zRemyPlayerUseGeneric : public zCommonPlayerAction
{
public:
    virtual void AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags);
    virtual U32 GetID() { return ezRemyPlayerActions_UseGeneric; }
    virtual void AddStates(xAnimTable* table);
    virtual void AddActionTransitions(xAnimTable* table);
    virtual void Update(F32 dt);
    virtual void Begin();
    virtual void End();

    void BeginHide();
    void EndHide();

    PLAYER_ACTION_DEST_CHECK(zRemyPlayerUseGeneric, StartCheck)
    PLAYER_ACTION_BEFORE(zRemyPlayerUseGeneric, UseBeforeEnter)
};

class zRemyPlayerUseSwipe : public zCommonPlayerAction
{
public:
    virtual void AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags);
    virtual U32 GetID() { return ezRemyPlayerActions_UseSwipe; }
    virtual void AddStates(xAnimTable* table);
    virtual void AddActionTransitions(xAnimTable* table);
    virtual void Update(F32 dt);
    virtual void Begin();

    void AddAttacks(zCombatAttack* attackStates, zCombatAttack::hitCallback hitCB);

    PLAYER_ACTION_DEST_CHECK(zRemyPlayerUseSwipe, StartCheck)
    PLAYER_ACTION_BEFORE(zRemyPlayerUseSwipe, UseBeforeEnter)
};

class zRemyPlayerUseHide : public zCommonPlayerAction
{
public:
    virtual void AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags);
    virtual U32 GetID() { return ezRemyPlayerActions_UseHide; }
    virtual void AddStates(xAnimTable* table);
    virtual void AddInternalTransitions(xAnimTable* table);
    virtual void AddActionTransitions(xAnimTable* table);
    virtual void Update(F32 dt);
    virtual void Begin();
    virtual void End();

    PLAYER_ACTION_DEST_CHECK(zRemyPlayerUseHide, StartCheck)
    U32 ButtonOffCheck(xAnimTransition*, xAnimSingle*); // UNUSED
};

class zRemyPlayerUseAttract : public zCommonPlayerAction
{
public:
    virtual void AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags);
    virtual U32 GetID() { return ezRemyPlayerActions_UseAttract; }
    virtual void AddStates(xAnimTable* table);
    virtual void AddInternalTransitions(xAnimTable* table);
    virtual void AddActionTransitions(xAnimTable* table);
    virtual void Update(F32 dt);
    virtual void Begin();
    virtual void End();

    PLAYER_ACTION_DEST_CHECK(zRemyPlayerUseAttract, StartCheck)
    U32 ButtonOffCheck(xAnimTransition*, xAnimSingle*); // UNUSED
};

class zRemyPlayerUseRepel : public zCommonPlayerAction
{
public:
    virtual void AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags);
    virtual U32 GetID() { return ezRemyPlayerActions_UseRepel; }
    virtual void AddStates(xAnimTable* table);
    virtual void AddInternalTransitions(xAnimTable* table);
    virtual void AddActionTransitions(xAnimTable* table);
    virtual void Update(F32 dt);
    virtual void Begin();
    virtual void End();

    PLAYER_ACTION_DEST_CHECK(zRemyPlayerUseRepel, StartCheck)
    U32 ButtonOffCheck(xAnimTransition*, xAnimSingle*); // UNUSED
};

class zRemyPlayerUseGlide : public zCommonPlayerAction
{
public:
    virtual void AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags);
    virtual U32 GetID() { return ezRemyPlayerActions_UseGlide; }
    virtual void AddStates(xAnimTable* table);
    virtual void AddInternalTransitions(xAnimTable* table);
    virtual void AddActionTransitions(xAnimTable* table);
    virtual void Move(xScene* s, F32 dt, xEntFrame* frame);
    virtual void Update(F32 dt);
    virtual void Begin();
    virtual void End();
    virtual void Timestep(F32);
#if DEBUG || RELEASE
    virtual void AddTweaks();
#endif

    PLAYER_ACTION_DEST_CHECK(zRemyPlayerUseGlide, StartCheck)
    PLAYER_ACTION_DEST_CHECK(zRemyPlayerUseGlide, StopCheck)
};

class zRemyPlayerUseRoll : public zCommonPlayerAction
{
public:
    virtual void AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags);
    virtual U32 GetID() { return ezRemyPlayerActions_UseRoll; }
    virtual void AddStates(xAnimTable* table);
    virtual void AddInternalTransitions(xAnimTable* table);
    virtual void AddActionTransitions(xAnimTable* table);
    virtual void Move(xScene* s, F32 dt, xEntFrame* frame);
    virtual void Update(F32 dt);
    virtual bool CollisionResponse(const xVec3& currentDir, const SphereCollisionResults& sceneCollide, xVec3& responseDpos);
    virtual void Begin();
    virtual void End();
#if DEBUG || RELEASE
    virtual void AddTweaks();
#endif

    void UpdateOrientation(F32 dt);

    PLAYER_ACTION_DEST_CHECK(zRemyPlayerUseRoll, StartCheck)

    zBallForces forces;
};

class zRemyPlayerGrabWhif : public zCommonPlayerAction
{
public:
    virtual void AddStandardTransitionsFrom(xAnimTable* table, const char* fromStates);
    virtual void AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags);
    virtual U32 GetID() { return ezRemyPlayerActions_GrabWhif; }
    virtual void AddStates(xAnimTable* table);
    virtual void AddActionTransitions(xAnimTable* table);
    virtual void Update(F32 dt);

    void AddPunchTransitionsFrom(xAnimTable* table, const char* fromStates);

    PLAYER_ACTION_DEST_CHECK(zRemyPlayerGrabWhif, StartCheck)
    PLAYER_ACTION_PUNCH_INTERRUPT_CHECK(zRemyPlayerGrabWhif, StartCheck)
};

class zRemyPlayerIdle : public zPlayerIdle
{
public:
    virtual void AddActionTransitions(xAnimTable* table);
};

class zRemyPlayerSkidStop : public zPlayerSkidStop
{
public:
    virtual void AddActionTransitions(xAnimTable* table);
};

class zRemyPlayerSlip : public zPlayerSlip
{
public:
    virtual void AddActionTransitions(xAnimTable* table);
};

class zRemyPlayerWalk : public zPlayerWalk
{
public:
    virtual void AddActionTransitions(xAnimTable* table);
};

class zRemyPlayerRun : public zPlayerRun
{
public:
    virtual void AddActionTransitions(xAnimTable* table);
};

class zRemyPlayerPunch : public zPlayerPunch
{
public:
    virtual void AddActionTransitions(xAnimTable* table);
    virtual void SetUpgradeLevel(zCombatAttack* attackStates, zCommonPlayerUpgradeLevel level);

    void AddAttacks(zCombatAttack* attackStates, zCombatAttack::hitCallback hitCB);
};

class zRemyPlayerDodge : public zPlayerDodge
{
public:
    virtual void AddActionTransitions(xAnimTable* table); // UNUSED

    U32 DodgePickupCheck(xAnimTransition* tran, xAnimSingle* anim); // UNUSED
    // UNUSED (reconstruction)
    static U32 anDodgePickupCheck(xAnimTransition* tran, xAnimSingle* anim, void*) { return ((zRemyPlayerDodge*)anim->State->CallbackData)->DodgePickupCheck(tran, anim); }
};

#endif
