#ifndef ZCOMPLOGICRIGHTARM_H
#define ZCOMPLOGICRIGHTARM_H

#include "zCompStateMachine.h"

struct AttachInfo;

class zRightArmIdle : public zCompState
{
public:
    zRightArmIdle();

    virtual void Update(zNPCBase* owner, F32);
    virtual void Enter(zNPCBase* owner);
    virtual void Resume(zNPCBase* owner);
};

class zRightArmLR : public zCompState
{
    AttachInfo* attach;

public:
    zRightArmLR();

    virtual void Update(zNPCBase* owner, F32);
    virtual void Enter(zNPCBase* owner);
    virtual void Resume(zNPCBase* owner);
};

class zRightArmUR : public zCompState
{
    AttachInfo* attach;

public:
    zRightArmUR();

    virtual void Update(zNPCBase* owner, F32);
    virtual void Enter(zNPCBase* owner);
    virtual void Resume(zNPCBase* owner);
};

class zCompLogicRightArm : public zCompStateMachine
{
public:
    zCompLogicRightArm() {}

    static bool LRTriggered(zNPCBase*, zCompState*, zCompState*);
    static bool URTriggered(zNPCBase*, zCompState*, zCompState*);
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
