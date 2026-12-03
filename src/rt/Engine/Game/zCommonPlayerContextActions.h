#ifndef ZCOMMONPLAYERCONTEXTACTIONS_H
#define ZCOMMONPLAYERCONTEXTACTIONS_H

#include "zCommonPlayerActions.h"

class zContextObjectTightrope;

class zPlayerContextAction : public zCommonPlayerAction
{
public:
    zContextObjectManager& GetContextObjectManager()
    {
        return GetCommonPlayer()->contextManager;
    }

    PLAYER_ACTION_CHECK_L(zPlayerContextAction, MountedCheck, 29)
};

class zPlayerTightrope : public zPlayerContextAction
{
public:
    static const char* GetTransitionString() { return "Tightrope*"; }

    virtual void AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags);
    virtual U32 GetID() { return ezCommonPlayerActions_Tightrope; }
    virtual void AddStates(xAnimTable* table);
    virtual void AddInternalTransitions(xAnimTable* table);
    virtual void AddActionTransitions(xAnimTable* table);
    virtual void Move(xScene* s, F32 dt, xEntFrame* frame);
    virtual void Begin();
    virtual void End();
    virtual void Timestep(F32 dt);
#if DEBUG || RELEASE
    virtual void AddTweaks();
#endif

    PLAYER_ACTION_CHECK_L(zPlayerTightrope, TurnAroundCB, 69)
    PLAYER_ACTION_CHECK_L(zPlayerTightrope, FallCB, 70)
    PLAYER_ACTION_CHECK_L(zPlayerTightrope, MountedCB, 71)
    PLAYER_ACTION_CHECK_L(zPlayerTightrope, CaughtCB, 72)

    PLAYER_ACTION_CHECK_L(zPlayerTightrope, DismountCheck, 75)
    PLAYER_ACTION_CHECK_L(zPlayerTightrope, IdleCheck, 76)
    PLAYER_ACTION_CHECK_L(zPlayerTightrope, IdleMountCheck, 77)
    PLAYER_ACTION_CHECK_L(zPlayerTightrope, WalkCheck, 78)
    PLAYER_ACTION_CHECK_L(zPlayerTightrope, WalkMountCheck, 79)
    PLAYER_ACTION_CHECK_L(zPlayerTightrope, TurnAroundCheck, 80)
    PLAYER_ACTION_CHECK_L(zPlayerTightrope, FallLeftCheck, 81)
    PLAYER_ACTION_CHECK_L(zPlayerTightrope, FallRightCheck, 82)
    U32 CatchLeftCheck(xAnimTransition* tran, xAnimSingle* anim); // UNUSED
    U32 CatchRightCheck(xAnimTransition* tran, xAnimSingle* anim); // UNUSED
    PLAYER_ACTION_CHECK_L(zPlayerTightrope, CaughtCheck, 85)
    static inline U32 anCatchLeftCheck(xAnimTransition* tran, xAnimSingle* anim, void*);
    static inline U32 anCatchRightCheck(xAnimTransition* tran, xAnimSingle* anim, void*);

    PLAYER_ACTION_DEST_CHECK(zPlayerTightrope, StartCheck)

    void ForceCameraOrientation();
    void UpdateLean(F32 magnitude, F32 cosDiff, F32 dt);
    void UpdatePos(const zContextObjectTightrope* tightrope, F32 dt);
    void TightropeMove(F32 dt, xEntFrame* frame, const zContextObjectTightrope* tightrope);

protected:
    F32 u;
    F32 leanAngle;
    F32 leanSpeed;
    F32 angleDiff;
    F32 speed;
    F32 camBlendTimer;
    F32 magnitude;
    bool forward;
    bool hitEnd;
};

class zPlayerPoleSwing : public zPlayerContextAction
{
public:
    static const char* GetTransitionString() { return "PoleSwingFling*"; }

    virtual void AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16, F32, U32, U32);
    virtual U32 GetID() { return ezCommonPlayerActions_PoleSwing; }
    virtual void AddStates(xAnimTable* table);
    virtual void AddInternalTransitions(xAnimTable* table);
    virtual void AddActionTransitions(xAnimTable* table);
    virtual void Move(xScene* s, F32 dt, xEntFrame* frame);
    virtual void Update(F32 dt);
    virtual void Begin();
    virtual void End();
#if DEBUG || RELEASE
    virtual void AddTweaks();
#endif

    PLAYER_ACTION_DEST_CHECK(zPlayerPoleSwing, StartCheck)
    PLAYER_ACTION_DEST_CHECK(zPlayerPoleSwing, FlingDefCheck)
    PLAYER_ACTION_DEST_CHECK(zPlayerPoleSwing, FlingTranCheck)
    PLAYER_ACTION_DEST_CHECK(zPlayerPoleSwing, ReverseDefCheck)
    PLAYER_ACTION_DEST_CHECK(zPlayerPoleSwing, ReverseTranCheck)

    PLAYER_ACTION_CHECK_L(zPlayerPoleSwing, GrabbedCB, 123)
    PLAYER_ACTION_CHECK_L(zPlayerPoleSwing, FlingCB, 124)
    PLAYER_ACTION_CHECK_L(zPlayerPoleSwing, ReverseCB, 125)

    bool StickBackwards();

protected:
    F32 angle;
    bool pressed;
    bool rotate;
    F32 animTime;
};

class zSpringboard;

class zPlayerSpringboard : public zCommonPlayerAction
{
public:
#if DEBUG || RELEASE
    virtual void AddTweaks();
#endif

    void InterpolateToBoard(zSpringboard* springboard, F32 dt);
};

class zPlayerTrampoline : public zPlayerSpringboard
{
public:
    virtual void AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags);
    virtual U32 GetID() { return ezCommonPlayerActions_Trampoline; }
    virtual void AddStates(xAnimTable* table);
    virtual void AddInternalTransitions(xAnimTable* table);
    virtual void AddActionTransitions(xAnimTable* table);
    virtual void Move(xScene* s, F32 dt, xEntFrame* frame);
    virtual void Begin();
#if DEBUG || RELEASE
    virtual void AddTweaks();
#endif

    void SpringboardBeforeEnter(xAnimPlay* play, xAnimState* state);
    static void anSpringboardBeforeEnter(xAnimPlay* play, xAnimState* state, void*) { ((zPlayerTrampoline*)state->CallbackData)->SpringboardBeforeEnter(play, state); }

    PLAYER_ACTION_DEST_CHECK(zPlayerTrampoline, StartCheck)
    PLAYER_ACTION_CHECK_L(zPlayerTrampoline, LaunchEarlyCheck, 164)
    U32 SuccessCheck(xAnimTransition*, xAnimSingle*);
    static U32 anSuccessCheck(xAnimTransition* tran, xAnimSingle* anim, void*) { return ((zPlayerTrampoline*)anim->State->CallbackData)->SuccessCheck(tran, anim); }
    PLAYER_ACTION_CHECK_L(zPlayerTrampoline, LaunchEarlyCB, 167)
    PLAYER_ACTION_CHECK_L(zPlayerTrampoline, FailureCB, 168)

protected:
    enum
    {
        NO_INPUT,
        SUCCESS,
        FAILURE
    } state;
};

class zPlayerBoardLaunch : public zCommonPlayerAction
{
public:
    virtual void AddStandardTransitionsFrom(xAnimTable* table, const char* fromStates);
    virtual void AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags);
    virtual U32 GetID() { return ezCommonPlayerActions_BoardLaunch; }
    virtual void AddStates(xAnimTable* table);
    virtual void AddInternalTransitions(xAnimTable* table);
    virtual void AddActionTransitions(xAnimTable* table);
    virtual void Move(xScene* s, F32 dt, xEntFrame* frame);
    virtual void Begin();

    static const char* GetTransitionString() { return "SpringboardApex01 SpringboardFa*"; }
    PLAYER_ACTION_DEST_CHECK(zPlayerBoardLaunch, StartBounceCheck)
    PLAYER_ACTION_DEST_CHECK(zPlayerBoardLaunch, StartApexCheck)
    PLAYER_ACTION_CHECK_L(zPlayerBoardLaunch, ApexCheck, 188)

protected:
    bool faceVel;
};

class zPlayerChargeboard : public zPlayerSpringboard
{
public:
    void SpringboardBeforeEnter(xAnimPlay* play, xAnimState* state);
    static void anSpringboardBeforeEnter(xAnimPlay* play, xAnimState* state, void*) { ((zPlayerChargeboard*)state->CallbackData)->SpringboardBeforeEnter(play, state); }

    virtual void AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags);
    virtual U32 GetID() { return ezCommonPlayerActions_Chargeboard; }
    virtual void AddStates(xAnimTable* table);
    virtual void AddInternalTransitions(xAnimTable* table);
    virtual void AddActionTransitions(xAnimTable* table);
    virtual void Move(xScene* s, F32 dt, xEntFrame* frame);
    virtual void Begin();
    virtual void End();
    virtual zSpringboard* GetSpringboard() const { return springboard; }

    PLAYER_ACTION_DEST_CHECK(zPlayerChargeboard, StartCheck)
    PLAYER_ACTION_CHECK_L(zPlayerChargeboard, LaunchCheck, 211)
    PLAYER_ACTION_CHECK_L(zPlayerChargeboard, LaunchCB, 212)

protected:
    F32 scale;
    zSpringboard* springboard;
};

class zPlayerActionLaunch : public zPlayerInteraction
{
public:
    virtual void AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags);
    virtual U32 GetID() { return ezCommonPlayerActions_ActionLaunch; }
    virtual void AddStates(xAnimTable* table);
    virtual void AddInternalTransitions(xAnimTable* table);
    virtual void AddActionTransitions(xAnimTable* table);
    virtual void Move(xScene* s, F32 dt, xEntFrame* frame);
    virtual void End();
#if DEBUG || RELEASE
    virtual void AddTweaks();
#endif

    void LaunchBeforeEnter(xAnimPlay*, xAnimState* state);
    static void anLaunchBeforeEnter(xAnimPlay* play, xAnimState* state, void*) { ((zPlayerActionLaunch*)state->CallbackData)->LaunchBeforeEnter(play, state); }

    PLAYER_ACTION_DEST_CHECK(zPlayerActionLaunch, StartCheck)
    PLAYER_ACTION_CHECK_L(zPlayerActionLaunch, ApexCheck, 230)
    PLAYER_ACTION_CHECK_L(zPlayerActionLaunch, FlingCheck, 231)
    PLAYER_ACTION_CHECK_L(zPlayerActionLaunch, LandCheck, 232)
    U32 QuitCheck(xAnimTransition*, xAnimSingle*);
    static U32 anQuitCheck(xAnimTransition* tran, xAnimSingle* anim, void*) { return ((zPlayerActionLaunch*)anim->State->CallbackData)->QuitCheck(tran, anim); }
    PLAYER_ACTION_CHECK_L(zPlayerActionLaunch, GrabCB, 235)
    PLAYER_ACTION_CHECK_L(zPlayerActionLaunch, LiftCB, 236)
    PLAYER_ACTION_CHECK_L(zPlayerActionLaunch, LandCB, 237)
};

class zPlayerActionUseLookoutPoint : public zCommonPlayerAction
{
public:
    virtual void AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags);
    virtual U32 GetID() { return ezCommonPlayerActions_UseLookoutPoint; }
    virtual void AddStates(xAnimTable* table);
    virtual void AddActionTransitions(xAnimTable* table);
    virtual void Move(xScene*, F32 dt, xEntFrame*);
    virtual void Render();

    PLAYER_ACTION_DEST_CHECK(zPlayerActionUseLookoutPoint, StartCheck)
    U32 QuitCheck(xAnimTransition*, xAnimSingle*);
    static U32 anQuitCheck(xAnimTransition* tran, xAnimSingle* anim, void*) { return ((zPlayerActionUseLookoutPoint*)anim->State->CallbackData)->QuitCheck(tran, anim); }

protected:
    F32 inStateTimer;
};

#endif
