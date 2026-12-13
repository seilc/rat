#ifndef ZPARTICLEGENERATOR_H
#define ZPARTICLEGENERATOR_H

#include "xBase.h"
#include "xDebugTweak.h"
#include "xEnt.h"
#include "zParticleAsset.h"

struct zParticleGenerator;

class zParticleSystem
{
public:
    struct relative_ordering
    {
        S32 other;
        bool before_other;
    };

    // need
    // GUESSED NAMES
    enum
    {
        NEED_SCENE_ENTER = 0x1,
        NEED_SCENE_EXIT = 0x2,
        NEED_SETUP = 0x4,
        NEED_RESET = 0x8,
        NEED_UPDATE = 0x10,
        NEED_PRE_RENDER = 0x20,
        NEED_RENDER = 0x40
    };

    S32 type;
    S32 need;
    zParticleGenerator** generators;
    S32 generators_size;
    S32 generators_active;

    virtual zParticleGenerator* create_generator(zParticleAsset& asset) = 0;
    virtual void destroy_generator(zParticleGenerator*) {}
    virtual void scene_enter() {}
    virtual void scene_exit() {}
    virtual void setup() {}
    virtual void reset();
    virtual void update(F32 dt) {}
    virtual void pre_render() {}
    virtual void render() {}
    virtual relative_ordering* get_ordering(S32& size, S32) { size = 0; return NULL; }
    virtual S32 get_asset_size() const = 0;

    template <class T>
    inline void update_generators(F32 dt);

#if DEBUG || RELEASE
    zParticleSystem(S32 type, S32 need, const char* name) : type(type), need(need), name(name) {}
    virtual void add_tweaks(const char* prefix) {}
    virtual void debug_render(bool all) {}

    const char* name;
#else
    zParticleSystem(S32 type, S32 need) : type(type), need(need) {}
#endif
};

#if DEBUG || RELEASE
#define zPARTICLESYSTEM(type, need, name) zParticleSystem(type, need, name) // GUESSED NAME
#else
#define zPARTICLESYSTEM(type, need, name) zParticleSystem(type, need) // GUESSED NAME
#endif

struct zParticleGenerator : xBase
{
    // flags
    enum
    {
        FLAG_ON = 0x1,
        FLAG_RUNNING = 0x2
    };

    zParticleAsset* asset;
    S32 flags;
    F32 lifetime;

    void create(zParticleSystem&, zParticleAsset& asset);
    virtual void reset();
    virtual void activate(xEnt* = NULL);
    virtual void deactivate(xEnt* = NULL);
    virtual bool cullUpdate();
    virtual void pause();
    virtual void resume();
    static void event_handler(xBase* from, xBase* to, U32 event, const F32* argf, xBase* toParamWidget,
                              U32 toParamWidgetID);
    static xEnt* get_attach_entity(const zParticleAsset& asset);
    static void perturb_dir(xVec3& dir, F32 angle);

#if DEBUG || RELEASE
    static void addTweaksCB(const tweak_info& info);
    static void on_tweaked(const tweak_info& info);
    virtual void add_tweaks(const char* prefix);
    virtual void debug_render(bool all);
    virtual void asset_tweaked(const zParticleAsset& asset) {}

    friend void zParticleSetup();

protected:
    char tweakPrefix[128];

private:
    struct debug_info;

    debug_info* debug;
#endif
};

template <class T>
inline void zParticleSystem::update_generators(F32 dt)
{
    T** it = (T**)generators;
    T** end_it = it + generators_size;
    for (; it != end_it; it++) {
        T& gen = **it;
        if (!(gen.flags & gen.FLAG_ON)) {
            continue;
        }
        bool cullUpdate = gen.cullUpdate();
        S32 isRunning = gen.flags & gen.FLAG_RUNNING;

        if (gen.lifetime > 0.0f) {
            gen.lifetime -= dt;
            if (gen.lifetime <= 0.0f) {
                gen.deactivate(NULL);
                continue;
            }
        }

        if (cullUpdate && isRunning)
            gen.pause();
        else if (!cullUpdate && !isRunning)
            gen.resume();

        if (gen.flags & gen.FLAG_RUNNING) {
            gen.update(dt);
        }
    }
}

void zParticleSceneEnter();
void zParticleSceneExit();
void zParticleSetup();
void zParticleReset();
void zParticleUpdate(F32 dt);
void zParticlePreRender();
void zParticleRender();

#endif
