#ifndef ZNPCINTERESTPOINTERASSET_H
#define ZNPCINTERESTPOINTERASSET_H

#include "xDynAsset.h"
#include "xVec3.h"

namespace zNPC {

struct zNPCInterestPointerAsset : xDynAsset
{
    enum { VERSION = 1 };

    xVec3 location;
    F32 yaw;
    F32 pitch;
    F32 roll;
    U32 interestType;
};

}

#endif
