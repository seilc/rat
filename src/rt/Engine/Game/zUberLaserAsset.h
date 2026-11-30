#ifndef ZUBERLASERASSET_H
#define ZUBERLASERASSET_H

#include "xDynAsset.h"

struct zUberLaserAsset : xDynAsset
{
    static const S32 VERSION = 1;

    U32 marker_start_id;
    U32 marker_end_id;
    F32 time;
};

#endif
