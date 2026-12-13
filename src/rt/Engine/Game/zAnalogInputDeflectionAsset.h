#ifndef ZANALOGINPUTDEFLECTIONASSET_H
#define ZANALOGINPUTDEFLECTIONASSET_H

#include "xDynAsset.h"

#define MAX_DEFLECTION_OUTPUTS ((U32)2) // GUESSED NAME

struct zAnalogInputDeflectionAsset : xDynAsset
{
    enum { VERSION = 1 };

    U32 stick;
    U32 axis;
    U32 outputID[MAX_DEFLECTION_OUTPUTS];
};

#endif
