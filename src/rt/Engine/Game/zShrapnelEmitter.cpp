#include "xCommon.h"
#include "zShrapnelEmitter.h"

#include "xDebugTweak.h"
#include "xEnt.h"
#include "xMath.h"
#include "xMemMgr.h"
#include "xModel.h"
#include "xModelPipe.h"
#include "xRand.h"
#include "xString.h"
#include "xstransvc.h"
#include "xutil.h"
#include "zGlobals.h"
#include "zPlayer.h"
#include "zScene.h"
#include "zShrapnel.h"

#include "decomp.h"

#include <string.h>

#define DEFAULT_SPHERE_EMITTERS_MAX 16
#define DEFAULT_FRAG_ASSET_MAX 32

enum
{
    MAX_FRAG_MODELS = 12
};

namespace
{
    struct shared_frag_asset;
#if DEBUG || RELEASE
    struct debug_info;
#endif
}

struct zShrapnelEmitterSphere::activity_data
{
    xMat4x3 mat;
    struct
    {
        bool modulate_color;
    } flag;
    zShrapnelEmitterSphere* owner;
    const config_type* cfg;
    shared_frag_asset* asset;
    xModelInstance parent_model;
    U32 model_ids[MAX_FRAG_MODELS];
    RpAtomic* models[MAX_FRAG_MODELS];
    S32 models_size;
    xVec3* dir;
    F32 zmin;
    F32 zmax;
    F32 radius_range;
    F32 vel_range;
    F32 intensity_range;
    F32 rot_vel_range;
    F32 scale_range;
};

namespace
{
    namespace tweak
    {
        namespace debug
        {
            namespace test_sphere
            {
                xTWEAKABLE bool track_player = true;
                xTWEAKABLE F32 repeat_delay = -1.0f;
                xTWEAKABLE F32 yoffset = 0.0f;
                xTWEAKABLE F32 dir_yaw = 0.0f;
                xTWEAKABLE F32 dir_pitch = 0.0f;
                xTWEAKABLE F32 dir_roll = 0.0f;
            } // namespace test_sphere
        } // namespace debug

#if DEBUG || RELEASE
        void add_tweaks()
        {
            const char* prefix = "FX|Shrapnel Emitter|";

            xAUTOTWEAK_BOOL_VAR(prefix, debug::test_sphere::track_player, NULL, NULL, 0, true);
            xAUTOTWEAK_VAR(prefix, debug::test_sphere::yoffset, -1000.0f, 1000.0f, NULL, NULL, 0, true);
            xAUTOTWEAK_VAR(prefix, debug::test_sphere::repeat_delay, -1.0f, 100.0f, NULL, NULL, 0, true);
            xAUTOTWEAK_VAR(prefix, debug::test_sphere::dir_yaw, -100000.0f, 100000.0f, NULL, NULL, 0, true);
            xAUTOTWEAK_VAR(prefix, debug::test_sphere::dir_pitch, -90.0f, 90.0f, NULL, NULL, 0, true);
            xAUTOTWEAK_VAR(prefix, debug::test_sphere::dir_roll, -100000.0f, 100000.0f, NULL, NULL, 0, true);
        }
#else
        void add_tweaks() {}
#endif
    } // namespace tweak

    struct shared_frag_asset
    {
        union
        {
            S32 refcount;
            shared_frag_asset* next;
        };
        zShrapnelEmitterSphere* owner;
        zShrapnelAsset shrap;
        zFragProjectileAsset proj;
    };

    class module_type
    {
    public:
        module_type(S32 sphere_emitters_max, S32 frag_asset_max, bool tweak_alloc);
        void reset();
        void update(F32 dt);
        void render();
        shared_frag_asset* alloc_frag_asset();
        void free_frag_asset(shared_frag_asset* frag);
        void ref_frag_asset(shared_frag_asset* frag);
        void unref_frag_asset(shared_frag_asset* frag);
        shared_frag_asset* get_frag_asset(const zFragProjectileAsset* from);

    private:
        friend class zShrapnelEmitterSphere;

        struct
        {
            U8 foo;
        } flag;
        zShrapnelEmitterSphere::activity_data* sphere_emitters;
        S32 sphere_emitters_max;
        S32 sphere_emitters_used;
        shared_frag_asset* frag_asset_buffer;
        shared_frag_asset* frag_asset_head;
        S32 frag_asset_max;
#if DEBUG || RELEASE
        debug_info* debug;

        void add_tweaks();
        void debug_init();
        void debug_update(F32 dt);
#else
        void debug_init() {}
        void debug_update(F32) {}
#endif
    };

    module_type* module;

#if DEBUG || RELEASE
    struct debug_info
    {
        struct
        {
            zShrapnelEmitterSphere emitter;
            zShrapnelEmitterSphere::config_type cfg;
            xVec3 center;
            F32 repeat_time;
        } test_sphere;
    };
#endif

    void get_scene_parameters(S32& sphere_emitters_max, S32& frag_asset_max)
    {
        sphere_emitters_max = DEFAULT_SPHERE_EMITTERS_MAX;
        frag_asset_max = DEFAULT_FRAG_ASSET_MAX;
    }

    module_type::module_type(S32 sphere_emitters_max, S32 frag_asset_max, bool tweak_alloc)
        : sphere_emitters_max(sphere_emitters_max), frag_asset_max(frag_asset_max)
    {
#if DEBUG || RELEASE
        if (tweak_alloc) {
            sphere_emitters = new (eMemTweakType_0, eMemMgrTag_Shrapnel) zShrapnelEmitterSphere::activity_data[sphere_emitters_max];
            frag_asset_buffer = new (eMemTweakType_0, eMemMgrTag_Shrapnel) shared_frag_asset[frag_asset_max];
        } else
#endif
        {
            sphere_emitters = new (eMemStaticType_0, eMemMgrTag_Shrapnel) zShrapnelEmitterSphere::activity_data[sphere_emitters_max];
            frag_asset_buffer = new (eMemStaticType_0, eMemMgrTag_Shrapnel) shared_frag_asset[frag_asset_max];
        }

        reset();

        debug_init();
    }

    void module_type::reset()
    {
        sphere_emitters_used = 0;
        memset(frag_asset_buffer, 0, frag_asset_max * sizeof(shared_frag_asset));

        shared_frag_asset* proj = frag_asset_buffer, *end_proj = proj + frag_asset_max - 1;
        for (; proj != end_proj; proj++)
            proj->next = proj + 1;

        proj->next = NULL;
        frag_asset_head = frag_asset_buffer;
    }

    void module_type::update(F32 dt)
    {
        zShrapnelEmitterSphere::activity_data* sphere_emitter = sphere_emitters, *end_sphere_emitter = sphere_emitter + sphere_emitters_used;

        for (; sphere_emitter != end_sphere_emitter; sphere_emitter++)
            sphere_emitter->owner->update(dt);

        debug_update(dt);
    }

    void module_type::render()
    {
    }

    shared_frag_asset* module_type::alloc_frag_asset()
    {
        xASSERT_L(191, frag_asset_head != 0);
        shared_frag_asset* proj = frag_asset_head;
        frag_asset_head = proj->next;
        proj->refcount = 0;
        return proj;
    }

    void module_type::free_frag_asset(shared_frag_asset* frag)
    {
        xASSERT_L(200, (frag >= frag_asset_buffer) && (frag < (frag_asset_buffer + frag_asset_max)));
#if DEBUG || RELEASE
        shared_frag_asset* it = frag_asset_head;
        for (; it; it = it->next)
            xASSERT_L(204, it != frag);
#endif
        frag->next = frag_asset_head;
        frag_asset_head = frag;
    }

    void module_type::ref_frag_asset(shared_frag_asset* frag)
    {
        xASSERT_L(212, (frag >= frag_asset_buffer) && (frag < (frag_asset_buffer + frag_asset_max)));
        xASSERT_L(213, !((frag->next >= frag_asset_buffer) && (frag->next < (frag_asset_buffer + frag_asset_max))));
        xASSERT_L(214, frag->refcount < 1000);
        xASSERT_L(215, frag->refcount >= 0);
        frag->refcount++;
    }

    void module_type::unref_frag_asset(shared_frag_asset* frag)
    {
        xASSERT_L(221, (frag >= frag_asset_buffer) && (frag < (frag_asset_buffer + frag_asset_max)));
        xASSERT_L(222, !((frag->next >= frag_asset_buffer) && (frag->next < (frag_asset_buffer + frag_asset_max))));
        xASSERT_L(223, frag->refcount < 1000);
        xASSERT_L(224, frag->refcount > 0);
        frag->refcount--;
        if (frag->refcount <= 0)
            free_frag_asset(frag);
    }

    shared_frag_asset* module_type::get_frag_asset(const zFragProjectileAsset* from)
    {
        shared_frag_asset* proj = (shared_frag_asset*)((U8*)from - offsetof(shared_frag_asset, proj));
        xASSERT_L(233, (proj >= frag_asset_buffer) && (proj < (frag_asset_buffer + frag_asset_max)));
        return proj;
    }

#if DEBUG || RELEASE
    void module_type::add_tweaks()
    {
        const char* prefix = "FX|Shrapnel Emitter|";
    }

    void module_type::debug_init()
    {
        debug = new (eMemTweakType_0, eMemMgrTag_Debug) debug_info;
        debug->test_sphere.emitter.create();
        add_tweaks();

        static U32 test_models[] = {
            xStrHash("fx_nuke_MRi_rock_a"),
            xStrHash("fx_nuke_MRi_rock_b"),
            xStrHash("fx_nuke_MRi_rock_c"),
        };

        debug->test_sphere.emitter.set_default_config(debug->test_sphere.cfg);
        debug->test_sphere.cfg.models = test_models;
        debug->test_sphere.cfg.models_size = ARRAY_LENGTH(test_models);

        debug->test_sphere.emitter.add_config_tweaks("FX|Shrapnel Emitter|debug|test_sphere|", debug->test_sphere.cfg, NULL, NULL);
    }

    void module_type::debug_update(F32 dt)
    {
        if (tweak::debug::test_sphere::repeat_delay >= 0.0f) {
            if (tweak::debug::test_sphere::track_player) {
                debug->test_sphere.center = xEntGetFrame(CURPLAYERS[0])->pos;
                debug->test_sphere.center.y += tweak::debug::test_sphere::yoffset;
            }

            debug->test_sphere.repeat_time += dt;
            if (debug->test_sphere.repeat_time >= tweak::debug::test_sphere::repeat_delay) {
                debug->test_sphere.repeat_time -= tweak::debug::test_sphere::repeat_delay;
                if (debug->test_sphere.repeat_time >= tweak::debug::test_sphere::repeat_delay)
                    debug->test_sphere.repeat_time = tweak::debug::test_sphere::repeat_delay;

                bool havamodel = false;
                for (S32 i = 0; i < debug->test_sphere.cfg.models_size; i++) {
                    if (xModelFindAtomic(debug->test_sphere.cfg.models[i])) {
                        havamodel = true;
                        break;
                    }
                }

                if (havamodel) {
                    debug->test_sphere.emitter.activate(debug->test_sphere.cfg);
                    F32 yaw = DEG2RAD(tweak::debug::test_sphere::dir_yaw);
                    F32 pitch = DEG2RAD(tweak::debug::test_sphere::dir_pitch);
                    F32 roll = DEG2RAD(tweak::debug::test_sphere::dir_roll);
                    if (yaw != xrmod(yaw)) {
                        yaw = xrmod(yaw);
                        tweak::debug::test_sphere::dir_yaw = (180.0f / M_PI) * yaw;
                    }

                    if (roll != xrmod(roll)) {
                        roll = xrmod(roll);
                        tweak::debug::test_sphere::dir_roll = (180.0f / M_PI) * roll;
                    }

                    xMat4x3 mat;
                    xMat3x3Euler(&mat, yaw, pitch, roll);
                    mat.pos = debug->test_sphere.center;
                    debug->test_sphere.emitter.spawn(mat, -1);
                    debug->test_sphere.emitter.deactivate();
                }
            }
        } else {
            debug->test_sphere.repeat_time = 0.0f;
        }
    }
#endif
} // namespace

void zShrapnelEmitterSceneEnter()
{
    S32 sphere_emitters_max, frag_asset_max;
    get_scene_parameters(sphere_emitters_max, frag_asset_max);

    if (sphere_emitters_max <= 0) {
#if DEBUG || RELEASE
        module = new (eMemTweakType_0, eMemMgrTag_Shrapnel) module_type(DEFAULT_SPHERE_EMITTERS_MAX, frag_asset_max <= 0 ? DEFAULT_FRAG_ASSET_MAX : frag_asset_max, true);
#else
        module = NULL;
#endif
    } else {
        module = new (eMemStaticType_0, eMemMgrTag_Shrapnel) module_type(sphere_emitters_max, frag_asset_max, false);
    }

    if (module)
        tweak::add_tweaks();
}

void zShrapnelEmitterSceneExit()
{
    if (!module)
        return;
}

void zShrapnelEmitterReset()
{
    if (module)
        module->reset();
}

void zShrapnelEmitterUpdate(F32 dt)
{
    if (module)
        module->update(dt);
}

void zShrapnelEmitterRender()
{
    if (module)
        module->render();
}

void zShrapnelEmitterSphere::set_default_config(config_type& cfg)
{
    cfg.spawn_min = 1;
    cfg.spawn_max = 1;
    cfg.radius_min = 0.0f;
    cfg.radius_max = 1.0f;
    cfg.pitch_min = -0.5f * M_PI;
    cfg.pitch_max = 0.5f * M_PI;
    cfg.vel_min = 1.0f;
    cfg.vel_max = 2.0f;
    cfg.scale_min = 1.0f;
    cfg.scale_max = 2.0f;
    cfg.rot_vel_min = 0.0f;
    cfg.rot_vel_max = 2.0f * M_PI;
    cfg.intensity_min = 1.0f;
    cfg.intensity_max = 1.0f;
    cfg.color.r = 1.0f;
    cfg.color.g = 1.0f;
    cfg.color.b = 1.0f;
    cfg.color.a = 1.0f;
    cfg.lifetime = 2.0f;
    cfg.gravity = 10.0f;
    cfg.bounce = 0.5f;
    cfg.friction = 0.0f;
    cfg.max_bounces = 3;
    cfg.proj_flags = 0;
    cfg.child = 0;
    cfg.models = NULL;
    cfg.models_size = 0;
}

#if DEBUG || RELEASE
DECOMP_FORCEACTIVE("asset.type == eFragProjectile");
#endif

void zShrapnelEmitterSphere::create()
{
    act = NULL;
}

void zShrapnelEmitterSphere::activate(const config_type& cfg)
{
    xASSERT_L(441, module != 0);
    xASSERT_L(442, !active());
    if (module->sphere_emitters_used >= module->sphere_emitters_max)
        return;
    if (!module->frag_asset_head)
        return;

    act = alloc_activity();
    act->owner = this;
    act->cfg = &cfg;
    act->asset = module->alloc_frag_asset();
    module->ref_frag_asset(act->asset);
    act->asset->owner = this;

    zShrapnelAsset& shrap = act->asset->shrap;
    shrap.fassetCount = 1;
    shrap.shrapnelID = 0;
    shrap.initCB = zShrapnel_DefaultInit;

    zFragProjectileAsset& proj = act->asset->proj;
    proj.type = eFragProjectile;
    proj.id = 0;
    memset(proj.parentID, 0, sizeof(proj.parentID));
    proj.delay = 0.0f;
    proj.minScale = 1.0f;
    proj.maxScale = 1.0f;
    proj._scaleCurveID = 0;
    proj._scaleCurve = NULL;

    memset(&act->parent_model, 0, sizeof(act->parent_model));
    act->parent_model.Mat = (RwMatrix*)&act->mat;

    set_config(cfg);
}

void zShrapnelEmitterSphere::deactivate()
{
    xASSERT_L(478, module != 0);
    xASSERT_L(479, active());
    module->unref_frag_asset(act->asset);
    free_activity(act);
    act = NULL;
}

void zShrapnelEmitterSphere::set_config(const config_type& cfg)
{
    xASSERT_L(487, module != 0);
    xASSERT_L(488, active());
    act->cfg = &cfg;

    act->radius_range = (1.0f / 4294967296.0f) * (cfg.radius_max - cfg.radius_min);
    act->vel_range = (1.0f / 4294967296.0f) * (cfg.vel_max - cfg.vel_min);
    act->intensity_range = (1.0f / 4294967296.0f) * (cfg.intensity_max - cfg.intensity_min);
    act->rot_vel_range = (1.0f / 4294967296.0f) * (cfg.rot_vel_max - cfg.rot_vel_min);
    act->scale_range = (1.0f / 4294967296.0f) * (cfg.scale_max - cfg.scale_min);
    act->zmin = isin(cfg.pitch_min);
    act->zmax = isin(cfg.pitch_max);

    act->flag.modulate_color = cfg.intensity_min < 1.0f || cfg.intensity_max < 1.0f || cfg.color.r < 1.0f ||
                               cfg.color.g < 1.0f || cfg.color.b < 1.0f;

    zFragProjectileAsset& proj = act->asset->proj;
    proj.lifetime = cfg.lifetime;
    proj.bounce = cfg.bounce;
    proj.maxBounces = cfg.max_bounces;
    proj.flags = cfg.proj_flags | 0x1000;
    proj.childID = cfg.child;
    proj.child = proj.childID == 0 ? NULL : (zShrapnelAsset*)xSTFindAsset(proj.childID);
    proj.gravity = cfg.gravity;

    act->models_size = 0;
    xASSERT_L(523, cfg.models_size <= MAX_FRAG_MODELS);
    for (S32 i = 0; i < cfg.models_size; i++) {
        U32 model_id = cfg.models[i];
        act->models[act->models_size] = xModelFindAtomic(model_id, &act->model_ids[act->models_size]);
        if (act->models[act->models_size])
            act->models_size++;
    }
    xASSERT_L(531, act->models_size > 0);

    xModelPipe pipe = xModelGetPipe(act->models[0]);
    if ((pipe.Flags & eSRCBLEND_MASK) == (ePIPEBLEND_ONE << eSRCBLEND_SHIFT))
        proj.flags |= 0x2000;
}

void zShrapnelEmitterSphere::spawn(const xMat4x3& mat, S32 amount)
{
    xASSERT_L(540, module != 0);
    xASSERT_L(541, active());

    if (amount < 0) {
        amount = act->cfg->spawn_min;
        S32 spawn_range = act->cfg->spawn_max - act->cfg->spawn_min;
        if (spawn_range > 0)
            amount += xrand_RandomInt32() % spawn_range;
    }
    if (amount <= 0) {
        return;
    }

    act->mat = mat;

    xVec3* dir_buffer = (xVec3*)xMEMPUSHTEMP_L(amount * sizeof(xVec3), 0, 555);
    xRandUniformSpherePoints(dir_buffer, amount, act->zmin, act->zmax);
    act->dir = dir_buffer;

    zShrapnelAsset& shrap = act->asset->shrap;
    zFragProjectileAsset& proj = act->asset->proj;
    for (S32 i = 0; i < amount; i++) {
        S32 model_index = xrand_RandomInt32() % act->models_size;
        proj.modelInfoID = act->model_ids[model_index];
        proj.modelFile = act->models[model_index];
        zShrapnel_DefaultInit(&shrap, &act->parent_model, NULL, NULL, cb_init_projectile);
    }

    xMEMPOPTEMP(dir_buffer);
}

void zShrapnelEmitterSphere::update(F32)
{
}

zShrapnelEmitterSphere::activity_data* zShrapnelEmitterSphere::alloc_activity()
{
    xASSERT_L(579, module->sphere_emitters_used < module->sphere_emitters_max);
    module->sphere_emitters_used++;
    return &module->sphere_emitters[module->sphere_emitters_used - 1];
}

void zShrapnelEmitterSphere::free_activity(activity_data* v)
{
    xASSERT_L(586, (v >= module->sphere_emitters) && (v < (module->sphere_emitters + module->sphere_emitters_used)));
    module->sphere_emitters_used--;
    activity_data* tail = module->sphere_emitters + module->sphere_emitters_used;
    if (v != tail) {
        *v = *tail;
        v->owner->act = v;
    }
}

void zShrapnelEmitterSphere::init_projectile(zFrag* frag)
{
    zFragProjectile& proj = frag->info.projectile;

    xVec3 dir;
    xMat3x3RMulVec(&dir, &act->mat, act->dir);
    act->dir++;

    F32 radius = act->cfg->radius_min + act->radius_range * xrand_RandomInt32();
    proj.path.initPos.x = dir.x * radius + act->mat.pos.x;
    proj.path.initPos.y = dir.y * radius + act->mat.pos.y;
    proj.path.initPos.z = dir.z * radius + act->mat.pos.z;

    F32 velmag = act->cfg->vel_min + act->vel_range * xrand_RandomInt32();
    proj.path.initVel.assign(dir.x * velmag, dir.y * velmag, dir.z * velmag);

    proj.alpha = act->cfg->color.a;
    if (act->flag.modulate_color) {
        F32 intensity = act->cfg->intensity_min + act->intensity_range * xrand_RandomInt32();
        proj.model->RedMultiplier = intensity * act->cfg->color.r;
        proj.model->GreenMultiplier = intensity * act->cfg->color.g;
        proj.model->BlueMultiplier = intensity * act->cfg->color.b;
        proj.model->Flags |= ModelInstance_Unk0x4000;
    }

    proj.angVel = act->cfg->rot_vel_min + act->rot_vel_range * xrand_RandomInt32();
    zShrapnel_CalcBounceCoefficients(proj.bounceC1, proj.bounceC2, act->cfg->bounce, act->cfg->friction);

    F32 scale = act->cfg->scale_min + act->scale_range * xrand_RandomInt32();
    xMat4x3& proj_mat = *(xMat4x3*)proj.model->Mat;
    xMat3x3MulScaleC(&proj_mat, &proj_mat, scale, scale, scale);
    proj.scale = scale;

    module->ref_frag_asset(act->asset);

    frag->destroy = cb_destroy_projectile;
}

void zShrapnelEmitterSphere::cb_init_projectile(zFrag* frag, zFragAsset* asset)
{
    xASSERT_L(649, frag->type == eFragProjectile);
    shared_frag_asset* sfrag = module->get_frag_asset((zFragProjectileAsset*)asset);
    sfrag->owner->init_projectile(frag);
}

void zShrapnelEmitterSphere::cb_destroy_projectile(zFrag* frag)
{
    xASSERT_L(656, frag->type == eFragProjectile);
    zFragProjectile& proj = frag->info.projectile;
    shared_frag_asset* sfrag = module->get_frag_asset(proj.fasset);
    module->unref_frag_asset(sfrag);
}

#if DEBUG || RELEASE
void zShrapnelEmitterSphere::add_config_tweaks(const char* prefix, config_type& cfg, const tweak_callback* cb, void* context)
{
    const tweak_callback* cb_convert_degrees;
    if (cb == NULL)
        cb_convert_degrees = &cb_tweak_convert_degrees;
    else
        cb_convert_degrees = xDebugTweakChainCallbacks(cb_tweak_convert_degrees, *cb);

    xAUTOTWEAK_MEMBER(prefix, cfg., spawn_min, 1, 1000, cb, context, 0, true);
    xAUTOTWEAK_MEMBER(prefix, cfg., spawn_max, 1, 1000, cb, context, 0, true);
    xAUTOTWEAK_MEMBER(prefix, cfg., radius_min, 0.0f, 100000.0f, cb, context, 0, true);
    xAUTOTWEAK_MEMBER(prefix, cfg., radius_max, 0.0f, 100000.0f, cb, context, 0, true);
    xAUTOTWEAK_MEMBER(prefix, cfg., pitch_min, -90.0f, 90.0f, cb_convert_degrees, context, 0, true);
    xAUTOTWEAK_MEMBER(prefix, cfg., pitch_max, -90.0f, 90.0f, cb_convert_degrees, context, 0, true);
    xAUTOTWEAK_MEMBER(prefix, cfg., vel_min, 0.0f, 100000.0f, cb, context, 0, true);
    xAUTOTWEAK_MEMBER(prefix, cfg., vel_max, 0.0f, 100000.0f, cb, context, 0, true);
    xAUTOTWEAK_MEMBER(prefix, cfg., scale_min, 0.01f, 100.0f, cb, context, 0, true);
    xAUTOTWEAK_MEMBER(prefix, cfg., scale_max, 0.01f, 100.0f, cb, context, 0, true);
    xAUTOTWEAK_MEMBER(prefix, cfg., rot_vel_min, 0.0f, 100000.0f, cb_convert_degrees, context, 0, true);
    xAUTOTWEAK_MEMBER(prefix, cfg., rot_vel_max, 0.0f, 100000.0f, cb_convert_degrees, context, 0, true);
    xAUTOTWEAK_MEMBER(prefix, cfg., intensity_min, 0.0f, 1.0f, cb, context, 0, true);
    xAUTOTWEAK_MEMBER(prefix, cfg., intensity_max, 0.0f, 1.0f, cb, context, 0, true);
    xAUTOTWEAK_MEMBER(prefix, cfg., color.r, 0.0f, 1.0f, cb, context, 0, true);
    xAUTOTWEAK_MEMBER(prefix, cfg., color.g, 0.0f, 1.0f, cb, context, 0, true);
    xAUTOTWEAK_MEMBER(prefix, cfg., color.b, 0.0f, 1.0f, cb, context, 0, true);
    xAUTOTWEAK_MEMBER(prefix, cfg., color.a, 0.0f, 1.0f, cb, context, 0, true);
    xAUTOTWEAK_MEMBER(prefix, cfg., lifetime, 0.01f, 100.0f, cb, context, 0, true);
    xAUTOTWEAK_MEMBER(prefix, cfg., gravity, -100000.0f, 100000.0f, cb, context, 0, true);
    xAUTOTWEAK_MEMBER(prefix, cfg., bounce, 0.0f, 1.0f, cb, context, 0, true);
    xAUTOTWEAK_MEMBER(prefix, cfg., friction, 0.0f, 1.0f, cb, context, 0, true);
    xAUTOTWEAK_MEMBER(prefix, cfg., max_bounces, 0, 1000, cb, context, 0, true);
    xAUTOTWEAK_FLAG(prefix, "env_collision", &cfg.proj_flags, k_ZFRAGPROJECTILEASSET_ENV_COLLISION, cb, context, 0);
    xAUTOTWEAK_FLAG(prefix, "orient_to_path", &cfg.proj_flags, k_ZFRAGPROJECTILEASSET_ORIENT_TO_PATH, cb, context, 0);

    const char **frag_labels, **model_labels;
    const U32 *frag_ids, *model_ids;
    U32 frags = zSceneGetAssetTweakMap(frag_labels, frag_ids, 'SHRP', 0);
    U32 models = zSceneGetModelTweakMap(model_labels, model_ids);
    xAUTOTWEAK_SELECT_MEMBER(prefix, cfg., child, frag_labels, frag_ids, frags, cb, context, 0, true);

    for (S32 i = 0; i < cfg.models_size; i++) {
        char name[128];
        U32 actual_id;
        if (xModelFindAtomic(cfg.models[i], &actual_id))
            ((U32*)cfg.models)[i] = actual_id;
        sprintf(name, "model%d", i);
        if (i == 0)
            xAUTOTWEAK_SELECT(prefix, name, (U32*)&cfg.models[i], model_labels + 1, model_ids + 1, models - 1, cb, context, 0, false);
        else
            xAUTOTWEAK_SELECT(prefix, name, (U32*)&cfg.models[i], model_labels, model_ids, models, cb, context, 0, false);
    }
}
#endif
