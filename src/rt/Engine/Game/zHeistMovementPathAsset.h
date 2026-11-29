#ifndef ZHEISTMOVEMENTPATHASSET_H
#define ZHEISTMOVEMENTPATHASSET_H

#include "xDynAsset.h"

#define MAX_CONNECTING_PATHS 3

struct zHeistMovementPathAsset : xDynAsset
{
    enum { VERSION = 2 };

    U32 startingPointId;
    U32 endingPointId;
    U32 connectStartPathIds[MAX_CONNECTING_PATHS];
    U32 connectEndPathIds[MAX_CONNECTING_PATHS];
    U32 gangMemberDetectionPointId;
    U32 enemyDetectionPointId;
};

#endif
