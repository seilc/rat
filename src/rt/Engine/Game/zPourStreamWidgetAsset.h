#ifndef ZPOURSTREAMWIDGETASSET_H
#define ZPOURSTREAMWIDGETASSET_H

#include "xDynAsset.h"

struct zPourStreamWidgetAsset : xDynAsset
{
    enum { VERSION = 1 };

    U32 textureId;
    U32 pointerId;
};

#endif
