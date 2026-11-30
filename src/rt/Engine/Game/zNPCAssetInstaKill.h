#ifndef ZNPCASSETINSTAKILL_H
#define ZNPCASSETINSTAKILL_H

#include "zNPCAsset.h"

struct zNPCAssetInstaKill : zNPCAssetRATS
{
    enum { VERSION = 2 };

    U32 firstMovePoint;
};

#endif
