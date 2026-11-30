#ifndef ZNPCASSETCONTEXTSENSITIVE_H
#define ZNPCASSETCONTEXTSENSITIVE_H

#include "zNPCAsset.h"

struct zNPCAssetContextSensitive : zNPCAssetRATS
{
    enum { VERSION = 1 };

    U32 firstMovePoint;
};

#endif
