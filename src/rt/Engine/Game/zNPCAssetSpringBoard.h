#ifndef ZNPCASSETSPRINGBOARD_H
#define ZNPCASSETSPRINGBOARD_H

#include "zNPCAsset.h"

struct zNPCAssetSpringBoard : zNPCAssetRATS
{
    enum { VERSION = 1 };

    U32 firstMovePoint;
};

#endif
