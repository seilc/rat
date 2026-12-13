#include "xCommon.h"
#include "zTransientModel.h"

#include "containers.h"
#include "xCollide.h"
#include "xDebugTweak.h"
#include "xEnt.h"
#include "xFont.h"
#include "xMath.h"
#include "xModel.h"
#include "xModelBucket.h"
#include "xRand.h"
#include "xScene.h"
#include "xSpacePartitionTree.h"
#include "xTransient.h"
#include "zDestructible.h"
#include "zGlobals.h"
#include "zHashes.h"
#include "zPlayer.h"
#include "zScene.h"
#include "zTransient.h"

#include "decomp.h"

#include <stdio.h>
#include <string.h>

// GUESSED NAMES
#define DEFAULT_EMITTERS_MAX 8
#define DEFAULT_INSTANCES_MAX 128
#define TWEAK_INSTANCES_MAX 64

enum { MAX_MODELS = 8 };

namespace
{
    namespace tweak
    {
        namespace debug
        {
            namespace test
            {
                xTWEAKABLE F32 repeat_every = -1.0f;
            } // namespace test
        } // namespace debug

#if DEBUG || RELEASE
        void add_tweaks()
        {
            const char* prefix = "FX|Transient Model|";

            xAUTOTWEAK_VAR(prefix, debug::test::repeat_every, -1.0f, 100.0f, NULL, NULL, 0, true);
        }
#else
        void add_tweaks() {}
#endif
    } // namespace tweak

    struct transient_instance
    {
        F32 age;
        F32 alpha_scale;
        xModelInstance* model;
        zTransientModelEmitter* owner;
        xSpacePartitionTree2D::entry_data* space_entry;
    };

    typedef pool_list<transient_instance> instance_list; // GUESSED NAME
} // namespace

struct zTransientModelEmitter::activity_data
{
    xMat4x3 mat;
    struct
    {
        bool modulate_color;
    } flag;
    zTransientModelEmitter* owner;
    const config_type* cfg;
    U32 model_ids[MAX_MODELS];
    RpAtomic* models[MAX_MODELS];
    xBox model_bounds[MAX_MODELS];
    S32 models_size;
    instance_list::node_type* head;
    instance_list::node_type* tail;
    S32 active;
    F32 intensity_range;
    F32 scale_range;
    F32 fade_in_alpha_scale;
    F32 fade_out_alpha_scale;
};

namespace
{
#if DEBUG || RELEASE
    struct debug_info;
#endif

    class module_type
    {
    public:
        module_type(S32 emitters_max, S32 instances_max, bool tweak_alloc);
        void reset();
        void update(F32 dt);
        void render();
        instance_list::node_type* destroy_instance(instance_list::node_type* it);
        void fade_away(instance_list::node_type* it, F32 time, F32 alpha_scale);
        instance_list::node_type* fade_away(zTransientModelEmitter::activity_data& act, instance_list::node_type* it);
#if DEBUG || RELEASE
        void validate_fade(); // UNUSED
        void add_tweaks();
        void debug_init();
        void debug_update(F32 dt);
        static void on_test_spawn(const tweak_info&);
#endif

    private:
        struct
        {
            bool foo;
        } flag;
        linear_pool<zTransientModelEmitter::activity_data> activities;
        instance_list instances;
        instance_list::node_type* fade_head;
        S32 fade_active;
#if DEBUG || RELEASE
        debug_info* debug;
#else
        void debug_init() {}
        void debug_update(F32) {}
#endif

        friend class ::zTransientModelEmitter;
    };

    module_type* module;

    void get_scene_parameters(S32& emitters_max, S32& instances_max)
    {
        (void)globals; // FAKEMATCH: unused reference
        emitters_max = DEFAULT_EMITTERS_MAX;
        instances_max = DEFAULT_INSTANCES_MAX;
    }
} // namespace

module_type::module_type(S32 emitters_max, S32 instances_max, bool tweak_alloc)
{
#if DEBUG || RELEASE
    if (tweak_alloc) {
        activities.create(emitters_max, new (eMemTweakType_0, eMemMgrTag_Model) zTransientModelEmitter::activity_data[emitters_max]);
        // BUG: sized as transient_instance, not the list's nodes
        instances.create(instances_max, eMemMgrTag_Model, new (eMemTweakType_0, eMemMgrTag_Model) transient_instance[instances_max]);
    } else
#endif
    {
        activities.create(emitters_max, eMemMgrTag_Model);
        instances.create(instances_max, eMemMgrTag_Model, NULL);
    }

    reset();

    debug_init();
}

void module_type::reset()
{
    zTransientModelEmitter::activity_data* act = activities.begin(), *end_act = activities.end();
    for (; act != end_act; act++)
        act->owner->act = NULL;
    activities.clear();

    while (!instances.empty())
        destroy_instance(instances.begin());
    instances.reset();

    fade_active = 0;
}

void module_type::update(F32 dt)
{
    zTransientModelEmitter::activity_data* act = activities.begin(), *end_act = activities.end();
    for (; act != end_act; act++)
        act->owner->update(dt);

    instance_list::node_type* it = fade_head;
    for (S32 i = 0, end = fade_active; i < end; i++) {
        transient_instance& inst = it->value;
        inst.age -= dt;
        F32 alpha = inst.alpha_scale * dt;
        if (inst.age <= 0.0f) {
            if (fade_head == it)
                fade_head = it->next;
            it = destroy_instance(it);
            fade_active--;
        } else {
            it = it->next;
        }
    }

    debug_update(dt);
}

void module_type::render()
{
    zTransientModelEmitter::activity_data* act = activities.begin(), *end_act = activities.end();
    for (; act != end_act; act++)
        act->owner->render();

    instance_list::node_type* it = fade_head;
    for (S32 i = 0, end = fade_active; i < end; i++) {
        transient_instance& inst = it->value;
        xModelBucket_AddAlphaFade(inst.model, inst.age * inst.alpha_scale, false);
        it = it->next;
    }
}

instance_list::node_type* module_type::destroy_instance(instance_list::node_type* it)
{
    transient_instance& inst = it->value;
    if (inst.space_entry)
        xTransient::space_tree.erase(inst.space_entry);
    xModelInstanceFree_L(inst.model, true, 239);
    return instances.erase(it);
}

void module_type::fade_away(instance_list::node_type* it, F32 time, F32 alpha_scale)
{
    if (fade_active == 0)
        instances.move(it, instances.end());
    else
        instances.move(it, fade_head);
    fade_head = it;
    fade_active++;

    transient_instance& inst = it->value;
    inst.age = time;
    inst.alpha_scale = alpha_scale;
    if (inst.space_entry) {
        xTransient::space_tree.erase(inst.space_entry);
        inst.space_entry = NULL;
    }
}

instance_list::node_type* module_type::fade_away(zTransientModelEmitter::activity_data& act, instance_list::node_type* it)
{
    if (act.head == it)
        act.head = it->next;
    if (act.tail == it)
        act.tail = it->prev;

    instance_list::node_type* dead = it;
    it = it->next;
    act.active--;
    module->fade_away(dead, act.cfg->fade_out_time, act.fade_out_alpha_scale);
    return it;
}

#if DEBUG || RELEASE
namespace
{
    struct debug_info
    {
        struct
        {
            zTransientModelEmitter emitter;
            zTransientModelEmitter::config_type cfg;
            F32 repeat_time;
        } test;
    };
} // namespace

DECOMP_FORCEACTIVE("it != it_fade")

void module_type::add_tweaks()
{
    const char* prefix = "FX|Transient Model|";
    static const tweak_callback cb_test_spawn = { on_test_spawn };

    xAUTOTWEAK_MESSAGE(prefix, "debug|test|Spawn", "Go!", &cb_test_spawn, NULL, 0, false);
}

void module_type::debug_init()
{
    debug = new (eMemTweakType_0, eMemMgrTag_Debug) debug_info;
    debug->test.emitter.create();
    add_tweaks();

    static U32 test_models[] = { HASH_omni_crater_grab_a, HASH_omni_crater_grab_b };
    debug->test.emitter.set_default_config(debug->test.cfg);
    debug->test.cfg.models = test_models;
    debug->test.cfg.models_size = ARRAY_LENGTH(test_models);
    debug->test.emitter.add_config_tweaks("FX|Transient Model|debug|test|", debug->test.cfg, NULL, NULL);
}

void module_type::debug_update(F32 dt)
{
    if (tweak::debug::test::repeat_every >= 0.0f) {
        debug->test.repeat_time += dt;
        if (debug->test.repeat_time >= tweak::debug::test::repeat_every) {
            debug->test.repeat_time -= tweak::debug::test::repeat_every;
            if (debug->test.repeat_time >= tweak::debug::test::repeat_every)
                debug->test.repeat_time = tweak::debug::test::repeat_every;
            xMat4x3 mat = *xEntGetFrame(CURPLAYERS[0]);
            if (!debug->test.emitter.active())
                debug->test.emitter.activate(debug->test.cfg);
            debug->test.emitter.spawn(mat, -1.0f, 0);
        }
    }

    if (debug->test.emitter.active()) {
        debug->test.emitter.set_config(debug->test.cfg);
        if (debug->test.emitter.size() <= 0)
            debug->test.emitter.deactivate();
    }
}

void module_type::on_test_spawn(const tweak_info&)
{
    xMat4x3 mat = *xEntGetFrame(CURPLAYERS[0]);
    if (!module->debug->test.emitter.active())
        module->debug->test.emitter.activate(module->debug->test.cfg);
    module->debug->test.emitter.spawn(mat, -1.0f, 0);
}
#endif

namespace
{
    struct cb_check_overlap
    {
        zTransientModelEmitter* owner;
        xVec3 center;
        F32 radius2;
        S32 hits;

        cb_check_overlap(zTransientModelEmitter* owner, const xVec3& center, F32 radius, S32 hits) : owner(owner), center(center), radius2(radius * radius), hits(hits) {}

        bool operator()(xSpacePartitionTree2D::entry_data* e)
        {
            if (e->type != k_ZTRANSIENT_TYPE_MODEL)
                return true;
            instance_list::node_type* it = (instance_list::node_type*)e->value;
            if (it->value.owner != owner)
                return true;
            const xVec3& loc = ((xMat4x3*)it->value.model->Mat)->pos;
            F32 dx = loc.x - center.x, dy = loc.y - center.y, dz = loc.z - center.z;
            F32 dist2 = dx * dx + dy * dy + dz * dz;
            if (dist2 > radius2)
                return true;
            hits--;
            return hits > 0;
        }
    };
} // namespace

void zTransientModelSceneEnter()
{
    S32 emitters_max, instances_max;
    get_scene_parameters(emitters_max, instances_max);

    if (emitters_max <= 0) {
#if DEBUG || RELEASE
        module = new (eMemTweakType_0, eMemMgrTag_Model) module_type(DEFAULT_EMITTERS_MAX, instances_max <= 0 ? TWEAK_INSTANCES_MAX : instances_max, true);
#else
        module = NULL;
#endif
    } else {
        module = new (eMemStaticType_0, eMemMgrTag_Model, 0) module_type(emitters_max, instances_max, false);
    }

    if (module)
        tweak::add_tweaks();
}

void zTransientModelSceneExit()
{
    if (!module)
        return;
}

void zTransientModelReset()
{
    if (module)
        module->reset();
}

void zTransientModelUpdate(F32 dt)
{
    if (module)
        module->update(dt);
}

void zTransientModelRender()
{
    if (module)
        module->render();
}

void zTransientModelEmitter::set_default_config(config_type& cfg)
{
    cfg.max_active = 1;
    cfg.overlap_max = 1;
    cfg.overlap_radius = 1.0f;
    cfg.kill_dist = 40.0f;
    cfg.fade_in_time = 0.25f;
    cfg.fade_out_time = 1.0f;
    cfg.max_life = 0.0f;
    cfg.scale_min = 1.0f;
    cfg.scale_max = 2.0f;
    cfg.intensity_min = 1.0f;
    cfg.intensity_max = 1.0f;
    cfg.color.r = 1.0f;
    cfg.color.g = 1.0f;
    cfg.color.b = 1.0f;
    cfg.color.a = 1.0f;
    cfg.models = NULL;
    cfg.models_size = 0;
}

void zTransientModelEmitter::create()
{
    act = NULL;
}

S32 zTransientModelEmitter::size() const
{
    xASSERT_L(473, module != 0);
    xASSERT_L(474, active());
    return act->active;
}

void zTransientModelEmitter::activate(const config_type& cfg)
{
    xASSERT_L(480, module != 0);
    xASSERT_L(481, !active());
    if (module->activities.full())
        return;

    act = alloc_activity();
    act->owner = this;
    act->cfg = &cfg;
    act->active = 0;

    set_config(cfg);
}

void zTransientModelEmitter::deactivate()
{
    xASSERT_L(494, module != 0);
    xASSERT_L(495, active());
    free_activity(act);
    act = NULL;
}

void zTransientModelEmitter::set_config(const config_type& cfg)
{
    xASSERT_L(502, module != 0);
    xASSERT_L(503, active());
    act->cfg = &cfg;

    act->intensity_range = (1.0f / 4294967296.0f) * (cfg.intensity_max - cfg.intensity_min);
    act->scale_range = (1.0f / 4294967296.0f) * (cfg.scale_max - cfg.scale_min);

    act->fade_in_alpha_scale = act->cfg->fade_in_time <= 0.0f ? HUGE : 1.0f / act->cfg->fade_in_time;
    act->fade_out_alpha_scale = act->cfg->fade_out_time <= 0.0f ? HUGE : 1.0f / act->cfg->fade_out_time;
    act->flag.modulate_color = cfg.intensity_min < 1.0f || cfg.intensity_max < 1.0f || cfg.color.r < 1.0f || cfg.color.g < 1.0f || cfg.color.b < 1.0f;

    act->models_size = 0;
    xASSERT_L(518, cfg.models_size < MAX_MODELS);
    for (S32 i = 0; i < cfg.models_size; i++) {
        act->models[act->models_size] = xModelFindAtomic(cfg.models[i], &act->model_ids[act->models_size]);
        if (act->models[act->models_size]) {
            xBox& box = act->model_bounds[act->models_size];
            memset(&box, 0, sizeof(box));
            xBoxForIModelLocal(box, act->models[act->models_size], true);
            act->models_size++;
        }
    }

    xASSERT_L(530, act->models_size > 0);
}

namespace
{
    bool HitsScene(const xVec3& corner, const xMat4x3& mat)
    {
        xVec3 pos;
        xMat4x3ToWorld(&pos, &mat, &corner);

        xCollis coll;
        xRay3 ray;
        ray.origin = pos;
        ray.origin.y += 0.1f;
        ray.dir.Negate(mat.up);
        ray.min_t = 0.0f;
        ray.max_t = 0.2f;
        ray.flags = XRAY3_USE_MAX;

        coll.flags = 0;
        coll.dist = HUGE;
        coll.optr = NULL;
        coll.mptr = NULL;

        xRayHitsSceneFlags(globals.sceneCur, &ray, &coll, k_XENT_COLLTYPE_PC, k_XENT_COLLTYPE_STAT | k_XENT_COLLTYPE_ENV);

        if (coll.flags & k_HIT_IT)
            return !coll.optr || !zDestructibleGetFromEntity((xEnt*)coll.optr);

        return false;
    }
} // namespace

void zTransientModelEmitter::spawn(const xMat4x3& mat, F32 fade_in_time, U32 flags)
{
    xASSERT_L(605, module != 0);
    xASSERT_L(606, active());
    if (module->instances.full())
        return;

    if (act->cfg->overlap_max > 0) {
        cb_check_overlap cb(this, mat.pos, act->cfg->overlap_radius, act->cfg->overlap_max);
        xTransient::space_tree.intersect_circle(mat.pos.x, mat.pos.z, act->cfg->overlap_radius, cb);
        if (cb.hits <= 0)
            return;
    }

    S32 model_index = act->models_size <= 1 ? 0 : xrand_RandomInt32() % act->models_size;
    if (flags & k_ZTRANSIENT_MODEL_SPAWN_GROUNDED) {
        S32 start_model_index = model_index;
        bool found = false;
        do {
            xBox& box = act->model_bounds[model_index];
            xVec3 corner = { box.lower.x, box.lower.y, box.lower.z };
            if (HitsScene(corner, mat)) {
                corner.assign(box.lower.x, box.lower.y, box.upper.z);
                if (HitsScene(corner, mat)) {
                    corner.assign(box.upper.x, box.lower.y, box.lower.z);
                    if (HitsScene(corner, mat)) {
                        corner.assign(box.upper.x, box.lower.y, box.upper.z);
                        if (HitsScene(corner, mat)) {
                            found = true;
                            break;
                        }
                    }
                }
            }
            model_index = (model_index + 1) % act->models_size;
        } while (model_index != start_model_index);

        if (!found)
            return;
    }

    xModelInstance* model = xModelInstanceAlloc(act->models[model_index], NULL, 0);
    xModelInstanceSetIDSafe_L(658, model, (U32)0);
    if (!model)
        return;

    model->LightKit = CURPLAYERS[0]->model->LightKit;

    if (act->cfg->max_active > 0 && act->active >= act->cfg->max_active)
        module->fade_away(*act, act->head);

    if (act->active == 0)
        act->head = act->tail = module->instances.insert(module->instances.end());
    else
        act->tail = module->instances.insert(act->tail->next);
    act->active++;

    transient_instance& inst = act->tail->value;
    inst.owner = this;
    inst.age = 0.0f;
    inst.model = model;
    if (fade_in_time == 0.0f)
        inst.alpha_scale = HUGE;
    else if (fade_in_time > 0.0f)
        inst.alpha_scale = 1.0f / fade_in_time;
    else
        inst.alpha_scale = act->fade_in_alpha_scale;

    F32 scale = act->scale_range * xrand_RandomInt32() + act->cfg->scale_min;
    xMat4x3& model_mat = *(xMat4x3*)inst.model->Mat;
    xMat3x3MulScaleC(&model_mat, &mat, scale, scale, scale);
    model_mat.pos = mat.pos;

    F32& radius = model->Data->worldBoundingSphere.radius;
    xVec3& center = (xVec3&)model->Data->worldBoundingSphere.center;
    radius = model->Data->boundingSphere.radius * scale;
    xMat4x3ToWorld(&center, &model_mat, (xVec3*)&model->Data->boundingSphere.center);

    if (act->flag.modulate_color) {
        F32 intensity = act->intensity_range * xrand_RandomInt32() + act->cfg->intensity_min;
        model->RedMultiplier = act->cfg->color.r * intensity;
        model->GreenMultiplier = act->cfg->color.g * intensity;
        model->BlueMultiplier = act->cfg->color.b * intensity;
        model->Flags |= ModelInstance_ExternalColor;
    }

    if (act->cfg->overlap_max > 0 && !xTransient::space_tree.full())
        inst.space_entry = xTransient::space_tree.insert(act->tail, k_ZTRANSIENT_TYPE_MODEL, center.x, center.z, radius);
    else
        inst.space_entry = NULL;
}

void zTransientModelEmitter::update(F32 dt)
{
    xASSERT_L(729, active());

    F32 max_life = act->cfg->max_life;
    instance_list::node_type* it = act->head;
    S32 i = 0, end = act->active;
    if (max_life > 0.0f) {
        for (; i < end; i++) {
            transient_instance& inst = it->value;
            inst.age += dt;
            if (inst.age >= max_life)
                it = module->fade_away(*act, it);
            else
                it = it->next;
        }
    } else {
        for (; i < end; i++) {
            it->value.age += dt;
            it = it->next;
        }
    }
}

void zTransientModelEmitter::render()
{
    xASSERT_L(759, active());

    const xMat4x3& cam_mat = globals.cam->mat;
    F32 cx = cam_mat.pos.x, cy = cam_mat.pos.y, cz = cam_mat.pos.z;
    F32 max_dist = act->cfg->kill_dist;
    F32 max_dist2 = max_dist * max_dist;
    instance_list::node_type* it = act->head;
    for (S32 i = 0, end = act->active; i < end; i++) {
        transient_instance& inst = it->value;
        const xVec3& loc = ((xMat4x3*)inst.model->Mat)->pos;
        F32 dx = loc.x - cx, dy = loc.y - cy, dz = loc.z - cz;
        F32 dist2 = dx * dx + dy * dy + dz * dz;
        if (dist2 > max_dist2) {
            it = module->fade_away(*act, it);
            continue;
        }
        F32 alpha = inst.alpha_scale * inst.age;
        if (alpha >= 1.0f / 255) {
            if (alpha > 1.0f)
                alpha = 1.0f;
            xModelBucket_AddAlphaFade(inst.model, alpha, false);
        }
        it = it->next;
    }
}

zTransientModelEmitter::activity_data* zTransientModelEmitter::alloc_activity()
{
    module->activities.push_back();
    return &module->activities.back();
}

void zTransientModelEmitter::free_activity(activity_data* v)
{
    module->activities.erase(v);
    if (v != module->activities.end())
        v->owner->act = v;
}

#if DEBUG || RELEASE
void zTransientModelEmitter::add_config_tweaks(const char* prefix, config_type& cfg, const tweak_callback* cb, void* context)
{
    const tweak_callback* cb_convert_degrees;
    if (!cb)
        cb_convert_degrees = &cb_tweak_convert_degrees;
    else
        cb_convert_degrees = xDebugTweakChainCallbacks(cb_tweak_convert_degrees, *cb);

    xAUTOTWEAK_MEMBER(prefix, cfg., max_active, 1, 1000, cb, context, 0, true);
    xAUTOTWEAK_MEMBER(prefix, cfg., overlap_max, 1, 1000, cb, context, 0, true);
    xAUTOTWEAK_MEMBER(prefix, cfg., overlap_radius, 0.0f, 100000.0f, cb, context, 0, true);
    xAUTOTWEAK_MEMBER(prefix, cfg., kill_dist, 0.0f, 1e9f, cb, context, 0, true);
    xAUTOTWEAK_MEMBER(prefix, cfg., fade_in_time, 0.0f, 10.0f, cb, context, 0, true);
    xAUTOTWEAK_MEMBER(prefix, cfg., fade_out_time, 0.0f, 10.0f, cb, context, 0, true);
    xAUTOTWEAK_MEMBER(prefix, cfg., max_life, 0.0f, 1e9f, cb, context, 0, true);
    xAUTOTWEAK_MEMBER(prefix, cfg., scale_min, 0.01f, 100.0f, cb, context, 0, true);
    xAUTOTWEAK_MEMBER(prefix, cfg., scale_max, 0.01f, 100.0f, cb, context, 0, true);
    xAUTOTWEAK_MEMBER(prefix, cfg., intensity_min, 0.0f, 1.0f, cb, context, 0, true);
    xAUTOTWEAK_MEMBER(prefix, cfg., intensity_max, 0.0f, 1.0f, cb, context, 0, true);
    xAUTOTWEAK_MEMBER(prefix, cfg., color.r, 0.0f, 1.0f, cb, context, 0, true);
    xAUTOTWEAK_MEMBER(prefix, cfg., color.g, 0.0f, 1.0f, cb, context, 0, true);
    xAUTOTWEAK_MEMBER(prefix, cfg., color.b, 0.0f, 1.0f, cb, context, 0, true);
    xAUTOTWEAK_MEMBER(prefix, cfg., color.a, 0.0f, 1.0f, cb, context, 0, true);

    const char** model_labels;
    const U32* model_ids;
    U32 models = zSceneGetModelTweakMap(model_labels, model_ids);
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
