#ifndef ZNPCASSETWAITER_H
#define ZNPCASSETWAITER_H

#include "zNPCAsset.h"

struct zNPCAssetWaiter : zNPCAssetRATS
{
    enum { VERSION = 2 };

    U32 firstMovePoint;
};

#endif
