#ifndef ZNPCTHIEF_H
#define ZNPCTHIEF_H

#include "zNPCBase.h"
#include "zCompStateMachine.h"

struct xAnimTable;
struct xGroup;
struct xMovePoint;
class zCarryableObject;

class zNPCThief : public zNPCBase
{
public:
#if (DEBUG || RELEASE) && !RT_FIRST_PLAYABLE
    static void AddTweaks(const char* branchString);
#endif
    static void CreateAnimTable(xAnimTable* table);
    static void InitCombatDamage();

    virtual bool Activate();
#if !RT_FIRST_PLAYABLE
    virtual void Deactivate();
#endif
    virtual void Update(xScene* xscn, F32 dt);
    virtual void Render();
};

class zThiefPatrol : public zCompState
{
    xMovePoint* curPatrolPoint;

public:
    zThiefPatrol();

    virtual void Update(zNPCBase* owner, F32 dt);
    void CheckTranstitions(zNPCBase* owner);
    virtual void DebugRender(zNPCBase* owner);
    virtual void Enter(zNPCBase* owner);
    virtual void Resume(zNPCBase* owner);
};

class zThiefAlert : public zCompState
{
public:
    zThiefAlert();

    virtual void Update(zNPCBase* owner, F32 dt);
    void CheckTranstitions(zNPCBase* owner);
    virtual void Resume(zNPCBase* owner);
};

class zThiefChase : public zCompState
{
public:
    zThiefChase();

    virtual void Update(zNPCBase* owner, F32 dt);
    void CheckTranstitions(zNPCBase* owner);
    virtual void Enter(zNPCBase* owner);
    virtual void Resume(zNPCBase* owner);
};

class zThiefTagPlayer : public zCompState
{
    bool tagSuccessful;

public:
    virtual void Enter(zNPCBase* owner);
    virtual void Exit(zNPCBase*);
    virtual void Resume(zNPCBase* owner);
    virtual void Update(zNPCBase* owner, F32 dt);
    void TagSuccessful() { tagSuccessful = true; }
};

class zThiefPickUp : public zCompState
{
    bool readyToPickupObj;
    xVec3 initialObjEuler;
    xVec3 initialObjPos;
    F32 interpolationTime;

public:
    zThiefPickUp();

    virtual void Update(zNPCBase* owner, F32 dt);
    bool PickUpObj(zNPCBase* owner, F32 dt);
    bool MoveThiefForPickup(zNPCBase* owner, F32 dt);
    virtual void Resume(zNPCBase* owner);
};

class zThiefRunAway : public zCompState
{
    F32 initialObjYaw;
    F32 initialNPCYaw;
    xGroup* hideCirclesGroup;
    xVec3 currentHidePoint;
    F32 hideUpdateTimer;
    F32 burstTimer;
    bool hidingPointActive;
    bool playerTagSuccessful;

public:
    zThiefRunAway();

    virtual void Update(zNPCBase* owner, F32 dt);
    virtual void Enter(zNPCBase* owner);
    virtual void Resume(zNPCBase* owner);
    xGroup* FindHideCirclesGroup(zNPCBase* owner);
    void UpdateHideBehavior(zNPCBase* owner);
    void UpdateHidePoint(zNPCBase* owner);
    virtual void DebugRender(zNPCBase* owner);
    void PlayerTagSuccessful() { playerTagSuccessful = true; }
};

class zThiefDrop : public zCompState
{
    F32 stateTime;

public:
    zThiefDrop();

    virtual void Update(zNPCBase* owner, F32 dt);
    virtual void Enter(zNPCBase* owner);
    virtual void Resume(zNPCBase* owner);
};

class zThiefConfused : public zCompState
{
    F32 stateTime;

public:
    virtual void Resume(zNPCBase* owner);
    virtual void Update(zNPCBase* owner, F32 dt);
};

class zCompLogicThief : public zCompStateMachine
{
    xVec3 acc;
    xVec3 oldAcc;

public:
    bool objectUnderControl;
    zCarryableObject* attractor;
    xVec3 zoneCenter;

    zCompLogicThief() { attractor = NULL; }

#if (DEBUG || RELEASE) && !RT_FIRST_PLAYABLE
    static void AddStaticTweaks();
#endif

    virtual void SetupStateTranstitionTests();
    virtual S32 GetInitialStateEnum();
    virtual zCompStateMachineTable* GetStateTable();
    virtual void Attached();
    virtual void Detached();
    virtual void AllAttached();
    virtual void NPCGetsDamage(const zCombatDamageInfo&);
    virtual void NPCGivesDamage(xEnt*, const zCombatDamageInfo&);
    void StopNPC(F32 StopForceMag, F32 dt);
};

#endif
