#ifndef ZNPCASSETTHIEF_H
#define ZNPCASSETTHIEF_H

#include "zNPCAsset.h"

struct zNPCAssetThief : zNPCAssetRATS
{
    enum { VERSION = 4 };

    U32 firstMovePoint;
    U32 attractor;
    U32 hideCirclesGroup;
};

#endif
