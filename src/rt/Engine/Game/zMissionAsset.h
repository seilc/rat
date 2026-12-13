#ifndef ZMISSIONASSET_H
#define ZMISSIONASSET_H

#include "xDynAsset.h"

// GUESSED NAMES
#define MAX_REQUIRED_TASKS ((U32)16)
#define MAX_REQUIRED_MISSIONS ((U32)4)
#define MAX_MISSION_TASKS ((U32)16)

enum ezTaskAvailability
{
    eTS_Unavailable,
    eTS_Available
};

struct zTaskAsset : xDynAsset
{
    static const S32 VERSION = 2;

    U32 checkpointID;
    bool required;
    ezTaskAvailability initialAvailability;
    U32 requiredTask[MAX_REQUIRED_TASKS];
};

enum ezMissionStatus
{
    eMS_Locked,
    eMS_Unlocked,
    eMS_Completed
};

struct zMissionAsset : xDynAsset
{
    static const S32 VERSION = 2;

    U32 requiredMission[MAX_REQUIRED_MISSIONS];
    ezMissionStatus initialLockStatus;
    U8 onceOnly;
    U8 loadInSlot;
    U32 task[MAX_MISSION_TASKS];
    U32 externalLoadID;
};

#endif
