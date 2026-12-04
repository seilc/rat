#include "xCommon.h"
#include "zSmoke.h"

#include "xCam.h"
#include "xDebugGraph.h"
#include "xDebugTweak.h"
#include "xDraw.h"
#include "xDynAsset.h"
#include "xEnt.h"
#include "xMath.h"
#include "xParticleBatch.h"
#include "xRand.h"
#include "xSpacePartitionTree.h"
#include "xstransvc.h"
#include "zBase.h"
#include "zEvent.h"
#include "zGlobals.h"
#include "zPlayer.h"
#include "zScene.h"

#include <stdio.h>
#include <string.h>

struct zSmokeEmitter::asset_type : xDynAsset
{
    static const char* type_name() { return "Effect:smoke_emitter"; }

    enum { VERSION = 1 };

    // flags
    enum
    {
        FLAG_ON = 0x1,
        FLAG_BEHIND_FIRE = 0x2
    };

    U32 flags;
    struct
    {
        U32 attach_to;
        xVec3 loc;
        xVec3 dir;
        xVec3 scale;
    } region;
    U32 texture;
    U16 texture_rows;
    U16 texture_columns;
    F32 rate;
    F32 life_min;
    F32 life_max;
    F32 size_min;
    F32 size_max;
    F32 vel_min;
    F32 vel_max;
    F32 growth;
    xVec3 vel_dir;
    F32 vel_dir_vary;
    F32 wind;
    xColor color_birth;
    xColor color_death;
};

#if DEBUG || RELEASE
struct zSmokeEmitter::debug_info
{
    bool track_player;
};
#endif

namespace {
    namespace tweak {
        namespace wind {
            xTWEAKABLE F32 magnitude_freq = 0.2f;
            xTWEAKABLE F32 magnitude_min = -0.5f;
            xTWEAKABLE F32 magnitude_max = 1.0f;
            xTWEAKABLE F32 yaw_freq = 0.05f;
            xTWEAKABLE F32 yaw_min = DEG2RAD(-45.0f);
            xTWEAKABLE F32 yaw_max = DEG2RAD(45.0f);
            xTWEAKABLE F32 pitch_freq = 1.0f;
            xTWEAKABLE F32 pitch_min = DEG2RAD(-15.0f);
            xTWEAKABLE F32 pitch_max = DEG2RAD(15.0f);
        } // namespace wind

#if DEBUG || RELEASE
        const tweak_callback cb_deg_lteq = { tweak_force_lteq, NULL, NULL, NULL, NULL, NULL, NULL, NULL, tweak_rtod, tweak_dtor };
        const tweak_callback cb_deg_gteq = { tweak_force_gteq, NULL, NULL, NULL, NULL, NULL, NULL, NULL, tweak_rtod, tweak_dtor };

        void add_tweaks()
        {
            const char* prefix = "FX|Smoke|";

            xAUTOTWEAK_VAR(prefix, wind::magnitude_freq, 0.0f, 100000.0f, NULL, NULL, 0, true);
            xAUTOTWEAK_VAR(prefix, wind::magnitude_min, -100000.0f, 100000.0f, &cb_tweak_force_lteq, &wind::magnitude_max, 0, true);
            xAUTOTWEAK_VAR(prefix, wind::magnitude_max, -100000.0f, 100000.0f, &cb_tweak_force_gteq, &wind::magnitude_min, 0, true);
            xAUTOTWEAK_VAR(prefix, wind::yaw_freq, 0.0f, 100000.0f, NULL, NULL, 0, true);
            xAUTOTWEAK_VAR(prefix, wind::yaw_min, -360.0f, 360.0f, &cb_deg_lteq, &wind::yaw_max, 0, true);
            xAUTOTWEAK_VAR(prefix, wind::yaw_max, -360.0f, 360.0f, &cb_deg_gteq, &wind::yaw_min, 0, true);
            xAUTOTWEAK_VAR(prefix, wind::pitch_freq, 0.0f, 100000.0f, NULL, NULL, 0, true);
            xAUTOTWEAK_VAR(prefix, wind::pitch_min, -90.0f, 90.0f, &cb_deg_lteq, &wind::pitch_max, 0, true);
            xAUTOTWEAK_VAR(prefix, wind::pitch_max, -90.0f, 90.0f, &cb_deg_gteq, &wind::pitch_min, 0, true);
        }
#else
        void add_tweaks() {}
#endif
    } // namespace tweak

    F32 wind_magnitude_time;
    F32 wind_yaw_time;
    F32 wind_pitch_time;
    xVec3 wind_delta;

    struct smoke_particle
    {
        xVec3 loc;
        F32 size;
        xColor color;
        xVec3 vel;
        xVec2 uv[2];
        F32 age;
        F32 age_rate;
        F32 growth;
        F32 wind;
        F32 dr;
        F32 dg;
        F32 db;
        F32 da;
    };

    xParticleBatchGroup batch_group;
#if DEBUG || RELEASE
    zSmokeEmitter* hilighted;
#endif

    S32 update_particles(U8* mem, S32 count, ptank_pool& apool, F32 dt, void*)
    {
        FPTANK_BEGIN(pos_color_size_uv2, apool);
        smoke_particle* p = (smoke_particle*)mem, *end = p + count;
        while (p != end) {
            p->age += p->age_rate * dt;

            if (p->age >= 1.0f) {
                *p = *--end;
                continue;
            }

            p->vel.x += wind_delta.x * p->wind;
            p->vel.y += wind_delta.y * p->wind;
            p->vel.z += wind_delta.z * p->wind;
            p->loc.x += p->vel.x * dt;
            p->loc.y += p->vel.y * dt;
            p->loc.z += p->vel.z * dt;

            const F32 oldsize = p->size;
            p->size += p->age * p->growth;

            xIF_SPHERE_VISIBLE(p->loc.m_RwV3d, p->size) {
                FPTANK_NEXT(pos_color_size_uv2);

                F32 t1 = p->age;
                F32 t2 = t1 * t1;
                F32 t3 = t1 * t2;
                F32 alpha = 8.067227f * t1 + -14.789916f * t2 + 6.722689f * t3;
                if (alpha > 1.0f) alpha = 1.0f;
                S32 a = alpha * (p->color.a + p->da * t1);
                S32 r = p->color.r + (S32)(p->dr * t1);
                S32 g = p->color.g + (S32)(p->dg * t1);
                S32 b = p->color.b + (S32)(p->db * t1);
                *(U32*)pool_color = a + (b << 8) + (g << 16) + (r << 24);
                *pool_pos = p->loc;
                pool_size->assign(p->size, p->size);
                pool_uv[0] = p->uv[0];
                pool_uv[1] = p->uv[1];
            }

            p->size = oldsize;
            p++;
        }

        FPTANK_END(pos_color_size_uv2);
        return p - (smoke_particle*)mem;
    }

    void set_system(xParticleBatchSystem& system, RwTexture* texture, bool behind_fire)
    {
        system.pool_type = PGT_POS_COLOR_SIZE_UV2;
        system.rs.texture = texture;
        system.rs.src_blend = rwBLENDSRCALPHA;
        system.rs.dst_blend = rwBLENDINVSRCALPHA;
        system.rs.flags = ptank_pool::FLAG_ORDERED;
        system.order_group = 'HOBO';
        system.order_index = behind_fire ? 4 : 6;
        system.stride = sizeof(smoke_particle);
        system.update = update_particles;
        system.context = NULL;
    }

    void perturb_dir(xVec3& dir, F32 mag)
    {
        F32 rand_scale = (1.0f / 4294967296.0f) * mag;
        F32 ang_min = 0.5f * mag;
        xVec3 ang = {
            rand_scale * xrand_RandomInt32() - ang_min,
            rand_scale * xrand_RandomInt32() - ang_min,
            rand_scale * xrand_RandomInt32() - ang_min
        };
        xMat3x3 mat;
        xMat3x3Euler(&mat, &ang);
        xMat3x3LMulVec(&dir, &mat, &dir);
    }

    void update_wind(F32 dt)
    {
        wind_magnitude_time += dt * (2.0f * M_PI * tweak::wind::magnitude_freq);
        wind_magnitude_time = xrmod(wind_magnitude_time);
        F32 magnitude_range = 0.5f * (tweak::wind::magnitude_max - tweak::wind::magnitude_min);
        F32 magnitude = tweak::wind::magnitude_min + magnitude_range * (1.0f + isin(wind_magnitude_time));

        wind_yaw_time += dt * (2.0f * M_PI * tweak::wind::yaw_freq);
        wind_yaw_time = xrmod(wind_yaw_time);
        F32 yaw_range = 0.5f * (tweak::wind::yaw_max - tweak::wind::yaw_min);
        F32 yaw = tweak::wind::yaw_min + yaw_range * (1.0f + isin(wind_yaw_time));

        wind_pitch_time += dt * (2.0f * M_PI * tweak::wind::pitch_freq);
        wind_pitch_time = xrmod(wind_pitch_time);
        F32 pitch_range = 0.5f * (tweak::wind::pitch_max - tweak::wind::pitch_min);
        F32 pitch = tweak::wind::pitch_min + pitch_range * (1.0f + isin(wind_pitch_time));

        F32 sy = isin(yaw), cy = icos(yaw);
        F32 sp = isin(pitch), cp = icos(pitch);
        F32 t = magnitude * dt;
        wind_delta.x = cp * (t * sy);
        wind_delta.y = t * -sp;
        wind_delta.z = cp * (t * cy);

#if DEBUG || RELEASE
        F32 ax = cp * (magnitude * sy), ay = magnitude * -sp, az = cp * (magnitude * cy);
        xDebugGraphAdd("FX|Smoke|wind|\001Graph|Accel X|", ax);
        xDebugGraphAdd("FX|Smoke|wind|\001Graph|Accel Y|", ay);
        xDebugGraphAdd("FX|Smoke|wind|\001Graph|Accel Z|", az);
        xDebugGraphAdd("FX|Smoke|wind|\001Graph|Magnitude|", magnitude);
        xDebugGraphAdd("FX|Smoke|wind|\001Graph|Yaw|", yaw);
        xDebugGraphAdd("FX|Smoke|wind|\001Graph|Pitch|", pitch);
#endif
    }

    inline void random_sphere_offset(xVec3& offset, F32 radius)
    {
        F32 ang = (2.0f * M_PI / 4294967296.0f) * xrand_RandomInt32();
        F32 uz = (2.0f / 4294967296.0f) * xrand_RandomInt32() - 1.0f;
        F32 r = radius * xsqrt(1.0f - uz * uz);
        offset.assign(r * icos(ang), r * isin(ang), uz * radius);
    }

#if DEBUG || RELEASE
    zSmokeEmitter::asset_type dummy_asset;
    zSmokeEmitter dummy_emitter;

    void create_dummy_emitter()
    {
        dummy_asset.flags = 0;
        dummy_asset.region.attach_to = 0;
        dummy_asset.region.loc.assign(-37.0f, 70.0f, -28.0f);
        dummy_asset.region.dir = 0.0f;
        dummy_asset.region.scale.assign(1.0f, 1.0f, 1.0f);
        dummy_asset.texture = xStrHash("smoke_hotelfire_ld");
        dummy_asset.texture_rows = 1;
        dummy_asset.texture_columns = 1;
        dummy_asset.rate = 2.0f;
        dummy_asset.life_min = 6.0f;
        dummy_asset.life_max = 7.0f;
        dummy_asset.size_min = 9.0f;
        dummy_asset.size_max = 10.0f;
        dummy_asset.vel_min = 14.5f;
        dummy_asset.vel_max = 15.0f;
        dummy_asset.growth = 5.0f;
        dummy_asset.vel_dir.assign(DEG2RAD(90.0f), DEG2RAD(-65.0f), 0.0f);
        dummy_asset.vel_dir_vary = DEG2RAD(10.0f);

        dummy_asset.wind = 4.0f;
        xColorInit(dummy_asset.color_birth, 150, 150, 150, 255);
        xColorInit(dummy_asset.color_death, 50, 50, 50, 55);

        dummy_emitter.load(dummy_asset);
    }

    void debug_init()
    {
        hilighted = NULL;
        create_dummy_emitter();
        tweak::add_tweaks();
    }
#else
    inline void debug_init() {}
#endif
} // namespace

void zSmokeSceneEnter()
{
    wind_magnitude_time = wind_yaw_time = wind_pitch_time = 0.0f;
    wind_delta = 0.0f;

    batch_group.create();

    debug_init();
}

void zSmokeSceneExit()
{
}

void zSmokeUpdate(F32 dt)
{
    update_wind(dt);
    zSmokeEmitter::update_all(dt);
}

void zSmokeEmitSphere(S32 system_id, const zSmokeSphereVolume& volume, S32 amount)
{
    xASSERT_L(372, amount > 0);

    F32 size_min = volume.size_min;
    F32 size_rand_scale = (1.0f / 4294967296.0f) * (volume.size_max - size_min);
    F32 age_rate_min = 1.0f / volume.life_max;
    F32 age_rate_max = 1.0f / volume.life_min;
    F32 age_rate_rand_scale = (1.0f / 4294967296.0f) * (age_rate_max - age_rate_min);
    xColor color_birth = volume.color_birth;
    F32 dr = (F32)volume.color_death.r - (F32)color_birth.r;
    F32 dg = (F32)volume.color_death.g - (F32)color_birth.g;
    F32 db = (F32)volume.color_death.b - (F32)color_birth.b;
    F32 da = (F32)volume.color_death.a - (F32)color_birth.a;

    F32 cx = volume.center.x, cy = volume.center.y, cz = volume.center.z;
    F32 radius = volume.radius;

    xVec3 vel_dir = volume.vel_dir;
    F32 vel_dir_vary = volume.vel_dir_vary;
    F32 vel_min = volume.vel_min;
    F32 vel_rand_scale = (1.0f / 4294967296.0f) * (volume.vel_max - vel_min);
    F32 growth = volume.growth;
    F32 wind = volume.wind;

    S32 texture_rows = volume.texture_rows;
    S32 max_frame = texture_rows * volume.texture_columns;
    F32 du = 1.0f / volume.texture_columns;
    F32 dv = 1.0f / texture_rows;
    amount = xParticleBatchRequest(system_id, amount);
    while (amount > 0) {
        U8* mem;
        S32 have = xParticleBatchEmit(system_id, amount, &mem);
        if (!have) {
            break;
        }

        smoke_particle* p = (smoke_particle*)mem, *endp = p + have;
        for (; p != endp; p++) {
            p->size = size_min + size_rand_scale * xrand_RandomInt32();
            p->age = 0.0f;
            p->age_rate = age_rate_min + age_rate_rand_scale * xrand_RandomInt32();
            p->color = color_birth;
            p->dr = dr; p->dg = dg; p->db = db; p->da = da;

            random_sphere_offset(p->loc, radius);
            p->loc.x += cx; p->loc.y += cy; p->loc.z += cz;

            p->vel = vel_dir;
            perturb_dir(p->vel, vel_dir_vary);
            p->vel *= vel_min + vel_rand_scale * xrand_RandomInt32();

            p->growth = p->size * growth;
            p->wind = wind;

            // BUG: ui and vi use rows, not columns
            S32 frame = xrand_RandomInt32() % max_frame, ui = frame % texture_rows, vi = frame / texture_rows;
            p->uv[0].assign(du * ui, dv * vi);
            p->uv[1].assign(p->uv[0].x + du, p->uv[0].y + dv);
        }

        amount -= have;
    }
}

void zSmokeEmitter::load(xBase& data, xDynAsset& asset, size_t asset_size)
{
    xDynAssetValidate_L(446, asset, asset_size, asset_type, asset_type::type_name());
    ((zSmokeEmitter&)data).load((asset_type&)asset);
}

void zSmokeEmitter::load(const asset_type& a)
{
    asset = (asset_type*)&a;

    xBaseInit(this, asset);
    baseType = eBaseTypeSmokeEmitter;
    eventFunc = cb_dispatch;
    if (linkCount) link = (xLinkAsset*)(asset + 1);

    create_system();
    refresh_mat();
    reset();

    flags = asset->flags;

    xMat3x3 dir_mat;
    xMat3x3Euler(&dir_mat, &asset->vel_dir);
    vel_dir = dir_mat.at;
    max_frame = asset->texture_rows * asset->texture_columns;
    du = 1.0f / asset->texture_columns;
    dv = 1.0f / asset->texture_rows;
    age_rate_min = 1.0f / asset->life_max;
    F32 age_rate_max = 1.0f / asset->life_min;
    age_rate_range = age_rate_max - age_rate_min;
    dr = (F32)asset->color_death.r - (F32)asset->color_birth.r;
    dg = (F32)asset->color_death.g - (F32)asset->color_birth.g;
    db = (F32)asset->color_death.b - (F32)asset->color_birth.b;
    da = (F32)asset->color_death.a - (F32)asset->color_birth.a;

    debug_init();
}

void zSmokeEmitter::debug_reset()
{
    refresh_mat();
    reset();

    flags = asset->flags;

    xMat3x3 dir_mat;
    xMat3x3Euler(&dir_mat, &asset->vel_dir);
    vel_dir = dir_mat.at;
    max_frame = asset->texture_rows * asset->texture_columns;
    du = 1.0f / asset->texture_columns;
    dv = 1.0f / asset->texture_rows;
    age_rate_min = 1.0f / asset->life_max;
    F32 age_rate_max = 1.0f / asset->life_min;
    age_rate_range = age_rate_max - age_rate_min;
    dr = (F32)asset->color_death.r - (F32)asset->color_birth.r;
    dg = (F32)asset->color_death.g - (F32)asset->color_birth.g;
    db = (F32)asset->color_death.b - (F32)asset->color_birth.b;
    da = (F32)asset->color_death.a - (F32)asset->color_birth.a;
}

void zSmokeEmitter::reset()
{
    emitted = 0.0f;
    flags = asset->flags;
}

void zSmokeEmitter::update(F32 dt)
{
    debug_update(dt);

    F32 rate = asset->rate;

    emitted += xParticleBatchRequest(system_id, rate * dt);
    S32 emit = emitted;
    if (emit <= 0) return;

    emitted -= emit;

    U8* mem;
    while (emit > 0) {
        S32 have = xParticleBatchEmit(system_id, emit, &mem);
        if (!have) {
            break;
        }

        smoke_particle* p = (smoke_particle*)mem, *endp = p + have;
        for (; p != endp; p++) {
            p->size = asset->size_min + xurand() * (asset->size_max - asset->size_min);
            p->age = 0.0f;
            p->age_rate = age_rate_min + xurand() * age_rate_range;
            p->color = asset->color_birth;
            p->dr = dr; p->dg = dg; p->db = db; p->da = da;

            p->loc.assign(xurand(), xurand(), xurand());
            xMat4x3ToWorld(&p->loc, &emit_mat, &p->loc);

            p->vel = vel_dir;
            perturb_dir(p->vel, asset->vel_dir_vary);
            p->vel *= asset->vel_min + xurand() * (asset->vel_max - asset->vel_min);

            p->growth = p->size * asset->growth;
            p->wind = asset->wind;

            // BUG: ui and vi use rows, not columns
            S32 frame = xrand_RandomInt32() % max_frame;
            S32 ui = frame % asset->texture_rows, vi = frame / asset->texture_rows;
            p->uv[0].assign(du * ui, dv * vi);
            p->uv[1].assign(p->uv[0].x + du, p->uv[0].y + dv);
        }

        emit -= have;
    }
}

void zSmokeEmitter::prepare_volume(zSmokeSphereVolume& volume) const
{
    volume.size_min = asset->size_min;
    volume.size_max = asset->size_max;
    volume.life_min = asset->life_min;
    volume.life_max = asset->life_max;
    volume.vel_min = asset->vel_min;
    volume.vel_max = asset->vel_max;
    volume.growth = asset->growth;
    volume.vel_dir = vel_dir;
    volume.vel_dir_vary = asset->vel_dir_vary;
    volume.wind = asset->wind;
    volume.color_birth = asset->color_birth;
    volume.color_death = asset->color_death;
    volume.texture_columns = asset->texture_columns;
    volume.texture_rows = asset->texture_rows;
}

RwTexture* zSmokeEmitter::get_texture() const
{
    if (!asset->texture)
        return NULL;
    RwTexture* texture = (RwTexture*)xSTFindAsset(asset->texture);
    return texture;
}

void zSmokeEmitter::create_system()
{
    xParticleBatchSystem system;
    set_system(system, get_texture(), asset->flags & asset_type::FLAG_BEHIND_FIRE);
    system_id = xPARTICLEBATCHGROUP_CREATE_SYSTEM_L(batch_group, system, 598);
}

void zSmokeEmitter::refresh_mat()
{
    xMat3x3Euler(&emit_mat, &asset->region.dir);
    emit_mat.right *= asset->region.scale.x;
    emit_mat.up *= asset->region.scale.y;
    emit_mat.at *= asset->region.scale.z;
    emit_mat.pos.assign(-0.5f, -0.5f, -0.5f);
    xMat3x3RMulVec(&emit_mat.pos, &emit_mat, &emit_mat.pos);
    emit_mat.pos += asset->region.loc;
}

void zSmokeEmitter::update_all(F32 dt)
{
#if DEBUG || RELEASE
    if (dummy_emitter.flags & asset_type::FLAG_ON) {
        dummy_emitter.update(dt);
    }
#endif

    zScene& scene = *globals.sceneCur;
    zSmokeEmitter* it = (zSmokeEmitter*)scene.baseList[eBaseTypeSmokeEmitter], *end = it + scene.baseCount[eBaseTypeSmokeEmitter];

    for (; it != end; it++) {
        if (it->flags & asset_type::FLAG_ON)
            it->update(dt);
    }
}

void zSmokeEmitter::cb_dispatch(xBase*, xBase* to, U32 event, const F32*, xBase*, U32)
{
    xASSERT_L(633, to != 0);
    zSmokeEmitter& e = *(zSmokeEmitter*)to;
    xASSERT_L(635, e.baseType == eBaseTypeSmokeEmitter);

    switch (event) {
    case eEventDebugReset:
        e.debug_reset();
        break;
    case eEventOn:
        e.flags |= asset_type::FLAG_ON;
        break;
    case eEventOff:
        e.flags &= ~asset_type::FLAG_ON;
        e.emitted = 0.0f;
        break;
    }
}

#if DEBUG || RELEASE
void zSmokeEmitter::debug_init()
{
    debug = (debug_info*)xDebugTweak_StaticAlloc(sizeof(debug_info));

    debug->track_player = false;

    add_tweaks();
}

void zSmokeEmitter::debug_update(F32)
{
    if (debug->track_player) {
        asset->region.loc = xEntGetFrame(CURPLAYERS[0])->pos;
        refresh_mat();
    }

    if (hilighted == this) {
        xDrawSetColor(g_MAGENTA);
        xBox box;
        box.lower = 0.0f;
        box.upper = 1.0f;
        xDrawOBB(&box, &emit_mat);

        xDrawSetColor(g_GREEN);
        xMat3x3 vel_mat;
        xMat3x3Euler(&vel_mat, &asset->vel_dir);
        F32 vel_length = asset->vel_max < 1.0f ? 1.0f : asset->vel_max;
        xVec3 end_cone; end_cone.AddScale(asset->region.loc, vel_mat.at, vel_length);
        F32 end_cone_r = vel_length * isin(asset->vel_dir_vary);
        xDrawCone(asset->region.loc, 0.0f, end_cone, end_cone_r, 12, 4);

        xDrawSetColor(g_RED);
        xVec3 wind_vel = wind_delta;
        wind_vel.up_normalize();
        xDrawArrow(&asset->region.loc, &wind_vel, false, 1.0f);
    }
}

void zSmokeEmitter::add_tweaks()
{
    char prefix[128];
    if (this == &dummy_emitter)
        strcpy(prefix, "FX|Smoke|\001Emitters|\001Dummy|");
    else
        sprintf(prefix, "FX|Smoke|\001Emitters|%s|", xSTAssetNameOrID(asset->id));

    static const tweak_callback cb_hilight = { NULL, enable_hilight, disable_hilight, NULL, NULL, NULL, NULL, NULL, NULL, NULL };
    static const tweak_callback cb_move = { on_move, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL };
    static const tweak_callback cb_move_dir = { on_move, NULL, NULL, NULL, NULL, NULL, NULL, NULL, tweak_rtod, tweak_dtor };
    static const tweak_callback cb_frame = { on_change_frame, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL };
    static const tweak_callback cb_life = { on_change_life, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL };
    static const tweak_callback cb_vel_dir = { on_change_vel_dir, NULL, NULL, NULL, NULL, NULL, NULL, NULL, tweak_rtod, tweak_dtor };
    static const tweak_callback cb_color = { on_change_color, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL };

    asset_type& a = *asset;

    _auto_tweak_branch(prefix, "", &cb_hilight, this, 0);

    xAUTOTWEAK_FLAG(prefix, "on", &flags, asset_type::FLAG_ON, NULL, NULL, 0);
    xAUTOTWEAK(prefix, "box \001\001location ", &a.region.loc, 0, 0, &cb_move, this, 0, false);
    xAUTOTWEAK(prefix, "box \001\001scale ", &a.region.scale, 0, 0, &cb_move, this, 0, false);
    xAUTOTWEAK(prefix, "box \001yaw", &a.region.dir.x, -1000.0f, 1000.0f, &cb_move_dir, this, 0, false);
    xAUTOTWEAK(prefix, "box \002pitch", &a.region.dir.y, -1000.0f, 1000.0f, &cb_move_dir, this, 0, false);
    xAUTOTWEAK(prefix, "box roll", &a.region.dir.z, -1000.0f, 1000.0f, &cb_move_dir, this, 0, false);

    xAUTOTWEAK(prefix, "rate", &a.rate, 0.0f, 1000000000.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "texture rows", &a.texture_rows, 1, 100, &cb_frame, this, 0, false);
    xAUTOTWEAK(prefix, "texture columns", &a.texture_columns, 1, 100, &cb_frame, this, 0, false);
    xAUTOTWEAK(prefix, "life_min", &a.life_min, 0.0f, 1000000000.0f, &cb_life, this, 0, false);
    xAUTOTWEAK(prefix, "life_max", &a.life_max, 0.0f, 1000000000.0f, &cb_life, this, 0, false);
    xAUTOTWEAK(prefix, "size_min", &a.size_min, 0.0f, 1000000000.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "size_max", &a.size_max, 0.0f, 1000000000.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "vel_min", &a.vel_min, 0.0f, 1000000000.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "vel_max", &a.vel_max, 0.0f, 1000000000.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "growth", &a.growth, -1.0f, 1000000000.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "vel \001yaw", &a.vel_dir.x, -1000.0f, 1000.0f, &cb_vel_dir, this, 0, false);
    xAUTOTWEAK(prefix, "vel pitch", &a.vel_dir.y, -1000.0f, 1000.0f, &cb_vel_dir, this, 0, false);
    xAUTOTWEAK(prefix, "vel_dir_vary", &a.vel_dir_vary, 0.0f, 360.0f, &cb_tweak_convert_degrees, this, 0, false);

    xAUTOTWEAK(prefix, "wind", &a.wind, 0.0f, 1000000000.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "color_birth ", &a.color_birth, 0, 0, &cb_color, this, 0, false);
    xAUTOTWEAK(prefix, "color_death ", &a.color_death, 0, 0, &cb_color, this, 0, false);

    strcat(prefix, "\001Debug|");
    xAUTOTWEAK_BOOL(prefix, "track_player", &debug->track_player, NULL, NULL, 0, false);

    batch_group.add_tweaks(&system_id, prefix);
}

void zSmokeEmitter::enable_hilight(const tweak_info& info)
{
    hilighted = (zSmokeEmitter*)info.context;
}

void zSmokeEmitter::disable_hilight(const tweak_info&)
{
    hilighted = NULL;
}

void zSmokeEmitter::on_move(const tweak_info& info)
{
    zSmokeEmitter& e = *(zSmokeEmitter*)info.context;
    asset_type& a = *e.asset;
    a.region.dir.x = xrmod(a.region.dir.x);
    a.region.dir.y = xrmod(a.region.dir.y + M_PI) - M_PI;
    a.region.dir.z = xrmod(a.region.dir.z);
    e.refresh_mat();
}

void zSmokeEmitter::on_change_frame(const tweak_info& info)
{
    zSmokeEmitter& e = *(zSmokeEmitter*)info.context;

    e.max_frame = e.asset->texture_rows * e.asset->texture_columns;
    e.du = 1.0f / e.asset->texture_columns;
    e.dv = 1.0f / e.asset->texture_rows;
}

void zSmokeEmitter::on_change_life(const tweak_info& info)
{
    zSmokeEmitter& e = *(zSmokeEmitter*)info.context;
    asset_type& a = *e.asset;

    e.age_rate_min = 1.0f / a.life_max;
    F32 age_rate_max = 1.0f / a.life_min;
    e.age_rate_range = age_rate_max - e.age_rate_min;
}

void zSmokeEmitter::on_change_vel_dir(const tweak_info& info)
{
    zSmokeEmitter& e = *(zSmokeEmitter*)info.context;
    asset_type& a = *e.asset;
    a.vel_dir.x = xrmod(a.vel_dir.x);
    a.vel_dir.y = xrmod(a.vel_dir.y + M_PI) - M_PI;
    a.vel_dir.z = xrmod(a.vel_dir.z);

    xMat3x3 dir_mat;
    xMat3x3Euler(&dir_mat, &a.vel_dir);
    e.vel_dir = dir_mat.at;
}

void zSmokeEmitter::on_change_color(const tweak_info& info)
{
    zSmokeEmitter& e = *(zSmokeEmitter*)info.context;
    asset_type& a = *e.asset;

    e.dr = (F32)a.color_death.r - (F32)a.color_birth.r;
    e.dg = (F32)a.color_death.g - (F32)a.color_birth.g;
    e.db = (F32)a.color_death.b - (F32)a.color_birth.b;
    e.da = (F32)a.color_death.a - (F32)a.color_birth.a;
}
#endif
