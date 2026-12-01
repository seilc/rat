#ifndef ZCMGPOURWIDGETASSET_H
#define ZCMGPOURWIDGETASSET_H

#include "xDynAsset.h"

struct zCMGPourWidgetAsset : xDynAsset
{
    enum { VERSION = 2 };

    F32 volume;
    U32 fillInputID;
    U32 fillInputType;
    F32 fillInputMin;
    F32 fillInputMax;
    F32 fillFlowRate;
    U32 tiltInputID;
    U32 tiltInputType;
    F32 tiltInputMin;
    F32 tiltInputMax;
    F32 fillWeight;
    F32 spillWeight;
    F32 foamWeight;
    U32 scoreCounterID;
    U32 flowOutputID;
    U32 fillOutputID;
};

#endif
