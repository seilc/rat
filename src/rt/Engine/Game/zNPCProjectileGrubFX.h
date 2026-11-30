#ifndef ZNPCPROJECTILEGRUBFX_H
#define ZNPCPROJECTILEGRUBFX_H

#include "xVec3.h"

struct xEnt;
struct xMat4x3;
struct xModelInstance;
class zNPCProjectile;
struct ptank_pool;

class zNPCProjectileGrubTrail
{
public:
    struct TrailConfig
    {
        F32 floor;
        F32 SMOKE_ALPHA_DELTA;
        F32 SMOKE_SIZE_DELTA;
        F32 SMOKE_START_SIZE;
        xVec3 SMOKE_VELOCITY;
        F32 SMOKE_EMIT_RATE;
        F32 SMOKE_ROTATION_DELTA_MIN;
        F32 SMOKE_ROTATION_DELTA_MAX;
        F32 SMOKE_COLOR;
        F32 VELOCITY_RANDOM;
        F32 START_ALPHA;
        F32 R_MULT;
        F32 G_MULT;
        F32 B_MULT;
        bool distance_emit;
    };

    struct Particle;

#if DEBUG || RELEASE
    static void AddStaticTweaks();
#endif
    static void SceneSetup();
    static void Emit(F32& emit_remaining, const xVec3 position, const xVec3& velocity, F32 dt, F32 scale, TrailConfig* cfg);
    static S32 Update(U8* mem, S32 count, ptank_pool& pool_, F32 dt, void*);

    static S32 systemID;
};

class zNPCProjectileTGrubTrail
{
public:
    struct TrailConfig
    {
        F32 floor;
        F32 SMOKE_ALPHA_DELTA;
        F32 SMOKE_SIZE_DELTA;
        F32 SMOKE_START_SIZE;
        xVec3 SMOKE_VELOCITY;
        F32 SMOKE_EMIT_RATE;
        F32 SMOKE_ROTATION_DELTA_MIN;
        F32 SMOKE_ROTATION_DELTA_MAX;
        F32 SMOKE_COLOR;
        F32 VELOCITY_RANDOM;
        F32 START_ALPHA;
        bool distance_emit;
    };

    struct Particle;

#if DEBUG || RELEASE
    static void AddStaticTweaks();
#endif
    static void SceneSetup();
    static void Emit(F32& emit_remaining, const xVec3 position, const xVec3& velocity, F32 dt, F32 scale, TrailConfig* cfg);
    static S32 Update(U8* mem, S32 count, ptank_pool& pool_, F32 dt, void*);

    static S32 systemID;
};

class zNPCProjectileGrubSparks
{
public:
    struct SparkConfig
    {
        F32 lifeMin;
        F32 lifeMax;
        F32 sizeMin;
        F32 sizeMax;
        F32 emitRate;
        F32 rotateDeltaMin;
        F32 rotateDeltaMax;
        F32 velRandom;
        F32 posRandom;
        F32 swapTime;
        F32 endFadeIn;
        F32 startFadeOut;
        bool distance_emit;
    };

    struct Particle;

    static void SceneSetup();
    static void Emit(F32& emit_remaining, const xVec3 position, const xVec3& velocity, F32 dt, SparkConfig* cfg);
    static S32 Update(U8* mem, S32 count, ptank_pool& pool_, F32 dt, void*);

    static S32 systemID;
};

class zNPCProjectileEGrubSparks
{
public:
    struct SparkConfig
    {
        F32 lifeMin;
        F32 lifeMax;
        F32 sizeMin;
        F32 sizeMax;
        F32 emitRate;
        F32 rotateDeltaMin;
        F32 rotateDeltaMax;
        F32 velRandom;
        F32 posRandom;
        F32 swapTime;
        F32 endFadeIn;
        F32 startFadeOut;
        bool distance_emit;
    };

    struct Particle;

    static void SceneSetup();
    static void Emit(F32& emit_remaining, const xVec3 position, const xVec3& velocity, F32 dt, SparkConfig* cfg); // UNUSED
    static S32 Update(U8* mem, S32 count, ptank_pool& pool_, F32 dt, void*);

    static S32 systemID;
};

class zNPCProjectileGrubArc
{
public:
    struct ArcConfig
    {
        F32 lifeMin;
        F32 lifeMax;
        F32 sizeMin;
        F32 sizeMax;
        F32 emitRate;
        F32 swapTime;
        bool emitAll;
        bool attachToParent;
    };

    struct Particle
    {
        xVec3 pos;
        F32 size;
        xModelInstance* refModel;
        U32 vertIdx;
        F32 rot;
        F32 life;
        F32 swapTime;
        U32 cell;
        const ArcConfig* cfg;
        zNPCProjectile* ownerGrub;
    };

    static void SceneSetup();
    static void Emit(F32& emit_remaining, const ArcConfig* cfg, xModelInstance* model, zNPCProjectile* ownerGrub = NULL,
                     F32 dt = -1.0f, S32 sysID = -1);
    static S32 Update(U8* mem, S32 count, ptank_pool& pool_, F32 dt, void*);

    static S32 systemID;
};

extern zNPCProjectileGrubSparks::SparkConfig burstSparkConfig;

void zNPCProjectileGrubFX_SceneSetup();
void zNPCProjectileGrubFX_SceneExit();
void zNPCProjectileGrubFX_SceneReset();
void zNPCProjectileGrubFX_Update(F32 dt);
void zNPCProjectileGrubFX_RenderModels();
void zNPCProjectileGrubHitExplosionSceneSetup();
void zNPCProjectileGrubHitExplosionSceneReset();
void zNPCProjectileGrubHitExplosionEmit(const xMat4x3& mat);
void zNPCProjectileGrubHitExplosionUpdate(F32 dt);
void zNPCProjectileGrubHitExplosionRender();
void zNPCProjectileGrubBigHitExplosionSceneSetup();
void zNPCProjectileGrubBigHitExplosionSceneReset();
void zNPCProjectileGrubBigHitExplosionEmit(const xMat4x3& mat, F32 radius, xEnt* ent, S32 damage); // UNUSED
void zNPCProjectileGrubBigHitExplosionUpdate(F32 dt);
void zNPCProjectileGrubBigHitExplosionRender();

#endif
