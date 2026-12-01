#ifndef ZNPCALARMER_H
#define ZNPCALARMER_H

#include "zNPCBase.h"
#if !RT_FIRST_PLAYABLE
#include "zICompLogic.h"
#endif

struct xAnimTable;
#if RT_FIRST_PLAYABLE
class zCompSteeringGenericParams;
class zCompPerceptionParams;
class zICompNPCEntityParams;
#endif

class zNPCAlarmer : public zNPCBase
{
public:
#if RT_FIRST_PLAYABLE
    static void CompParametersInit();
    static void AddTweaks(const char*); // UNUSED
#endif
    static void CreateAnimTable(xAnimTable* table);

    virtual bool Activate();
#if !RT_FIRST_PLAYABLE
    virtual void Deactivate();
#endif
    virtual void Update(xScene* xscn, F32 dt);
    virtual void Render();

#if RT_FIRST_PLAYABLE
    static zICompNPCEntityParams sEntParams;
    static zCompPerceptionParams sPerceptionParams;
    static zCompSteeringGenericParams sSteeringPatrolParams;
#endif
};

#if !RT_FIRST_PLAYABLE
class zCompLogicAlarmer : public zICompLogic
{
public:
    enum eAlarmerStates
    {
        eAlarmerStates_None = -1,
        eAlarmerStates_SearchPlayer,
        eAlarmerStates_ActivatingAlarm,
        eAlarmerStates_Alarm,
        eAlarmerStates_DeactivatingAlarm
    };

    zCompLogicAlarmer() {}

#if (DEBUG || RELEASE) && !RT_FIRST_PLAYABLE
    static void AddStaticTweaks();
#endif

    virtual void Attached();
    virtual void AllAttached() {}
    virtual void Detached() {}
    virtual void Update(xScene*, F32);
    virtual bool SystemEvent(xBase*, xBase*, U32, const F32*, xBase*, U32) { return false; }
    virtual F32 GetMaxMoveSpeed() { return 5.0f; }

    void ChangeState(eAlarmerStates nextState);

private:
    eAlarmerStates curState;
};
#endif

#endif
