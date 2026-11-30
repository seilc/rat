#ifndef ZSHRAPNELASSET_H
#define ZSHRAPNELASSET_H

#include "xModel.h"

struct zFrag;
struct zFragAsset;
struct zShrapnelAsset;

typedef void (*zShrapnelFragCallback)(zFrag*, zFragAsset*);
typedef void (*zShrapnelInitCallback)(zShrapnelAsset*, xModelInstance*, xVec3*, xVec3*, zShrapnelFragCallback);

struct zShrapnelAsset
{
    S32 fassetCount;
    U32 shrapnelID;
    zShrapnelInitCallback initCB;
};

enum zFragType
{
    eFragInactive,
    eFragGroup,
    eFragShrapnel,
    eFragParticle,
    eFragProjectile,
    eFragLightning,
    eFragSound,
    eFragShockwave,
    eFragExplosion,
    eFragDistortion,
    eFragFire,
    eFragLight,
    eFragSmoke,
    eFragGoo,
    eFragCount,
    eFragForceSize = FORCEENUMSIZEINT
};

struct zFragAsset
{
    zFragType type;
    U32 id;
    U32 parentID[2];
    F32 lifetime;
    F32 delay;
};

struct zFragBone
{
    S32 index;
    xVec3 offset;
};

enum zFragLocType
{
    eFragLocBone,
    eFragLocBoneUpdated,
    eFragLocBoneLocal,
    eFragLocBoneLocalUpdated,
    eFragLocTag,
    eFragLocTagUpdated,
    eFragLocCount,
    eFragLocForceSize = FORCEENUMSIZEINT
};

union zFragLocInfo
{
    zFragBone bone;
    xModelTag tag;
};

struct zFragLocation
{
    zFragLocType type;
    zFragLocInfo info;
    F32 rand_radius;
};

struct zFragLightInfo
{
    xFColor lightColor;
    F32 radius;
    F32 fadeUpTime;
    F32 fadeDownTime;
    F32 duration;
};

// zFragProjectileAsset::flags
#define k_ZFRAGPROJECTILEASSET_ENV_COLLISION ((U32)0x1)
#define k_ZFRAGPROJECTILEASSET_ORIENT_TO_PATH ((U32)0x20)

struct zFragProjectileAsset : zFragAsset
{
    U32 modelInfoID;
    RpAtomic* modelFile;
    zFragLocation launch;
    zFragLocation vel;
    zFragLocation velPlusMinus;
    zFragLocation rot;
    zFragLocation rotPlusMinus;
    zFragLocation initRot;
    F32 bounce;
    S32 maxBounces;
    U32 flags;
    U32 childID;
    zShrapnelAsset* child;
    F32 minScale;
    F32 maxScale;
    U32 _scaleCurveID;
    void* _scaleCurve;
    F32 gravity;
    zFragLightInfo lightInfo;
};

#endif
