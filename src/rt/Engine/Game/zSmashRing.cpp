#include "xCommon.h"
#include "zSmashRing.h"

#include "xDebugTweak.h"
#include "xEnt.h"
#include "xIM.h"
#include "xMath.h"
#include "xMemMgr.h"
#include "xRand.h"
#include "xRenderState.h"
#include "xstransvc.h"
#include "xutil.h"
#include "zGlobals.h"
#include "zHashes.h"
#include "zPlayer.h"
#include "zRenderState.h"
#include "zScene.h"

#include <string.h>

#define MAX_RASTERS 32
#define DEFAULT_MAX_RINGS 128
#define DEFAULT_RING_EMITTERS_MAX 16

namespace
{
    namespace tweak
    {
        namespace debug
        {
            namespace test_ring
            {
                xTWEAKABLE bool loop = false;
                xTWEAKABLE bool stoppit = false;
                xTWEAKABLE bool track_player = true;
                xTWEAKABLE F32 repeat_delay = 0.0f;
                xTWEAKABLE F32 yoffset = 0.0f;
            } // namespace test_ring
        } // namespace debug

#if DEBUG || RELEASE
        void add_tweaks()
        {
            const char* prefix = "FX|Smash Ring|";

            xAUTOTWEAK_BOOL_VAR(prefix, debug::test_ring::loop, NULL, NULL, 0, true);
            xAUTOTWEAK_BOOL_VAR(prefix, debug::test_ring::stoppit, NULL, NULL, 0, true);
            xAUTOTWEAK_BOOL_VAR(prefix, debug::test_ring::track_player, NULL, NULL, 0, true);
            xAUTOTWEAK_VAR(prefix, debug::test_ring::yoffset, -1000.0f, 1000.0f, NULL, NULL, 0, true);
            xAUTOTWEAK_VAR(prefix, debug::test_ring::repeat_delay, 0.0f, 100.0f, NULL, NULL, 0, true);
        }
#else
        void add_tweaks() {}
#endif
    } // namespace tweak

    struct ring_type
    {
        S32 sort_key;
        S32 segments;
        F32 age;
        F32 age_end;
        F32 age_fall;
        xVec3 center;
        F32 y;
        F32 ypeak;
        F32 yvel;
        F32 yaccel_rise;
        F32 yaccel_fall;
        F32 radius0;
        F32 radius1;
        F32 u;
        F32 du;
        F32 dcos;
        F32 dsin;
        xColor color0;
        xColor color1;

        void set_sort_key(S32 raster_id, S32 emitter_id, S32 ring_id)
        {
            sort_key = (raster_id << 24) | (emitter_id << 16) | ring_id;
        }
    };

    struct emitter_id_node
    {
        emitter_id_node* next;
    };

#if DEBUG || RELEASE
    struct debug_info
    {
        zSmashRingEmitter test_ring_emitter;
        zSmashRingEmitter::config_type test_ring_emitter_cfg;
        xVec3 test_ring_center;
        F32 repeat_time;
    };
#endif

    class module_type
    {
    public:
        module_type(S32 rings_max, S32 ring_emitters_max, bool tweak_alloc);
        void reset();
        void update(F32 dt);
        void render();
        S32 get_raster_id(U32 texture);
        S32 get_raster_id(RwTexture* texture);
        S32 get_raster_id(RwRaster* raster);
        S32 alloc_emitter_id();
        void free_emitter_id(S32 id);
        S32 find_unused_raster() const;
        ring_type* alloc_ring();
        void free_ring(ring_type* ring);
        void update_rings(F32 dt);
        void render_rings();
        void render_ring_batch(xIMLockContext& lock);
#if DEBUG || RELEASE
        void add_tweaks();
        void debug_init();
        void debug_update(F32 dt);
#endif

        bool rings_full() const
        {
            return rings_used >= rings_max;
        }

    private:
        struct
        {
            bool sort_rings;
        } flag;
        ring_type* rings;
        S32 rings_max;
        S32 rings_used;
        RwRaster* rasters[MAX_RASTERS];
        S32 rasters_used;
        zSmashRingEmitter::activity_data* ring_emitters;
        S32 ring_emitters_max;
        S32 ring_emitters_used;
        emitter_id_node* emitter_id_buffer;
        emitter_id_node* emitter_id_head;
        S32 emitter_ids_max;
#if DEBUG || RELEASE
        debug_info* debug;
#else
        void debug_init() {}
        void debug_update(F32) {}
#endif

        friend class ::zSmashRingEmitter;
    };

    module_type* module;

    void get_scene_parameters(S32& max_rings, S32& ring_emitters_max)
    {
        max_rings = DEFAULT_MAX_RINGS;
        ring_emitters_max = DEFAULT_RING_EMITTERS_MAX;
    }
} // namespace

struct zSmashRingEmitter::activity_data
{
    zSmashRingEmitter* owner;
    const config_type* cfg;
    S32 raster_id;
    S32 emitter_id;
    S32 ring_index;
    F32 age;
    xVec3 center;
    F32 sscale;
    F32 ds;
    F32 force_scale;
    F32 force_damp;
    F32 yaccel_rise;
    F32 yaccel_fall;
    F32 du;
    F32 dcos;
    F32 dsin;
    F32 age_end_scale;
    F32 age_fall_scale;
    F32 alpha0_start;
    F32 dalpha0;
    F32 alpha1_start;
    F32 dalpha1;
};

module_type::module_type(S32 rings_max, S32 ring_emitters_max, bool tweak_alloc)
    : rings_max(rings_max), ring_emitters_max(ring_emitters_max), emitter_ids_max(ring_emitters_max)
{
#if DEBUG || RELEASE
    if (tweak_alloc) {
        rings = new (eMemTweakType_0, eMemMgrTag_SmashRing) ring_type[this->rings_max];
        ring_emitters = new (eMemTweakType_0, eMemMgrTag_SmashRing) zSmashRingEmitter::activity_data[this->ring_emitters_max];
        emitter_id_buffer = new (eMemTweakType_0, eMemMgrTag_SmashRing) emitter_id_node[emitter_ids_max];
    } else
#endif
    {
        rings = new (eMemStaticType_0, eMemMgrTag_SmashRing, 0) ring_type[this->rings_max];
        ring_emitters = new (eMemStaticType_0, eMemMgrTag_SmashRing, 0) zSmashRingEmitter::activity_data[this->ring_emitters_max];
        emitter_id_buffer = new (eMemStaticType_0, eMemMgrTag_SmashRing, 0) emitter_id_node[emitter_ids_max];
    }

    rings_used = 0;
    ring_emitters_used = 0;
    rasters_used = 0;
    reset();

    debug_init();
}

void module_type::reset()
{
    for (S32 i = 0; i < ring_emitters_used; i++) {
        if (ring_emitters[i].owner)
            ring_emitters[i].owner->act = NULL;
    }

    rings_used = 0;
    ring_emitters_used = 0;
    rasters_used = 0;
    emitter_id_node* it = emitter_id_buffer;
    emitter_id_node* end = it + emitter_ids_max - 1;
    for (; it != end; it++)
        it->next = it + 1;
    it->next = NULL;
    emitter_id_head = emitter_id_buffer;
}

void module_type::update(F32 dt)
{
    zSmashRingEmitter::activity_data* ring_emitter = ring_emitters, *end_ring_emitter = ring_emitter + ring_emitters_used;

    for (; ring_emitter != end_ring_emitter; ring_emitter++)
        ring_emitter->owner->update(dt);

    if (rings_used > 0) {
        update_rings(dt);
    }

    debug_update(dt);
}

void module_type::render()
{
    if (rings_used > 0)
        render_rings();
}

S32 module_type::get_raster_id(U32 texture)
{
    return get_raster_id(texture == 0 ? NULL : (RwTexture*)xSTFindAsset(texture));
}

S32 module_type::get_raster_id(RwTexture* texture)
{
    return get_raster_id(texture == NULL ? NULL : RwTextureGetRaster(texture));
}

S32 module_type::get_raster_id(RwRaster* raster)
{
    for (S32 i = 0; i < rasters_used; i++) {
        if (rasters[i] == raster)
            return i;
    }
    if (rasters_used >= MAX_RASTERS) {
        S32 unused = find_unused_raster();
        xASSERT_L(241, unused >= 0);
        rasters[unused] = raster;
        return unused;
    } else {
        rasters[rasters_used] = raster;
        rasters_used++;
        return rasters_used - 1;
    }
}

S32 module_type::alloc_emitter_id()
{
    xASSERT_L(255, emitter_id_head != 0);

    S32 id = emitter_id_head - emitter_id_buffer;
    emitter_id_head = emitter_id_head->next;
    return id;
}

void module_type::free_emitter_id(S32 id)
{
    xASSERT_L(263, (id >= 0) && (id < emitter_ids_max));

#if DEBUG || RELEASE
    emitter_id_node* it = emitter_id_head;
    for (; it; it = it->next) {
        S32 check_id = it - emitter_id_buffer;
        xASSERT_L(269, id != check_id);
    }
#endif

    emitter_id_node* node = emitter_id_buffer + id;
    node->next = emitter_id_head;
    emitter_id_head = node;
}

S32 module_type::find_unused_raster() const
{
    bool used[MAX_RASTERS];
    memset(used, 0, rasters_used);

    ring_type* ring = rings;
    ring_type* end_ring = ring + rings_used;
    for (; ring != end_ring; ring++) {
        S32 raster_id = ring->sort_key >> 24;
        xASSERT_L(287, (raster_id >= 0) && (raster_id < rasters_used));
        used[raster_id] = true;
    }
    for (S32 i = 0; i < rasters_used; i++) {
        if (!used[i])
            return i;
    }

    return -1;
}

ring_type* module_type::alloc_ring()
{
    xASSERT_L(306, rings_used < rings_max);
    rings_used++;
    flag.sort_rings = true;
    return rings + rings_used - 1;
}

void module_type::free_ring(ring_type* ring)
{
    xASSERT_L(314, (ring >= rings) && (ring <= (rings + rings_used)));
    rings_used--;
    ring_type* tail = rings + rings_used;
    if (tail != ring) {
        *ring = *tail;
    }

    flag.sort_rings = false;
}

void module_type::update_rings(F32 dt)
{
    ring_type* ring = rings, *end_ring = ring + rings_used;
    while (ring != end_ring) {
        ring->age += dt;
        if (ring->age >= ring->age_end) {
            free_ring(ring);
            end_ring--;
            continue;
        }

        F32 t;
        if (ring->age < ring->age_fall) {
            t = ring->age;
            ring->y = ring->center.y + ring->yvel * t + ring->yaccel_rise * t * t;
        } else {
            t = ring->age - ring->age_fall;
            ring->y = ring->ypeak + ring->yaccel_fall * t * t;
        }

        ring++;
    }
}

void module_type::render_rings()
{
    xASSERT_L(355, rings_used > 0);
    zRenderState(eRenderStateSmashRing);

    if (flag.sort_rings) {
        quicksort_int(rings, rings_used, sizeof(ring_type), 0);
    }

    xIMLockContext lock;
    xVec3* pos = NULL;
    xVec2* uv;
    U32* color;
    S32 verts_size, last_raster_id = -1;
    ring_type* ring = rings;
    ring_type* end_ring = ring + rings_used;
    for (; ring != end_ring; ring++) {
        S32 raster_id = ring->sort_key >> 24;
        if (raster_id != last_raster_id) {
            if (pos) {
                xASSERT_L(377, (pos - lock.pos) == verts_size);
                render_ring_batch(lock);
            }
            verts_size = (ring->segments + 1) * 2;
            ring_type* batch_ring = ring + 1;
            for (; batch_ring < end_ring; batch_ring++) {
                if ((batch_ring->sort_key >> 24) != raster_id)
                    break;
                verts_size += (batch_ring->segments + 1) * 2 + 2;
            }

            last_raster_id = raster_id;
            RwRaster* raster = rasters[raster_id];
            RwRenderStateSet(rwRENDERSTATETEXTURERASTER, raster);
            xIMLock(lock, XIM_TRISTRIP, verts_size);
            pos = lock.pos;
            uv = lock.uv;
            color = (U32*)lock.color;
        }

        F32 Cx = ring->center.x;
        F32 Cz = ring->center.z;
        F32 Ay = ring->center.y;
        F32 By = ring->y;
        F32 r0 = ring->radius0;
        F32 r1 = ring->radius1;
        U32 color0 = *(U32*)&ring->color0;
        U32 color1 = *(U32*)&ring->color1;
        F32 du = ring->du, dsin = ring->dsin, dcos = ring->dcos, u = ring->u, s = 0.0f, c = 1.0f;
        if (pos != lock.pos) {
            pos->assign(Cx, Ay, Cz + r0); pos++;
            uv++; color++;
        }
        xVec3* const end_pos = pos + ring->segments * 2;
        while (pos != end_pos) {
            pos->assign(Cx + r0 * s, Ay, Cz + r0 * c); pos++;
            uv->assign(0.0f, u); uv++;
            *color = color0; color++;
            pos->assign(Cx + r1 * s, By, Cz + r1 * c); pos++;
            uv->assign(1.0f, u);
            uv++;
            *color = color1;
            color++;
            u += du;
            F32 tempc = c;
            c = dcos * c - dsin * s;
            s = dcos * s + dsin * tempc;
        }
        pos->assign(Cx, Ay, Cz + r0); pos++;
        uv->assign(0.0f, u); uv++;
        *color = color0; color++;
        pos->assign(Cx, By, Cz + r1); pos++;
        uv->assign(1.0f, u); uv++;
        *color = color1;
        color++;
        if ((pos - lock.pos) != verts_size) {
            pos->assign(Cx, By, Cz + r1); pos++;
            uv++; color++;
        }
    }
    xASSERT_L(450, (pos - lock.pos) == verts_size);
    render_ring_batch(lock);
    RwRenderStateSet(rwRENDERSTATECULLMODE, (void*)rwCULLMODECULLNONE);
}

void module_type::render_ring_batch(xIMLockContext& lock)
{
    RwRenderStateSet(rwRENDERSTATECULLMODE, (void*)rwCULLMODECULLBACK);
    xIMRender(lock, NULL, rwIM3D_VERTEXUV | rwIM3D_NOCLIP | rwIM3D_VERTEXXYZ | rwIM3D_VERTEXRGBA);
    RwRenderStateSet(rwRENDERSTATECULLMODE, (void*)rwCULLMODECULLFRONT);

    xIMRender(lock, NULL, rwIM3D_VERTEXUV | rwIM3D_NOCLIP | rwIM3D_VERTEXXYZ | rwIM3D_VERTEXRGBA);
    xIMUnlock(lock);
}

#if DEBUG || RELEASE
void module_type::add_tweaks()
{
    const char* prefix = "FX|Smash Ring|";
}

void module_type::debug_init()
{
    debug = new (eMemTweakType_0, eMemMgrTag_Debug) debug_info;
    debug->test_ring_emitter.create();
    add_tweaks();

    debug->test_ring_emitter.load_default_config(debug->test_ring_emitter_cfg);
    debug->test_ring_emitter.add_config_tweaks("FX|Smash Ring|debug|test_ring|", debug->test_ring_emitter_cfg, NULL, NULL);
}

void module_type::debug_update(F32 dt)
{
    if (tweak::debug::test_ring::stoppit) {
        if (debug->test_ring_emitter.active())
            debug->test_ring_emitter.stop();
        tweak::debug::test_ring::stoppit = false;
        tweak::debug::test_ring::loop = false;
    }
    else if (tweak::debug::test_ring::loop) {
        if (tweak::debug::test_ring::track_player) {
            debug->test_ring_center = xEntGetFrame(CURPLAYERS[0])->pos;
            debug->test_ring_center.y += tweak::debug::test_ring::yoffset;
        }

        if (!debug->test_ring_emitter.active()) {
            debug->repeat_time += dt;
            if (debug->repeat_time >= tweak::debug::test_ring::repeat_delay) {
                debug->repeat_time -= tweak::debug::test_ring::repeat_delay;
                if (debug->repeat_time >= tweak::debug::test_ring::repeat_delay)
                    debug->repeat_time = tweak::debug::test_ring::repeat_delay;
                debug->test_ring_emitter.start(debug->test_ring_emitter_cfg, debug->test_ring_center);
            }
        }
    }

    if (!tweak::debug::test_ring::loop) {
        debug->repeat_time = 0.0f;
    }
}
#endif

void zSmashRingSceneEnter()
{
    S32 max_rings, ring_emitters_max;
    get_scene_parameters(max_rings, ring_emitters_max);

    if (max_rings <= 0) {
#if DEBUG || RELEASE
        module = new (eMemTweakType_0, eMemMgrTag_SmashRing) module_type(DEFAULT_MAX_RINGS, MAX(ring_emitters_max, DEFAULT_RING_EMITTERS_MAX), true);
#else
        module = NULL;
#endif
    } else {
        module = new (eMemStaticType_0, eMemMgrTag_SmashRing, 0) module_type(max_rings, ring_emitters_max, false);
    }

    if (module)
        tweak::add_tweaks();
}

void zSmashRingSceneExit()
{
    if (!module)
        return;
}

void zSmashRingReset()
{
    if (module)
        module->reset();
}

void zSmashRingUpdate(F32 dt)
{
    if (module)
        module->update(dt);
}

void zSmashRingRender()
{
    if (module)
        module->render();
}

void zSmashRingEmitter::load_default_config(config_type& cfg)
{
    cfg.texture = HASH_fx_streak1;
    cfg.texture_repeats = 1;
    cfg.radius_inner = 0.0f;
    cfg.radius_outer = 5.0f;
    cfg.radial_vel = 5.0f;
    cfg.emit_dist = 0.5f;
    cfg.gravity_rise = 10.0f;
    cfg.gravity_fall = 10.0f;
    cfg.max_height = 2.0f;
    cfg.height_damp = 10.0f;
    cfg.ring_segments = 11;
    *(U32*)&cfg.color_lower = 0xFFFFFFFF;
    *(U32*)&cfg.color_upper = 0xFFFFFFFF;
}

void zSmashRingEmitter::create()
{
    act = NULL;
}

void zSmashRingEmitter::start(const config_type& cfg, const xVec3& center)
{
    activate();
    act->cfg = &cfg;
    act->age = 0.0f;
    act->raster_id = module->get_raster_id(cfg.texture);
    act->center = center;
    act->ring_index = 0;
    act->sscale = 1.0f / cfg.radial_vel;
    act->ds = cfg.emit_dist * act->sscale;
    act->force_scale = xsqrt(2.0f * cfg.gravity_rise * cfg.max_height);
    act->force_damp = -cfg.height_damp;
    act->yaccel_rise = -0.5f * cfg.gravity_rise;
    act->yaccel_fall = -0.5f * cfg.gravity_fall;
    act->du = (F32)cfg.texture_repeats / (F32)cfg.ring_segments;
    F32 dang = 2.0f * M_PI / cfg.ring_segments;
    act->dcos = icos(dang);
    act->dsin = isin(dang);
    act->age_fall_scale = 1.0f / cfg.gravity_rise;
    act->age_end_scale = xsqrt(2.0f / act->cfg->gravity_fall);
    F32 life = act->sscale * (cfg.radius_outer - cfg.radius_inner);
    F32 ilife = 1.0f / life;
    act->alpha0_start = cfg.color_lower.a;
    act->dalpha0 = -act->alpha0_start * ilife;
    act->alpha1_start = cfg.color_upper.a;
    act->dalpha1 = -act->alpha1_start * ilife;
}

void zSmashRingEmitter::stop()
{
    if (active())
        deactivate();
}

void zSmashRingEmitter::update(F32 dt)
{
    F32 s0 = act->age;
    F32 s1 = s0 + dt;
    act->age = s1;

    F32 rmin = act->cfg->radius_inner, rmax = act->cfg->radius_outer;
    F32 rvel = act->cfg->radial_vel;
    F32 r0 = rmin + rvel * s0;
    F32 r1 = rmin + rvel * s1;
    if (r1 > rmax) {
        r1 = rmax;
        s1 = act->sscale * (r1 - rmin);
    }

    F32 dr = act->cfg->emit_dist;
    F32 ds = act->ds;
    F32 force_scale = act->force_scale;
    F32 force_damp = act->force_damp;
    F32 r = r0 + dr - xfmod(r0, dr);
    F32 s = act->sscale * (r - rmin);
    for (; r <= r1; r += dr, s += ds) {
        F32 force = force_scale * xexp(force_damp * s);
        F32 yvel = force;
        if (module->rings_full())
            break;
        ring_type* ring = module->alloc_ring();
        ring->set_sort_key(act->raster_id, act->emitter_id, act->ring_index);
        ring->segments = act->cfg->ring_segments;
        ring->age = s0 - s;
        F32 tpeak = yvel * act->age_fall_scale;
        F32 ypeak = yvel * tpeak + act->yaccel_rise * tpeak * tpeak;
        F32 tfall = act->age_end_scale * xsqrt(ypeak);
        ring->age_fall = tpeak;
        ring->ypeak = act->center.y + ypeak;
        ring->age_end = tpeak + tfall;
        ring->center = act->center;
        ring->yvel = yvel;
        ring->yaccel_rise = act->yaccel_rise;
        ring->yaccel_fall = act->yaccel_fall;
        ring->radius0 = r;
        ring->radius1 = r + 5.0f * dr;
        ring->u = xurand();
        ring->du = act->du;
        ring->dcos = act->dcos;
        ring->dsin = act->dsin;
        F32 alpha0 = act->alpha0_start + act->dalpha0 * s;
        F32 alpha1 = act->alpha1_start + act->dalpha1 * s;
        *(U32*)&ring->color0 = (*(U32*)&act->cfg->color_lower & 0xFFFFFF00) | (U32)alpha0;
        *(U32*)&ring->color1 = (*(U32*)&act->cfg->color_upper & 0xFFFFFF00) | (U32)alpha1;

        act->ring_index++;
    }

    if (r1 >= rmax)
        deactivate();
}

zSmashRingEmitter::activity_data* zSmashRingEmitter::alloc_activity()
{
    xASSERT_L(710, module->ring_emitters_used < module->ring_emitters_max);
    module->ring_emitters_used++;
    return &module->ring_emitters[module->ring_emitters_used - 1];
}

void zSmashRingEmitter::free_activity(activity_data* v)
{
    xASSERT_L(717, (v >= module->ring_emitters) && (v < (module->ring_emitters + module->ring_emitters_used)));
    module->ring_emitters_used--;
    activity_data* tail = module->ring_emitters + module->ring_emitters_used;
    if (v != tail) {
        *v = *tail;
        v->owner->act = v;
    }
}

void zSmashRingEmitter::activate()
{
    xASSERT_L(729, module != 0);
    if (active())
        return;
    if (module->ring_emitters_used >= module->ring_emitters_max)
        return;

    act = alloc_activity();
    act->owner = this;
    act->emitter_id = module->alloc_emitter_id();
}

void zSmashRingEmitter::deactivate()
{
    xASSERT_L(741, module != 0);
    xASSERT_L(742, act != 0);
    module->free_emitter_id(act->emitter_id);
    free_activity(act);
    act = NULL;
}

#if DEBUG || RELEASE
void zSmashRingEmitter::add_config_tweaks(const char* prefix, config_type& cfg, const tweak_callback* cb, void* context)
{
    const char** texture_labels;
    const U32* texture_ids;
    U32 textures = zSceneGetTextureTweakMap(texture_labels, texture_ids);

    xAUTOTWEAK_SELECT_MEMBER(prefix, cfg., texture, texture_labels, texture_ids, textures, cb, context, 0, true);
    xAUTOTWEAK_MEMBER(prefix, cfg., texture_repeats, 1, 1000, cb, context, 0, true);
    xAUTOTWEAK_MEMBER(prefix, cfg., radius_inner, 0.0f, 100000.0f, cb, context, 0, true);
    xAUTOTWEAK_MEMBER(prefix, cfg., radius_outer, 0.0f, 100000.0f, cb, context, 0, true);
    xAUTOTWEAK_MEMBER(prefix, cfg., radial_vel, 0.01f, 100000.0f, cb, context, 0, true);
    xAUTOTWEAK_MEMBER(prefix, cfg., emit_dist, 0.01f, 10.0f, cb, context, 0, true);
    xAUTOTWEAK_MEMBER(prefix, cfg., gravity_rise, 0.01f, 100000.0f, cb, context, 0, true);
    xAUTOTWEAK_MEMBER(prefix, cfg., gravity_fall, 0.01f, 100000.0f, cb, context, 0, true);
    xAUTOTWEAK_MEMBER(prefix, cfg., max_height, 0.01f, 10000.0f, cb, context, 0, true);
    xAUTOTWEAK_MEMBER(prefix, cfg., height_damp, -1e9f, 1e9f, cb, context, 0, true);
    xAUTOTWEAK_MEMBER(prefix, cfg., ring_segments, 3, 100, cb, context, 0, true);
    xAUTOTWEAK_MEMBER(prefix, cfg., color_lower, 0, 0, cb, context, 0, true);
    xAUTOTWEAK_MEMBER(prefix, cfg., color_upper, 0, 0, cb, context, 0, true);
}
#endif
