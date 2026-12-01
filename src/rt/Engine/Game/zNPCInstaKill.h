#ifndef ZNPCINSTAKILL_H
#define ZNPCINSTAKILL_H

#include "zNPCBase.h"
#if !RT_FIRST_PLAYABLE
#include "zCompStateMachine.h"
#endif

#if RT_FIRST_PLAYABLE
struct xAnimTable;
class zCompSteeringGenericParams;
class zCompPerceptionParams;
class zICompNPCEntityParams;
#endif

class zNPCInstaKill : public zNPCBase
{
public:
    static void CompParametersInit();
#if RT_FIRST_PLAYABLE
    static void CreateAnimTable(xAnimTable* table);
    static void InitCombatDamage();
#endif
#if DEBUG || RELEASE
    static void AddTweaks(const char* branchString);
#endif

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
    static zCompSteeringGenericParams sSteeringAlertParams;
    static zCompSteeringGenericParams sSteeringChaseParams;
#endif
};

#if !RT_FIRST_PLAYABLE
class zCompLogicInstaKill : public zCompStateMachine
{
public:
    xVec3 zoneCenter;

    virtual void AllAttached();
    virtual void NPCGetsDamage(const zCombatDamageInfo&) {}
    virtual void NPCGivesDamage(xEnt*, const zCombatDamageInfo&) {}
#if (DEBUG || RELEASE) && !RT_FIRST_PLAYABLE
    static void AddStaticTweaks() {}
#endif
    virtual S32 GetInitialStateEnum();
    virtual zCompStateMachineTable* GetStateTable();
    virtual void SetupStateTranstitionTests();
};
#endif

#endif
