#ifndef ZCARRYABLEPROPERTY_H
#define ZCARRYABLEPROPERTY_H

#include "xDynAsset.h"

struct zCarryableProperty : xDynAsset
{
    U32 shrapnelID;
    U32 animCode;
    struct
    {
        bool destroyDrop;
        bool pad1;
        bool pad2;
        bool pad3;
    } flags;
};

#endif
