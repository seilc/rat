#include "xCommon.h"
#include "zDust.h"

#include "xCam.h"
#include "xDebugTweak.h"
#include "xEnt.h"
#include "xFont.h"
#include "xMath.h"
#include "xParticleBatch.h"
#include "xPtankPool.h"
#include "xRand.h"
#include "xstransvc.h"
#include "zGlobals.h"
#include "zHashes.h"
#include "zPlayer.h"
#include "zScene.h"

#include <stdio.h>
#include <string.h>

// GUESSED NAMES
#define RING_CHAINS 2
#define MAX_RING_SEGMENTS 8
#define MAX_DIRT_ROWS 10
#define MAX_DIRT_COLUMNS 10

struct zDustRingEmitter::activity_data
{
    zDustRingEmitter* owner;
    F32 emitted[RING_CHAINS];
    F32 intensity_min;
    F32 intensity_delta;
    U8 alpha;
    U8 pad1;
    U8 pad2;
    U8 pad3;
};

#if DEBUG || RELEASE
struct zDustRingEmitter::debug_data
{
    config_type cfg;
    bool track_player;
    xVec3 center;
    F32 force;
    F32 yoffset;
};
#endif

namespace
{
    enum
    {
        RING_CHAIN_RANDOM,
        RING_CHAIN_ROTATE,
        RING_CHAIN_WAVE,
        RING_CHAIN_TYPES
    };

    char* ring_chain_labels[RING_CHAIN_TYPES] = { "Random", "Rotate", "Wave" };

    struct ring_chain_data
    {
        F32 emit_rate;
        S32 type;
        S32 segments;
        F32 rot_vel;
        F32 rot_mag;
        F32 dcos;
        F32 dsin;
    };

    void compute_cubic_coeff(F32& a, F32& b, F32& c, F32 S, F32 T);
    void refresh_dirt_system();
    void reset_ring_chains();
    S32 update_dust_particles(U8* mem, S32 count, ptank_pool& apool, F32 dt, void*);
    S32 update_dust_particles_uv2(U8* mem, S32 count, ptank_pool& apool, F32 dt, void*);

    namespace tweak
    {
        namespace ring
        {
            xTWEAKABLE F32 emit_rate = 500.0f;
            xTWEAKABLE F32 size_min = 0.3f;
            xTWEAKABLE F32 size_max = 0.4f;
            xTWEAKABLE F32 vel_min = 5.0f;
            xTWEAKABLE F32 vel_max = 7.0f;
            xTWEAKABLE F32 life_min = 1.0f;
            xTWEAKABLE F32 life_max = 1.2f;
            xTWEAKABLE F32 growth = 1.5f;
            xTWEAKABLE F32 intensity_min = 0.75f;
            xTWEAKABLE F32 intensity_max = 1.0f;
            xTWEAKABLE F32 vel_decay = 3.0f;
            xTWEAKABLE F32 rot_vel_min = 4.0f;
            xTWEAKABLE F32 rot_vel_max = 8.0f;
            xTWEAKABLE F32 base_alpha = 1.0f;
            xTWEAKABLE F32 alpha_coeff1 = 17.77778f;
            xTWEAKABLE F32 alpha_coeff2 = -30.66667f;
            xTWEAKABLE F32 alpha_coeff3 = 12.88889f;
            xTWEAKABLE F32 fade_in_time = 0.1f;
            xTWEAKABLE F32 fade_out_time = 0.5f;

            xTWEAKABLE ring_chain_data chain[RING_CHAINS] = {
                { 0.4f, RING_CHAIN_RANDOM, 8, 1.0f, 1.0f, M_SQRT1_2, M_SQRT1_2 },
                { 0.6f, RING_CHAIN_WAVE, 6, 1.5f, 0.3f, M_SQRT1_2, M_SQRT1_2 }
            };
        } // namespace ring

        namespace dirt
        {
            xTWEAKABLE U32 texture = HASH_fx_bot_dust;
            S32 texture_rows = 2;
            S32 texture_columns = 2;
        } // namespace dirt

#if DEBUG || RELEASE
        void on_change_ring_fade(const tweak_info& info)
        {
            F32 total_fade_time = ring::fade_in_time + ring::fade_out_time;

            if (total_fade_time > 1.0f) {
                if (info.value == &ring::fade_in_time)
                    ring::fade_in_time = 1.0f - ring::fade_out_time;
                else
                    ring::fade_out_time = 1.0f - ring::fade_in_time;
            }

            compute_cubic_coeff(ring::alpha_coeff1, ring::alpha_coeff2, ring::alpha_coeff3, ring::fade_in_time,
                                1.0f - ring::fade_out_time);
        }

        void on_refresh_dirt_system(const tweak_info&)
        {
            refresh_dirt_system();
        }

        void on_reset_ring_chains(const tweak_info&)
        {
            for (S32 i = 0; i < RING_CHAINS; i++) {
                ring::chain[i].dcos = icos(2.0f * M_PI / ring::chain[i].segments);
                ring::chain[i].dsin = isin(2.0f * M_PI / ring::chain[i].segments);
            }
            reset_ring_chains();
        }

        void add_tweaks()
        {
            const char* prefix = "FX|Dust|";

            static const tweak_callback cb_ring_fade = { on_change_ring_fade };
            static const tweak_callback cb_refresh_dirt_system = { on_refresh_dirt_system };
            static const tweak_callback cb_reset_ring_chains = { on_reset_ring_chains };

            xAUTOTWEAK_VAR(prefix, ring::emit_rate, 0.01f, 100000.0f, NULL, NULL, 0, true);
            xAUTOTWEAK_VAR(prefix, ring::size_min, 0.01f, 1e9f, NULL, NULL, 0, true);
            xAUTOTWEAK_VAR(prefix, ring::size_max, 0.01f, 1e9f, NULL, NULL, 0, true);
            xAUTOTWEAK_VAR(prefix, ring::vel_min, 0.0f, 1e9f, NULL, NULL, 0, true);
            xAUTOTWEAK_VAR(prefix, ring::vel_max, 0.0f, 1e9f, NULL, NULL, 0, true);
            xAUTOTWEAK_VAR(prefix, ring::life_min, 0.01f, 10.0f, NULL, NULL, 0, true);
            xAUTOTWEAK_VAR(prefix, ring::life_max, 0.01f, 10.0f, NULL, NULL, 0, true);
            xAUTOTWEAK_VAR(prefix, ring::growth, 0.0f, 100.0f, NULL, NULL, 0, true);
            xAUTOTWEAK_VAR(prefix, ring::intensity_min, 0.0f, 1.0f, NULL, NULL, 0, true);
            xAUTOTWEAK_VAR(prefix, ring::intensity_max, 0.0f, 1.0f, NULL, NULL, 0, true);
            xAUTOTWEAK_VAR(prefix, ring::rot_vel_min, 0.0f, 100000.0f, NULL, NULL, 0, true);
            xAUTOTWEAK_VAR(prefix, ring::rot_vel_max, 0.0f, 100000.0f, NULL, NULL, 0, true);
            xAUTOTWEAK_VAR(prefix, ring::vel_decay, 0.0f, 1e9f, NULL, NULL, 0, true);
            xAUTOTWEAK_VAR(prefix, ring::base_alpha, 0.0f, 1.0f, NULL, NULL, 0, true);
            xAUTOTWEAK_VAR(prefix, ring::alpha_coeff1, 0.0f, 0.0f, NULL, NULL, 0, true);
            xAUTOTWEAK_VAR(prefix, ring::alpha_coeff2, 0.0f, 0.0f, NULL, NULL, 0, true);
            xAUTOTWEAK_VAR(prefix, ring::alpha_coeff3, 0.0f, 0.0f, NULL, NULL, 0, true);
            xAUTOTWEAK_VAR(prefix, ring::fade_in_time, 0.001f, 0.999f, &cb_ring_fade, NULL, 0, true);
            xAUTOTWEAK_VAR(prefix, ring::fade_out_time, 0.001f, 0.999f, &cb_ring_fade, NULL, 0, true);

            xAUTOTWEAK_VAR(prefix, dirt::texture_rows, 1, MAX_DIRT_ROWS, &cb_refresh_dirt_system, NULL, 0, true);
            xAUTOTWEAK_VAR(prefix, dirt::texture_columns, 1, MAX_DIRT_COLUMNS, &cb_refresh_dirt_system, NULL, 0, true);

            const char** texture_labels;
            const U32* texture_ids;
            U32 textures = zSceneGetTextureTweakMap(texture_labels, texture_ids);
            xAUTOTWEAK_SELECT_VAR(prefix, dirt::texture, texture_labels, texture_ids, textures, &cb_refresh_dirt_system, NULL, 0, true);

            for (S32 i = 0; i < RING_CHAINS; i++) {
                char prefix[128];
                sprintf(prefix, "FX|Dust|ring|chain%d|", i);

                xAUTOTWEAK_MEMBER(prefix, ring::chain[i]., emit_rate, 0.0f, 100000.0f, NULL, NULL, 0, true);
                xAUTOTWEAK_SELECT_MEMBER(prefix, ring::chain[i]., type, (const char**)ring_chain_labels, (S32*)NULL, RING_CHAIN_TYPES, &cb_reset_ring_chains, NULL, 0, true);
                xAUTOTWEAK_MEMBER(prefix, ring::chain[i]., segments, 1, MAX_RING_SEGMENTS, &cb_reset_ring_chains, NULL, 0, true);
                xAUTOTWEAK_MEMBER(prefix, ring::chain[i]., rot_vel, -100000.0f, 100000.0f, NULL, NULL, 0, true);
                xAUTOTWEAK_MEMBER(prefix, ring::chain[i]., rot_mag, -100000.0f, 100000.0f, NULL, NULL, 0, true);
            }
        }
#else
        void add_tweaks() {}
#endif
    } // namespace tweak

    struct dust_particle
    {
        xVec3 loc;
        F32 size;
        xVec3 vel;
        F32 rot;
        F32 age;
        F32 age_rate;
        F32 dsize;
        xColor color;
        F32 rot_vel;
        const xVec2* uv;
        F32 pad1;
        F32 pad2;
    };

    S32 dirt_system_id;
    F32 ring_vel_decay;
    xVec2* dirt_uvs;
    bool refreshed_ring_chains;
    F32 ring_chain_ang[RING_CHAINS];
    xVec2 ring_chain[RING_CHAINS][MAX_RING_SEGMENTS];

    void compute_cubic_coeff(F32& a, F32& b, F32& c, F32 S, F32 T)
    {
        F32 S2 = S * S, T2 = T * T, idenom = -1.0f / ((S - 1.0f) * S * (T2 - T));
        a = idenom * (S + T - 1.0f);
        b = idenom * (-S2 - T * S - T2 + 1.0f);
        c = -(a + b);
    }

    void set_uv_frames(xVec2* uv, S32 rows, S32 columns)
    {
        F32 du = 1.0f / columns, dv = 1.0f / rows, v = 0.0f;

        for (S32 row = 0; row < rows; row++, v += dv) {
            F32 u = 0.0f;

            for (S32 col = 0; col < columns; col++, u += du) {
                uv->assign(u, v);
                uv++;
                uv->assign(u + du, v + dv);
                uv++;
            }
        }
    }

    void create_dirt_system()
    {
        S32 uvpairs = tweak::dirt::texture_rows * tweak::dirt::texture_columns;

        dirt_uvs = (xVec2*)xMEMALLOC_L(uvpairs * sizeof(xVec2) * 2, 0, eMemMgrTag_Particle, 0, 272);
#if DEBUG || RELEASE
        dirt_uvs = (xVec2*)xDebugTweak_StaticAlloc(MAX_DIRT_ROWS * MAX_DIRT_COLUMNS * 2 * sizeof(xVec2));
#endif
        set_uv_frames(dirt_uvs, tweak::dirt::texture_rows, tweak::dirt::texture_columns);

        RwTexture* dirt_texture = !tweak::dirt::texture ? NULL : (RwTexture*)xSTFindAsset(tweak::dirt::texture);

        xParticleBatchSystem system;
        system.pool_type = uvpairs == 1 ? PGT_POS_COLOR_SIZE_ROT : PGT_POS_COLOR_SIZE_ROT_UV2;
        system.rs.texture = dirt_texture;
        system.rs.src_blend = rwBLENDSRCALPHA;
        system.rs.dst_blend = rwBLENDINVSRCALPHA;
        system.rs.flags = 0;
        system.order_group = 0;
        system.order_index = 0;
        system.stride = sizeof(dust_particle);
        system.update = uvpairs == 1 ? update_dust_particles : update_dust_particles_uv2;
        system.context = NULL;
        dirt_system_id = xPARTICLEBATCHADDSYSTEM_L(system, 291);
    }

    void refresh_dirt_system()
    {
        S32 uvpairs = tweak::dirt::texture_rows * tweak::dirt::texture_columns;
        set_uv_frames(dirt_uvs, tweak::dirt::texture_rows, tweak::dirt::texture_columns);

        RwTexture* dirt_texture = !tweak::dirt::texture ? NULL : (RwTexture*)xSTFindAsset(tweak::dirt::texture);

        xParticleBatchSystem system;
        system.pool_type = uvpairs == 1 ? PGT_POS_COLOR_SIZE_ROT : PGT_POS_COLOR_SIZE_ROT_UV2;
        system.rs.texture = dirt_texture;
        system.rs.src_blend = rwBLENDSRCALPHA;
        system.rs.dst_blend = rwBLENDINVSRCALPHA;
        system.rs.flags = 0;
        system.order_group = 0;
        system.order_index = 0;
        system.stride = sizeof(dust_particle);
        system.update = uvpairs == 1 ? update_dust_particles : update_dust_particles_uv2;
        system.context = NULL;
        xParticleBatchReplaceSystem(dirt_system_id, system);
    }

    S32 update_dust_particles(U8* mem, S32 count, ptank_pool& apool, F32 dt, void*)
    {
        ptank_pool__pos_color_size_rot& pool = (ptank_pool__pos_color_size_rot&)apool;
        F32 vel_decay = ring_vel_decay;

        F32 max_alpha = 255.0f * tweak::ring::base_alpha;
        F32 a1 = tweak::ring::alpha_coeff1;
        F32 a2 = tweak::ring::alpha_coeff2;
        F32 a3 = tweak::ring::alpha_coeff3;

        dust_particle* p = (dust_particle*)mem, *end = p + count;

        while (p != end) {
            p->age += p->age_rate * dt;

            if (p->age >= 1.0f) {
                *p = *--end;
                continue;
            }

            p->size += p->dsize * dt;
            F32 hsize = 0.5f * p->size;

            p->vel *= vel_decay;
            p->loc.x += p->vel.x * dt;
            p->loc.y += p->vel.y * dt + hsize;
            p->loc.z += p->vel.z * dt;
            p->rot += p->rot_vel * (1.0f - p->age) * dt;
            if (p->rot > M_PI)
                p->rot -= 2.0f * M_PI;
            else if (p->rot < -M_PI)
                p->rot += 2.0f * M_PI;

            xIF_SPHERE_VISIBLE(p->loc.m_RwV3d, p->size) {
                pool.next();
                if (!pool.valid()) {
                    end = p;
                    break;
                }

                F32 t1 = p->age, t2 = t1 * t1, t3 = t1 * t2;

                *(U32*)pool.color = *(U32*)&p->color;
                F32 alpha = a1 * t1 + a2 * t2 + a3 * t3;
                if (alpha < 0.0f)
                    pool.color->a = 0;
                else if (alpha < 1.0f)
                    pool.color->a = alpha * p->color.a + 0.5f;

                *pool.pos = p->loc;
                pool.size->assign(p->size, p->size);
                pool.SetRot(p->rot);
            }

            p->loc.y -= hsize;
            p++;
        }

        return end - (dust_particle*)mem;
    }

    S32 update_dust_particles_uv2(U8* mem, S32 count, ptank_pool& apool, F32 dt, void*)
    {
        ptank_pool__pos_color_size_rot_uv2& pool = (ptank_pool__pos_color_size_rot_uv2&)apool;
        F32 vel_decay = ring_vel_decay;

        F32 max_alpha = 255.0f * tweak::ring::base_alpha;
        F32 a1 = tweak::ring::alpha_coeff1;
        F32 a2 = tweak::ring::alpha_coeff2;
        F32 a3 = tweak::ring::alpha_coeff3;

        dust_particle* p = (dust_particle*)mem, *end = p + count;

        while (p != end) {
            p->age += p->age_rate * dt;

            if (p->age >= 1.0f) {
                *p = *--end;
                continue;
            }

            p->size += p->dsize * dt;
            F32 hsize = 0.5f * p->size;

            p->vel *= vel_decay;
            p->loc.x += p->vel.x * dt;
            p->loc.y += p->vel.y * dt + hsize;
            p->loc.z += p->vel.z * dt;
            p->rot += p->rot_vel * (1.0f - p->age) * dt;
            if (p->rot > M_PI)
                p->rot -= 2.0f * M_PI;
            else if (p->rot < -M_PI)
                p->rot += 2.0f * M_PI;

            xIF_SPHERE_VISIBLE(p->loc.m_RwV3d, p->size) {
                pool.next();
                if (!pool.valid()) {
                    end = p;
                    break;
                }

                F32 t1 = p->age, t2 = t1 * t1, t3 = t1 * t2;

                *(U32*)pool.color = *(U32*)&p->color;
                F32 alpha = a1 * t1 + a2 * t2 + a3 * t3;
                if (alpha < 0.0f)
                    pool.color->a = 0;
                else if (alpha < 1.0f)
                    pool.color->a = alpha * p->color.a + 0.5f;

                *pool.pos = p->loc;
                pool.size->assign(p->size, p->size);
                *pool.rot = p->rot;

                pool.uv[0] = p->uv[0];
                pool.uv[1] = p->uv[1];
            }

            p->loc.y -= hsize;
            p++;
        }

        return end - (dust_particle*)mem;
    }

    void move_ring_chain(xVec2* chain, xVec2* end_chain, F32 x, F32 z, F32 dcos, F32 dsin)
    {
        chain->x = x;
        chain->y = z;
        chain++;

        for (; chain != end_chain; chain++) {
            chain->x = dcos * x - dsin * z;
            z = dcos * z + dsin * x;
            x = chain->x;
            chain->y = z;
        }
    }

    void refresh_ring_chains()
    {
        if (refreshed_ring_chains)
            return;

        refreshed_ring_chains = true;
        F32 dt = globals.update_dt;

        for (S32 i = 0; i < RING_CHAINS; i++) {
            const ring_chain_data& data = tweak::ring::chain[i];
            if (data.type != RING_CHAIN_RANDOM) {
                ring_chain_ang[i] = xrmod(ring_chain_ang[i] + data.rot_vel * dt);
                F32 ang = data.type == RING_CHAIN_ROTATE ? ring_chain_ang[i] : data.rot_mag * isin(ring_chain_ang[i]);

                move_ring_chain(ring_chain[i], ring_chain[i] + data.segments, icos(ang), isin(ang), data.dcos, data.dsin);
            }
        }
    }

    void reset_ring_chains()
    {
        for (S32 i = 0; i < RING_CHAINS; i++)
            ring_chain_ang[i] = (2.0f * M_PI / 4294967296.0f) * xrand_RandomInt32();

        refreshed_ring_chains = false;
    }

    void get_ring_dir(F32& dx, F32& dz, const ring_chain_data& data, const xVec2* chain)
    {
        if (data.type == RING_CHAIN_RANDOM) {
            F32 rand_ang = (2.0f * M_PI / 4294967296.0f) * xrand_RandomInt32() - M_PI;
            dx = icos(rand_ang);
            dz = isin(rand_ang);
        } else {
            S32 seg = xrand_RandomInt32() % data.segments;
            dx = chain[seg].x;
            dz = chain[seg].y;
        }
    }
} // namespace

void zDustSceneEnter()
{
    create_dirt_system();

    zDustRingEmitter::scene_enter();

    zDustReset();

#if DEBUG || RELEASE
    static zDustRingEmitter dummy_emitter;
    dummy_emitter.create();
    dummy_emitter.add_tweaks("Dummy");
#endif

    tweak::add_tweaks();
}

void zDustReset()
{
    reset_ring_chains();

    zDustRingEmitter::reset_all();
}

void zDustUpdate(F32 dt)
{
    zDustRingEmitter::update_all(dt);
}

void zDustRender()
{
    refreshed_ring_chains = false;
}

S32 zDustRingEmitter::activities_used;
zDustRingEmitter::activity_data* zDustRingEmitter::activities;

void zDustRingEmitter::create()
{
    data = NULL;
#if DEBUG || RELEASE
    debug = NULL;
#endif
}

// UNUSED: needed to match (code from Incredibles GC)
void zDustRingEmitter::reset()
{
    if (data && data->owner) {
        xASSERT(data->owner == this);
        deactivate();
    }
    data = NULL;
}

void zDustRingEmitter::load_default_config(config_type& cfg)
{
    cfg.radius_inner = cfg.radius_outer = 0.0f;
    cfg.intensity = 1.0f;
    cfg.alpha = 1.0f;
    cfg.rate_scale = 1.0f;
}

bool zDustRingEmitter::activate()
{
    if (data)
        return true;
    xASSERT_L(660, cfg != 0);

    if (activities_used >= MAX_ACTIVE)
        return false;
    data = start_activity();
    data->owner = this;

    for (S32 i = 0; i < RING_CHAINS; i++)
        data->emitted[i] = 0.0f;

    refresh_activity();

    return true;
}

void zDustRingEmitter::deactivate()
{
    if (!data)
        return;
    xASSERT_L(681, cfg != 0);

    stop_activity(data);
    data = NULL;
}

void zDustRingEmitter::kickup(const xVec3& center, F32 force, F32 dt)
{
#if DEBUG || RELEASE
    refresh_activity();
#endif

    refresh_ring_chains();

    xASSERT_L(696, data != 0);
    xASSERT_L(697, cfg != 0);

    F32 cx = center.x;
    F32 cy = center.y;
    F32 cz = center.z;
    F32 radius_min = cfg->radius_inner;
    F32 radius_delta = cfg->radius_outer - radius_min;

    F32 size_min = tweak::ring::size_min * force;

    F32 size_max = tweak::ring::size_max * force;
    F32 size_delta = (size_max - size_min) * (1.0f / 65535.0f);
    F32 vmag_min = force * tweak::ring::vel_min;
    F32 vmag_delta = force * ((tweak::ring::vel_max - tweak::ring::vel_min) * (1.0f / 4294967296.0f));
    F32 life_min = tweak::ring::life_min;
    F32 life_delta = (tweak::ring::life_max - life_min) * (1.0f / 65535.0f);
    F32 rot_vel_min = tweak::ring::rot_vel_min;
    F32 rot_vel_delta = (tweak::ring::rot_vel_max - rot_vel_min) * (2.0f * M_PI / 65535.0f);
    F32 growth = tweak::ring::growth;

    F32 intensity_min = data->intensity_min;
    F32 intensity_delta = data->intensity_delta;
    U8 alpha = data->alpha;
    S32 dirt_frames = tweak::dirt::texture_rows * tweak::dirt::texture_columns;
    for (S32 i = 0; i < RING_CHAINS; i++) {
        F32 emit_rate = tweak::ring::emit_rate * tweak::ring::chain[i].emit_rate * cfg->rate_scale;
        data->emitted[i] += xParticleBatchRequest(dirt_system_id, emit_rate * force * dt);
        xASSERT_L(730, data->emitted[i] >= 0.0f);
        S32 emit = data->emitted[i];
        if (emit <= 0)
            continue;

        data->emitted[i] -= emit;
        xASSERT_L(735, data->emitted[i] >= 0.0f);

        U32 rval;
        while (emit > 0) {
            U8* mem;
            S32 have = xParticleBatchEmit(dirt_system_id, emit, &mem);
            if (!have)
                break;

            dust_particle* p = (dust_particle*)mem, *endp = p + have;
            for (; p != endp; p++) {
                rval = xrand_RandomInt32();

                F32 dx, dz;
                S32 chain_index = rval & 1;
                get_ring_dir(dx, dz, tweak::ring::chain[i], ring_chain[i]);

                F32 rr = 1.0f - (1.0f / 65535.0f) * (rval >> 16);
                rr *= rr;
                F32 rand_radius = radius_delta * rr + radius_min;

                p->loc.x = rand_radius * dx + cx;
                p->loc.y = cy;
                p->loc.z = rand_radius * dz + cz;

                F32 vmag = vmag_delta * xrand_RandomInt32() + vmag_min;
                p->vel.x = dx * vmag;
                p->vel.y = 0.0f;
                p->vel.z = dz * vmag;

                rval = xrand_RandomInt32();
                F32 life = (rval & 0xFFFF) * life_delta + life_min;
                p->age = 0.0f;
                p->age_rate = 1.0f / life;
                p->size = (rval >> 16) * size_delta + size_min;
                p->dsize = p->size * growth * p->age_rate;

                rval = xrand_RandomInt32();
                F32 intensity = (rval >> 16) * intensity_delta + intensity_min;
                p->color.r = p->color.g = p->color.b = intensity + 0.5f;
                p->color.a = alpha;

                S32 frame = (U16)rval % dirt_frames;
                p->uv = dirt_uvs + frame * 2;

                rval = xrand_RandomInt32();
                p->rot = (2.0f * M_PI / 65535.0f) * (rval & 0xFFFF) - M_PI;
                p->rot_vel = (rval >> 16) * rot_vel_delta + rot_vel_min;
                if (rval & 0x10000)
                    p->rot_vel = -p->rot_vel;
            }

            emit -= have;
        }
    }
}

void zDustRingEmitter::refresh_activity()
{
    xASSERT_L(817, data != 0);
    F32 intensity_min = 255.9f * tweak::ring::intensity_min * cfg->intensity;
    if (intensity_min > 255.9f)
        intensity_min = 255.9f;
    F32 intensity_max = 255.9f * tweak::ring::intensity_max * cfg->intensity;
    if (intensity_max > 255.9f)
        intensity_max = 255.9f;
    F32 intensity_delta = (intensity_max - intensity_min) * (1.0f / 4294967296.0f);
    data->intensity_min = intensity_min;
    data->intensity_delta = intensity_delta;

    data->alpha = 255.0f * tweak::ring::base_alpha * cfg->alpha + 0.5f;
}

void zDustRingEmitter::scene_enter()
{
    activities = new (eMemStaticType_0, eMemMgrTag_Particle, 0) activity_data[MAX_ACTIVE];
    activities_used = 0;
}

void zDustRingEmitter::reset_all()
{
    // BUG: clears activities_used before the loop
    activities_used = 0;
    activity_data* act = activities, * const end_act = act + activities_used;

    for (; act != end_act; act++)
        act->owner = NULL;
}

void zDustRingEmitter::update_all(F32 dt)
{
    ring_vel_decay = xexp(-tweak::ring::vel_decay * dt);

#if DEBUG || RELEASE
    activity_data* activity = activities;
    activity_data* end_activity = activity + activities_used;
    for (; activity != end_activity; activity++)
        activity->owner->debug_update(dt);
#endif
}

zDustRingEmitter::activity_data* zDustRingEmitter::start_activity()
{
    xASSERT_L(861, activities_used < MAX_ACTIVE);
    activity_data* activity = activities + activities_used;
    activities_used++;
    return activity;
}

void zDustRingEmitter::stop_activity(activity_data* activity)
{
    xASSERT_L(869, (activity - activities) < activities_used);
    activities_used--;
    activity_data* tail_activity = activities + activities_used;
    if (activity == tail_activity)
        return;
    *activity = *tail_activity;
    activity->owner->data = activity;
}

#if DEBUG || RELEASE
void zDustRingEmitter::debug_init(const char* tweak_prefix)
{
    if (debug)
        return;
    if (!tweak_prefix)
        return;
    debug = (debug_data*)xDebugTweak_StaticAlloc(sizeof(debug_data));

    load_default_config(debug->cfg);
    cfg = &debug->cfg;
    debug->track_player = true;
    debug->center = 0.0f;
    debug->force = 0.0f;
    debug->yoffset = 0.0f;
}

void zDustRingEmitter::debug_update(F32 dt)
{
    if (!debug)
        return;
    if (debug->force <= 0.0f)
        return;
    if (debug->track_player)
        debug->center = xEntGetFrame(CURPLAYERS[0])->pos;

    xVec3 center = debug->center;
    center.y += debug->yoffset;
    kickup(center, debug->force, dt);
}

void zDustRingEmitter::add_config_tweaks(const char* prefix, config_type& cfg, const tweak_callback* cb, void* context)
{
    xAUTOTWEAK_MEMBER(prefix, cfg., radius_inner, 0.0f, 100.0f, cb, context, 0, true);
    xAUTOTWEAK_MEMBER(prefix, cfg., radius_outer, 0.0f, 100.0f, cb, context, 0, true);
    xAUTOTWEAK_MEMBER(prefix, cfg., intensity, 0.0f, 1.0f, cb, context, 0, true);
    xAUTOTWEAK_MEMBER(prefix, cfg., alpha, 0.0f, 1.0f, cb, context, 0, true);
    xAUTOTWEAK_MEMBER(prefix, cfg., rate_scale, 0.0f, 1.0f, cb, context, 0, true);
}

void zDustRingEmitter::add_tweaks(const char* tweak_prefix)
{
    char buffer[128];
    const char* prefix;
    if (!strchr(tweak_prefix, '|')) {
        sprintf(buffer, "FX|Dust|%s|", tweak_prefix);
        prefix = buffer;
    } else {
        prefix = tweak_prefix;
    }

    debug_init(tweak_prefix);

    static const tweak_callback cb_check_active = { check_active };
    static const tweak_callback cb_refresh_config = { on_refresh_config };

    add_config_tweaks(prefix, debug->cfg, &cb_refresh_config, this);
    xAUTOTWEAK_BOOL_VAR(prefix, debug->track_player, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, debug->center, 0, 0, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, debug->force, 0.0f, 100000.0f, &cb_check_active, this, 0, true);
    xAUTOTWEAK_VAR(prefix, debug->yoffset, -10.0f, 10.0f, NULL, NULL, 0, true);
}

void zDustRingEmitter::check_active(const tweak_info& info)
{
    zDustRingEmitter& owner = *(zDustRingEmitter*)info.context;
    if (owner.debug->force <= 0.0f)
        owner.deactivate();
    else
        owner.activate();
}

void zDustRingEmitter::on_refresh_config(const tweak_info& info)
{
    zDustRingEmitter& owner = *(zDustRingEmitter*)info.context;
    if (owner.active())
        owner.refresh_activity();
}
#endif
