#ifndef ZPLAYERACTION_H
#define ZPLAYERACTION_H

#include "zEnt.h"

class zPlayerActionManager;
struct zPlayer;
struct SphereCollisionResults;

class zPlayerAction
{
    friend class zPlayerActionManager;

protected:
    zPlayerActionManager* manager;
    zPlayer* player;

public:
    virtual void AddStandardTransitionsFrom(xAnimTable* table, const char* fromStates)
    {
        AddTransitionsFrom(table, fromStates, 1000, 0.15f, 0, 0);
    }

    virtual void AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags) = 0;
    virtual U32 GetID() = 0;
    virtual void AddStates(xAnimTable* table) = 0;
    virtual void AddInternalTransitions(xAnimTable*) {}
    virtual void AddActionTransitions(xAnimTable* table) = 0;
    virtual void Reset() {}
    virtual void Move(xScene* s, F32 dt, xEntFrame* frame);
    virtual void BeginUpdate(F32 dt);
    virtual void Update(F32 dt);
    virtual void EndUpdate(F32 dt);
    virtual void NotifyCollision(const xVec3&, const SphereCollisionResults&) {}
    virtual bool CollisionResponse(const xVec3& currentDir, const SphereCollisionResults& sceneCollide, xVec3& responseDpos);
    virtual void Setup() {}
    virtual void Begin() {}
    virtual void End() {}
    virtual void Render() {}
    virtual void Timestep(F32) {}
#if DEBUG || RELEASE
    virtual void AddTweaks() {}
#endif

    static void AddActionTransition(xAnimTable* table, const char* source, const char* dest, xAnimTransitionCallback condition, U16 priority, F32 blend, U32 flags, U32 userFlags);
    xAnimState* NewState(xAnimTable* table, const char* name, U32 flags, U32 userFlags, F32 speed = 1.0f, F32* boneBlend = NULL, F32* timeSnap = NULL, F32 fadeRecip = 0.0f, U16* fadeOffset = NULL, xAnimBeforeEnterCallback beforeEnter = NULL, xAnimStateCallback stateCallback = NULL, xAnimBeforeAnimMatricesCallback beforeAnimMatrices = NULL);
    void NewStateMany(xAnimTable* table, const char* name, S32 howMany, U32 flags, U32 userFlags, F32 speed, F32* boneBlend, F32* timeSnap, F32 fadeRecip, U16* fadeOffset, xAnimBeforeEnterCallback beforeEnter, xAnimStateCallback stateCallback = NULL, xAnimBeforeAnimMatricesCallback beforeAnimMatrices = NULL);
    static U32 ActionChange(xAnimTransition* tran, xAnimSingle*, void*);
};

// GUESSED NAMES
#define PLAYER_ACTION_CHECK_L(cls, name, line)                                                                                                      \
    U32 name(xAnimTransition*, xAnimSingle*);                                                                                                       \
    static U32 an##name(xAnimTransition* tran, xAnimSingle* anim, void*)                                                                            \
    {                                                                                                                                               \
        xASSERT_FMT_L(line, anim->State->CallbackData == tran->Dest->CallbackData,                                                                  \
            "Action transition that didn't use the action transition function. This will potentially cause an error.");                             \
        return ((cls*)anim->State->CallbackData)->name(tran, anim);                                                                                 \
    }
#define PLAYER_ACTION_CHECK(cls, name) PLAYER_ACTION_CHECK_L(cls, name, __LINE__)

// GUESSED NAME
#define PLAYER_ACTION_DEST_CHECK(cls, name)                                                       \
    U32 name(xAnimTransition*, xAnimSingle*);                                                     \
    static U32 an##name(xAnimTransition* tran, xAnimSingle* anim, void*)                          \
    {                                                                                             \
        return ((cls*)tran->Dest->CallbackData)->name(tran, anim);                                \
    }

// GUESSED NAME
#define PLAYER_ACTION_STATE_CHECK(cls, name)                                                      \
    U32 name(xAnimTransition*, xAnimSingle*);                                                     \
    static U32 an##name(xAnimTransition* tran, xAnimSingle* anim, void*)                          \
    {                                                                                             \
        return ((cls*)anim->State->CallbackData)->name(tran, anim);                               \
    }

// GUESSED NAME
#define PLAYER_ACTION_BEFORE(cls, name)                                                           \
    void name(xAnimPlay*, xAnimState*);                                                           \
    static void an##name(xAnimPlay* play, xAnimState* state, void*)                               \
    {                                                                                             \
        ((cls*)state->CallbackData)->name(play, state);                                           \
    }

// GUESSED NAME
#define PLAYER_ACTION_PUNCH_INTERRUPT_CHECK(cls, name)                                            \
    static U32 anPunchInterrupt##name(xAnimTransition* tran, xAnimSingle* anim, void*)            \
    {                                                                                             \
        return ((zPlayerPunch*)anim->State->CallbackData)->PunchInterruptCheck(tran, anim) &&     \
               ((cls*)tran->Dest->CallbackData)->name(tran, anim);                                \
    }

class zPlayerActionManager
{
public:
    zPlayerActionManager() : actionList(NULL)
    {
    }

    void SetCurrentAction(zPlayerAction* newCurrentAction);
    U32 GetCurrentActionID() const;
    void Init(U32 actionCount);
    void Add(zPlayer* player, zPlayerAction* action);
    void Setup();
    void Reset();
    void BeginUpdate(F32 dt);
    void Update(F32 dt);
    void EndUpdate(F32 dt);
    void Move(xScene* s, F32 dt, xEntFrame* frame);
    void Render();
    bool CollisionResponse(const xVec3& currentDir, const SphereCollisionResults& sceneCollide, xVec3& responseDpos);
    void AddStates(xAnimTable* table);
    void AddTransitions(xAnimTable* table);
#if DEBUG || RELEASE
    void AddTweaks();
#endif
    void AddStandardTransitionsTo(U32 actionID, xAnimTable* table, const char* fromStates);
    void AddTransitionsTo(U32 actionID, xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags);
    zPlayerAction* GetAction(U32 actionID);
    zPlayerAction* GetAction(U32 actionID) const;

protected:
    zPlayerAction** actionList;
    zPlayerAction* currentAction;
    U32 listSize;
};

#endif
