#ifndef ZANIMLISTASSET_H
#define ZANIMLISTASSET_H

#include "types.h"

#define ZANIMLIST_NUM 10

struct zAnimListAsset
{
    U32 ids[ZANIMLIST_NUM];
    U32 stateHashes[ZANIMLIST_NUM];
    bool hasPhysics[ZANIMLIST_NUM];
};

#endif
