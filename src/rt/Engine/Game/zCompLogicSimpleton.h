#ifndef ZCOMPLOGICSIMPLETON_H
#define ZCOMPLOGICSIMPLETON_H

#include "zCompStateMachine.h"

struct xAnimTable;
struct xMovePoint;
struct zAnimListAsset;

class zSimpletonMoveTo : public zCompState
{
    xMovePoint* curMovePoint;
    U32 isPaused;

public:
    zSimpletonMoveTo();

#if (DEBUG || RELEASE) && !RT_FIRST_PLAYABLE
    static void AddStaticTweaks(const char* name);
#endif

    virtual void Update(zNPCBase* owner, F32 dt);
    virtual void DebugRender(zNPCBase* owner);
    virtual void Enter(zNPCBase* owner);
    virtual void Resume(zNPCBase* owner);
    virtual bool SystemEvent(xBase*, xBase* to, U32 to_event, const F32*, xBase*, U32);

    void SetMovePoint(xMovePoint* inPoint) { curMovePoint = inPoint; }
    xMovePoint* GetMovePoint() { return curMovePoint; }
};

class zSimpletonPatrol : public zCompState
{
    xMovePoint* curMovePoint;
    xMovePoint* prevMovePoint;
    U32 isPaused;

public:
    zSimpletonPatrol();

#if (DEBUG || RELEASE) && !RT_FIRST_PLAYABLE
    static void AddStaticTweaks(const char*);
#endif

    virtual void Update(zNPCBase* owner, F32 dt);
    virtual void DebugRender(zNPCBase* owner);
    virtual void Enter(zNPCBase* owner);
    virtual void Resume(zNPCBase* owner);
    virtual bool SystemEvent(xBase*, xBase* to, U32 to_event, const F32*, xBase*, U32);

    void SetMovePoint(xMovePoint* inPoint) { curMovePoint = inPoint; }
    xMovePoint* GetMovePoint() { return curMovePoint; }
};

class zSimpletonIdle : public zCompState
{
public:
    zSimpletonIdle();

#if (DEBUG || RELEASE) && !RT_FIRST_PLAYABLE
    static void AddStaticTweaks(const char*);
#endif

    virtual void Update(zNPCBase*, F32);
    virtual void Enter(zNPCBase* owner);
    virtual void Resume(zNPCBase* owner);
};

class zSimpletonPlayCustomAnim : public zCompState
{
    zAnimListAsset* animListAsset;
    U32 animID;
    U32 looped;

public:
    zSimpletonPlayCustomAnim();

#if (DEBUG || RELEASE) && !RT_FIRST_PLAYABLE
    static void AddStaticTweaks(const char*); // UNUSED
#endif

    virtual void Update(zNPCBase* owner, F32 dt);
    virtual void Enter(zNPCBase* owner);
    virtual void Resume(zNPCBase* owner);

    void SetCustomAnimId(U32 inId, U32 inLooped) { animID = inId; looped = inLooped; }
};

class zCompLogicSimpleton : public zCompStateMachine
{
public:
    zCompLogicSimpleton() {}

#if (DEBUG || RELEASE) && !RT_FIRST_PLAYABLE
    static void AddStaticTweaks();
#endif
    static void CreateAnimTable(xAnimTable* table);

    virtual bool SystemEvent(xBase* from, xBase* to, U32 to_event, const F32* to_param, xBase* to_param_widget, U32 to_param_widget_id);
    virtual void SetupStateTranstitionTests();
    virtual S32 GetInitialStateEnum();
    virtual zCompStateMachineTable* GetStateTable();
};

#endif
