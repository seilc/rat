#ifndef ZINTERACTIONASSET_H
#define ZINTERACTIONASSET_H

#include "xDynAsset.h"
#include "xVec3.h"

struct zInteractionAsset : xDynAsset
{
    bool initiallyActive;
    bool initiallyAvailable;
};

struct zTriggerInteractionAsset : zInteractionAsset
{
    U32 triggerID;
};

struct zSwitchLeverAsset : zTriggerInteractionAsset
{
    enum { VERSION = 3 };

    xVec3 location;
    F32 yaw;
    U32 modelID;
    U32 offIdleAnimID;
    U32 onIdleAnimID;
    U32 switchOffAnimID;
    U32 switchOnAnimID;
    U32 lightID;
    U32 sparkOffID;
    U32 sparkOnID;
    bool initiallyOn;
};

struct zLaunchAsset : zInteractionAsset
{
    enum { VERSION = 3 };

    U32 launchType;
    U32 launchObject;
    U32 targetAsset;
    F32 gravity;
    F32 height;
};

#endif
