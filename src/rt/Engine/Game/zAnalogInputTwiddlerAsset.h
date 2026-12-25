#ifndef ZANALOGINPUTTWIDDLERASSET_H
#define ZANALOGINPUTTWIDDLERASSET_H

#include "xDynAsset.h"

// zAnalogInputTwiddlerAsset::type
// GUESSED NAMES
#define k_ZANALOGINPUTTWIDDLER_TYPE_ROTATE 0
#define k_ZANALOGINPUTTWIDDLER_TYPE_TRANSLATE 1

// zAnalogInputTwiddlerAsset::axis
// GUESSED NAMES
#define k_ZANALOGINPUTTWIDDLER_AXIS_X 0
#define k_ZANALOGINPUTTWIDDLER_AXIS_Y 1
#define k_ZANALOGINPUTTWIDDLER_AXIS_Z 2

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
