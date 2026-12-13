#ifndef ZANALOGINPUTDIRECTIONASSET_H
#define ZANALOGINPUTDIRECTIONASSET_H

#include "xDynAsset.h"

#define MAX_DIRECTION_OUTPUTS ((U32)2) // GUESSED NAME

struct zAnalogInputDirectionAsset : xDynAsset
{
    enum { VERSION = 1 };

    U32 stick;
    U32 outputID[MAX_DIRECTION_OUTPUTS];
};

#endif
