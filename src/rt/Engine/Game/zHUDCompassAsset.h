#ifndef ZHUDCOMPASSASSET_H
#define ZHUDCOMPASSASSET_H

#include "xDynAsset.h"
#include "xVec3.h"

struct zHUDCompassSystemAsset : xDynAsset
{
    enum { VERSION = 3 };

    F32 radius;
    F32 centerY;
    F32 centerX;
    U32 textureId;
    F32 maxDistance;
    F32 minBeadSize;
    F32 maxBeadSize;
    U32 systemOpacity;
    U32 beadOpacity;
};

struct zHUDCompassObjectAsset : xDynAsset
{
    enum { VERSION = 1 };

    U32 objectId;
    xVec3 location;
    U32 textureId;
    U32 compassSystemId;
};

#endif
