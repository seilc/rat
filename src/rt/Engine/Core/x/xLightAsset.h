#ifndef XLIGHTASSET_H
#define XLIGHTASSET_H

#include "xDynAsset.h"
#include "xColor.h"
#include "xMath3.h"

enum eLightType
{
    eLightType_Ambient,
    eLightType_Spotlight,
    eLightType_Directional,
    eLightType_Point
};

// xLightAsset::lightFlags
// GUESSED NAMES
#define k_XLIGHTASSET_APPLY_TO_NPC 0x1
#define k_XLIGHTASSET_APPLY_TO_PLAYER 0x2
#define k_XLIGHTASSET_APPLY_TO_OBJECTS 0x4
#define k_XLIGHTASSET_APPLY_TO_ENV 0x8
#define k_XLIGHTASSET_START_ON 0x10

struct xLightAsset : xDynAsset
{
    static const char* type_name() { return "Effect:light"; }

    enum { VERSION = 2 };

    eLightType lightType;
    U32 lightEffectID;
    F32 lightEffectSpeed;
    U32 lightFlags;
    xFColor lightColor;
    xSphere lightSphere;
    U32 attachID;
    U32 lightCardID;
    F32 lightCardScale;
};

#endif
