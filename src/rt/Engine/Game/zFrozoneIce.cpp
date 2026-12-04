#include "xCommon.h"
#include "zFrozoneIce.h"

#include "iFile.h"
#include "xCam.h"
#include "xDebugTweak.h"
#include "xDraw.h"
#include "xFX.h"
#include "xFile.h"
#include "xIM.h"
#include "xMath.h"
#include "xMath3.h"
#include "xMemMgr.h"
#include "xParticleBatch.h"
#include "xPtankPool.h"
#include "xRand.h"
#include "xRenderState.h"
#include "xSpacePartitionTree.h"
#include "xstransvc.h"
#include "xutil.h"
#include "zCineFXShared.h"
#include "zCutsceneMgr.h"
#include "zFrostEffect.h"
#include "zGlobals.h"
#include "zHashes.h"
#include "zRenderState.h"
#include "zScene.h"

#include "decomp.h"

#include <stdio.h>
#include <string.h>

#define MAX_RECORDS 1024

enum { MAX_SPIKES = 128 };

namespace {

struct frobridge_spike
{
    xMat4x3 mat;
    F32 lower_scale;
    xColor upper_color;
    xColor lower_color;
    F32 path_dist;
    S32 animating;
    F32 age;
    F32 age_rate;
    F32 scale_down;
    F32 scale_out;
    F32 emit_rate;
    F32 emit_volume_scale;
    F32 emitted;
};

struct frobridge_spike_anim
{
    F32 alpha;
    F32 glow;
    F32 scale_xz;
    F32 scale_y;
    F32 emit_rate;
};

struct frobridge_spike_curve_node
{
    F32 t;
    frobridge_spike_anim anim;
};

struct frobridge_spike_ref
{
    S32 sort_value;
    frobridge_spike* spike;
};

struct decay_particle
{
    F32 x;
    F32 z;
    F32 y0;
    F32 y1;
    F32 age;
    F32 age_rate;
    xColor color;
    F32 width;
};

struct frozone_data
{
    const zFrozoneIceConfig* config;
    bool was_active;
    bool active;
    bool gap;
    bool force_gap;
    xVec3 lead_loc;
    xVec3 foot_loc;
    xVec3 last_lead_loc;
    xVec3 last_foot_loc;
    frobridge_spike spikes[MAX_SPIKES];
    S32 spikes_size;
    F32 spikes_emitted;
    xResponseCurve spike_curve[2];
    struct
    {
        F32 y0;
        F32 y1;
        F32 v;
        F32 a;
        F32 t;
        F32 tend;
        F32 trestart;
    } parabola;
    RwRaster* spike_raster;
    RwRaster* spike_raster_cap;
    S32 spawn_system_id;
    S32 decay_system_id;
    xIMLockContext lock;
};

#if DEBUG || RELEASE
const char* dump_output_file = "FRODUMP.TXT";
zFrozoneIceRecordEntry record[MAX_RECORDS];
S32 record_size;
#endif

void load_assets();
#if DEBUG || RELEASE
void record_dump();
#endif

namespace tweak {

xTWEAKABLE F32 lead_time = 0.3f;

xTWEAKABLE zFrozoneIceConfig default_config = {
    2.5f, 0.8f, 1.0f, 12.0f, 15.0f, 2.0f, 6.0f, 0.25f, 0.2f, MeltType_DISTANCE
};

namespace spike {

xTWEAKABLE bool anim_linear = true;
xTWEAKABLE bool anim_scurve = true;
xTWEAKABLE U32 texture = HASH_ice_crystals;
xTWEAKABLE U32 cap_texture = HASH_frost_decal;
xTWEAKABLE S32 alpha_discard = 30;
xTWEAKABLE F32 rand_tilt = 0.02f;
xTWEAKABLE F32 rand_width = 0.5f;
xTWEAKABLE F32 rand_offset_x = 10.0f;
xTWEAKABLE F32 rand_offset_y = 0.0f;
xTWEAKABLE F32 rand_offset_z = 0.0f;
xTWEAKABLE S32 rand_blue = 40;
xTWEAKABLE F32 test_lower_scale = 0.5f;
xTWEAKABLE S32 glow_lower = 0;
xTWEAKABLE S32 glow_upper = 35;
xTWEAKABLE xColor lower_color = { 0x78, 0x78, 0xFF, 0xFF };
xTWEAKABLE F32 pillar_width = 0.0f;
xTWEAKABLE F32 spawn_time = 0.1f;
xTWEAKABLE F32 decay_time = 0.5f;
xTWEAKABLE F32 decay_dist = 7.0f;
xTWEAKABLE F32 max_dist = 35.0f;
xTWEAKABLE F32 cap_offset_y = 0.1f;
xTWEAKABLE F32 decal_emit_distance = 2.0f;

} // namespace spike

namespace decay {

xTWEAKABLE U32 texture = HASH_fx_iceglide_debris;
xTWEAKABLE F32 fade_in_time = 0.2f;
xTWEAKABLE F32 fade_out_time = 0.4f;
xTWEAKABLE F32 emit_rate = 50.0f;
xTWEAKABLE F32 life_min = 0.3f;
xTWEAKABLE F32 life_max = 0.4f;
xTWEAKABLE F32 intensity_min = 0.8f;
xTWEAKABLE F32 intensity_max = 1.0f;
xTWEAKABLE F32 width_min = 0.4f;
xTWEAKABLE F32 width_max = 0.5f;
xTWEAKABLE F32 start_height = 1.0f;
xTWEAKABLE F32 gravity_top = 10.0f;
xTWEAKABLE F32 gravity_bottom = 30.0f;
xTWEAKABLE F32 color_red = 1.0f;
xTWEAKABLE F32 color_green = 1.0f;
xTWEAKABLE F32 color_blue = 1.0f;
xTWEAKABLE F32 color_alpha = 0.8f;
xTWEAKABLE F32 add_color_red = 0.2f;
xTWEAKABLE F32 add_color_green = 0.2f;
xTWEAKABLE F32 add_color_blue = 0.0f;

} // namespace decay

namespace record {

xTWEAKABLE bool active = false;
xTWEAKABLE bool render = false;
xTWEAKABLE F32 dist_min = 1.0f;
xTWEAKABLE F32 vel_break = 50.0f;
xTWEAKABLE F32 color_speed = 1.0f;

} // namespace record

namespace debug {

xTWEAKABLE bool render_cinepath = false;

} // namespace debug

#if DEBUG || RELEASE
void on_reload_assets(const tweak_info&)
{
    load_assets();
}

const tweak_callback cb_reload_assets = { on_reload_assets };

void on_change_decay_fade(const tweak_info& info);

const tweak_callback cb_decay_fade = { on_change_decay_fade };

void on_dump(const tweak_info&) { record_dump(); }

const tweak_callback cb_dump = { on_dump };

void add_tweaks()
{
    const char* prefix = "FX|Frozone Ice|";

    const char** texture_labels;
    const U32* texture_ids;
    U32 textures = zSceneGetTextureTweakMap(texture_labels, texture_ids);

    xAUTOTWEAK_VAR(prefix, lead_time, 0.0f, 100.0f, NULL, NULL, 0, true);

    xAUTOTWEAK_VAR(prefix, default_config.spike_emit, 0.0f, 100000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, default_config.spike_width, 0.0f, 100000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, default_config.path_width, 0.0f, 100000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, default_config.parabola_dist_min, 0.0f, 100000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, default_config.parabola_dist_max, 0.0f, 100000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, default_config.parabola_height_min, 0.0f, 100000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, default_config.parabola_height_max, 0.0f, 100000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, default_config.min_height, 0.0f, 100000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, default_config.rand_height, 0.0f, 100000.0f, NULL, NULL, 0, true);

    xAUTOTWEAK_BOOL_VAR(prefix, spike::anim_linear, NULL, NULL, 0, true);
    xAUTOTWEAK_BOOL_VAR(prefix, spike::anim_scurve, NULL, NULL, 0, true);
    xAUTOTWEAK_SELECT_VAR(prefix, spike::texture, texture_labels, texture_ids, textures, &cb_reload_assets, NULL, 0, true);
    xAUTOTWEAK_SELECT_VAR(prefix, spike::cap_texture, texture_labels, texture_ids, textures, &cb_reload_assets, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, spike::alpha_discard, 0, 255, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, spike::test_lower_scale, 0.0f, 100000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, spike::rand_tilt, 0.0f, 1.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, spike::rand_width, 0.0f, 100000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, spike::rand_offset_x, 0.0f, 100000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, spike::rand_offset_y, 0.0f, 100000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, spike::rand_offset_z, 0.0f, 100000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, spike::rand_blue, 0, 255, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, spike::glow_lower, 0, 255, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, spike::glow_upper, 0, 255, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, spike::lower_color, 0, 0, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, spike::pillar_width, 0.0f, 100000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, spike::spawn_time, 0.01f, 100000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, spike::decay_time, 0.01f, 100000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, spike::decay_dist, 0.01f, 100000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, spike::max_dist, 0.01f, 100000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, spike::cap_offset_y, -100000.0f, 100000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, spike::decal_emit_distance, -100000.0f, 100000.0f, NULL, NULL, 0, true);

    xAUTOTWEAK_SELECT_VAR(prefix, decay::texture, texture_labels, texture_ids, textures, &cb_reload_assets, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, decay::fade_in_time, 0.0f, 1.0f, &cb_decay_fade, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, decay::fade_out_time, 0.0f, 1.0f, &cb_decay_fade, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, decay::emit_rate, 0.0f, 100000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, decay::life_min, 0.0f, 10.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, decay::life_max, 0.0f, 10.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, decay::intensity_min, 0.0f, 1.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, decay::intensity_max, 0.0f, 1.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, decay::width_min, 0.0f, 10.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, decay::width_max, 0.0f, 10.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, decay::start_height, 0.0f, 10.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, decay::gravity_top, 0.0f, 100000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, decay::gravity_bottom, 0.0f, 100000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, decay::color_red, 0.0f, 1.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, decay::color_green, 0.0f, 1.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, decay::color_blue, 0.0f, 1.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, decay::color_alpha, 0.0f, 1.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, decay::add_color_red, 0.0f, 1.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, decay::add_color_green, 0.0f, 1.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, decay::add_color_blue, 0.0f, 1.0f, NULL, NULL, 0, true);

    xAUTOTWEAK_BOOL_VAR(prefix, record::active, NULL, NULL, 0, true);
    xAUTOTWEAK_BOOL_VAR(prefix, record::render, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, record::dist_min, 0.01f, 100.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, record::vel_break, 0.0f, 1e9f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, record::color_speed, 0.01f, 1e9f, NULL, NULL, 0, true);
    xAUTOTWEAK_MESSAGE(prefix, "record|Dump To", dump_output_file, &cb_dump, NULL, 0, false);
    xAUTOTWEAK(prefix, "record|size", &record_size, 0, 0, NULL, NULL, 0, false);

    xAUTOTWEAK_BOOL_VAR(prefix, debug::render_cinepath, NULL, NULL, 0, true);
}

void on_change_decay_fade(const tweak_info& info)
{
    F32 total_fade_time = decay::fade_in_time + decay::fade_out_time;

    if (total_fade_time > 1.0f) {
        if (info.value == &decay::fade_in_time)
            decay::fade_in_time = 1.0f - decay::fade_out_time;
        else
            decay::fade_out_time = 1.0f - decay::fade_in_time;
    }
}
#else
void add_tweaks()
{
}
#endif

} // namespace tweak

frozone_data* frodata;

const frobridge_spike_curve_node spike_appear_curve[] = {
    { 0.0f, { 0.0f, 0.0f, 0.1f, 0.77f, 1.0f } },
    { 0.4f, { 0.0f, 0.4f, 0.53f, 0.73f, 0.0f } },
    { 0.6f, { 0.6f, 0.6f, 0.72f, 0.82f, 0.0f } },
    { 1.0f, { 1.0f, 1.0f, 1.0f, 1.0f, 0.0f } },
};

const frobridge_spike_curve_node spike_disappear_curve[] = {
    { 0.0f, { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f } },
    { 0.5f, { 0.5f, 0.5f, 1.0f, 1.0f, 1.0f } },
    { 1.0f, { 0.0f, 0.0f, 1.0f, 1.0f, 0.0f } },
};

RwRaster* load_raster(U32 id)
{
    if (!id)
        return NULL;

    RwTexture* texture = (RwTexture*)xSTFindAsset(id, NULL);
    return !texture ? NULL : RwTextureGetRaster(texture);
}

S32 create_particle_system(S32 old_system_id, U32 texture, U32 src_blend, U32 dst_blend, S32 stride,
                           xParticleBatchUpdateCallback update)
{
    xParticleBatchSystem system;
    system.pool_type = PGT_POS_COLOR_SIZE;
    system.rs.texture = !texture ? NULL : (RwTexture*)xSTFindAsset(texture, NULL);
    system.rs.src_blend = src_blend;
    system.rs.dst_blend = dst_blend;
    system.rs.flags = ptank_pool::FLAG_ORDERED;
    system.order_group = 'HOBO';
    system.order_index = 7;
    system.stride = stride;
    system.update = update;
    system.context = NULL;

    if (old_system_id == -1)
        return xPARTICLEBATCHADDSYSTEM_L(system, 491);

    xParticleBatchReplaceSystem(old_system_id, system);
    return old_system_id;
}

S32 update_decay_particles(U8* mem, S32 count, ptank_pool& apool, F32 dt, void*);

void load_assets()
{
    frodata->spike_raster = load_raster(tweak::spike::texture);
    frodata->spike_raster_cap = load_raster(tweak::spike::cap_texture);
    frodata->decay_system_id = create_particle_system(frodata->decay_system_id, tweak::decay::texture,
                                                      rwBLENDSRCALPHA, rwBLENDINVSRCALPHA, sizeof(decay_particle),
                                                      update_decay_particles);
}

frobridge_spike* alloc_spike()
{
    xASSERT_L(518, frodata->spikes_size < MAX_SPIKES);
    frobridge_spike* spike = &frodata->spikes[frodata->spikes_size];
    frodata->spikes_size++;
    return spike;
}

void free_spike(frobridge_spike* spike)
{
    xASSERT_L(526, (spike >= frodata->spikes) && (spike < (frodata->spikes + frodata->spikes_size)));
    frodata->spikes_size--;
    frobridge_spike* tail_spike = &frodata->spikes[frodata->spikes_size];
    if (spike != tail_spike)
        *spike = *tail_spike;
}

S32 reserve_spikes(S32 amount)
{
    S32 spikes_left = MAX_SPIKES - frodata->spikes_size;
    if (spikes_left >= amount)
        return amount;

    if (amount >= MAX_SPIKES) {
        frodata->spikes_size = 0;
        return MAX_SPIKES;
    }

    frobridge_spike* spikes = frodata->spikes;

    for (; spikes_left < amount; spikes_left++) {
        S32 eldest = 0;
        F32 eldest_age = spikes[eldest].age;

        for (S32 i = 1, endi = frodata->spikes_size; i < endi; i++)
            if (eldest_age < spikes[i].age) {
                eldest = i;
                eldest_age = spikes[i].age;
            }

        free_spike(&spikes[eldest]);
    }

    return amount;
}

void create_parabola(F32& v, F32& a, F32 y0, F32 y1, F32 t)
{
    xASSERT_L(566, (y0 > 0.0f) && (y1 >= 0.0f) && (t > 0.0f));
    v = -2.0f / t * (y0 + xsqrt(y0 * y1));
    a = 0.5f * v * v / y0;
}

F32 evaluate_parabola(F32 y0, F32 v, F32 a, F32 t)
{
    return y0 + (0.5f * a * t * t + v * t);
}

void reset_parabola_height()
{
    F32 parabola_height_min = frodata->config->parabola_height_min;
    F32 parabola_height_max = frodata->config->parabola_height_max;

    F32 y1 = parabola_height_min +
             (1.0f / 4294967296.0f) * (parabola_height_max - parabola_height_min) * xrand_RandomInt32();

    frodata->parabola.y1 = y1;
    frodata->parabola.t = 0.0f;
    frodata->parabola.tend = 0.0f;
    frodata->parabola.trestart = tweak::spike::pillar_width;
}

F32 get_parabola_height()
{
    F32 parabola_dist_min = frodata->config->parabola_dist_min;
    F32 parabola_dist_max = frodata->config->parabola_dist_max;
    F32 parabola_height_min = frodata->config->parabola_height_min;
    F32 parabola_height_max = frodata->config->parabola_height_max;

    if (parabola_height_min == parabola_height_max)
        return parabola_height_min;

    if (frodata->parabola.t >= frodata->parabola.trestart) {
        F32 t = parabola_dist_min +
                (1.0f / 4294967296.0f) * (parabola_dist_max - parabola_dist_min) * xrand_RandomInt32();
        F32 y1 = parabola_height_min +
                 (1.0f / 4294967296.0f) * (parabola_height_max - parabola_height_min) * xrand_RandomInt32();
        frodata->parabola.y0 = frodata->parabola.y1;
        frodata->parabola.y1 = y1;
        create_parabola(frodata->parabola.v, frodata->parabola.a, frodata->parabola.y0, y1, t);
        frodata->parabola.t -= frodata->parabola.trestart;
        frodata->parabola.tend = t;
        frodata->parabola.trestart = t + tweak::spike::pillar_width;
    }

    if (frodata->parabola.t >= frodata->parabola.tend)
        return frodata->parabola.y1;

    return evaluate_parabola(frodata->parabola.y0, frodata->parabola.v, frodata->parabola.a, frodata->parabola.t);
}

inline void refresh_spike(frobridge_spike& spike)
{
    xASSERT_L(628, spike.animating != -1);

    const xResponseCurve& curve = frodata->spike_curve[spike.animating];
    F32 t = spike.age * spike.age_rate;
    if (t >= 1.0f) {
        t = 1.0f;
        spike.animating = -1;
    }

    frobridge_spike_anim value;
    if (tweak::spike::anim_scurve)
        t = xSCurve(t);

    if (tweak::spike::anim_linear)
        curve.eval_linear(t, (F32*)&value);
    else
        curve.eval_smooth(t, (F32*)&value);

    spike.upper_color.a = spike.lower_color.a = 255.9f * value.alpha;
    spike.scale_down = 1.0f - 2.0f * value.scale_y;
    spike.scale_out = value.scale_xz;
    spike.emit_rate = value.emit_rate;
}

void emit_spikes(const xVec3& A, const xVec3& B, F32 dt)
{
    F32 width = frodata->config->spike_width;
    F32 rand_offset_x = frodata->config->path_width;
    F32 ABx = B.x - A.x, ABy = B.y - A.y, ABz = B.z - A.z;
    F32 ABmag = xsqrt(xsqr(ABx) + xsqr(ABy) + xsqr(ABz));
    const F32 old_emitted = frodata->spikes_emitted;
    frodata->spikes_emitted += ABmag * frodata->config->spike_emit;

    S32 emit = frodata->spikes_emitted;
    if (emit == 0)
        return;

    frodata->spikes_emitted -= emit;
    emit = reserve_spikes(emit);

    F32 ABrmag = 1.0f / ABmag, xdir = ABx * ABrmag, ydir = ABy * ABrmag, zdir = ABz * ABrmag;

    xMat3x3 path_mat, path_imat;
    xVec3 path_at = { xdir, 0.0f, zdir };
    xMat3x3LookVec3(path_mat, path_at);
    xMat3x3Transpose(&path_imat, &path_mat);

    F32 iemit = 1.0f / emit;
    F32 dage = dt * iemit;
    F32 age = dage * (emit - (1.0f - old_emitted));
    F32 emit_dist = 1.0f / frodata->config->spike_emit;
    F32 start_dist = (1.0f - old_emitted) * emit_dist;
    frodata->parabola.t += start_dist;
    F32 x = A.x + start_dist * xdir, y = A.y + start_dist * ydir, z = A.z + start_dist * zdir;
    F32 dx = emit_dist * xdir, dy = emit_dist * ydir, dz = emit_dist * zdir;

    while (emit > 0) {
        frobridge_spike* spike = alloc_spike();

        F32 parabola_height = get_parabola_height();
        F32 yscale = frodata->config->min_height + parabola_height +
                     (1.0f / 4294967296.0f) * frodata->config->rand_height * xrand_RandomInt32();
        F32 xscale = 1.0f + (1.0f / 4294967296.0f) * tweak::spike::rand_width * xrand_RandomInt32();
        F32 zscale = 1.0f + (1.0f / 4294967296.0f) * tweak::spike::rand_width * xrand_RandomInt32();

        spike->emit_volume_scale = yscale * (xscale * width) * (zscale * width);

        xMat3x3 pre_scale_mat;
        xMat3x3ScaleC(&pre_scale_mat, width, yscale, width);

        F32 yaw = (1.0f / 4294967296.0f) * (2.0f * M_PI) * xrand_RandomInt32() - M_PI;
        F32 pitch = (1.0f / 4294967296.0f) * (M_PI * tweak::spike::rand_tilt) * xrand_RandomInt32() -
                    M_PI * (0.5f * tweak::spike::rand_tilt);
        F32 roll = (1.0f / 4294967296.0f) * (M_PI * tweak::spike::rand_tilt) * xrand_RandomInt32() -
                   M_PI * (0.5f * tweak::spike::rand_tilt);
        xMat3x3 rot_mat;
        xMat3x3Euler(&rot_mat, yaw, pitch, roll);

        xMat3x3 post_scale_mat;
        post_scale_mat.right.assign(xscale, 0.0f, 0.0f);
        post_scale_mat.up.assign(0.0f, 1.0f, 0.0f);
        post_scale_mat.at.assign(0.0f, 0.0f, zscale);

        xMat3x3 temp_mat;
        xMat3x3Mul(&temp_mat, &pre_scale_mat, &rot_mat);
        xMat3x3Mul(&spike->mat, &temp_mat, &path_imat);
        xMat3x3Mul(&temp_mat, &spike->mat, &post_scale_mat);
        xMat3x3Mul(&spike->mat, &temp_mat, &path_mat);

        xVec3 offset = {
            (1.0f / 4294967296.0f) * rand_offset_x * xrand_RandomInt32() - 0.5f * rand_offset_x,
            (1.0f / 4294967296.0f) * tweak::spike::rand_offset_y * xrand_RandomInt32() -
                0.5f * tweak::spike::rand_offset_y,
            (1.0f / 4294967296.0f) * tweak::spike::rand_offset_z * xrand_RandomInt32() -
                0.5f * tweak::spike::rand_offset_z
        };
        xMat3x3RMulVec(&offset, &path_mat, &offset);

        spike->mat.pos.assign(x, y, z);
        spike->mat.pos -= spike->mat.up;
        spike->mat.pos += offset;

        spike->animating = 0;
        spike->age = (emit == 1) ? 0.0f : age;
        spike->lower_scale = tweak::spike::test_lower_scale;
        spike->age_rate = 1.0f / tweak::spike::spawn_time;
        spike->emitted = (0.99f / 4294967296.0f) * xrand_RandomInt32();

        S32 dblue = xrand_RandomInt32() % tweak::spike::rand_blue;
        S32 upper_red = 255 - dblue, upper_green = 255 - dblue;
        S32 lower_red = (tweak::spike::lower_color.r - dblue < 0) ? 0 : tweak::spike::lower_color.r - dblue;
        S32 lower_green = (tweak::spike::lower_color.g - dblue < 0) ? 0 : tweak::spike::lower_color.g - dblue;
        *(U32*)&spike->upper_color = (255 << 8) + (upper_green << 16) + (upper_red << 24);
        *(U32*)&spike->lower_color = (tweak::spike::lower_color.b << 8) + (lower_green << 16) + (lower_red << 24);

        refresh_spike(*spike);

        xRay3 ray;
        ray.origin.assign(x, y, z);
        ray.dir.assign(0.0f, -1.0f, 0.0f);
        ray.max_t = 0.5f * tweak::spike::decal_emit_distance;
        zFrostEffect::ApplyFrost(ray, 0.0f, tweak::spike::decal_emit_distance);

        emit--; age -= dage; x += dx; y += dy; z += dz; frodata->parabola.t += emit_dist;
    }
}

void transform_spikes(xVec3* pos, xVec2* uv, U32* color, U32*, const frobridge_spike_ref* sspikes, S32 spikes_size,
                      xVec3* cap_pos)
{
    xVec3* start_pos = pos;
    xVec2* start_uv = uv;
    U32* start_color = color;

    const frobridge_spike_ref* sspike;
    const frobridge_spike_ref* const end_sspike = sspikes + spikes_size;

    for (sspike = sspikes; sspike != end_sspike; sspike++) {
        const frobridge_spike& spike = *sspike->spike;
        const xMat4x3& mat = spike.mat;
        F32 tx = mat.pos.x + mat.up.x, ty = mat.pos.y + mat.up.y, tz = mat.pos.z + mat.up.z;
        F32 bscale = spike.scale_down;
        F32 bx = mat.pos.x + mat.up.x * bscale;
        F32 by = mat.pos.y + mat.up.y * bscale;
        F32 bz = mat.pos.z + mat.up.z * bscale;
        F32 lower_scale = spike.lower_scale;
        F32 oscale = spike.scale_out;
        F32 tox = mat.right.x * oscale, toy = mat.right.y * oscale, toz = mat.right.z * oscale;
        F32 box = lower_scale * tox, boy = lower_scale * toy, boz = lower_scale * toz;
        pos->x = tx - tox; pos->y = ty - toy; pos->z = tz - toz; pos++;
        pos->x = tx + tox; pos->y = ty + toy; pos->z = tz + toz; pos++;
        pos->x = bx - box; pos->y = by - boy; pos->z = bz - boz; pos++;
        *pos = pos[-2]; pos++;
        *pos = pos[-2]; pos++;
        pos->x = bx + box; pos->y = by + boy; pos->z = bz + boz; pos++;
        tox = mat.at.x * oscale; toy = mat.at.y * oscale; toz = mat.at.z * oscale;
        box = lower_scale * tox; boy = lower_scale * toy; boz = lower_scale * toz;

        pos->x = tx - tox; pos->y = ty - toy; pos->z = tz - toz; pos++;
        pos->x = tx + tox; pos->y = ty + toy; pos->z = tz + toz; pos++;
        pos->x = bx - box; pos->y = by - boy; pos->z = bz - boz; pos++;
        *pos = pos[-2]; pos++;
        *pos = pos[-2]; pos++;
        pos->x = bx + box; pos->y = by + boy; pos->z = bz + boz; pos++;

        F32 cap_off = tweak::spike::cap_offset_y;

        *cap_pos = pos[-12]; cap_pos->y -= cap_off; cap_pos++;
        *cap_pos = pos[-6]; cap_pos->y -= cap_off; cap_pos++;
        *cap_pos = pos[-5]; cap_pos->y -= cap_off; cap_pos++;
        *cap_pos = cap_pos[-2]; cap_pos->y -= cap_off; cap_pos++;
        *cap_pos = cap_pos[-2]; cap_pos->y -= cap_off; cap_pos++;
        *cap_pos = pos[-11]; cap_pos->y -= cap_off; cap_pos++;

        U32 upper_color = *(U32*)&spike.upper_color;
        U32 lower_color = *(U32*)&spike.lower_color;
        *color = upper_color; color++;
        *color = upper_color; color++;
        *color = lower_color; color++;
        *color = upper_color; color++;
        *color = lower_color; color++;
        *color = lower_color; color++;
        *color = upper_color; color++;
        *color = upper_color; color++;
        *color = lower_color; color++;
        *color = upper_color; color++;
        *color = lower_color; color++;
        *color = lower_color; color++;
    }

    for (sspike = sspikes; sspike != end_sspike; sspike++) {
        uv->x = 0.0f; uv->y = 0.0f; uv++;
        uv->x = 0.0f; uv->y = 1.0f; uv++;
        uv->x = 1.0f; uv->y = 0.0f; uv++;
        uv->x = 0.0f; uv->y = 1.0f; uv++;
        uv->x = 1.0f; uv->y = 0.0f; uv++;
        uv->x = 1.0f; uv->y = 1.0f; uv++;
        uv->x = 0.0f; uv->y = 0.0f; uv++;
        uv->x = 0.0f; uv->y = 1.0f; uv++;
        uv->x = 1.0f; uv->y = 0.0f; uv++;
        uv->x = 0.0f; uv->y = 1.0f; uv++;
        uv->x = 1.0f; uv->y = 0.0f; uv++;
        uv->x = 1.0f; uv->y = 1.0f; uv++;
    }

    S32 verts_size = spikes_size * 12;
    xASSERT_L(899, (pos - start_pos) == verts_size);
    xASSERT_L(900, (uv - start_uv) == verts_size);
    xASSERT_L(901, (color - start_color) == verts_size);
}

void setup_spike_caps(xVec3* pos, xVec2* uv, U32* color, U32*, const frobridge_spike_ref* sspikes, S32 spikes_size,
                      xVec3* cap_pos)
{
    xVec2* start_uv = uv;
    U32* start_color = color;

    S32 verts_size = spikes_size * 6;
    memcpy(pos, cap_pos, verts_size * sizeof(xVec3));

    const frobridge_spike_ref* sspike;
    const frobridge_spike_ref* const end_sspike = sspikes + spikes_size;
    for (sspike = sspikes; sspike != end_sspike; sspike++) {
        const frobridge_spike& spike = *sspike->spike;
        U32 upper_color = *(U32*)&spike.upper_color;

        *color = upper_color; color++;
        *color = upper_color; color++;
        *color = upper_color; color++;
        *color = upper_color; color++;
        *color = upper_color; color++;
        *color = upper_color; color++;

        uv->x = 0.0f; uv->y = 0.0f; uv++;
        uv->x = 0.0f; uv->y = 1.0f; uv++;
        uv->x = 1.0f; uv->y = 0.0f; uv++;
        uv->x = 0.0f; uv->y = 1.0f; uv++;
        uv->x = 1.0f; uv->y = 0.0f; uv++;
        uv->x = 1.0f; uv->y = 1.0f; uv++;
    }

    xASSERT_L(948, (uv - start_uv) == verts_size);
    xASSERT_L(949, (color - start_color) == verts_size);
}

void im_lock(xVec3*& pos, xVec2*& uv, U32*& color, U32*& glow_color, S32 verts_size)
{
    xIMLock(frodata->lock, XIM_TRILIST, verts_size);
    glow_color = NULL;

    pos = frodata->lock.pos;
    uv = frodata->lock.uv;
    color = (U32*)frodata->lock.color;
}

void im_unlock(xVec3*, xVec2*, U32*, U32*, S32)
{
    xIMUnlock(frodata->lock);
}

void im_render(xVec3*, xVec2*, U32*, U32*, S32)
{
    xRenderStateSetAlphaDiscard(tweak::spike::alpha_discard);
    xIMRender(frodata->lock, NULL, 0);
    xRenderStateResetAlphaDiscard();
}

void render_spikes()
{
    S32 spikes_size = frodata->spikes_size;
    if (spikes_size <= 0)
        return;

    frobridge_spike* unsorted_spikes = frodata->spikes;
    frobridge_spike_ref* sspikes =
        (frobridge_spike_ref*)xMEMPUSHTEMP_L(spikes_size * sizeof(frobridge_spike_ref), 0, 1007);
    frobridge_spike_ref* sspike;

    const xMat4x3& cam_mat = *(xMat4x3*)RwFrameGetMatrix(RwCameraGetFrame(RwCameraGetCurrentCamera()));
    F32 ax = cam_mat.at.x, ay = cam_mat.at.y, az = cam_mat.at.z;
    F32 cam_dist = cam_mat.pos.dot(cam_mat.at);
    sspike = sspikes;

    for (S32 i = 0; i < spikes_size; i++) {
        sspike->spike = &unsorted_spikes[i];
        const xVec3& center = unsorted_spikes[i].mat.pos;
        F32 depth = center.x * ax + center.y * ay + center.z * az - cam_dist;
        if (depth < -10.0f)
            continue;

        S32 sort_value = 1024.0f * depth;
        sspike->sort_value = 1024 - (S32)(1024.0f * depth);
        sspike++;
    }

    spikes_size = sspike - sspikes;

    if (spikes_size > 0) {
        quicksort_int(sspikes, spikes_size, sizeof(frobridge_spike_ref), 0);

        S32 verts_size = spikes_size * 12;
        S32 verts_size_top = spikes_size * 6;
        xVec3* spike_cap_pos = (xVec3*)xMEMPUSHTEMP_L(verts_size_top * sizeof(xVec3), 0, 1038);
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, frodata->spike_raster);

        xVec3* pos;
        xVec2* uv;
        U32* color;
        U32* glow_color;

        im_lock(pos, uv, color, glow_color, verts_size);
        transform_spikes(pos, uv, color, glow_color, sspikes, spikes_size, spike_cap_pos);
        im_render(pos, uv, color, glow_color, verts_size);
        im_unlock(pos, uv, color, glow_color, verts_size);

        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, frodata->spike_raster_cap);

        im_lock(pos, uv, color, glow_color, verts_size_top);
        setup_spike_caps(pos, uv, color, glow_color, sspikes, spikes_size, spike_cap_pos);
        im_render(pos, uv, color, glow_color, verts_size_top);
        im_unlock(pos, uv, color, glow_color, verts_size_top);

        xMEMPOPTEMP(spike_cap_pos);
    }

    xMEMPOPTEMP(sspikes);
}

void start_spike_spawn(frobridge_spike& spike); // UNUSED

void start_spike_decay(frobridge_spike& spike)
{
    spike.animating = 1;
    spike.age = 0.0f;
    spike.age_rate = 1.0f / tweak::spike::decay_time;
    spike.emitted = (0.99f / 4294967296.0f) * xrand_RandomInt32();
}

S32 update_decay_particles(U8* mem, S32 count, ptank_pool& apool, F32 dt, void*)
{
    ptank_pool__pos_color_size& pool = (ptank_pool__pos_color_size&)apool;
    F32 yaccel0 = -0.5f * tweak::decay::gravity_top;
    F32 yaccel1 = -0.5f * tweak::decay::gravity_bottom;

    decay_particle *p = (decay_particle*)mem, *end = p + count;
    while (p != end) {
        p->age += dt;

        F32 t1 = p->age * p->age_rate;
        if (t1 >= 1.0f) {
            end--;
            *p = *end;
            continue;
        }

        F32 age2 = xsqr(p->age);
        F32 y0 = p->y0 + yaccel0 * age2;
        F32 y1 = p->y1 + yaccel1 * age2;
        F32 height = y0 - y1;
        F32 size = MAX(height, xabs(p->width));

        xVec4 loc;
        loc.x = p->x;
        loc.y = 0.5f * (y0 + y1);
        loc.z = p->z;
        loc.w = size;

        xIF_SPHERE_VISIBLE(*(RwV3d*)&loc, loc.w) {
            pool.next();
            if (!pool.valid()) {
                end = p;
                break;
            }

            F32 alpha;
            if (t1 < tweak::decay::fade_in_time)
                alpha = t1 * (1.0f / tweak::decay::fade_in_time);
            else if (t1 > 1.0f - tweak::decay::fade_out_time)
                alpha = (1.0f - t1) * (1.0f / tweak::decay::fade_out_time);
            else
                alpha = 1.0f;

            xASSERT_L(1275, (alpha >= 0.0f) && (alpha <= 1.0f));
            *(U32*)pool.color = (*(U32*)&p->color & 0xFFFFFF00) | (U32)(p->color.a * alpha);
            *pool.pos = *(xVec3*)&loc;
            pool.size->assign(p->width, height);
        }

        ++p;
    }

    return end - (decay_particle*)mem;
}

void emit_decay_particles(frobridge_spike& spike, F32 dt)
{
    F32 rate = tweak::decay::emit_rate * spike.emit_rate * spike.emit_volume_scale;
    spike.emitted += rate * dt;
    S32 emit = spike.emitted;
    if (emit <= 0)
        return;

    spike.emitted -= emit;

    F32 life_min = tweak::decay::life_min;
    F32 life_range = (1.0f / 4294967296.0f) * (tweak::decay::life_max - life_min);
    F32 width_min = tweak::decay::width_min;
    F32 width_range = (1.0f / 4294967296.0f) * (tweak::decay::width_max - width_min);
    F32 intensity_min = tweak::decay::intensity_min;
    F32 intensity_range = (1.0f / 4294967296.0f) * (tweak::decay::intensity_max - intensity_min);
    F32 xzscale_max = spike.lower_scale;
    F32 xzscale_range = xzscale_max - 1.0f;
    F32 y_min = spike.scale_down;
    F32 y_range = 1.0f - y_min;
    F32 xz_min = -spike.scale_out;
    F32 xz_max = spike.scale_out;
    F32 xz_range = (1.0f / 4294967296.0f) * (xz_max - xz_min);

    F32 red_upper = tweak::decay::color_red * spike.upper_color.r + 255.0f * tweak::decay::add_color_red;
    F32 red_lower = tweak::decay::color_red * spike.lower_color.r + 255.0f * tweak::decay::add_color_red;
    if (red_upper > 255.9f)
        red_upper = 255.9f;
    if (red_lower > 255.9f)
        red_lower = 255.9f;
    F32 red_range = red_upper - red_lower;

    F32 green_upper = tweak::decay::color_green * spike.upper_color.g + 255.0f * tweak::decay::add_color_green;
    F32 green_lower = tweak::decay::color_green * spike.lower_color.g + 255.0f * tweak::decay::add_color_green;
    if (green_upper > 255.9f)
        green_upper = 255.9f;
    if (green_lower > 255.9f)
        green_lower = 255.9f;
    F32 green_range = green_upper - green_lower;

    F32 blue_upper = tweak::decay::color_blue * spike.upper_color.b + 255.0f * tweak::decay::add_color_blue;
    F32 blue_lower = tweak::decay::color_blue * spike.lower_color.b + 255.0f * tweak::decay::add_color_blue;
    if (blue_upper > 255.9f)
        blue_upper = 255.9f;
    if (blue_lower > 255.9f)
        blue_lower = 255.9f;
    F32 blue_range = blue_upper - blue_lower;

    S32 system_id = frodata->decay_system_id;
    while (emit > 0) {
        U8* mem;
        S32 have = xParticleBatchEmit(system_id, emit, &mem);
        if (!have)
            break;

        decay_particle *p = (decay_particle*)mem, *endp = p + have;
        for (; p != endp; ++p) {
            F32 life = life_min + life_range * xrand_RandomInt32();
            p->width = width_min + width_range * xrand_RandomInt32();
            p->age = 0.0f;
            p->age_rate = 1.0f / life;

            U32 r = xrand_RandomInt32();
            if (r & 0x8)
                p->width = -p->width;

            F32 yrand = (1.0f / 4294967296.0f) * r;
            F32 xzscale = 1.0f + xzscale_range * yrand;
            xVec3 offset = {
                xzscale * (xz_min + xz_range * xrand_RandomInt32()),
                y_min + y_range * yrand,
                xzscale * (xz_min + xz_range * xrand_RandomInt32())
            };
            xMat4x3ToWorld(&offset, &spike.mat, &offset);
            p->x = offset.x;
            p->z = offset.z;
            p->y0 = offset.y;
            p->y1 = offset.y - tweak::decay::start_height;
            F32 red = red_lower + red_range * yrand;
            F32 green = green_lower + green_range * yrand;
            F32 blue = blue_lower + blue_range * yrand;
            F32 intensity = intensity_min + intensity_range * xrand_RandomInt32();
            p->color.r = red * intensity + 0.5f;
            p->color.g = green * intensity + 0.5f;
            p->color.b = blue * intensity + 0.5f;
            p->color.a = 255.0f * tweak::decay::color_alpha + 0.5f;
        }

        emit -= have;
    }
}

inline void lerp(xVec3& v, const xVec3& a, const xVec3& b, F32 s)
{
    v.x = (1.0f - s) * a.x + s * b.x;
    v.y = (1.0f - s) * a.y + s * b.y;
    v.z = (1.0f - s) * a.z + s * b.z;
}

struct cb_compare_records
{
    S32 operator()(F32 time, const zFrozoneIceRecordEntry& e) const
    {
        F32 d;
        if (e.time < 0.0f) {
            xASSERT_L(1405, (&e - 1)->time >= 0.0f);
            d = time - (&e - 1)->time;
        } else {
            d = time - e.time;
        }

        if (d < 0.0f)
            return -1;
        if (d > 0.0f)
            return 1;
        return 0;
    }
};

#if DEBUG || RELEASE
void record_render(const zFrozoneIceRecordEntry* record, S32 record_size)
{
    for (S32 i = 1; i < record_size; i++) {
        const zFrozoneIceRecordEntry &e0 = record[i - 1], &e1 = record[i];
        if (e0.time < 0.0f || e1.time < 0.0f)
            continue;

        xColor color = { 0xFF, 0x00, 0x00, 0xFF };
        F32 green = 255.9f / tweak::record::color_speed * xfmod(e1.time, tweak::record::color_speed);
        color.g = green;
        xDrawSetColor(color);
        xDrawLine(&e0.loc, &e1.loc);
    }
}

void record_update(F32)
{
    if (!tweak::record::active)
        record_size = 0;

    if (tweak::record::render)
        record_render(record, record_size);
}

void record_add(const xVec3& loc)
{
    if (!globals.cmgr)
        return;

    if (record_size >= MAX_RECORDS - 1)
        return;

    F32 time = globals.cmgr->csn->Time;

    zFrozoneIceRecordEntry& entry = record[record_size];
    record_size++;
    entry.loc = loc;
    entry.time = time;

    if (record_size > 1) {
        zFrozoneIceRecordEntry& prev = record[record_size - 2];
        F32 dist = loc.Distance(prev.loc);
        F32 dt = time - prev.time;
        if (dt > EPSILON) {
            F32 vel = dist / dt;
            if (vel >= tweak::record::vel_break) {
                record[record_size] = entry;
                entry.loc = g_O3;
                entry.time = -1.0f;
                record_size++;
            }
        }
    }

    if (record_size > 2) {
        zFrozoneIceRecordEntry& prev0 = record[record_size - 3];
        zFrozoneIceRecordEntry& prev1 = record[record_size - 2];
        F32 dist0 = loc.Distance(prev0.loc);
        F32 dist1 = loc.Distance(prev1.loc);
        if (dist0 < tweak::record::dist_min && dist1 < tweak::record::dist_min) {
            prev1 = entry;
            record_size--;
        }
    }
}

class log_stream
{
public:
    virtual void write(const char* text) = 0;
};

class file_log_stream : public log_stream
{
public:
    xFile& file;

    file_log_stream(xFile& file) : file(file) {}

    virtual void write(const char* text)
    {
        iFileWrite(&file, (void*)text, strlen(text));
    }
};

void record_dump()
{
    if (record_size <= 0)
        return;

    xFile file;
    S32 flags = IFILE_WRITE | 0xC;
    flags |= IFILE_HOST_IO;

    if (iFileOpen(dump_output_file, flags, &file))
        return;

    file_log_stream os(file);
    char ts[32], xs[32], ys[32], zs[32], dds[32], dts[32], ds[32], vs[32], buffer[512];
    F32 d;

    for (S32 i = 0; i < record_size; i++) {
        const zFrozoneIceRecordEntry& e = record[i];
        if (e.time < 0.0f) {
            sprintf(buffer, "\t{ -1.0f }, // BREAK\r\n");
        } else {
            F32 dd, dt, v;
            if (i == 0 || e.time < 0.0f || record[i - 1].time < 0.0f) {
                dd = dt = d = v = 0.0f;
            } else {
                dd = e.loc.Distance(record[i - 1].loc);
                dt = e.time - record[i - 1].time;
                d += dd;
                v = dd / dt;
            }

            sprintf(ts, "%.6f", e.time);
            sprintf(xs, "%.5f", e.loc.x);
            sprintf(ys, "%.5f", e.loc.y);
            sprintf(zs, "%.5f", e.loc.z);
            sprintf(dds, "%.2f", dd);
            sprintf(dts, "%.4f", dt);
            sprintf(ds, "%.2f", d);
            sprintf(vs, "%.2f", v);
            sprintf(buffer,
                    "\t{ % 9sf, { % 9sf, % 9sf, % 9sf } }, // %04d, dd = % 5s, dt = % 7s, d = % 6s, v = % 6s\r\n",
                    ts, xs, ys, zs, i, dds, dts, ds, vs);
        }

        os.write(buffer);
    }

    iFileClose(&file);
}
#endif

} // namespace

void zFrozoneIceSceneEnter()
{
    frodata = new (eMemStaticType_0, eMemMgrTag_Player) frozone_data;
    frodata->spawn_system_id = frodata->decay_system_id = -1;

    load_assets();

    frodata->spike_curve[0].reset(sizeof(frobridge_spike_anim) / sizeof(F32), spike_appear_curve,
                                  ARRAY_LENGTH(spike_appear_curve));
    frodata->spike_curve[1].reset(sizeof(frobridge_spike_anim) / sizeof(F32), spike_disappear_curve,
                                  ARRAY_LENGTH(spike_disappear_curve));

#if DEBUG || RELEASE
    static const char* spike_anim_value_names[] = { "alpha", "glow", "scale_xz", "scale_y", "emit_rate" };
    frodata->spike_curve[0].add_tweaks("FX|Frozone Ice|spike|anim_appear|", spike_anim_value_names);
    frodata->spike_curve[1].add_tweaks("FX|Frozone Ice|spike|anim_disappear|", spike_anim_value_names);
#endif

    tweak::add_tweaks();
    frodata->config = &tweak::default_config;
}

void zFrozoneIceSceneExit()
{
}

#if DEBUG || RELEASE
DECOMP_FORCEACTIVE("spike_emit", "spike_width", "path_width", "parabola_dist_min", "parabola_dist_max",
                   "parabola_height_min", "parabola_height_max", "min_height", "rand_height");
#endif

void zFrozoneIceUpdate(F32 dt)
{
#if DEBUG || RELEASE
    record_update(dt);
#endif

    if (!frodata || !frodata->active)
        return;

    F32 cx = frodata->foot_loc.x, cy = frodata->foot_loc.y, cz = frodata->foot_loc.z;
    F32 max_dist2 = xsqr(tweak::spike::max_dist);
    F32 decay_dist2 = xsqr(tweak::spike::decay_dist);
    frobridge_spike* spike = frodata->spikes;
    frobridge_spike* end_spike = spike + frodata->spikes_size;

    while (spike != end_spike) {
        spike->age += dt;

        F32 dx = spike->mat.pos.x - cx;
        F32 dy = spike->mat.pos.y - cy;
        F32 dz = spike->mat.pos.z - cz;
        F32 dist2 = xsqr(dx) + xsqr(dy) + xsqr(dz);
        if (dist2 > max_dist2) {
            free_spike(spike);
            end_spike--;
            continue;
        }

        if (spike->animating == -1) {
            if (frodata->config->melt_type == MeltType_INSTANT ||
                (frodata->config->melt_type == MeltType_DISTANCE && dist2 >= decay_dist2)) {
                start_spike_decay(*spike);
            } else {
                spike++;
                continue;
            }
        }

        S32 was_animating = spike->animating;
        refresh_spike(*spike);

        if (spike->animating == 1)
            emit_decay_particles(*spike, dt);

        if (spike->animating == -1 && was_animating == 1) {
            free_spike(spike);
            end_spike--;
            continue;
        }

        spike++;
    }
}

void zFrozoneIceRender()
{
    if (!frodata || !frodata->active)
        return;

    zRenderState(eRenderStateFrozone);

    render_spikes();
}

void zFrozoneIceBridgeStart(bool force_gap)
{
    frodata->gap = false;
    frodata->force_gap = force_gap;
    if (frodata->active)
        return;

    frodata->active = true;
    frodata->was_active = false;
    frodata->spikes_size = 0;
    frodata->spikes_emitted = 0.0f;
    reset_parabola_height();
}

void zFrozoneIceBridgeMove(const xVec3& lead_loc, const xVec3& foot_loc, bool gap)
{
    xASSERT_L(1758, frodata->active);
    if (!frodata->was_active) {
        frodata->was_active = true;
        frodata->last_lead_loc = lead_loc;
        frodata->last_foot_loc = foot_loc;
    } else {
        frodata->last_lead_loc = frodata->lead_loc;
        frodata->last_foot_loc = frodata->foot_loc;
    }

    frodata->lead_loc = lead_loc;
    frodata->foot_loc = foot_loc;
    frodata->gap = gap || frodata->force_gap;
    frodata->force_gap = false;

    if (!frodata->gap)
        emit_spikes(frodata->last_lead_loc, frodata->lead_loc, globals.update_dt);

    frodata->last_lead_loc = frodata->lead_loc;
    frodata->last_foot_loc = frodata->foot_loc;
}

void zFrozoneIceBridgeStop()
{
    frodata->active = false;
}

bool zFrozoneIceEvalRecord(xVec3& v0, xVec3& v1, F32 t0, F32 t1, const zFrozoneIceRecordEntry* record,
                           S32 record_size)
{
    xASSERT_L(1789, t1 >= t0);
    xASSERT_L(1790, record_size > 0);
    if (record_size == 1) {
        v0 = v1 = record->loc;
        return false;
    }

    const zFrozoneIceRecordEntry* e0;
    const zFrozoneIceRecordEntry* e1;
    const zFrozoneIceRecordEntry* end = record + record_size;
    const zFrozoneIceRecordEntry* tail = end - 1;
    e0 = binary_find_partial(record, end, t0, cb_compare_records());
    e1 = binary_find_partial(record, end, t1, cb_compare_records());
    if (e0 > record)
        e0--;
    if (e1 > record)
        e1--;
    xASSERT_L(1806, e0 <= e1);
    if (e0 >= tail) {
        v0 = v1 = record[record_size - 1].loc;
        return false;
    }
    if (e1 == end)
        e1--;

    if (e0->time < 0.0f) {
        xASSERT_L(1819, e0 != record);
        e0++;
        xASSERT_L(1821, (e0 != end) && (e0->time >= 0.0f));
    }

    for (const zFrozoneIceRecordEntry* e = e0 + 1; e <= e1; e++)
        if (e->time < 0.0f) {
            e1 = e - 1;
            break;
        }

    if (e0 > e1 || e0 >= tail) {
        v0 = v1 = e0->loc;
        return false;
    }

    const zFrozoneIceRecordEntry* enext = e0 + 1;
    if (enext->time - e0->time < EPSILON || t0 <= e0->time)
        v0 = e0->loc;
    else if (t0 >= enext->time)
        v0 = enext->loc;
    else
        lerp(v0, e0->loc, enext->loc, (t0 - e0->time) / (enext->time - e0->time));

    enext = e1 + 1;
    if (enext >= end || enext->time < 0.0f || enext->time - e1->time < EPSILON || t1 <= e1->time)
        v1 = e1->loc;
    else if (t1 >= enext->time)
        v1 = enext->loc;
    else
        lerp(v1, e1->loc, enext->loc, (t1 - e1->time) / (enext->time - e1->time));

    return true;
}

void cinfx_frobridge_update(const zCutsceneMgr*, NCINEntry* fxrec, S32 killit)
{
    const cinfx_frobridge_context& context = *(const cinfx_frobridge_context*)fxrec->input.fxparm;

    if (killit) {
        if (!tweak::record::active) {
            if (!(context.flags & CINFX_FROBRIDGE_KEEP_ACTIVE))
                zFrozoneIceBridgeStop();
        }

        fxrec->flg_stat |= NCIN_FXF_DONE;
    }

    if (fxrec->flg_stat & NCIN_FXF_START) {
        PosInput* pi = &fxrec->basic;
        zFrozoneIceBridgeStart(true);
    }
}

void cinfx_frobridge_animate(const zCutsceneMgr*, NCINEntry* fxrec, RpAtomic*, RwMatrix* animMat, U32 animIndex, U32,
                             U32&)
{
    if (animIndex != fxrec->index.idx_anim)
        return;

#if DEBUG || RELEASE
    if (tweak::record::active) {
        const xMat4x3& root_mat = *(xMat4x3*)animMat;
        const xMat4x3& foot_bone_mat = *(xMat4x3*)&animMat[fxrec->index.idx_boneA];
        xMat4x3 foot_mat;
        if (fxrec->index.idx_boneA == 0)
            foot_mat = root_mat;
        else
            xMat4x3Mul(&foot_mat, &foot_bone_mat, &root_mat);

        xVec3 record_loc;
        xMat4x3ToWorld(&record_loc, &foot_mat, (xVec3*)&fxrec->basic.pos_A[1]);
        record_add(record_loc);
        return;
    }
#endif

    const cinfx_frobridge_context& context = *(const cinfx_frobridge_context*)fxrec->input.fxparm;
    const zFrozoneIceRecordEntry* record = context.record;
    F32 t0 = globals.cmgr->csn->Time;
    F32 t1 = t0 + tweak::lead_time;

    xVec3 foot_loc, lead_loc;
    bool gap = !zFrozoneIceEvalRecord(foot_loc, lead_loc, t0, t1, context.record, context.record_size);

    if (tweak::debug::render_cinepath) {
        xDrawSetColor(g_RED);
        xDrawSphere(&lead_loc, 0.5f);
        xDrawSetColor(g_GREEN);
        xDrawSphere(&foot_loc, 0.5f);
#if DEBUG || RELEASE
        record_render(context.record, context.record_size);
#endif
    }

    if (t0 == 0.0f) {
        gap = false;
        const xVec3& v = context.record->loc;
        zFrozoneIceBridgeMove(v, v, false);
    }

    zFrozoneIceBridgeMove(lead_loc, foot_loc, gap);
}

void cinfx_frobridge_render(const zCutsceneMgr*, NCINEntry*)
{
}

void cinfx_frobridge_add_tweaks(const char*, NCINEntry*)
{
}
