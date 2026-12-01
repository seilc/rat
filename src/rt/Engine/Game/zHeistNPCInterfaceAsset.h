#ifndef ZHEISTNPCINTERFACEASSET_H
#define ZHEISTNPCINTERFACEASSET_H

#include "xDynAsset.h"

struct zHeistNPCDetectorEnemyInterfaceAsset : xDynAsset
{
    enum { VERSION = 6 };

    U32 objId;
    U32 startingMovePointId;
    F32 detectionRadius;
    F32 detectionFOV;
    F32 alertRadius;
    F32 alertFOV;
    F32 detectionHeight;
    F32 detectBelowDist;
    F32 speed;
    S32 renderFOVLines;
};

struct zHeistNPCDetectorViewBlockerAsset : xDynAsset
{
    enum { VERSION = 2 };

    U32 blockerObjectId;
    F32 blockerRadius;
    F32 safeAreaLength;
    F32 safeAreaHeight;
};

struct zHeistGangMemberInterfaceAsset : xDynAsset
{
    enum { VERSION = 1 };

    U32 gangMemberId;
    U32 startingPathId;
    F32 speed;
};

#endif
