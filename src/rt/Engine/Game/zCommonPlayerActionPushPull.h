#ifndef ZCOMMONPLAYERACTIONPUSHPULL_H
#define ZCOMMONPLAYERACTIONPUSHPULL_H

#include "zCommonPlayerActions.h"

class zPushableObject;

// xAnimState::UserFlags
// GUESSED NAMES
#define PLAYERANIM_PUSHPULL_PUSH 0x4000
#define PLAYERANIM_PUSHPULL_PULL 0x8000
#define PLAYERANIM_PUSHPULL_GRAB 0x10000

// zCommonPlayerActionPushPull::state
// GUESSED NAMES
#define k_ZPUSHPULL_STATE_IDLE 0
#define k_ZPUSHPULL_STATE_PUSH 1
#define k_ZPUSHPULL_STATE_PULL 2

class zCommonPlayerActionPushPull : public zCommonPlayerAction
{
public:
    virtual void AddStandardTransitionsFrom(xAnimTable* table, const char* fromStates);
    virtual void AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags);
    virtual U32 GetID() { return ezCommonPlayerActions_PushPull; }
    virtual void AddStates(xAnimTable* table);
    virtual void AddInternalTransitions(xAnimTable* table);
    virtual void AddActionTransitions(xAnimTable* table);
    virtual void Reset();
    virtual void Move(xScene* s, F32 dt, xEntFrame* frame);
    virtual void NotifyCollision(const xVec3&, const SphereCollisionResults& sceneCollide);
    virtual void Begin();
    virtual void End();
    virtual void Timestep(F32);
#if DEBUG || RELEASE
    virtual void AddTweaks();
#endif

    U8 GetDesiredState();
    bool PullCanSucceed(F32 translation);
    bool PushCanSucceed(F32 translation);

    PLAYER_ACTION_CHECK_L(zCommonPlayerActionPushPull, PushCheck, 68)
    PLAYER_ACTION_CHECK_L(zCommonPlayerActionPushPull, PullCheck, 69)
    PLAYER_ACTION_CHECK_L(zCommonPlayerActionPushPull, MoveStopCheck, 70)
    PLAYER_ACTION_CHECK_L(zCommonPlayerActionPushPull, MoveReleaseCheck, 71)
    PLAYER_ACTION_CHECK_L(zCommonPlayerActionPushPull, ReleaseCheck, 72)
    PLAYER_ACTION_DEST_CHECK(zCommonPlayerActionPushPull, StartCheck)
    PLAYER_ACTION_CHECK_L(zCommonPlayerActionPushPull, GrabFinishCB, 78)

protected:
    zPushableObject* object;
    zPushableObject* nextObject;
    bool held;
    U8 state;
    union
    {
        xVec3 blendVel;
        F32 distance;
    };
    F32 targetAngle;
    F32 speed;
};

#endif
