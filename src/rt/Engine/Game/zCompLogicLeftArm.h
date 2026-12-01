#ifndef ZCOMPLOGICLEFTARM_H
#define ZCOMPLOGICLEFTARM_H

#include "zCompStateMachine.h"

struct AttachInfo;

class zLeftArmIdle : public zCompState
{
public:
    zLeftArmIdle();

    virtual void Update(zNPCBase* owner, F32);
    virtual void Enter(zNPCBase* owner);
    virtual void Resume(zNPCBase* owner);
};

class zLeftArmStir : public zCompState
{
public:
    zLeftArmStir();

    virtual void Update(zNPCBase* owner, F32);
    virtual void Enter(zNPCBase* owner);
    virtual void Resume(zNPCBase* owner);
};

class zLeftArmLL : public zCompState
{
    AttachInfo* attach;

public:
    zLeftArmLL();

    virtual void Update(zNPCBase* owner, F32);
    virtual void Enter(zNPCBase* owner);
    virtual void Resume(zNPCBase* owner);
};

class zLeftArmUL : public zCompState
{
    AttachInfo* attach;

public:
    zLeftArmUL();

    virtual void Update(zNPCBase* owner, F32);
    virtual void Enter(zNPCBase* owner);
    virtual void Resume(zNPCBase* owner);
};

class zCompLogicLeftArm : public zCompStateMachine
{
public:
    zCompLogicLeftArm() {}

    static bool IsPlayerStirring(zNPCBase*, zCompState*, zCompState*);
    static bool IsPlayerDoneStirring(zNPCBase* owner, zCompState* fromState, zCompState* toState);
    static bool LLTriggered(zNPCBase*, zCompState*, zCompState*);
    static bool ULTriggered(zNPCBase*, zCompState*, zCompState*);
    static bool IsAnimationStopped(zNPCBase* owner, zCompState*, zCompState*);
#if DEBUG || RELEASE
    static void AddStaticTweaks();
#endif
    static void BeforeAnimMatrices(xAnimPlay* play, xQuat* quat, xVec3* tran, S32 boneCount);
    static void CreateAnimTable(xAnimTable* table);

    virtual void SetupStateTranstitionTests();
    virtual S32 GetInitialStateEnum();
    virtual zCompStateMachineTable* GetStateTable();
    virtual void Attached();
    virtual void AllAttached();
    virtual void Detached() {}
    virtual void before_anim_matrices(xAnimPlay* play, xQuat* quat, xVec3* tran, S32 boneCount);
};

#endif
