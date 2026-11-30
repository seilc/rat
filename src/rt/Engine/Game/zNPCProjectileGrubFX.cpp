#include "xCommon.h"
#include "zNPCProjectileGrubFX.h"

#include "iModel.h"
#include "xCam.h"
#include "xDebugTweak.h"
#include "xGlobals.h"
#include "xMath.h"
#include "xModel.h"
#include "xParticleBatch.h"
#include "xPtankPool.h"
#include "xRand.h"
#include "xstransvc.h"
#include "xString.h"
#include "zBomb.h"
#include "zForceFieldEffect.h"
#include "zNPCProjectile.h"

#define MAX_HIT_EXPLOSIONS 20
#define MAX_BIG_HIT_EXPLOSIONS 2

struct zNPCProjectileGrubTrail::Particle
{
    xVec3 pos;
    F32 size;
    xVec3 vel;
    F32 rot;
    F32 a;
    F32 c;
    F32 rot_delta;
    TrailConfig* cfg;
};

struct zNPCProjectileTGrubTrail::Particle
{
    xVec3 pos;
    F32 size;
    xVec3 vel;
    F32 rot;
    F32 a;
    F32 c;
    F32 rot_delta;
    TrailConfig* cfg;
};

struct zNPCProjectileGrubSparks::Particle
{
    xVec3 pos;
    F32 size;
    xVec3 vel;
    F32 rot;
    F32 swapTime;
    U32 cell;
    F32 rot_delta;
    SparkConfig* cfg;
    F32 life;
    F32 maxLife;
    F32 endFadeIn;
    F32 startFadeOut;
};

struct zNPCProjectileEGrubSparks::Particle
{
    xVec3 pos;
    F32 size;
    xVec3 vel;
    F32 rot;
    F32 swapTime;
    U32 cell;
    F32 rot_delta;
    SparkConfig* cfg;
    F32 life;
    F32 maxLife;
    F32 endFadeIn;
    F32 startFadeOut;
};

struct zNPCProjectileGrubArc::Particle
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

namespace
{
    zNPCProjectileGrubTrail::TrailConfig defaultConfig;
}

#if DEBUG || RELEASE
void zNPCProjectileGrubTrail::AddStaticTweaks()
{
}
#endif

S32 zNPCProjectileGrubTrail::systemID = -1;

void zNPCProjectileGrubTrail::SceneSetup()
{
    RwTexture* texture = (RwTexture*)xSTFindAsset(xStrHash("rocket_smoke"));

    xParticleBatchSystem batch_system;
    batch_system.context = NULL;
    batch_system.update = Update;
    batch_system.pool_type = PGT_POS_COLOR_SIZE_ROT;
    batch_system.rs.flags = 0;
    batch_system.rs.src_blend = rwBLENDSRCALPHA;
    batch_system.rs.dst_blend = rwBLENDINVSRCALPHA;
    batch_system.rs.texture = texture;
    batch_system.stride = sizeof(Particle);
    systemID = xPARTICLEBATCHADDSYSTEM_NAMED(batch_system, "Grub Trail");

    defaultConfig.floor = -HUGE;
    defaultConfig.SMOKE_ALPHA_DELTA = -0.5f;
    defaultConfig.SMOKE_SIZE_DELTA = 0.2f;
    defaultConfig.SMOKE_START_SIZE = 0.5f;
    defaultConfig.SMOKE_VELOCITY.assign(0.0f, 0.0f, 0.0f);
    defaultConfig.SMOKE_EMIT_RATE = 3.5f;
    defaultConfig.SMOKE_ROTATION_DELTA_MIN = -2.0f;
    defaultConfig.SMOKE_ROTATION_DELTA_MAX = 2.0f;
    defaultConfig.SMOKE_COLOR = 0.7f;
    defaultConfig.VELOCITY_RANDOM = 0.5f;
    defaultConfig.START_ALPHA = 1.0f;
    defaultConfig.R_MULT = 0.0f;
    defaultConfig.G_MULT = 1.0f;
    defaultConfig.B_MULT = 0.0f;
    defaultConfig.distance_emit = true;

#if DEBUG || RELEASE
    AddStaticTweaks();
#endif
}

S32 zNPCProjectileGrubTrail::Update(U8* mem, S32 count, ptank_pool& pool_, F32 dt, void*)
{
    ptank_pool__pos_color_size_rot& pool = (ptank_pool__pos_color_size_rot&)pool_;
    Particle* p = (Particle*)mem;
    Particle* end = p + count;

    while (p != end) {
        p->a += p->cfg->SMOKE_ALPHA_DELTA * dt;
        if (p->a <= 0.0f) {
            *p = *--end;
            continue;
        }

        p->pos.AddScale(p->vel, dt);
        p->pos.y = MAX(p->size / 2.0f + p->cfg->floor, p->pos.y);
        p->size += p->cfg->SMOKE_SIZE_DELTA * dt;
        p->rot += p->rot_delta * dt;
        p->rot = xrmod(p->rot + PI) - PI;

        xIF_SPHERE_VISIBLE(p->pos.m_RwV3d, p->size) {
            pool.next();
            if (!pool.valid()) {
                return p - (Particle*)mem;
            }

            *pool.pos = p->pos;
            pool.SetRot(p->rot);
            pool.color->b = 255.0f * p->c * p->cfg->B_MULT;
            pool.color->g = 255.0f * p->c * p->cfg->G_MULT;
            pool.color->r = 255.0f * p->c * p->cfg->R_MULT;
            pool.color->a = 255.0f * p->a;
            pool.size->assign(p->size, p->size);
        }

        p++;
    }

    return end - (Particle*)mem;
}

void zNPCProjectileGrubTrail::Emit(F32& emit_remaining, const xVec3 position, const xVec3& velocity, F32 dt, F32 scale, TrailConfig* cfg)
{
    if (!cfg) {
        cfg = &defaultConfig;
    }

    F32 emit_rate;
    if (cfg->distance_emit) {
        emit_rate = cfg->SMOKE_EMIT_RATE * velocity.length();
        if (emit_rate < cfg->SMOKE_EMIT_RATE)
            emit_rate = cfg->SMOKE_EMIT_RATE;
    } else {
        emit_rate = cfg->SMOKE_EMIT_RATE;
    }

    F32 time_passed = emit_remaining / emit_rate;
    emit_remaining += xParticleBatchRequest(systemID, emit_rate * dt, 6);
    dt -= time_passed;
    S32 emit = emit_remaining;
    emit_remaining -= emit;

    while (emit > 0) {
        Particle* p;
        S32 count = xParticleBatchEmit(systemID, emit, (U8**)&p);
        if (count == 0) {
            emit_remaining = 0.0f;
            break;
        }

        Particle* end = p + count;
        while (p != end) {
            p->a = cfg->SMOKE_ALPHA_DELTA * dt + cfg->START_ALPHA;
            p->c = cfg->SMOKE_COLOR;
            p->size = cfg->SMOKE_SIZE_DELTA * dt + cfg->SMOKE_START_SIZE;
            if (scale != -1.0f)
                p->size *= scale;
            p->vel = cfg->SMOKE_VELOCITY;
            p->vel.x += cfg->VELOCITY_RANDOM * (xurand() - 0.5f);
            p->vel.y += cfg->VELOCITY_RANDOM * (xurand() - 0.5f);
            p->vel.z += cfg->VELOCITY_RANDOM * (xurand() - 0.5f);
            p->rot = 2.0f * PI * xurand() - PI;
            p->rot_delta = xurand() * (cfg->SMOKE_ROTATION_DELTA_MAX - cfg->SMOKE_ROTATION_DELTA_MIN) +
                           cfg->SMOKE_ROTATION_DELTA_MIN;
            p->cfg = cfg;
            p->pos.AddScale(position, velocity, time_passed);
            p->pos.AddScale(p->pos, p->vel, dt);
            time_passed += 1.0f / emit_rate;
            dt -= 1.0f / emit_rate;
            p++;
        }

        emit -= count;
    }
}

namespace
{
    zNPCProjectileTGrubTrail::TrailConfig defaultTConfig;
}

#if DEBUG || RELEASE
void zNPCProjectileTGrubTrail::AddStaticTweaks()
{
}
#endif

S32 zNPCProjectileTGrubTrail::systemID = -1;

void zNPCProjectileTGrubTrail::SceneSetup()
{
    RwTexture* texture = (RwTexture*)xSTFindAsset(xStrHash("rocket_smoke"));

    xParticleBatchSystem batch_system;
    batch_system.context = NULL;
    batch_system.update = Update;
    batch_system.pool_type = PGT_POS_COLOR_SIZE_ROT;
    batch_system.rs.flags = 0;
    batch_system.rs.src_blend = rwBLENDSRCALPHA;
    batch_system.rs.dst_blend = rwBLENDINVSRCALPHA;
    batch_system.rs.texture = texture;
    batch_system.stride = sizeof(Particle);
    systemID = xPARTICLEBATCHADDSYSTEM_NAMED(batch_system, "Tracking Grub Trail");

    defaultTConfig.floor = -HUGE;
    defaultTConfig.SMOKE_ALPHA_DELTA = -0.5f;
    defaultTConfig.SMOKE_SIZE_DELTA = 0.2f;
    defaultTConfig.SMOKE_START_SIZE = 0.5f;
    defaultTConfig.SMOKE_VELOCITY.assign(0.0f, 0.0f, 0.0f);
    defaultTConfig.SMOKE_EMIT_RATE = 3.5f;
    defaultTConfig.SMOKE_ROTATION_DELTA_MIN = -2.0f;
    defaultTConfig.SMOKE_ROTATION_DELTA_MAX = 2.0f;
    defaultTConfig.SMOKE_COLOR = 0.7f;
    defaultTConfig.VELOCITY_RANDOM = 0.5f;
    defaultTConfig.START_ALPHA = 1.0f;
    defaultTConfig.distance_emit = true;

#if DEBUG || RELEASE
    AddStaticTweaks();
#endif
}

S32 zNPCProjectileTGrubTrail::Update(U8* mem, S32 count, ptank_pool& pool_, F32 dt, void*)
{
    ptank_pool__pos_color_size_rot& pool = (ptank_pool__pos_color_size_rot&)pool_;
    Particle* p = (Particle*)mem;
    Particle* end = p + count;

    while (p != end) {
        p->a += p->cfg->SMOKE_ALPHA_DELTA * dt;
        if (p->a <= 0.0f) {
            *p = *--end;
            continue;
        }

        p->pos.AddScale(p->vel, dt);
        p->pos.y = MAX(p->size / 2.0f + p->cfg->floor, p->pos.y);
        p->size += p->cfg->SMOKE_SIZE_DELTA * dt;
        p->rot += p->rot_delta * dt;
        p->rot = xrmod(p->rot + PI) - PI;

        xIF_SPHERE_VISIBLE(p->pos.m_RwV3d, p->size) {
            pool.next();
            if (!pool.valid()) {
                return p - (Particle*)mem;
            }

            *pool.pos = p->pos;
            pool.SetRot(p->rot);
            pool.color->b = 0;
            pool.color->g = 255.0f * p->c;
            pool.color->r = 255.0f * p->c;
            pool.color->a = 255.0f * p->a;
            pool.size->assign(p->size, p->size);
        }

        p++;
    }

    return end - (Particle*)mem;
}

void zNPCProjectileTGrubTrail::Emit(F32& emit_remaining, const xVec3 position, const xVec3& velocity, F32 dt, F32 scale, TrailConfig* cfg)
{
    if (!cfg) {
        cfg = &defaultTConfig;
    }

    F32 emit_rate;
    if (cfg->distance_emit) {
        emit_rate = cfg->SMOKE_EMIT_RATE * velocity.length();
        if (emit_rate < cfg->SMOKE_EMIT_RATE)
            emit_rate = cfg->SMOKE_EMIT_RATE;
    } else {
        emit_rate = cfg->SMOKE_EMIT_RATE;
    }

    F32 time_passed = emit_remaining / emit_rate;
    emit_remaining += xParticleBatchRequest(systemID, emit_rate * dt, 6);
    dt -= time_passed;
    S32 emit = emit_remaining;
    emit_remaining -= emit;

    while (emit > 0) {
        Particle* p;
        S32 count = xParticleBatchEmit(systemID, emit, (U8**)&p);
        if (count == 0) {
            emit_remaining = 0.0f;
            break;
        }

        Particle* end = p + count;
        while (p != end) {
            p->a = cfg->SMOKE_ALPHA_DELTA * dt + cfg->START_ALPHA;
            p->c = cfg->SMOKE_COLOR;
            p->size = cfg->SMOKE_SIZE_DELTA * dt + cfg->SMOKE_START_SIZE;
            if (scale != -1.0f)
                p->size *= scale;
            p->vel = cfg->SMOKE_VELOCITY;
            p->vel.x += cfg->VELOCITY_RANDOM * (xurand() - 0.5f);
            p->vel.y += cfg->VELOCITY_RANDOM * (xurand() - 0.5f);
            p->vel.z += cfg->VELOCITY_RANDOM * (xurand() - 0.5f);
            p->rot = 2.0f * PI * xurand() - PI;
            p->rot_delta = xurand() * (cfg->SMOKE_ROTATION_DELTA_MAX - cfg->SMOKE_ROTATION_DELTA_MIN) +
                           cfg->SMOKE_ROTATION_DELTA_MIN;
            p->cfg = cfg;
            p->pos.AddScale(position, velocity, time_passed);
            p->pos.AddScale(p->pos, p->vel, dt);
            time_passed += 1.0f / emit_rate;
            dt -= 1.0f / emit_rate;
            p++;
        }

        emit -= count;
    }
}

zNPCProjectileGrubSparks::SparkConfig defaultSparkConfig;
zNPCProjectileGrubSparks::SparkConfig burstSparkConfig;
S32 zNPCProjectileGrubSparks::systemID = -1;

void zNPCProjectileGrubSparks::SceneSetup()
{
    RwTexture* texture = (RwTexture*)xSTFindAsset(xStrHash("fx_grub_sparks"));

    xParticleBatchSystem batch_system;
    batch_system.context = NULL;
    batch_system.update = Update;
    batch_system.pool_type = PGT_POS_COLOR_SIZE_ROT_UV2;
    batch_system.rs.flags = 0;
    batch_system.rs.src_blend = rwBLENDONE;
    batch_system.rs.dst_blend = rwBLENDONE;
    batch_system.rs.texture = texture;
    batch_system.stride = sizeof(Particle);

    defaultSparkConfig.lifeMin = 0.2f;
    defaultSparkConfig.lifeMax = 0.5f;
    defaultSparkConfig.sizeMin = 0.2f;
    defaultSparkConfig.sizeMax = 0.4f;
    defaultSparkConfig.emitRate = 10.0f;
    defaultSparkConfig.rotateDeltaMin = -2.0f;
    defaultSparkConfig.rotateDeltaMax = 2.0f;
    defaultSparkConfig.velRandom = 0.1f;
    defaultSparkConfig.posRandom = 0.8f;
    defaultSparkConfig.swapTime = 0.1f;
    defaultSparkConfig.endFadeIn = 0.4f;
    defaultSparkConfig.startFadeOut = 0.6f;
    defaultSparkConfig.distance_emit = true;

    burstSparkConfig.lifeMin = 0.4f;
    burstSparkConfig.lifeMax = 0.5f;
    burstSparkConfig.sizeMin = 0.3f;
    burstSparkConfig.sizeMax = 0.5f;
    burstSparkConfig.emitRate = 20.0f;
    burstSparkConfig.rotateDeltaMin = -2.0f;
    burstSparkConfig.rotateDeltaMax = 2.0f;
    burstSparkConfig.velRandom = 0.4f;
    burstSparkConfig.posRandom = 0.1f;
    burstSparkConfig.swapTime = 0.1f;
    burstSparkConfig.endFadeIn = 0.4f;
    burstSparkConfig.startFadeOut = 0.6f;
    burstSparkConfig.distance_emit = false;

    systemID = xPARTICLEBATCHADDSYSTEM_NAMED(batch_system, "Grub Sparks");
}

S32 zNPCProjectileGrubSparks::Update(U8* mem, S32 count, ptank_pool& pool_, F32 dt, void*)
{
    ptank_pool__pos_color_size_rot_uv2& pool = (ptank_pool__pos_color_size_rot_uv2&)pool_;
    Particle* p = (Particle*)mem;
    Particle* end = p + count;

    while (p != end) {
        p->life += dt;
        if (p->life > p->maxLife) {
            *p = *--end;
            continue;
        }

        p->swapTime -= dt;
        if (p->swapTime < 0.0f) {
            p->swapTime = p->cfg->swapTime;
            p->cell = xrand_RandomRange(0, 3);
        }

        p->pos.AddScale(p->vel, dt);
        p->rot += p->rot_delta * dt;
        p->rot = xrmod(p->rot + PI) - PI;

        xIF_SPHERE_VISIBLE(p->pos.m_RwV3d, p->size) {
            pool.next();
            if (!pool.valid()) {
                return p - (Particle*)mem;
            }

            *pool.pos = p->pos;
            pool.SetRot(p->rot);
            pool.color->b = 255;
            pool.color->g = 255;
            pool.color->r = 255;
            if (p->life < p->endFadeIn)
                pool.color->a = 255.0f * (p->life / p->endFadeIn);
            else if (p->life > p->startFadeOut)
                pool.color->a = 255.0f * (1.0f - (p->maxLife - p->life) / (p->maxLife - p->startFadeOut));
            else
                pool.color->a = 255;
            pool.size->assign(p->size, p->size);

            switch (p->cell) {
            case 0:
                pool.uv[0].x = 0.0f;
                pool.uv[0].y = 0.0f;
                pool.uv[1].x = 0.5f;
                pool.uv[1].y = 0.5f;
                break;
            case 1:
                pool.uv[0].x = 0.5f;
                pool.uv[0].y = 0.0f;
                pool.uv[1].x = 1.0f;
                pool.uv[1].y = 0.5f;
                break;
            case 2:
                pool.uv[0].x = 0.0f;
                pool.uv[0].y = 0.5f;
                pool.uv[1].x = 0.5f;
                pool.uv[1].y = 1.0f;
                break;
            case 3:
                pool.uv[0].x = 0.5f;
                pool.uv[0].y = 0.5f;
                pool.uv[1].x = 1.0f;
                pool.uv[1].y = 1.0f;
                break;
            }
        }

        p++;
    }

    return end - (Particle*)mem;
}

void zNPCProjectileGrubSparks::Emit(F32& emit_remaining, const xVec3 position, const xVec3& velocity, F32 dt, SparkConfig* cfg)
{
    if (!cfg) {
        cfg = &defaultSparkConfig;
    }

    F32 emit_rate;
    if (cfg->distance_emit) {
        emit_rate = cfg->emitRate * velocity.length();
        if (emit_rate < cfg->emitRate)
            emit_rate = cfg->emitRate;
    } else {
        emit_rate = cfg->emitRate;
    }

    F32 time_passed = emit_remaining / emit_rate;
    emit_remaining += emit_rate * dt;
    dt -= time_passed;
    S32 emit = emit_remaining;
    emit_remaining -= emit;

    while (emit > 0) {
        Particle* p;
        S32 count = xParticleBatchEmit(systemID, emit, (U8**)&p);
        if (count == 0) {
            emit_remaining = 0.0f;
            break;
        }

        Particle* end = p + count;
        while (p != end) {
            p->maxLife = xurand() * (cfg->lifeMax - cfg->lifeMin) + cfg->lifeMin;
            p->life = 0.0f;
            p->endFadeIn = p->maxLife * cfg->endFadeIn;
            p->startFadeOut = p->maxLife * cfg->startFadeOut;
            p->cell = xrand_RandomRange(0, 3);
            p->size = xurand() * (cfg->sizeMax - cfg->sizeMin) + cfg->sizeMin;
            p->vel.assign(0.0f, 0.0f, 0.0f);
            p->vel.x += cfg->velRandom * (xurand() - 0.5f);
            p->vel.y += cfg->velRandom * (xurand() - 0.5f);
            p->vel.z += cfg->velRandom * (xurand() - 0.5f);
            p->rot = 2.0f * PI * xurand() - PI;
            p->rot_delta = xurand() * (cfg->rotateDeltaMax - cfg->rotateDeltaMin) + cfg->rotateDeltaMin;
            p->cfg = cfg;
            p->pos.AddScale(position, velocity, time_passed);
            p->pos.AddScale(p->pos, p->vel, dt);
            p->pos.x += cfg->posRandom * (xurand() - 0.5f);
            p->pos.y += cfg->posRandom * (xurand() - 0.5f);
            p->pos.z += cfg->posRandom * (xurand() - 0.5f);
            time_passed += 1.0f / emit_rate;
            dt -= 1.0f / emit_rate;
            p++;
        }

        emit -= count;
    }
}

zNPCProjectileEGrubSparks::SparkConfig defaultESparkConfig;
zNPCProjectileEGrubSparks::SparkConfig burstESparkConfig;
S32 zNPCProjectileEGrubSparks::systemID = -1;

void zNPCProjectileEGrubSparks::SceneSetup()
{
    RwTexture* texture = (RwTexture*)xSTFindAsset(xStrHash("fx_grub_UM_sparks"));

    xParticleBatchSystem batch_system;
    batch_system.context = NULL;
    batch_system.update = Update;
    batch_system.pool_type = PGT_POS_COLOR_SIZE_ROT_UV2;
    batch_system.rs.flags = 0;
    batch_system.rs.src_blend = rwBLENDONE;
    batch_system.rs.dst_blend = rwBLENDONE;
    batch_system.rs.texture = texture;
    batch_system.stride = sizeof(Particle);

    defaultSparkConfig.lifeMin = 0.2f;
    defaultSparkConfig.lifeMax = 0.5f;
    defaultSparkConfig.sizeMin = 0.2f;
    defaultSparkConfig.sizeMax = 0.4f;
    defaultSparkConfig.emitRate = 10.0f;
    defaultSparkConfig.rotateDeltaMin = -2.0f;
    defaultSparkConfig.rotateDeltaMax = 2.0f;
    defaultSparkConfig.velRandom = 0.1f;
    defaultSparkConfig.posRandom = 0.8f;
    defaultSparkConfig.swapTime = 0.1f;
    defaultSparkConfig.endFadeIn = 0.4f;
    defaultSparkConfig.startFadeOut = 0.6f;
    defaultSparkConfig.distance_emit = true;

    defaultESparkConfig.lifeMin = 0.2f;
    defaultESparkConfig.lifeMax = 0.5f;
    defaultESparkConfig.sizeMin = 0.2f;
    defaultESparkConfig.sizeMax = 0.4f;
    defaultESparkConfig.emitRate = 10.0f;
    defaultESparkConfig.rotateDeltaMin = -2.0f;
    defaultESparkConfig.rotateDeltaMax = 2.0f;
    defaultESparkConfig.velRandom = 0.1f;
    defaultESparkConfig.posRandom = 0.8f;
    defaultESparkConfig.swapTime = 0.1f;
    defaultESparkConfig.endFadeIn = 0.4f;
    defaultESparkConfig.startFadeOut = 0.6f;
    defaultESparkConfig.distance_emit = true;

    burstSparkConfig.lifeMin = 0.4f;
    burstSparkConfig.lifeMax = 0.5f;
    burstSparkConfig.sizeMin = 0.3f;
    burstSparkConfig.sizeMax = 0.5f;
    burstSparkConfig.emitRate = 20.0f;
    burstSparkConfig.rotateDeltaMin = -2.0f;
    burstSparkConfig.rotateDeltaMax = 2.0f;
    burstSparkConfig.velRandom = 0.4f;
    burstSparkConfig.posRandom = 0.1f;
    burstSparkConfig.swapTime = 0.1f;
    burstSparkConfig.endFadeIn = 0.4f;
    burstSparkConfig.startFadeOut = 0.6f;
    burstSparkConfig.distance_emit = false;

    burstESparkConfig.lifeMin = 0.4f;
    burstESparkConfig.lifeMax = 0.5f;
    burstESparkConfig.sizeMin = 0.3f;
    burstESparkConfig.sizeMax = 0.5f;
    burstESparkConfig.emitRate = 20.0f;
    burstESparkConfig.rotateDeltaMin = -2.0f;
    burstESparkConfig.rotateDeltaMax = 2.0f;
    burstESparkConfig.velRandom = 0.4f;
    burstESparkConfig.posRandom = 0.1f;
    burstESparkConfig.swapTime = 0.1f;
    burstESparkConfig.endFadeIn = 0.4f;
    burstESparkConfig.startFadeOut = 0.6f;
    burstESparkConfig.distance_emit = false;

    systemID = xPARTICLEBATCHADDSYSTEM_NAMED(batch_system, "EGrub Sparks");
}

S32 zNPCProjectileEGrubSparks::Update(U8* mem, S32 count, ptank_pool& pool_, F32 dt, void*)
{
    ptank_pool__pos_color_size_rot_uv2& pool = (ptank_pool__pos_color_size_rot_uv2&)pool_;
    Particle* p = (Particle*)mem;
    Particle* end = p + count;

    while (p != end) {
        p->life += dt;
        if (p->life > p->maxLife) {
            *p = *--end;
            continue;
        }

        p->swapTime -= dt;
        if (p->swapTime < 0.0f) {
            p->swapTime = p->cfg->swapTime;
            p->cell = xrand_RandomRange(0, 3);
        }

        p->pos.AddScale(p->vel, dt);
        p->rot += p->rot_delta * dt;
        p->rot = xrmod(p->rot + PI) - PI;

        xIF_SPHERE_VISIBLE(p->pos.m_RwV3d, p->size) {
            pool.next();
            if (!pool.valid()) {
                return p - (Particle*)mem;
            }

            *pool.pos = p->pos;
            pool.SetRot(p->rot);
            pool.color->b = 255;
            pool.color->g = 255;
            pool.color->r = 255;
            if (p->life < p->endFadeIn)
                pool.color->a = 255.0f * (p->life / p->endFadeIn);
            else if (p->life > p->startFadeOut)
                pool.color->a = 255.0f * (1.0f - (p->maxLife - p->life) / (p->maxLife - p->startFadeOut));
            else
                pool.color->a = 255;
            pool.size->assign(p->size, p->size);

            switch (p->cell) {
            case 0:
                pool.uv[0].x = 0.0f;
                pool.uv[0].y = 0.0f;
                pool.uv[1].x = 0.5f;
                pool.uv[1].y = 0.5f;
                break;
            case 1:
                pool.uv[0].x = 0.5f;
                pool.uv[0].y = 0.0f;
                pool.uv[1].x = 1.0f;
                pool.uv[1].y = 0.5f;
                break;
            case 2:
                pool.uv[0].x = 0.0f;
                pool.uv[0].y = 0.5f;
                pool.uv[1].x = 0.5f;
                pool.uv[1].y = 1.0f;
                break;
            case 3:
                pool.uv[0].x = 0.5f;
                pool.uv[0].y = 0.5f;
                pool.uv[1].x = 1.0f;
                pool.uv[1].y = 1.0f;
                break;
            }
        }

        p++;
    }

    return end - (Particle*)mem;
}

namespace
{
    zNPCProjectileGrubArc::ArcConfig defaultArcConfig;
}

S32 zNPCProjectileGrubArc::systemID = -1;

void zNPCProjectileGrubArc::SceneSetup()
{
    RwTexture* texture = (RwTexture*)xSTFindAsset(xStrHash("fx_grub_hit"));

    xParticleBatchSystem batch_system;
    batch_system.context = NULL;
    batch_system.update = Update;
    batch_system.pool_type = PGT_POS_COLOR_SIZE_ROT_UV2;
    batch_system.rs.flags = 0;
    batch_system.rs.src_blend = rwBLENDONE;
    batch_system.rs.dst_blend = rwBLENDONE;
    batch_system.rs.texture = texture;
    batch_system.stride = sizeof(Particle);

    defaultArcConfig.lifeMin = 0.5f;
    defaultArcConfig.lifeMax = 1.0f;
    defaultArcConfig.sizeMin = 0.4f;
    defaultArcConfig.sizeMax = 0.8f;
    defaultArcConfig.emitRate = 15.0f;
    defaultArcConfig.swapTime = 0.07f;
    defaultArcConfig.emitAll = true;
    defaultArcConfig.attachToParent = true;

    systemID = xPARTICLEBATCHADDSYSTEM_NAMED(batch_system, "Grub Arc");
}

S32 zNPCProjectileGrubArc::Update(U8* mem, S32 count, ptank_pool& pool_, F32 dt, void*)
{
    ptank_pool__pos_color_size_rot_uv2& pool = (ptank_pool__pos_color_size_rot_uv2&)pool_;
    Particle* p = (Particle*)mem;
    Particle* end = p + count;

    while (p != end) {
        bool die = false;
        if (p->ownerGrub) {
            if (!p->ownerGrub->IsActive())
                die = true;
        } else {
            p->life -= dt;
            if (p->life <= 0.0f) {
                die = true;
            }
        }

        if (die) {
            *p = *--end;
            continue;
        }

        p->swapTime -= dt;
        if (p->swapTime < 0.0f) {
            p->swapTime = p->cfg->swapTime;
            p->cell++;
            if (p->cell > 3) {
                p->cell = 0;
            }
        }

        xVec3 newPos = p->pos;
        if (p->cfg->attachToParent) {
            xVec3 vertOffset;
            RpGeometry* geom = p->refModel->Data->geometry;
            iModelVertEval(p->refModel->Data, p->vertIdx, 1, p->refModel->Mat, NULL, &vertOffset);
            newPos.Add(vertOffset);
        }

        xIF_SPHERE_VISIBLE(p->pos.m_RwV3d, p->size) {
            pool.next();
            if (!pool.valid()) {
                return p - (Particle*)mem;
            }

            *pool.pos = newPos;
            pool.SetRot(p->rot);
            pool.color->b = 255;
            pool.color->g = 255;
            pool.color->r = 255;
            pool.color->a = 255;
            pool.size->assign(p->size, p->size);

            switch (p->cell) {
            case 0:
                pool.uv[0].x = 0.0f;
                pool.uv[0].y = 0.0f;
                pool.uv[1].x = 0.5f;
                pool.uv[1].y = 0.5f;
                break;
            case 1:
                pool.uv[0].x = 0.5f;
                pool.uv[0].y = 0.0f;
                pool.uv[1].x = 1.0f;
                pool.uv[1].y = 0.5f;
                break;
            case 2:
                pool.uv[0].x = 0.0f;
                pool.uv[0].y = 0.5f;
                pool.uv[1].x = 0.5f;
                pool.uv[1].y = 1.0f;
                break;
            case 3:
                pool.uv[0].x = 0.5f;
                pool.uv[0].y = 0.5f;
                pool.uv[1].x = 1.0f;
                pool.uv[1].y = 1.0f;
                break;
            }
        }

        p++;
    }

    return end - (Particle*)mem;
}

void zNPCProjectileGrubArc::Emit(F32& emit_remaining, const ArcConfig* cfg, xModelInstance* model, zNPCProjectile* ownerGrub, F32 dt, S32 sysID)
{
    if (!cfg) {
        cfg = &defaultArcConfig;
    }

    if (xModelIsPreinstanced(model)) {
        return;
    }

    xASSERT_FMT_L(1010, cfg->emitAll || dt >= 0, "Prog Bug:\nIf ArcConfig.emitAll is false, you must supply a dt!");

    if (cfg->emitAll) {
        dt = 1.0f;
    }

    S32 emit;
    F32 emit_rate = cfg->emitRate * dt + emit_remaining;
    emit = emit_rate;
    emit_remaining = emit_rate - emit;

    if (sysID == -1) {
        sysID = systemID;
    }

    while (emit > 0) {
        Particle* p;
        S32 count = xParticleBatchEmit(sysID, emit, (U8**)&p);
        if (count == 0) {
            emit_remaining = 0.0f;
            break;
        }

        Particle* end = p + count;
        while (p != end) {
            p->life = xurand() * (cfg->lifeMax - cfg->lifeMin) + cfg->lifeMin;
            p->swapTime = cfg->swapTime;
            p->cell = xrand_RandomRange(0, 3);
            p->size = xurand() * (cfg->sizeMax - cfg->sizeMin) + cfg->sizeMin;
            p->rot = 2.0f * PI * xurand() - PI;
            p->cfg = cfg;
            p->refModel = model;
            p->ownerGrub = ownerGrub;
            p->pos = xVec3::m_Null;

            if (!ownerGrub) {
                RpGeometry* geom = p->refModel->Data->geometry;
                p->vertIdx = xrand_RandomChoice(geom->numVertices);

                if (!p->cfg->attachToParent) {
                    iModelVertEval(model->Data, p->vertIdx, 1, model->Mat, NULL, &p->pos);
                }
            }

            p++;
        }

        emit -= count;
    }
}

struct GrubHitExplosion
{
    xModelInstance* model;
    F32 maxLife;
    F32 currLife;
    bool active;
};

static const U32 HIT_EXPLOSION_MODEL_ID = xStrHash("fx_grub_reg_hit");
static GrubHitExplosion* sHitExplosions;

void zNPCProjectileGrubHitExplosionSceneSetup()
{
    sHitExplosions = (GrubHitExplosion*)xMEMALLOC_L(MAX_HIT_EXPLOSIONS * sizeof(GrubHitExplosion), 0, eMemMgrTag_NPCFX, 0, 1099);
    zNPCProjectileGrubHitExplosionSceneReset();
}

void zNPCProjectileGrubHitExplosionSceneReset()
{
    RpAtomic* data = xModelFindAtomic(HIT_EXPLOSION_MODEL_ID, NULL);

    for (S32 i = 0; i < MAX_HIT_EXPLOSIONS; i++) {
        if (sHitExplosions[i].model) {
            xModelInstanceFree_L(sHitExplosions[i].model, true, 1111);
        }

        if (data) {
            sHitExplosions[i].model = xModelInstanceAlloc(data, NULL, 0, 0, NULL);
            xModelInstanceSetID_L(1116, sHitExplosions[i].model, HIT_EXPLOSION_MODEL_ID);
            sHitExplosions[i].active = false;
        } else {
            sHitExplosions[i].model = NULL;
            sHitExplosions[i].active = false;
        }
    }
}

void zNPCProjectileGrubHitExplosionEmit(const xMat4x3& mat)
{
    if (!sHitExplosions) {
        return;
    }

    for (S32 i = 0; i < MAX_HIT_EXPLOSIONS; i++) {
        if (sHitExplosions[i].model && !sHitExplosions[i].active) {
            xMat4x3* frame = (xMat4x3*)sHitExplosions[i].model->Mat;
            xMat4x3Copy(frame, &mat);

            sHitExplosions[i].model->Scale.x = 0.01f;
            sHitExplosions[i].model->Scale.y = 0.01f;
            sHitExplosions[i].model->Scale.z = 0.01f;
            sHitExplosions[i].model->Alpha = 1.0f;

            sHitExplosions[i].maxLife = 0.3f;
            sHitExplosions[i].currLife = sHitExplosions[i].maxLife;

            sHitExplosions[i].active = true;

            break;
        }
    }
}

void zNPCProjectileGrubHitExplosionUpdate(F32 dt)
{
    if (!sHitExplosions) {
        return;
    }

    for (S32 i = 0; i < MAX_HIT_EXPLOSIONS; i++) {
        if (sHitExplosions[i].active) {
            sHitExplosions[i].currLife -= dt;
            if (sHitExplosions[i].currLife <= 0.0f) {
                sHitExplosions[i].active = false;
                continue;
            }

            F32 scale = (sHitExplosions[i].maxLife - sHitExplosions[i].currLife) / sHitExplosions[i].maxLife;
            scale = MAX(scale, 0.01f);
            sHitExplosions[i].model->Scale.x = scale;
            sHitExplosions[i].model->Scale.y = scale;
            sHitExplosions[i].model->Scale.z = scale;
            sHitExplosions[i].model->Alpha = 1.0f - scale * scale;
        }
    }
}

void zNPCProjectileGrubHitExplosionRender()
{
    if (!sHitExplosions) {
        return;
    }

    for (S32 i = 0; i < MAX_HIT_EXPLOSIONS; i++) {
        if (sHitExplosions[i].active) {
            xModelRender(sHitExplosions[i].model);
        }
    }
}

static const U32 BIG_HIT_EXPLOSION_MODEL_ID = xStrHash("fx_grub_UM_hit1");
xTWEAKABLE F32 BIG_HIT_AWAY_KNOCKBACK = 40.0f;
xTWEAKABLE F32 BIG_HIT_UP_KNOCKBACK = 20.0f;

struct GrubBigHitExplosion
{
    xModelInstance* model;
    xMat4x3 ffeMat;
    F32 maxLife;
    F32 currLife;
    F32 modelMaxLife;
    F32 modelCurrLife;
    bool active;
    F32 radius;
    xEnt* owner;
    S32 damage;
    zForceFieldEffect* ffe;
    bool fading;
    F32 rippleTimer;
};

static GrubBigHitExplosion* sBigHitExplosions;

void zNPCProjectileGrubBigHitExplosionSceneSetup()
{
    sBigHitExplosions = (GrubBigHitExplosion*)xMEMALLOC_L(MAX_BIG_HIT_EXPLOSIONS * sizeof(GrubBigHitExplosion), 0, eMemMgrTag_NPCFX, 0, 1230);

    for (S32 i = 0; i < MAX_BIG_HIT_EXPLOSIONS; i++) {
        sBigHitExplosions[i].model = NULL;
    }

    zNPCProjectileGrubBigHitExplosionSceneReset();
}

void zNPCProjectileGrubBigHitExplosionSceneReset()
{
    RpAtomic* data = xModelFindAtomic(BIG_HIT_EXPLOSION_MODEL_ID, NULL);

    for (S32 i = 0; i < MAX_BIG_HIT_EXPLOSIONS; i++) {
        if (sBigHitExplosions[i].model) {
            xModelInstanceFree_L(sBigHitExplosions[i].model, true, 1248);
        }

        if (data) {
            sBigHitExplosions[i].model = xModelInstanceAlloc(data, NULL, 0, 0, NULL);
            xModelInstanceSetID_L(1253, sBigHitExplosions[i].model, BIG_HIT_EXPLOSION_MODEL_ID);
            sBigHitExplosions[i].active = false;
        } else {
            sBigHitExplosions[i].model = NULL;
            sBigHitExplosions[i].active = false;
        }
    }
}

void zNPCProjectileGrubBigHitExplosionUpdate(F32 dt)
{
    if (!sBigHitExplosions) {
        return;
    }

    for (S32 i = 0; i < MAX_BIG_HIT_EXPLOSIONS; i++) {
        if (sBigHitExplosions[i].active) {
            sBigHitExplosions[i].currLife -= dt;
            sBigHitExplosions[i].modelCurrLife -= dt;
            if (sBigHitExplosions[i].currLife <= 0.0f) {
                sBigHitExplosions[i].active = false;
                sBigHitExplosions[i].ffe->FreeForceField();
                sBigHitExplosions[i].ffe = NULL;
                continue;
            }

            if (sBigHitExplosions[i].modelCurrLife > 0.0f && sBigHitExplosions[i].model) {
                F32 modelScale = 4.0f * (sBigHitExplosions[i].radius *
                                         ((sBigHitExplosions[i].modelMaxLife - sBigHitExplosions[i].modelCurrLife) /
                                          sBigHitExplosions[i].modelMaxLife));
                modelScale = MAX(modelScale, 0.01f);
                sBigHitExplosions[i].model->Scale.x = modelScale;
                sBigHitExplosions[i].model->Scale.y = modelScale;
                sBigHitExplosions[i].model->Scale.z = modelScale;
                sBigHitExplosions[i].model->Alpha =
                    (sBigHitExplosions[i].modelMaxLife - sBigHitExplosions[i].modelCurrLife) / sBigHitExplosions[i].modelMaxLife;
            }

            F32 fadeOut = sBigHitExplosions[i].ffe->GetShieldFadeOutTime();

            F32 maxLife = sBigHitExplosions[i].maxLife - fadeOut;
            F32 scale = (maxLife - sBigHitExplosions[i].currLife) / maxLife * sBigHitExplosions[i].radius;
            scale = MAX(scale, 0.01f);
            if (sBigHitExplosions[i].currLife <= fadeOut) {
                scale = sBigHitExplosions[i].radius;
            }

            xVec3 position = sBigHitExplosions[i].ffeMat.pos;
            sphere_damage(
                sBigHitExplosions[i].owner, position, scale, sBigHitExplosions[i].damage, sBigHitExplosions[i].damage,
                sBigHitExplosions[i].damage, BIG_HIT_AWAY_KNOCKBACK, BIG_HIT_UP_KNOCKBACK, zHS_ENEMY_FLYBACK);

            xMat4x3 model_mat = sBigHitExplosions[i].ffeMat;
            model_mat.right *= scale;
            model_mat.up *= scale;
            model_mat.at *= scale;
            if (sBigHitExplosions[i].rippleTimer < 0.0f) {
                sBigHitExplosions[i].ffe->EmitRandomRipple(0.75f);
                sBigHitExplosions[i].rippleTimer = 0.2f;
            }

            sBigHitExplosions[i].ffe->Move(model_mat);
            sBigHitExplosions[i].ffe->Update(dt);

            if (!sBigHitExplosions[i].fading && sBigHitExplosions[i].currLife <= fadeOut) {
                sBigHitExplosions[i].ffe->DestroyShield(dt, NULL);
                sBigHitExplosions[i].fading = true;
            }
        }
    }
}

void zNPCProjectileGrubBigHitExplosionRender()
{
    if (!sBigHitExplosions) {
        return;
    }

    for (S32 i = 0; i < MAX_BIG_HIT_EXPLOSIONS; i++) {
        if (sBigHitExplosions[i].active) {
            if (sBigHitExplosions[i].modelCurrLife > 0.0f && sBigHitExplosions[i].model) {
                xModelRender(sBigHitExplosions[i].model);
            }
        }
    }
}

void zNPCProjectileGrubFX_SceneSetup()
{
    zNPCProjectileGrubSparks::SceneSetup();
    zNPCProjectileEGrubSparks::SceneSetup();
    zNPCProjectileGrubArc::SceneSetup();
    zNPCProjectileGrubHitExplosionSceneSetup();
    zNPCProjectileGrubBigHitExplosionSceneSetup();
}

void zNPCProjectileGrubFX_SceneExit()
{
    sHitExplosions = NULL;
    sBigHitExplosions = NULL;
}

void zNPCProjectileGrubFX_SceneReset()
{
    zNPCProjectileGrubHitExplosionSceneReset();
    zNPCProjectileGrubBigHitExplosionSceneReset();
}

void zNPCProjectileGrubFX_Update(F32 dt)
{
    zNPCProjectileGrubHitExplosionUpdate(dt);
    zNPCProjectileGrubBigHitExplosionUpdate(dt);
}

void zNPCProjectileGrubFX_RenderModels()
{
    zNPCProjectileGrubHitExplosionRender();
    zNPCProjectileGrubBigHitExplosionRender();
}
