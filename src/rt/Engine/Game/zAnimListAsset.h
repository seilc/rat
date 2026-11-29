#ifndef ZANIMLISTASSET_H
#define ZANIMLISTASSET_H

#include "types.h"

#define MAX_ANIM_LIST_ANIMS 10

struct zAnimListAsset
{
    U32 ids[MAX_ANIM_LIST_ANIMS];
    U32 stateHashes[MAX_ANIM_LIST_ANIMS];
    bool hasPhysics[MAX_ANIM_LIST_ANIMS];
};

#endif
