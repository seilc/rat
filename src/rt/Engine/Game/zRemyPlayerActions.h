#ifndef ZREMYPLAYERACTIONS_H
#define ZREMYPLAYERACTIONS_H

#include "zCommonPlayerActions.h"

class zBallForces
{
public:
    void Update(xMat4x3* directionMat, F32 xInput, F32 zInput, F32 dt);
    void Apply(xEntFrame* frame, F32 dt);
    void SetVelocity(xVec3 v);

protected:
    xVec3 velocity;
    xVec3 stickVec;
    xVec3 turboVec;
    xVec3 collisionVec;
    zPlayer* ourPlayer;
};

class zRemyPlayerCarry : public zCommonPlayerAction
{
public:
    virtual void AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags);
    virtual U32 GetID() { return 0x23; }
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
    void GetCarryBound(xSphere* sphere);
    bool ExtraCarrySphere();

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
    iSndGroupHandle pickupSmall;
    iSndGroupHandle throwSmall;
    iSndGroupHandle pickupMed;
    iSndGroupHandle throwMed;
    iSndGroupHandle pickupLarge;
    iSndGroupHandle throwLarge;
};

class zRemyPlayerUseGeneric : public zCommonPlayerAction
{
public:
    virtual void AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags);
    virtual U32 GetID() { return 0x25; }
    virtual void AddStates(xAnimTable* table);
    virtual void AddActionTransitions(xAnimTable* table);
    virtual void Update(F32 dt);
    virtual void Begin();
    virtual void End();
};

class zRemyPlayerUseSwipe : public zCommonPlayerAction
{
public:
    virtual void AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags);
    virtual U32 GetID() { return 0x28; }
    virtual void AddStates(xAnimTable* table);
    virtual void AddActionTransitions(xAnimTable* table);
    virtual void Update(F32 dt);
    virtual void Begin();

    void AddAttacks(zCombatAttack* attackStates, zCombatAttack::hitCallback hitCB);
};

class zRemyPlayerUseHide : public zCommonPlayerAction
{
public:
    virtual void AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags);
    virtual U32 GetID() { return 0x29; }
    virtual void AddStates(xAnimTable* table);
    virtual void AddInternalTransitions(xAnimTable* table);
    virtual void AddActionTransitions(xAnimTable* table);
    virtual void Update(F32 dt);
    virtual void Begin();
    virtual void End();
};

class zRemyPlayerUseAttract : public zCommonPlayerAction
{
public:
    virtual void AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags);
    virtual U32 GetID() { return 0x26; }
    virtual void AddStates(xAnimTable* table);
    virtual void AddInternalTransitions(xAnimTable* table);
    virtual void AddActionTransitions(xAnimTable* table);
    virtual void Update(F32 dt);
    virtual void Begin();
    virtual void End();
};

class zRemyPlayerUseRepel : public zCommonPlayerAction
{
public:
    virtual void AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags);
    virtual U32 GetID() { return 0x27; }
    virtual void AddStates(xAnimTable* table);
    virtual void AddInternalTransitions(xAnimTable* table);
    virtual void AddActionTransitions(xAnimTable* table);
    virtual void Update(F32 dt);
    virtual void Begin();
    virtual void End();
};

class zRemyPlayerUseGlide : public zCommonPlayerAction
{
public:
    virtual void AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags);
    virtual U32 GetID() { return 0x2A; }
    virtual void AddStates(xAnimTable* table);
    virtual void AddInternalTransitions(xAnimTable* table);
    virtual void AddActionTransitions(xAnimTable* table);
    virtual void Move(xScene* s, F32 dt, xEntFrame* frame);
    virtual void Update(F32 dt);
    virtual void Begin();
    virtual void End();
    virtual void Timestep(F32 dt);
#if DEBUG || RELEASE
    virtual void AddTweaks();
#endif
};

class zRemyPlayerUseRoll : public zCommonPlayerAction
{
public:
    virtual void AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags);
    virtual U32 GetID() { return 0x2B; }
    virtual void AddStates(xAnimTable* table);
    virtual void AddInternalTransitions(xAnimTable* table);
    virtual void AddActionTransitions(xAnimTable* table);
    virtual void Move(xScene* s, F32 dt, xEntFrame* frame);
    virtual void Update(F32 dt);
    virtual void CollisionResponse(xScene* s, F32 dt);
    virtual void Begin();
    virtual void End();
#if DEBUG || RELEASE
    virtual void AddTweaks();
#endif

    zBallForces forces;
};

class zRemyPlayerGrabWhif : public zCommonPlayerAction
{
public:
    virtual void AddStandardTransitionsFrom(xAnimTable* table, const char* fromStates);
    virtual void AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags);
    virtual U32 GetID() { return 0x24; }
    virtual void AddStates(xAnimTable* table);
    virtual void AddActionTransitions(xAnimTable* table);
    virtual void Update(F32 dt);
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
};

#endif
