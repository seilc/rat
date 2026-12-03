#ifndef ZPARTICLESYSTEMPOP_H
#define ZPARTICLESYSTEMPOP_H

#include "xParticleBatch.h"
#include "zParticleGenerator.h"

class zParticleLocator;
struct zParticleGeneratorPop;

class zParticleSystemPop : public zParticleSystem
{
    xParticleBatchGroup batch_group;

public:
    struct particle_instance
    {
        xVec3 loc;
        F32 age;
        xVec3 vel;
        U32 flags;
        F32 rotation;
        F32 rotSpeed;
        F32 pad[2];
    };

    struct asset_data
    {
        F32 gravity;
        F32 drift;
        F32 outVel;
        F32 size;
        F32 rotSpeed;
        F32 lifetime;
        F32 maxAlpha;
    };

    zParticleSystemPop() : zPARTICLESYSTEM(zParticleAsset::SYSTEM_POP, NEED_SCENE_ENTER | NEED_RESET | NEED_UPDATE, "Pop") {}

    virtual zParticleGenerator* create_generator(zParticleAsset& asset);
    virtual void scene_enter();
    virtual void scene_exit();
    virtual void update(F32 dt);
    virtual S32 get_asset_size() const;
    static S32 update_particles(U8* mem, S32 count, ptank_pool& apool, F32 dt, void* context);

    friend struct zParticleGeneratorPop;
};

struct zParticleGeneratorPop : zParticleGenerator
{
    static const S32 MAX_LOCATORS = 40;

    void update(F32 dt);
    void create(zParticleSystemPop& system, zParticleAsset& asset);
    virtual void reset();
    zParticleLocator* findLocator(xEnt* ent); // UNUSED
    virtual void activate(xEnt* ent);
    void activateEnt(xEnt* ent);
    virtual void deactivate(xEnt* ent);
    void deactivateEnt(xEnt* ent);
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
    };
#endif

    zParticleSystemPop* system;
    xEnt* attach_to;
    F32 emitted;
    zParticleLocator* locators[MAX_LOCATORS];
    S32 numLocators;
    S32 batch_id;
#if DEBUG || RELEASE
    debug debugInfo;
#endif

    friend class zParticleSystemPop;
};

zParticleLocator* allocLocator();
void freeLocator(zParticleLocator* locator);

#endif
