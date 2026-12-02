#ifndef ZCARRYABLEPROPERTY_H
#define ZCARRYABLEPROPERTY_H

#include "xDynAsset.h"
#include "zHashes.h"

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

struct zCarryableGenericUseProperty : zCarryableProperty
{
    U32 useAnimCode;

    static bool Is(const zCarryableProperty* prop) { return prop->type == HASH_Carrying_Carryable_Property_Generic_Use_Property; }
};

struct zCarryableAttractUseProperty : zCarryableProperty
{
    static bool Is(const zCarryableProperty* prop) { return prop->type == HASH_Carrying_Carryable_Property_Use_Property_Attract; }
};

struct zCarryableRepelUseProperty : zCarryableProperty
{
    static bool Is(const zCarryableProperty* prop) { return prop->type == HASH_Carrying_Carryable_Property_Use_Property_Repel; }
};

struct zCarryableSwipeUseProperty : zCarryableProperty
{
    U32 useAnimCode;

    static bool Is(const zCarryableProperty* prop) { return prop->type == HASH_Carrying_Carryable_Property_Use_Property_Swipe; }
};

struct zCarryableHideUseProperty : zCarryableProperty
{
    U32 useAnimCode;

    static bool Is(const zCarryableProperty* prop) { return prop->type == HASH_Carrying_Carryable_Property_Use_Property_Hide; }
};

struct zCarryableGlideUseProperty : zCarryableProperty
{
    U32 DirectionOfFlight;
    F32 timer;

    static bool Is(const zCarryableProperty* prop) { return prop->type == HASH_Carrying_Carryable_Property_Use_Property_Glide; }
};

struct zCarryableRollUseProperty : zCarryableProperty
{
    static bool Is(const zCarryableProperty* prop) { return prop->type == HASH_Carrying_Carryable_Property_Use_Property_Roll; }
};

#endif
