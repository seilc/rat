#ifndef ZPARTICLESYSTEMSNOW_H
#define ZPARTICLESYSTEMSNOW_H

#include "xParticleBatch.h"
#include "zParticleGenerator.h"
#include "zParticleLocator.h"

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

struct zParticleGeneratorSnow : zParticleGenerator
{
    struct particleLocation
    {
        xVec3 loc;
        zParticleSnowSubBox* boxPtr;
    };

    void updateSubBoxStatus(S32& activeBoxes, S32& newBoxes);
    S32 makeLocations(particleLocation* locList, F32 dt);
    void update(F32 dt);
    void create(zParticleSystemSnow& system, zParticleAsset& asset);
    virtual void reset();
    virtual void activate(xEnt*);
    virtual void deactivate(xEnt*);
    virtual void resume();
    virtual void pause();
    virtual bool cullUpdate();
#if DEBUG || RELEASE
    virtual void add_tweaks(const char* prefix);
    virtual void debug_render(bool all);
#endif

protected:
#if DEBUG || RELEASE
    struct debug
    {
        S32 attemptedEmit;
        S32 failedEmit;
        S32 activeBoxes;
    };
#endif

    zParticleSystemSnow* system;
    xEnt* attach_to;
    F32 emitted;
    zParticleLocator locator;
    S32 batch_id;
    bool firstEmit;
    bool killParticles;
    S32 numSubBoxes;
    F32 subBoxRowSize;
    F32 subBoxColSize;
    F32 subBoxHeight;
    F32 subBoxRadius;
    xMat4x3 subBoxRotMat;
    zParticleSnowSubBox* subBoxList;
#if DEBUG || RELEASE
    debug debugInfo;
#endif

    friend class zParticleSystemSnow;
};

#endif
