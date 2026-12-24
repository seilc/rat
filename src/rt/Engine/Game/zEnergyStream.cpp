#include "xCommon.h"
#include "zEnergyStream.h"

#include "xDraw.h"
#include "xFont.h"
#include "xFX.h"
#include "xSplineAsset.h"
#include "xutil.h"
#include "zFXRibbonPool.h"
#include "zGlobals.h"
#include "zPlayer.h"
#include "zScene.h"

namespace
{
    // UNUSED (code from Incredibles GC, Incredibles PS2)
    const xFXRibbon::curve_node ribbon_curve[2] = {
        { 0.0f, { 0xFF, 0xFF, 0xFF, 0xFF }, 1.0f },
        { 1.0f, { 0xFF, 0xFF, 0xFF, 0xFF }, 1.0f }
    };

    // UNUSED (code from Incredibles GC)
    xFXRibbon* initRibbon(xFXRibbon* ribbon)
    {
        if (ribbon == NULL) {
            return NULL;
        }

        static xFXRibbon::config_type cfg;
        cfg.flags = k_XFXRIBBON_TEXTURE_STRETCH | k_XFXRIBBON_VMAJOR | k_XFXRIBBON_BRIGHT;
        cfg.blend_src = rwBLENDSRCALPHA;
        cfg.blend_dst = rwBLENDINVSRCALPHA;
        cfg.life_time = HUGE;
        cfg.pivot = 0.5f;
        cfg.curve = ribbon_curve;
        cfg.curve_size = ARRAY_LENGTH(ribbon_curve);
        cfg.raster = xFXRibbon::get_raster("fx_bot_leap_energy");
        ribbon->set_config(&cfg);
        return ribbon;
    }
} // namespace

EnergyStream::config EnergyStream::default_config; // UNUSED (code from Incredibles GC, Incredibles PS2)
#if DEBUG || RELEASE
bool draw_controls; // UNUSED (reconstruction)
#endif

// UNUSED (code from Incredibles GC)
EnergyStream::EnergyStream() : zLightweight<EnergyStream, MAX_ENERGY_STREAMS>(false)
{
    target = new (eMemStaticType_0, eMemMgrTag_EnergyStream) xVec3[5];
    velocity = new (eMemStaticType_0, eMemMgrTag_EnergyStream) xVec3[5];
    velocity_v = new (eMemStaticType_0, eMemMgrTag_EnergyStream) F32[5];
    knots = new (eMemStaticType_0, eMemMgrTag_EnergyStream) F32[8];
    control = new (eMemStaticType_0, eMemMgrTag_EnergyStream) xVec3[5];
    spline = new (eMemStaticType_0, eMemMgrTag_EnergyStream) xNurbs(2, 8, control, knots);
    ribbon_size = new (eMemStaticType_0, eMemMgrTag_EnergyStream) F32[15];

    knots[0] = 0.0f;
    knots[1] = 0.0f;
    for (S32 i = 2; i < 6; i++) {
        knots[i] = (i - 2) / 3.0f;
    }
    knots[6] = 1.0f;
    knots[7] = 1.0f;
}

// UNUSED (code from Incredibles GC)
EnergyStream::EnergyStream(const xVec3* start, const xVec3* end, config* use_config)
    : zLightweight<EnergyStream, MAX_ENERGY_STREAMS>(true), cfg(use_config), time(0.0f), start(start), end(end)
{
    length = end->Distance(*start);
}

// UNUSED (code from Incredibles GC)
EnergyStream& EnergyStream::operator=(const EnergyStream& new_stream)
{
    SetUsed(new_stream.IsUsed());
    cfg = new_stream.cfg;
    length = new_stream.length;
    time = new_stream.time;
    start = new_stream.start;
    end = new_stream.end;
    direction.Sub(*end, *start);
    create_matrix();
    recalculate();
    ribbon = initRibbon(zFXRibbonPoolNew());

    ribbon_size_start = 0;
    for (S32 i = 0; i < cfg->ribbon_segments; i++) {
        F32 u = (F32)i / (cfg->ribbon_segments - 1);
        xVec3 position;
        spline->evaluate(u, position);
        ribbon_size[i] = cfg->min_width + (cfg->max_width - cfg->min_width) * xurand();
        ribbon->insert(position, g_X3, cfg->min_width, 1.0f, 0);
    }

    return *this;
}

// UNUSED (code from Incredibles GC)
void EnergyStream::Destroy()
{
    zFXRibbonPoolDelete(ribbon);
    ribbon = NULL;
}

// UNUSED (code from Incredibles GC)
void EnergyStream::Setup()
{
    default_config.speed = 10.0f;
    default_config.distance_min = 0.0f;
    default_config.distance_max = 1.0f;
    default_config.ribbon_texture_repeat = 5.0f;
    default_config.rot_change_distance = M_PI;
    default_config.ribbon_segments = 10;
    default_config.t_change = 0.2f;
    default_config.alpha = 0.999f;
    default_config.rot_change = M_PI_2;
    default_config.max_width = 0.2f;
    default_config.min_width = 0.1f;
    default_config.speed = 10.0f;
    default_config.frequency_min = 10.0f;
    default_config.frequency_max = 20.0f;
    default_config.target_velocity = 10.0f;
    default_config.velocity_blend_k = 10.0f;
    default_config.change_distance = 1.0f;

    const char* prefix = "FX|energy_stream|"; // GUESSED TEXT
    xAUTOTWEAK_BOOL_VAR(prefix, draw_controls, NULL, NULL, 0, true);
    add_tweaks("FX|", &default_config);
}

// UNUSED (code from Incredibles GC)
void EnergyStream::add_tweaks(const char* prefix, config* energy_stream)
{
    xAUTOTWEAK_VAR(prefix, energy_stream->speed, 0.0f, 1000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, energy_stream->distance_min, 0.0f, 1000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, energy_stream->distance_max, 0.0f, 1000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, energy_stream->ribbon_texture_repeat, 0.0f, 1000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, energy_stream->rot_change_distance, 0.0f, 1000.0f, &cb_tweak_convert_degrees, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, energy_stream->ribbon_segments, 0.0f, 1000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, energy_stream->t_change, 0.0f, 1000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, energy_stream->rot_change, 0.0f, 1000.0f, &cb_tweak_convert_degrees, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, energy_stream->frequency_min, 0.0f, 1000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, energy_stream->frequency_max, 0.0f, 1000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, energy_stream->alpha, 0.0f, 1.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, energy_stream->target_velocity, 0.0f, 1000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, energy_stream->velocity_blend_k, 0.0f, 1000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, energy_stream->change_distance, 0.0f, 1000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, energy_stream->max_width, 0.0f, 1000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, energy_stream->min_width, 0.0f, 1000.0f, NULL, NULL, 0, true);
}

// UNUSED (code from Incredibles GC)
void EnergyStream::create_matrix()
{
    mat.at = direction;
    mat.at.normalize();
    if (mat.at.y > mat.at.z) {
        mat.up = g_Z3;
    } else {
        mat.up = g_Y3;
    }
    mat.up.AddScale(mat.at, -mat.at.dot(mat.up));
    mat.up.normalize();
    mat.right.cross(mat.up, mat.at);
}

// UNUSED (code from Incredibles GC)
xVec3 EnergyStream::get_random_point(S32 i)
{
    F32 d = cfg->distance_min + (cfg->distance_max - cfg->distance_min) * xurand();
    F32 r = 2.0f * (M_PI * xurand());
    F32 t = cfg->t_change * (xurand() - 0.5f) + i / 4.0f;
    xVec3 rotation = { icos(r), isin(r), 0.0f };
    xMat3x3RMulVec(&rotation, &mat, &rotation);
    xVec3 point;
    point.AddCombine(*start, direction, length * t, rotation, d);
    return point;
}

// UNUSED (code from Incredibles GC)
void EnergyStream::Update(F32 dt)
{
    control[0] = *start;
    control[4] = *end;
    direction.Sub(*end, *start);
    length = direction.length();
    if (length > 0.0f) {
        direction /= length;
    }

    for (S32 i = 1; i < 4; i++) {
        xVec3 direction;
        direction.Sub(target[i], control[i]);
        F32 direction_length = direction.length();
        if (direction_length < cfg->change_distance) {
            target[i] = get_random_point(i);
        } else {
            direction /= direction_length;
            xVec3 target_velocity;
            target_velocity.Scale(direction, cfg->target_velocity);
            xCam::spring_interp(velocity[i], velocity_v[i], velocity[i], target_velocity, dt, cfg->velocity_blend_k);
        }
        control[i].AddScale(velocity[i], dt);
#if DEBUG || RELEASE
        if (draw_controls) {
            xDrawSetColor(g_YELLOW);
            xDrawSphere(&control[i], 0.1f);
        }
#endif
    }

    update_ribbon(dt);
}

// UNUSED (code from Incredibles GC)
void EnergyStream::Reset()
{
    if (ribbon != NULL) {
        ribbon->clear();
    }
}

// UNUSED (code from Incredibles GC)
void EnergyStream::recalculate()
{
    direction.Sub(*end, *start);
    length = direction.length();
    if (length > 0.0f) {
        direction /= length;
    }

    for (S32 i = 1; i < 4; i++) {
        target[i] = get_random_point(i);
        control[i] = target[i];
        velocity[i] = g_O3;
        velocity_v[i] = 0.0f;
    }
}

// UNUSED (code from Incredibles GC)
void EnergyStream::add_dpos(const xVec3& dpos)
{
    for (S32 i = 1; i < 4; i++) {
        target[i] += dpos;
        control[i] += dpos;
    }
}

// UNUSED (code from Incredibles GC)
void EnergyStream::update_ribbon(F32 dt)
{
    time -= dt;
    if (time < 0.0f) {
        time += 1.0f / cfg->speed;
        ribbon_size[ribbon_size_start] = cfg->min_width + (cfg->max_width - cfg->min_width) * xurand();
        ribbon_size_start--;
        if (ribbon_size_start < 0) {
            ribbon_size_start = cfg->ribbon_segments - 1;
        }
    }

    offset += cfg->speed * dt;
    while (offset > 1.0f) {
        offset -= 1.0f;
    }

    ribbon->texture_offset = offset;
    ribbon->texture_increment_scale = cfg->ribbon_texture_repeat;

    S32 count = 0;
    for (xFXRibbon::joint_iterator i = ribbon->begin(); i != ribbon->end(); ++i, count++) {
        if (ribbon->size() > 1) {
            F32 u = (F32)count / ribbon->size();
            spline->evaluate(u, i->loc);
            i->norm = globals.cam->mat.right;
            S32 s = (count + ribbon_size_start) % cfg->ribbon_segments;
            i->scale = ribbon_size[s];
            i->alpha = cfg->alpha;
        }
    }
}

// UNUSED (code from Incredibles GC)
void EnergyStream::remove()
{
    ribbon->clear();
    zFXRibbonPoolDelete(ribbon);
    ribbon = NULL;
    SetUsed(false);
}
