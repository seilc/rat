#include "xCommon.h"
#include "zComponentTypes.h"

#include "zComponentPool.h"
#include "zCompCombat.h"
#include "zCompLogicAnimViewer.h"
#include "zCompLogicContextSensitive.h"
#include "zCompLogicLeftArm.h"
#include "zCompLogicPourNSwirl.h"
#include "zCompLogicRightArm.h"
#include "zCompLogicSimpleton.h"
#include "zCompLogicSpringBoard.h"
#include "zCompLogicStirringPlayer.h"
#include "zCompLogicStirringRemy.h"
#include "zCompLogicSwarmBug.h"
#include "zCompLogicSwarmMember.h"
#include "zCompLogicSwarmOwl.h"
#include "zCompLogicWaiter.h"
#include "zCompPerception.h"
#include "zCompPerceptionParams.h"
#include "zCompSound.h"
#include "zCompSteeringBasic.h"
#include "zCompSteeringFlocking.h"
#include "zCompSteeringFlockingBrain.h"
#include "zCompSteeringGeneric.h"
#include "zICompNPCEntity.h"
#include "zNPCThief.h"
#if RT_FIRST_PLAYABLE
#include "zCompLogicAlarmer.h"
#include "zCompLogicInstaKill.h"
#else
#include "zNPCAlarmer.h"
#include "zNPCInstaKill.h"
#endif
#if DEBUG || RELEASE
#include "zPad.h"
#endif

// GUESSED NAMES
typedef zComponentPool<zCompSteeringBasic, zICompSteering, zNPCBase> zCompSteeringBasicPool;
typedef zComponentPool<zCompSteeringFlockingBrain, zICompSteering, zNPCBase> zCompSteeringFlockingBrainPool;
typedef zComponentPool<zCompSteeringFlocking, zICompSteering, zNPCBase> zCompSteeringFlockingPool;
typedef zComponentPool<zCompSteeringGeneric, zICompSteering, zNPCBase> zCompSteeringGenericPool;
typedef zComponentPool<zICompNPCEntity, zICompNPCEntity, zNPCBase> zICompNPCEntityPool;
typedef zComponentPool<zCompPerception, zICompPerception, zNPCBase> zCompPerceptionPool;
typedef zComponentPool<zCompLogicSwarmMember, zICompLogic, zNPCBase> zCompLogicSwarmMemberPool;
typedef zComponentPool<zCompLogicThief, zICompLogic, zNPCBase> zCompLogicThiefPool;
typedef zComponentPool<zCompLogicAlarmer, zICompLogic, zNPCBase> zCompLogicAlarmerPool;
typedef zComponentPool<zCompLogicWaiter, zICompLogic, zNPCBase> zCompLogicWaiterPool;
typedef zComponentPool<zCompLogicStirringPlayer, zICompLogic, zNPCBase> zCompLogicStirringPlayerPool;
typedef zComponentPool<zCompLogicStirringRemy, zICompLogic, zNPCBase> zCompLogicStirringRemyPool;
typedef zComponentPool<zCompLogicLeftArm, zICompLogic, zNPCBase> zCompLogicLeftArmPool;
typedef zComponentPool<zCompLogicRightArm, zICompLogic, zNPCBase> zCompLogicRightArmPool;
typedef zComponentPool<zCompLogicPourNSwirl, zICompLogic, zNPCBase> zCompLogicPourNSwirlPool;
typedef zComponentPool<zCompLogicSpringBoard, zICompLogic, zNPCBase> zCompLogicSpringBoardPool;
typedef zComponentPool<zCompLogicContextSensitive, zICompLogic, zNPCBase> zCompLogicContextSensitivePool;
typedef zComponentPool<zCompLogicAnimViewer, zICompLogic, zNPCBase> zCompLogicAnimViewerPool;
typedef zComponentPool<zCompLogicSwarmOwl, zICompLogic, zNPCBase> zCompLogicSwarmOwlPool;
typedef zComponentPool<zCompLogicSwarmBug, zICompLogic, zNPCBase> zCompLogicSwarmBugPool;
typedef zComponentPool<zCompLogicSimpleton, zICompLogic, zNPCBase> zCompLogicSimpletonPool;
typedef zComponentPool<zCompLogicInstaKill, zICompLogic, zNPCBase> zCompLogicInstaKillPool;
typedef zComponentPool<zCompSound, zICompSound, zNPCBase> zCompSoundPool;
typedef zComponentPool<zCompCombat, zICompCombat, zNPCBase> zCompCombatPool;

struct zComponentTypesTable
{
    eCompType componentType;
    S32 componentPoolSize;
    void (*initializeFunction)(S32);
    void (*deInitializeFunction)();
#if !RT_FIRST_PLAYABLE
    void (*paramsInitializeFunction)();
#endif
#if DEBUG || RELEASE
    const char* name;
    void (*fillDebugStatsFunction)(zComponentTypesTable*);
#if RT_FIRST_PLAYABLE
    void (*addTweaksFunction)();
#endif
    S32 PoolUsage;
    S32 PoolTotal;
    S32 MemPerComp;
    S32 MemoryTotal;
#endif
};

#if DEBUG || RELEASE
template <class T>
void zComponentTypes_FillDebugStats(zComponentTypesTable* tableEntry);
#endif

#if RT_FIRST_PLAYABLE
static zComponentTypesTable gComponentTypesTable[] = {
    { eCompType_Logic_Alarmer, 10, zCompLogicAlarmerPool::Initialize, zCompLogicAlarmerPool::DeInitialize, "Alarmer Logic", zComponentTypes_FillDebugStats<zCompLogicAlarmerPool>, NULL },
    { eCompType_Logic_Thief, 10, zCompLogicThiefPool::Initialize, zCompLogicThiefPool::DeInitialize, "Thief Logic", zComponentTypes_FillDebugStats<zCompLogicThiefPool>, NULL },
    { eCompType_Logic_SwarmMember, 100, zCompLogicSwarmMemberPool::Initialize, zCompLogicSwarmMemberPool::DeInitialize, "Swarm Member Logic", zComponentTypes_FillDebugStats<zCompLogicSwarmMemberPool>, NULL },
    { eCompType_Logic_Waiter, 10, zCompLogicWaiterPool::Initialize, zCompLogicWaiterPool::DeInitialize, "Waiter Logic", zComponentTypes_FillDebugStats<zCompLogicWaiterPool>, zCompLogicWaiter::AddStaticTweaks },
    { eCompType_Logic_StirringPlayer, 10, zCompLogicStirringPlayerPool::Initialize, zCompLogicStirringPlayerPool::DeInitialize, "Stirring Player Logic", zComponentTypes_FillDebugStats<zCompLogicStirringPlayerPool>, zCompLogicStirringPlayer::AddStaticTweaks },
    { eCompType_Logic_StirringRemy, 10, zCompLogicStirringRemyPool::Initialize, zCompLogicStirringRemyPool::DeInitialize, "Stirring Remy Logic", zComponentTypes_FillDebugStats<zCompLogicStirringRemyPool>, zCompLogicStirringRemy::AddStaticTweaks },
    { eCompType_Logic_LeftArm, 10, zCompLogicLeftArmPool::Initialize, zCompLogicLeftArmPool::DeInitialize, "Left Arm Logic", zComponentTypes_FillDebugStats<zCompLogicLeftArmPool>, zCompLogicLeftArm::AddStaticTweaks },
    { eCompType_Logic_RightArm, 10, zCompLogicRightArmPool::Initialize, zCompLogicRightArmPool::DeInitialize, "Right Arm Logic", zComponentTypes_FillDebugStats<zCompLogicRightArmPool>, zCompLogicRightArm::AddStaticTweaks },
    { eCompType_Logic_PourNSwirl, 10, zCompLogicPourNSwirlPool::Initialize, zCompLogicPourNSwirlPool::DeInitialize, "PourNSwirl Logic", zComponentTypes_FillDebugStats<zCompLogicPourNSwirlPool>, NULL },
    { eCompType_Logic_SpringBoard, 10, zCompLogicSpringBoardPool::Initialize, zCompLogicSpringBoardPool::DeInitialize, "Spring Board Logic", zComponentTypes_FillDebugStats<zCompLogicSpringBoardPool>, NULL },
    { eCompType_Logic_ContextSensitive, 10, zCompLogicContextSensitivePool::Initialize, zCompLogicContextSensitivePool::DeInitialize, "Context Sen. Logic", zComponentTypes_FillDebugStats<zCompLogicContextSensitivePool>, NULL },
    { eCompType_Logic_AnimViewer, 1, zCompLogicAnimViewerPool::Initialize, zCompLogicAnimViewerPool::DeInitialize, "AnimViewer Logic", zComponentTypes_FillDebugStats<zCompLogicAnimViewerPool>, NULL },
    { eCompType_Logic_SwarmBug, 10, zCompLogicSwarmBugPool::Initialize, zCompLogicSwarmBugPool::DeInitialize, "Swarm Bug Logic", zComponentTypes_FillDebugStats<zCompLogicSwarmBugPool>, NULL },
    { eCompType_Logic_SwarmOwl, 10, zCompLogicSwarmOwlPool::Initialize, zCompLogicSwarmOwlPool::DeInitialize, "Swarm Owl Logic", zComponentTypes_FillDebugStats<zCompLogicSwarmOwlPool>, NULL },
    { eCompType_Logic_Simpleton, 10, zCompLogicSimpletonPool::Initialize, zCompLogicSimpletonPool::DeInitialize, "Simpleton Logic", zComponentTypes_FillDebugStats<zCompLogicSimpletonPool>, NULL },
    { eCompType_Logic_InstaKill, 10, zCompLogicInstaKillPool::Initialize, zCompLogicInstaKillPool::DeInitialize, "InstaKill Logic", zComponentTypes_FillDebugStats<zCompLogicInstaKillPool>, NULL },
    { eCompType_NPCEntity_Default, 150, zICompNPCEntityPool::Initialize, zICompNPCEntityPool::DeInitialize, "NPC Entity", zComponentTypes_FillDebugStats<zICompNPCEntityPool>, NULL },
    { eCompType_Steering_Basic, 50, zCompSteeringBasicPool::Initialize, zCompSteeringBasicPool::DeInitialize, "Steering Basic", zComponentTypes_FillDebugStats<zCompSteeringBasicPool>, zCompSteeringBasic::AddStaticTweaks },
    { eCompType_Steering_Flocking, 100, zCompSteeringFlockingPool::Initialize, zCompSteeringFlockingPool::DeInitialize, "Steering Flock", zComponentTypes_FillDebugStats<zCompSteeringFlockingPool>, zCompSteeringFlocking::AddStaticTweaks },
    { eCompType_Steering_FlockingBrain, 20, zCompSteeringFlockingBrainPool::Initialize, zCompSteeringFlockingBrainPool::DeInitialize, "Steering Flock Brain", zComponentTypes_FillDebugStats<zCompSteeringFlockingBrainPool>, NULL },
    { eCompType_Steering_Generic, 10, zCompSteeringGenericPool::Initialize, zCompSteeringGenericPool::DeInitialize, "Steering Generic", zComponentTypes_FillDebugStats<zCompSteeringGenericPool>, zCompSteeringGeneric::AddStaticTweaks },
    { eCompType_Perception, 10, zCompPerceptionPool::Initialize, zCompPerceptionPool::DeInitialize, "Perception Generic", zComponentTypes_FillDebugStats<zCompPerceptionPool>, NULL },
    { eCompType_Sound_Basic, 20, zCompSoundPool::Initialize, zCompSoundPool::DeInitialize, "Sound Basic", zComponentTypes_FillDebugStats<zCompSoundPool>, NULL },
    { eCompType_Combat_Default, 10, zCompCombatPool::Initialize, zCompCombatPool::DeInitialize, "Combat Default", zComponentTypes_FillDebugStats<zCompCombatPool>, NULL },
    { eCompCount }
};
#else
static zComponentTypesTable gComponentTypesTable[] = {
    { eCompType_Logic_Alarmer, 10, zCompLogicAlarmerPool::Initialize, zCompLogicAlarmerPool::DeInitialize, NULL,
#if DEBUG || RELEASE
      "Alarmer Logic", zComponentTypes_FillDebugStats<zCompLogicAlarmerPool>,
#endif
    },
    { eCompType_Logic_Thief, 10, zCompLogicThiefPool::Initialize, zCompLogicThiefPool::DeInitialize, NULL,
#if DEBUG || RELEASE
      "Thief Logic", zComponentTypes_FillDebugStats<zCompLogicThiefPool>,
#endif
    },
    { eCompType_Logic_SwarmMember, 100, zCompLogicSwarmMemberPool::Initialize, zCompLogicSwarmMemberPool::DeInitialize, NULL,
#if DEBUG || RELEASE
      "Swarm Member Logic", zComponentTypes_FillDebugStats<zCompLogicSwarmMemberPool>,
#endif
    },
    { eCompType_Logic_Waiter, 10, zCompLogicWaiterPool::Initialize, zCompLogicWaiterPool::DeInitialize, NULL,
#if DEBUG || RELEASE
      "Waiter Logic", zComponentTypes_FillDebugStats<zCompLogicWaiterPool>,
#endif
    },
    { eCompType_Logic_StirringPlayer, 10, zCompLogicStirringPlayerPool::Initialize, zCompLogicStirringPlayerPool::DeInitialize, NULL,
#if DEBUG || RELEASE
      "Stirring Player Logic", zComponentTypes_FillDebugStats<zCompLogicStirringPlayerPool>,
#endif
    },
    { eCompType_Logic_StirringRemy, 10, zCompLogicStirringRemyPool::Initialize, zCompLogicStirringRemyPool::DeInitialize, NULL,
#if DEBUG || RELEASE
      "Stirring Remy Logic", zComponentTypes_FillDebugStats<zCompLogicStirringRemyPool>,
#endif
    },
    { eCompType_Logic_LeftArm, 10, zCompLogicLeftArmPool::Initialize, zCompLogicLeftArmPool::DeInitialize, NULL,
#if DEBUG || RELEASE
      "Left Arm Logic", zComponentTypes_FillDebugStats<zCompLogicLeftArmPool>,
#endif
    },
    { eCompType_Logic_RightArm, 10, zCompLogicRightArmPool::Initialize, zCompLogicRightArmPool::DeInitialize, NULL,
#if DEBUG || RELEASE
      "Right Arm Logic", zComponentTypes_FillDebugStats<zCompLogicRightArmPool>,
#endif
    },
    { eCompType_Logic_PourNSwirl, 10, zCompLogicPourNSwirlPool::Initialize, zCompLogicPourNSwirlPool::DeInitialize, NULL,
#if DEBUG || RELEASE
      "PourNSwirl Logic", zComponentTypes_FillDebugStats<zCompLogicPourNSwirlPool>,
#endif
    },
    { eCompType_Logic_SpringBoard, 10, zCompLogicSpringBoardPool::Initialize, zCompLogicSpringBoardPool::DeInitialize, NULL,
#if DEBUG || RELEASE
      "Spring Board Logic", zComponentTypes_FillDebugStats<zCompLogicSpringBoardPool>,
#endif
    },
    { eCompType_Logic_ContextSensitive, 10, zCompLogicContextSensitivePool::Initialize, zCompLogicContextSensitivePool::DeInitialize, NULL,
#if DEBUG || RELEASE
      "Context Sen. Logic", zComponentTypes_FillDebugStats<zCompLogicContextSensitivePool>,
#endif
    },
    { eCompType_Logic_AnimViewer, 1, zCompLogicAnimViewerPool::Initialize, zCompLogicAnimViewerPool::DeInitialize, NULL,
#if DEBUG || RELEASE
      "AnimViewer Logic", zComponentTypes_FillDebugStats<zCompLogicAnimViewerPool>,
#endif
    },
    { eCompType_Logic_SwarmBug, 10, zCompLogicSwarmBugPool::Initialize, zCompLogicSwarmBugPool::DeInitialize, NULL,
#if DEBUG || RELEASE
      "Swarm Bug Logic", zComponentTypes_FillDebugStats<zCompLogicSwarmBugPool>,
#endif
    },
    { eCompType_Logic_SwarmOwl, 10, zCompLogicSwarmOwlPool::Initialize, zCompLogicSwarmOwlPool::DeInitialize, NULL,
#if DEBUG || RELEASE
      "Swarm Owl Logic", zComponentTypes_FillDebugStats<zCompLogicSwarmOwlPool>,
#endif
    },
    { eCompType_Logic_Simpleton, 10, zCompLogicSimpletonPool::Initialize, zCompLogicSimpletonPool::DeInitialize, NULL,
#if DEBUG || RELEASE
      "Simpleton Logic", zComponentTypes_FillDebugStats<zCompLogicSimpletonPool>,
#endif
    },
    { eCompType_Logic_InstaKill, 10, zCompLogicInstaKillPool::Initialize, zCompLogicInstaKillPool::DeInitialize, NULL,
#if DEBUG || RELEASE
      "InstaKill Logic", zComponentTypes_FillDebugStats<zCompLogicInstaKillPool>,
#endif
    },
    { eCompType_NPCEntity_Default, 150, zICompNPCEntityPool::Initialize, zICompNPCEntityPool::DeInitialize, NULL,
#if DEBUG || RELEASE
      "NPC Entity", zComponentTypes_FillDebugStats<zICompNPCEntityPool>,
#endif
    },
    { eCompType_Steering_Basic, 50, zCompSteeringBasicPool::Initialize, zCompSteeringBasicPool::DeInitialize, NULL,
#if DEBUG || RELEASE
      "Steering Basic", zComponentTypes_FillDebugStats<zCompSteeringBasicPool>,
#endif
    },
    { eCompType_Steering_Flocking, 100, zCompSteeringFlockingPool::Initialize, zCompSteeringFlockingPool::DeInitialize, NULL,
#if DEBUG || RELEASE
      "Steering Flock", zComponentTypes_FillDebugStats<zCompSteeringFlockingPool>,
#endif
    },
    { eCompType_Steering_FlockingBrain, 20, zCompSteeringFlockingBrainPool::Initialize, zCompSteeringFlockingBrainPool::DeInitialize, NULL,
#if DEBUG || RELEASE
      "Steering Flock Brain", zComponentTypes_FillDebugStats<zCompSteeringFlockingBrainPool>,
#endif
    },
    { eCompType_Steering_Generic, 10, zCompSteeringGenericPool::Initialize, zCompSteeringGenericPool::DeInitialize, NULL,
#if DEBUG || RELEASE
      "Steering Generic", zComponentTypes_FillDebugStats<zCompSteeringGenericPool>,
#endif
    },
    { eCompType_Perception, 10, zCompPerceptionPool::Initialize, zCompPerceptionPool::DeInitialize, zCompPerceptionParams::InitializeDefaults,
#if DEBUG || RELEASE
      "Perception Generic", zComponentTypes_FillDebugStats<zCompPerceptionPool>,
#endif
    },
    { eCompType_Sound_Basic, 20, zCompSoundPool::Initialize, zCompSoundPool::DeInitialize, NULL,
#if DEBUG || RELEASE
      "Sound Basic", zComponentTypes_FillDebugStats<zCompSoundPool>,
#endif
    },
    { eCompType_Combat_Default, 10, zCompCombatPool::Initialize, zCompCombatPool::DeInitialize, NULL,
#if DEBUG || RELEASE
      "Combat Default", zComponentTypes_FillDebugStats<zCompCombatPool>,
#endif
    },
    { eCompCount }
};
#endif

void zComponentTypes_Startup()
{
    zComponentTypesTable* tableEntry = gComponentTypesTable;

    S32 i = 0;
    while (tableEntry->componentType != eCompCount) {
        xASSERT_FMT_L(RT_FIRST_PLAYABLE ? 142 : 150, (eCompType)i==tableEntry->componentType, "Components table is not in the same order with the components enums. This will cause problems!");
        tableEntry++;
        i++;
    }

    xASSERT_FMT_L(RT_FIRST_PLAYABLE ? 148 : 156, (eCompType)i==eCompCount, "Components table is not complete. The number of enums and the table entries doesn't match!");

    tableEntry = gComponentTypesTable;
    while (tableEntry->componentType != eCompCount) {
#if RT_FIRST_PLAYABLE
        if (tableEntry->addTweaksFunction) {
            tableEntry->addTweaksFunction();
        }
#else
        if (tableEntry->paramsInitializeFunction) {
            tableEntry->paramsInitializeFunction();
        }
#endif
        tableEntry++;
    }
}

void zComponentTypes_Shutdown()
{
}

void zComponentTypes_SceneInit()
{
    zComponentTypesTable* tableEntry = gComponentTypesTable;

    while (tableEntry->componentType != eCompCount) {
        xASSERT_L(RT_FIRST_PLAYABLE ? 175 : 181, tableEntry->initializeFunction);
        tableEntry->initializeFunction(tableEntry->componentPoolSize);
        tableEntry++;
    }

#if DEBUG || RELEASE
    zComponentTypes_SetupDebugServices();
#endif
}

void zComponentTypes_SceneExit()
{
    zComponentTypesTable* tableEntry = gComponentTypesTable;
    while (tableEntry->componentType != eCompCount) {
        // BUG: asserts initializeFunction, not deInitializeFunction
        xASSERT_L(RT_FIRST_PLAYABLE ? 193 : 199, tableEntry->initializeFunction);
        tableEntry->deInitializeFunction();
        tableEntry++;
    }
}

#if DEBUG || RELEASE
static S32 sComponentTypes_DebugCurLine;

static void zComponentTypes_DebugRender()
{
    gComponentTypesTable[eCompCount].MemoryTotal = 0;

    zComponentTypesTable* tableEntry = gComponentTypesTable;
    while (tableEntry->componentType != eCompCount) {
        tableEntry->fillDebugStatsFunction(tableEntry);
        gComponentTypesTable[eCompCount].MemoryTotal += tableEntry->MemoryTotal;
        tableEntry++;
    }

    xprintf("\n");
    xprintf("Name                  Pool     Mem Usage\n");
    xprintf("                      used/all perComp/All\n");
    xprintf("--------------------- -------- -------------\n");

    S32 LastLine = sComponentTypes_DebugCurLine + 15;
    if (LastLine > eCompCount) {
        LastLine = eCompCount;
    }

    for (S32 i = sComponentTypes_DebugCurLine; i < LastLine; i++) {
        xprintf(
            "%-22s %3d/%-3d% 5db/%3dK\n",
            gComponentTypesTable[i].name,
            gComponentTypesTable[i].PoolUsage,
            gComponentTypesTable[i].PoolTotal,
            gComponentTypesTable[i].MemPerComp,
            gComponentTypesTable[i].MemoryTotal / 1024);
    }

    xprintf("--------------------- -------- -------------\n");
    xprintf("               Total Mem Used:     %5dK\n", gComponentTypesTable[eCompCount].MemoryTotal / 1024);
}

static void zComponentTypes_DebugInput()
{
    if (zPad::GetDebugPad()->On(k_XPAD_UP) && sComponentTypes_DebugCurLine > 0) {
        sComponentTypes_DebugCurLine--;
    }
    else if (zPad::GetDebugPad()->On(k_XPAD_DOWN) && sComponentTypes_DebugCurLine < eCompCount) {
        sComponentTypes_DebugCurLine++;
    }
}

static void zComponentTypes_DebugCB()
{
    zComponentTypes_DebugRender();
    zComponentTypes_DebugInput();
}

void zComponentTypes_SetupDebugServices()
{
    xDebugModeRegisterCallback(5, zComponentTypes_DebugCB);
}

template <class T>
void zComponentTypes_FillDebugStats(zComponentTypesTable* tableEntry)
{
    tableEntry->PoolUsage = T::GetPoolUsage();
    tableEntry->PoolTotal = T::GetPoolSize();
    tableEntry->MemPerComp = T::GetMemUsagePerComponent();
    tableEntry->MemoryTotal = T::GetMemUsage();
}
#endif
