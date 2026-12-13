#ifndef ZRUBBLEGENERATORASSET_H
#define ZRUBBLEGENERATORASSET_H

#include "xDynAsset.h"
#include "xSnd.h"

enum zRubbleLandType
{
    ezRubbleLandType_None,
    ezRubbleLandType_Dust,
    ezRubbleLandType_ForceSize = FORCEENUMSIZEINT
};

// zRubbleGeneratorAsset::flags
// GUESSED NAMES
#define k_ZRUBBLEGENERATORASSET_FROZEN_OBJECT_FOUNTAIN 0x1
#define k_ZRUBBLEGENERATORASSET_START_ON 0x2
#define k_ZRUBBLEGENERATORASSET_INITIAL_GENERATION 0x4
#define k_ZRUBBLEGENERATORASSET_NPC_COLLISION 0x8
#define k_ZRUBBLEGENERATORASSET_SPHERICAL_RUBBLE 0x10
#define k_ZRUBBLEGENERATORASSET_SMASH_ME_PLEASE 0x20

struct zRubbleGeneratorAsset : xDynAsset
{
    enum { VERSION = 8 };

    U32 flags;
    U32 spawnFrom;
    U32 spawnTo;
    U32 modelCount;
    U32 modelOffset;
    F32 spawnRate;
    U32 spawnLimit;
    F32 minLaunchAngle;
    F32 maxLaunchAngle;
    F32 minBouncesDistRatio;
    F32 maxBouncesDistRatio;
    F32 minRotations;
    F32 maxRotations;
    zRubbleLandType landEffectType;
    U32 repeatType;
    union
    {
        U32 launchSoundGroupId;
        xSndGroupHandle launchSoundGroup;
    };
    union
    {
        U32 landSoundGroupId;
        xSndGroupHandle landSoundGroup;
    };
};

#endif
