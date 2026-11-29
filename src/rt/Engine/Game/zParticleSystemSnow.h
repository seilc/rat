#ifndef ZPARTICLESYSTEMSNOW_H
#define ZPARTICLESYSTEMSNOW_H

#include "xParticleBatch.h"
#include "zParticleGenerator.h"

struct zParticleGeneratorSnow;
struct zParticleSnowSubBox;

class zParticleSystemSnow : public zParticleSystem
{
    xParticleBatchGroup batch_group;

public:
    struct particle_instance
    {
        xVec3 loc;
        zParticleSnowSubBox* subBoxPtr;
        xVec3 orig;
        F32 scale;
        xVec2 driftSpeed;
        F32 rotation;
        S16 rotSpeed;
        U16 flags;
    };

    struct asset_data
    {
        F32 gravity;
        F32 driftForce;
        F32 maxDriftSpeed;
        F32 maxDriftDist;
        F32 minScale;
        F32 maxScale;
        F32 maxRotSpeed;
    };

    zParticleSystemSnow() : zPARTICLESYSTEM(zParticleAsset::SYSTEM_SNOW, NEED_SCENE_ENTER | NEED_RESET | NEED_UPDATE, "Snow") {}

    virtual zParticleGenerator* create_generator(zParticleAsset& asset);
    virtual void scene_enter();
    virtual void update(F32 dt);
    virtual S32 get_asset_size() const;
    static S32 update_particles(U8* mem, S32 count, ptank_pool& apool, F32 dt, void* context);

    friend struct zParticleGeneratorSnow;
};

#endif
