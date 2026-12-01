#ifndef ZSHRAPNEL_H
#define ZSHRAPNEL_H

#include "xSpacePartitionTree.h"
#include "zShrapnelAsset.h"
#include "xCollide.h"
#include "xDecal.h"
#include "xEntDrive.h"
#include "zExplosion.h"
#include "zSmoke.h"

struct xLight;
struct zLightning;
struct zFragShrapnelAsset;
struct zFragParticleAsset;
struct zFragLightningAsset;
struct zFragSoundAsset;
struct zFragShockwaveAsset;
struct zFragExplosionAsset;
struct zFragDistortionAsset;
struct zFragFireAsset;
struct zFragLightAsset;
struct zFragSmokeAsset;
struct zFragGooAsset;

struct zFragGroup
{
    zFrag* list[21];
};

struct zFragShrapnel
{
    zFragShrapnelAsset* fasset;
};

struct zFragParticle
{
    zFragParticleAsset* fasset;
    bool no_last_position;
    F32 emit_remaining;
    xVec3 last_position;
};

struct zFragProjectile
{
    zFragProjectileAsset* fasset;
    xModelInstance* model;
    xParabola path;
    F32 angVel;
    F32 t;
    F32 tColl;
    S32 numBounces;
    F32 scale;
    F32 alpha;
    F32 bounceC1;
    F32 bounceC2;
    xVec3 N;
    xVec3 axis;
    xLight* light;
};

struct zFragLightning
{
    zFragLightningAsset* fasset;
    xModelInstance* startParent;
    xModelInstance* endParent;
    zLightning* lightning;
};

struct zFragSound
{
    zFragSoundAsset* fasset;
    xSndHandle soundID;
};

struct zFragShockwave
{
    zFragShockwaveAsset* fasset;
    F32 currSize;
    F32 currVelocity;
    F32 deltVelocity;
    F32 currSpin;
    F32 deltSpin;
    F32 currColor[4];
    F32 deltColor[4];
};

struct zFragExplosion
{
    zFragExplosionAsset* fasset;
    zExplosion::trail_emitter trail;
    xVec3 initPos;
};

struct zFragDistortion
{
    zFragDistortionAsset* fasset;
    xVec3 loc;
    S32 type;
    F32 repeat_time;
};

struct zFragFire
{
    zFragFireAsset* fasset;
};

struct zFragLight
{
    zFragLightAsset* fasset;
    xLight* light;
    F32 duration;
};

struct zFragSmoke
{
    zFragSmokeAsset* fasset;
    zSmokeSphereVolume volume;
    F32 emit_remaining;
};

enum zGooStates
{
    ezGooState_Fly,
    ezGooState_Stick,
    ezGooState_Fade,
    ezGooState_StickChr
};

struct zFragGoo
{
    zFragGooAsset* fasset;
    xModelInstance* dropModel;
    xModelInstance* splatModel;
    xDecal::emit_context decalContext;
    U32 refVertIndex;
    xVec3 currentPosition;
    xEntDriveSimple drivenData;
    xVec3 velocity;
    F32 t;
    F32 decal_t;
    F32 scale;
    xVec3 N;
    bool slide;
    zGooStates state;
};

union zFragInfo
{
    zFragGroup group;
    zFragShrapnel shrapnel;
    zFragParticle particle;
    zFragProjectile projectile;
    zFragLightning lightning;
    zFragSound sound;
    zFragShockwave shockwave;
    zFragExplosion explosion;
    zFragDistortion distortion;
    zFragFire fire;
    zFragLight light;
    zFragSmoke smoke;
    zFragGoo goo;
};

struct zFrag
{
    zFragType type;
    zFragInfo info;
    F32 delay;
    F32 alivetime;
    F32 lifetime;
    void (*update)(zFrag*, F32);
    void (*destroy)(zFrag*);
    xModelInstance* parent[2];
    zFrag* prev;
    zFrag* next;
};

void zShrapnel_GameInit();
void zShrapnel_DefaultInit(zShrapnelAsset* shrap, xModelInstance* parent, xVec3* initOffset, xVec3* initVel,
                           zShrapnelFragCallback cb);

inline void zShrapnel_CalcBounceCoefficients(F32& c1, F32& c2, F32 bounce, F32 friction)
{
    c1 = (friction - 1.0f) * bounce - (1.0f + friction);
    c2 = friction * (bounce - 1.0f) + 1.0f;
}

#endif
