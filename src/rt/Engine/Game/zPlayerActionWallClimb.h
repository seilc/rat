#ifndef ZPLAYERACTIONWALLCLIMB_H
#define ZPLAYERACTIONWALLCLIMB_H

#include "zCommonPlayerActions.h"

// xAnimState::UserFlags
// GUESSED NAMES
#define PLAYERANIM_WALLCLIMB_GRAB 0x4000
#define PLAYERANIM_WALLCLIMB_CLIMB 0x8000

class zPlayerActionWallClimb : public zCommonPlayerAction
{
public:
    virtual void AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags);
    virtual U32 GetID() { return ezCommonPlayerActions_WallClimb; }
    virtual void AddStates(xAnimTable* table);
    virtual void AddInternalTransitions(xAnimTable* table);
    virtual void AddActionTransitions(xAnimTable* table);
    virtual void Reset();
    virtual void Move(xScene* s, F32 dt, xEntFrame* frame);
    virtual void NotifyCollision(const xVec3&, const SphereCollisionResults& sceneCollide);
    virtual void Begin();
    virtual void End();
#if DEBUG || RELEASE
    virtual void AddTweaks();
#endif

    PLAYER_ACTION_DEST_CHECK(zPlayerActionWallClimb, StartCheck)
    PLAYER_ACTION_CHECK_L(zPlayerActionWallClimb, ClimbUpCheck, 58)

protected:
    U32 ValidDeltaPos(const xVec3& dpos, xVec3* points);
    bool ValidLimbPos(const xVec3& pos, xVec3& actualPos);
    void TryClimbUp(const xVec3& dpos);

    xQuat targetOrientation;
    xQuat orientation;
    F32 orientationVel;
    bool mount;
    bool isObject;
    bool climbUp;
    union
    {
        xEnt* object;
        xJSPHeader* jsp;
    };
};

class zPlayerActionWallClimbJump : public zPlayerAction
{
public:
    virtual void AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags);
    virtual U32 GetID() { return ezCommonPlayerActions_WallClimbJump; }
    virtual void AddStates(xAnimTable* table);
    virtual void AddActionTransitions(xAnimTable* table);
    virtual void Begin();
#if DEBUG || RELEASE
    virtual void AddTweaks();
#endif

    const char* GetTransitionString() { return "WallClimbJump*"; }
    PLAYER_ACTION_DEST_CHECK(zPlayerActionWallClimbJump, StartCheck)
};

#endif
