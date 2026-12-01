#ifndef ZANALOGINPUTTWIDDLERASSET_H
#define ZANALOGINPUTTWIDDLERASSET_H

#include "xDynAsset.h"

struct zAnalogInputTwiddlerAsset : xDynAsset
{
    enum { VERSION = 2 };

    U32 twiddleeID;
    U32 type;
    U32 axis;
    F32 inputMin;
    F32 inputMax;
    F32 outputMin;
    F32 outputMax;
    F32 defaultValue;
};

#endif
