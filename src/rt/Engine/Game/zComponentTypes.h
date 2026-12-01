#ifndef ZCOMPONENTTYPES_H
#define ZCOMPONENTTYPES_H

enum eCompType
{
    eCompType_Unknown = -1,
    eCompType_Logic_Alarmer,
    eCompType_Logic_Thief,
    eCompType_Logic_SwarmMember,
    eCompType_Logic_Waiter,
    eCompType_Logic_StirringPlayer,
    eCompType_Logic_StirringRemy,
    eCompType_Logic_LeftArm,
    eCompType_Logic_RightArm,
    eCompType_Logic_PourNSwirl,
    eCompType_Logic_SpringBoard,
    eCompType_Logic_ContextSensitive,
    eCompType_Logic_AnimViewer,
    eCompType_Logic_SwarmBug,
    eCompType_Logic_SwarmOwl,
    eCompType_Logic_Simpleton,
    eCompType_Logic_InstaKill,
    eCompType_NPCEntity_Default,
    eCompType_Steering_Basic,
    eCompType_Steering_Flocking,
    eCompType_Steering_FlockingBrain,
    eCompType_Steering_Generic,
    eCompType_Perception,
    eCompType_Sound_Basic,
    eCompType_Combat_Default,
    eCompCount
};

void zComponentTypes_Startup();
void zComponentTypes_Shutdown();
void zComponentTypes_SceneInit();
void zComponentTypes_SceneExit();
#if DEBUG || RELEASE
void zComponentTypes_SetupDebugServices();
#endif

#endif
