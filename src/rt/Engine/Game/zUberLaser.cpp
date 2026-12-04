#include "xCommon.h"
#include "zUberLaser.h"

#include "xCollide.h"
#include "xDebugTweak.h"
#include "xFont.h"
#include "xFXHighDynamicRange.h"
#include "xIM.h"
#include "xMath.h"
#include "xModel.h"
#include "xModelBucket.h"
#include "xRenderBuffer.h"
#include "xRenderState.h"
#include "xstransvc.h"
#include "xString.h"
#include "zBase.h"
#include "zBomb.h"
#include "zCombat.h"
#include "zEvent.h"
#include "zGlobals.h"
#include "zPlayer.h"
#include "zRenderState.h"
#include "zScene.h"
#include "zUberLaserAsset.h"

#include "decomp.h"

#include <stdio.h>

void zUberLaser::load(xBase& data, xDynAsset& asset, size_t asset_size)
{
    xDynAssetValidate_L(41, asset, asset_size, zUberLaserAsset, "effect:uber_laser");

    zUberLaser& ulaser = (zUberLaser&)data;
    zUberLaserAsset& uasset = (zUberLaserAsset&)asset;
    xASSERT_FMT_L(44, uasset.marker_start_id != 0, "Source marker for Uber Laser not specified");
    xASSERT_FMT_L(45, uasset.marker_end_id != 0, "Target marker for Uber Laser not specified");

    U32 size;
    ulaser.start = (xVec3*)xSTFindAsset(uasset.marker_start_id, &size);
    ulaser.end = (xVec3*)xSTFindAsset(uasset.marker_end_id, &size);
    ulaser.time = uasset.time;

    xBaseInit(&ulaser, &asset);
    ulaser.baseType = eBaseTypeUberLaser;
    ulaser.eventFunc = handle_event;
}

void zUberLaser::handle_event(xBase*, xBase* to, U32 event, const F32*, xBase* widget_param, U32)
{
    zUberLaser* ulaser = (zUberLaser*)to;

    switch (event) {
    case eEventOn:
    {
        z::uber_laser new_ulaser((xEnt*)widget_param, *ulaser->start, *ulaser->end, ulaser->time, &z::uber_laser::default_config);
        ulaser->id = z::uber_laser::Add(new_ulaser);
        break;
    }
    case eEventOff:
        z::uber_laser* laser = z::uber_laser::Get(ulaser->id);
        if (laser) {
            if (laser->get_state() != z::EXPLODE && laser->get_state() != z::FADE) {
                laser->stop_firing();
            }
        }
        break;
    }
}

namespace {

inline F32 distance(const xVec3& P, const xVec3& A, const xVec3& B)
{
    xVec3 D;
    D.Sub(B, A);

    F32 D_length = D.length();
    if (D_length < 0.001f) {
        return 0.0f;
    }

    D /= D_length;

    xVec3 PD;
    PD.Sub(P, A);

    F32 dot = D.dot(PD);
    if (dot < 0.0f) {
        return P.Distance(A);
    }

    if (dot > D_length) {
        return P.Distance(B);
    }

    PD.AddScale(D, -dot);

    return PD.length();
}

} // namespace

namespace z {

uber_laser::config uber_laser::default_config = {
    10.0f, 1.0f, 1.5f, 40, 70.0f, -7.0f,
    { 0.12f, 0.5f, 0.12f },
    0.5f, 0.25f, -1.0f, 15.0f, -1.0f, 5.0f, 7.0f, 1.0f, 0.46f, 0.46f, -1.0f,
    1.2f, 0.3f, 20.0f, 0.0f, 0.0f, 4.0f, 100.0f, 2.5f, 0.2f, 45.0f, 1.0f, 40.0f, 1.0f, 1.35f, 100.0f,
    25, 25, 25,
    { 180, 180, 255, 255 },
    {
        0, 0, 0, 255, 255, 255,
        1.0f, -6.0f, 3.0f, 0.002f, 3.0f, 3.0f, 0.3f, 0.0f, 3.7f, 0.0f, 0.0f,
        { 0.2f, 0.1f, 8.0f, 4.0f, 1.5f, 200.0f, 5.0f, 5.0f, 1.0f, 0.0f, 0.0f },
        { 0.5f, 0.2f, 110.0f, 5.0f, 3.0f }
    },
    {
        0, 0, 0, 255, 255, 255,
        1.0f, -6.0f, 0.0f, 0.0f, 0.7f, 0.1f, 0.3f, 0.0f, 0.0f, 0.0f, 0.0f,
        { 0.4f, 0.15f, 65.0f, 0.0f, 1.5f, 200.0f, -100.0f, 100.0f, 15.0f, 80.0f, 0.0f },
        { 0.5f, 0.2f, 1.0f, 5.0f, 3.0f }
    }
};

S32 uber_laser::ring_explosion;
xSndGroupHandle uber_laser::shoot_charge;
xSndGroupHandle uber_laser::shoot;
xSndGroupHandle uber_laser::shoot_end;
xSndGroupHandle uber_laser::explode;
RwRaster* uber_laser::beam_raster;
RwIm3DVertex* uber_laser::vert;

#if DEBUG || RELEASE
void uber_laser::add_tweaks(config* cfg, const char* prefix)
{
    xAUTOTWEAK(prefix, "beam|cylinder|scale", &cfg->scale, 0, 0, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "beam|card|thickness", &cfg->thickness, 0.0f, 10.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "beam|width", &cfg->width_start, 0.0f, 1000.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "beam|switch_to_cylinder_distance", &cfg->switch_to_cylinder_distance, 0.0f, 1000.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "beam|switch_to_card_distance", &cfg->switch_to_card_distance, 0.0f, 1000.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "color", &cfg->color, 0, 0, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "explosion|size", &cfg->explosion_size_multiplier, 0.0f, 1000.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "explosion|orb_size", &cfg->orb_size_multiplier, 0.0f, 1000.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "explosion|orb_y_offset", &cfg->orb_y_offset, -10000.0f, 1000.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "explosion|time", &cfg->explode_time, -10000.0f, 1000.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "explosion|grow", &cfg->explode_grow, -10000.0f, 1000.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "explosion|damage_sphere_multiplier", &cfg->damage_sphere_multiplier, -10000.0f, 1000.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "explosion|accel", &cfg->explode_accel, -10000.0f, 1000.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "charge|time", &cfg->charge_time, -10000.0f, 1000.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "charge|emit_time", &cfg->charge_emit_time, -10000.0f, 1000.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "explosion|alpha_delta", &cfg->explode_alpha_delta, -10000.0f, 1000.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "explosion|min_alpha", &cfg->min_alpha, -10000.0f, 1000.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "fire|alpha_delta", &cfg->fire_alpha_delta, -10000.0f, 1000.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "fire|time", &cfg->fire_time, -10000.0f, 1000.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "target|grow", &cfg->target_grow, -10000.0f, 1000.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "target|time_grow", &cfg->target_time_grow, -10000.0f, 1000.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "target|max_size", &cfg->target_max_size, -10000.0f, 1000.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "target|time", &cfg->target_time, -10000.0f, 1000.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "fire|grow", &cfg->fire_grow, -10000.0f, 1000.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "fire|slow", &cfg->fire_slow, -10000.0f, 1000.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "fade|time", &cfg->fade_time, 0.0f, 1000.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "fire|rot_slow", &cfg->rot_slow, -10000.0f, 1000.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "explosion|ring|start_velocity", &cfg->start_ring_velocity, -10000.0f, 1000.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "explosion|ring|velocity_delta", &cfg->ring_accel, -10000.0f, 1000.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "explosion|max_size", &cfg->explode_grow_max_size, -10000.0f, 1000.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "explosion|ring|speed_min", &cfg->ring_speed_min, -10000.0f, 1000.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "explosion|ring|offset", &cfg->ring_offset, -10000.0f, 1000.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "explosion|ring|use_num_trails", &cfg->use_num_trails, 0, MAX_UBER_LASER_TRAILS, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "explosion|explode damage", &cfg->explode_damage, 0, 100000, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "target|target damage", &cfg->target_damage, 0, 100000, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "target|beam damage", &cfg->beam_damage, 0, 100000, NULL, NULL, 0, false);

    char temp[128];
    sprintf(temp, "%scharge|", prefix);
    energy_system::add_tweaks(temp, &cfg->charge_config);
    sprintf(temp, "%sfire|", prefix);
    energy_system::add_tweaks(temp, &cfg->fire_config);
}
#endif

void uber_laser::Setup()
{
    const char* prefix = "FX|uber_laser|";

    energy_system::scene_setup();
#if DEBUG || RELEASE
    add_tweaks(&default_config, prefix);
#endif
    ring_explosion = zExplosion::find_type(xStrHash("Ring Explosion"));

    shoot_charge = xSndMgrGetSoundGroup("BFL_FIRE_START");
    shoot = xSndMgrGetSoundGroup("BFL_FIRE_LOOP");
    shoot_end = xSndMgrGetSoundGroup("BFL_FIRE_END");
    explode = xSndMgrGetSoundGroup("BFL_EXPLOSION");

    void* mem;
    DECOMP_FORCEREGISTER(mem);
    vert = (RwIm3DVertex*)gRenderBuffer.m_vertex;

    U32 LASER_TEXTURE_ID = xStrHash("uber_laser");

    RwTexture* beam_texture = (RwTexture*)xSTFindAsset(LASER_TEXTURE_ID);
    if (!beam_texture) {
        iprintf("no uber laser texture found, assuming no use of the uber laser system\n");
        beam_raster = NULL;
        return;
    }

    beam_raster = RwTextureGetRaster(beam_texture);
    xASSERT_FMT_L(326, (beam_raster != 0), "Can't get uber laser raster.");
}

void uber_laser::Destroy()
{
    if (model) {
        xModelInstanceFree_L(model, true, 331);
    }
    if (state == FADE) {
        stop_ring();
    }
    charge.end();
    fire.end();
}

uber_laser::uber_laser() : zLightweight<uber_laser, MAX_UBER_LASERS>(false), cfg(NULL)
{
    U32 ball_model_id = xStrHash("orb_white");
    U32 size;
    RpAtomic* imodel = (RpAtomic*)xSTFindAsset(ball_model_id, &size);
    if (!imodel) {
        orb_model_outer = NULL;
        orb_model_inner = NULL;
        model = NULL;
        return;
    }
    orb_model_inner = xModelInstanceAlloc(imodel, NULL, 0);
    xModelInstanceSetID_L(354, orb_model_inner, ball_model_id);
    orb_model_inner->Pipe.Flags |= eBRIGHT;
    orb_model_outer = xModelInstanceAlloc(imodel, NULL, 0);
    xModelInstanceSetID_L(357, orb_model_outer, ball_model_id);

    U32 beam_model_id = xStrHash("fx_bfl_cylinder");
    imodel = (RpAtomic*)xSTFindAsset(beam_model_id, &size);
    if (!imodel) {
        model = NULL;
        return;
    }

    model = xModelInstanceAlloc(imodel, NULL, 0);
    xModelInstanceSetID_L(367, model, beam_model_id);
}

// UNUSED: needed to match (code from Incredibles GC)
void uber_laser::orient(const xVec3& start_pos, const xVec3& end_pos)
{
    start = start_pos;
    end = end_pos;
    direction.Sub(end, start);
    length = direction.length();
    if (length < 0.01f) {
        xFAIL_MSG("Uber laser start and end are at the same spot.");
        direction = g_Z3;
    } else {
        direction /= length;
    }
}

uber_laser::uber_laser(xEnt* owner, const xVec3& start, const xVec3& end, F32, xTWEAKABLE config* cfg)
    : zLightweight<uber_laser, MAX_UBER_LASERS>(true), cfg(cfg), start(start), end(end), time(0.0f),
      explosion_grow(cfg->explode_grow), owner(owner)
{
    direction.Sub(end, start);
    xASSERT_L(396, cfg);
    alpha = 0.0f;
    length = direction.length();

    width = cfg->width_start;
    explosion_alpha = 0.999f;
    state = CHARGE_START;

    if (length < 0.01f) {
        xFAIL_MSG_L(405, "Uber laser start and end are at the same spot.");
        direction = g_Z3;
    } else {
        direction /= length;
    }

    F32 distance_to_laser = distance(globals.cam->mat.pos, start, end);
    laser_render_type = CARD;
    if (distance_to_laser < cfg->switch_to_cylinder_distance) {
        laser_render_type = CYLINDER;
    }

    charge.setup(&cfg->charge_config, false);
    fire.setup(&cfg->fire_config, false);
}

void uber_laser::start_ring()
{
    static S32 trail_type = zExplosion::find_type(xStrHash("Ring Trail"));

    ring_size = 0.0f;
    ring_delta = cfg->start_ring_velocity;
    xVec3 ring_start = end;
    ring_start.y += cfg->ring_offset;

    for (S32 i = 0; i < cfg->use_num_trails; i++) {
        trail[i].start(trail_type, ring_start);
    }
}

void uber_laser::stop_ring()
{
    for (S32 i = 0; i < cfg->use_num_trails; i++) {
        if (trail[i].type != -1) {
            trail[i].stop();
        }
    }
}

void uber_laser::update_ring(F32 dt)
{
    if (ring_delta < cfg->ring_speed_min) {
        return;
    }

    ring_size += ring_delta * dt;
    ring_delta = MAX(0.0f, ring_delta + dt * (cfg->ring_accel * ring_delta));

    xVec3 ring_start = end;
    ring_start.y += cfg->ring_offset;

    F32 angle_delta = 2.0f * M_PI / cfg->use_num_trails;
    F32 intensity = CLAMP(ring_delta / cfg->ring_fade_speed, 0.0f, 1.0f);
    F32 angle = 0.0f;
    for (S32 i = 0; i < cfg->use_num_trails; i++) {
        xVec3 direction = { icos(angle), 0.0f, isin(angle) }, trail_position;
        trail_position.AddScale(ring_start, direction, ring_size);
        trail[i].update(trail_position, dt, intensity);
        angle += angle_delta;
    }
}

void uber_laser::Update(F32 dt)
{
    if (!model || !orb_model_inner || !beam_raster) {
        xFAIL_MSG_L(471, "Attempt to use uber laser without all the assets");
        SetUsed(false);
    }

    time -= dt;

    xMat3x3 mat;
    xMat3x3LookAt(&mat, &g_O3, &direction);

    bool damage = false;
    switch (state) {
    case CHARGE_EMIT:
        charge.emit(start, mat, dt, NULL);
        break;
    case FIRE:
        width += cfg->fire_grow * dt;
    case TARGET:
        fire.emit(start, mat, dt, &end);
        if (time < cfg->target_time_grow) {
            explosion_size = CLAMP(explosion_size + cfg->target_grow * dt, 0.0f, cfg->target_max_size);
        }
        alpha = 0.6f; damage = true;
        break;
    case FADE:
        update_ring(dt);
        explosion_alpha = CLAMP(explosion_alpha + cfg->explode_alpha_delta * dt, 0.0f, 0.999f);
        fire.set_master_alpha(explosion_alpha);
    case EXPLODE:
        if (explosion_alpha >= cfg->min_alpha) {
            damage = true;
        }
        explosion_size = CLAMP(explosion_size + explosion_grow * dt, 0.0f, cfg->explode_grow_max_size);
        explosion_grow += cfg->explode_accel * dt;
        fire.set_master_size(cfg->explosion_size_multiplier * explosion_size);
        break;
    }

    if (damage) {
        sphere_damage(
            owner, end, cfg->explosion_size_multiplier * (explosion_size * cfg->damage_sphere_multiplier),
            cfg->target_damage, 20.0f, 10.0f, zHS_EXPLOSION, zHT_GENERAL);
    }

    if (state_change(time)) {
        switch (state) {
        case CHARGE_START:
            state = CHARGE_EMIT;
            time = cfg->charge_emit_time;
            charge.start();
            shoot_sound_charge = xSndMgrPlay(shoot_charge, 0, &end);
            break;
        case CHARGE_EMIT:
            state = CHARGE;
            time = cfg->charge_time;
            charge.end();
            break;
        case CHARGE:
            state = TARGET;
            time = cfg->target_time;
            shoot_sound = xSndMgrPlay(shoot, 0, &end);
            charge.hide();
            fire_config = cfg->fire_config;
            fire.set_config(&fire_config);
            fire.start();
            break;
        case TARGET:
            state = FIRE;
            time = cfg->fire_time;
            break;
        case FIRE:
            state = EXPLODE;
            time = cfg->explode_time;
            xSndMgrStop(shoot_sound);
            shoot_sound_end = xSndMgrPlay(shoot_end, 0, &end);
            fire.end();
            fire_config.points.speed_slow = cfg->fire_slow;
            fire_config.points.min_speed = 0.0f;
            fire_config.points.rot_slow = cfg->rot_slow;
            fire_config.alpha_delta = cfg->fire_alpha_delta;
            break;
        case EXPLODE:
            state = FADE;
            time = cfg->fade_time;
            explode_sound = xSndMgrPlay(explode, 0, &end);
            start_ring();
            break;
        case FADE:
            fire.hide();
            stop_ring();
            SetUsed(false);
            break;
        }
    }

    xVec3 B;
    B.AddScale(start, direction, length);
    F32 distance_to_laser = distance(globals.cam->mat.pos, start, B);
    if (laser_render_type == CARD) {
        if (distance_to_laser < cfg->switch_to_cylinder_distance) {
            laser_render_type = CYLINDER;
        }
    }

    if (laser_render_type == CYLINDER) {
        if (distance_to_laser > cfg->switch_to_card_distance) {
            laser_render_type = CARD;
        }
    }

    if (time < 0.0f) {
        SetUsed(false);
        fire.hide();
        charge.hide();
    }

    if (state == TARGET) {
        xRay3 ray;
        xCollis collision_record;

        ray.origin = start;
        ray.dir = direction;
        ray.min_t = 0.0f;
        ray.max_t = length;
        ray.flags = XRAY3_USE_MIN | XRAY3_USE_MAX;

        collision_record.flags = 0;
        collision_record.dist = HUGE;
        collision_record.optr = NULL;
        collision_record.mptr = NULL;

        for (S32 i = 0; i < CURPLAYERS.size(); i++) {
            const xSphere* player_spheres[zPlayer::MAX_EXTRA_SPHERES];
            S32 num_spheres = CURPLAYERS[i]->GetCollisionSpheres(player_spheres);
            for (S32 j = 0; j < num_spheres; j++) {
                xBound bound;
                bound.type = k_XBOUNDTYPE_SPHERE;
                bound.sph = *player_spheres[j];
                xRayHitsBound(&ray, &bound, &collision_record);
            }

            if (collision_record.flags & k_HIT_IT) {
                zCombatDamageInfo info;
                info.from = owner;
                info.damage = cfg->beam_damage;
                info.hitLocation.AddScale(ray.origin, ray.dir, collision_record.dist);
                info.source = zHS_LASER;
                info.target = zHT_GENERAL;

                xVec3 knockback;
                knockback.Sub(CURPLAYERS[i]->frame->mat.pos, start);
                knockback.AddScale(direction, -direction.dot(knockback));
                knockback.safe_normalize(g_X3);
                info.knockback = knockback;

                zCombatDamage(CURPLAYERS[i], info);
            }
        }
    }
}

uber_laser& uber_laser::operator=(const uber_laser& ulaser)
{
    SetUsed(ulaser.IsUsed());

    explosion_alpha = ulaser.explosion_alpha;
    explosion_grow = ulaser.explosion_grow;
    state = ulaser.state;
    length = ulaser.length;
    start = ulaser.start;
    end = ulaser.end;
    direction = ulaser.direction;
    time = ulaser.time;
    laser_render_type = ulaser.laser_render_type;
    explosion_size = 0.0f;
    width = ulaser.width;
    alpha = ulaser.alpha;
    owner = ulaser.owner;
    cfg = ulaser.cfg;
    memcpy(&charge, &ulaser.charge, sizeof(energy_system));
    memcpy(&fire, &ulaser.fire, sizeof(energy_system));

    return *this;
}

void uber_laser::Render() const
{
    if ((state == FIRE || state == TARGET) && laser_render_type == CYLINDER) {
        xMat4x3& mat = *(xMat4x3*)model->Mat;

        xMat3x3LookAt(&mat, &g_O3, &direction);

        xMat3x3 rot;
        xMat3x3Rot(&rot, &g_X3, M_PI_2);
        xMat3x3Mul(&mat, &rot, &mat);

        xVec3 s = cfg->scale;
        s.y *= length;
        s.x *= width;
        s.z *= width;

        xMat3x3 scale_mat;
        xMat3x3Scale(&scale_mat, &s);

        xMat3x3Mul(&mat, &scale_mat, &mat);

        mat.pos.AddScale(start, direction, 0.5f * length);

        model->Alpha = alpha;
        model->RedMultiplier = cfg->color.r / 255.0f;
        model->GreenMultiplier = cfg->color.g / 255.0f;
        model->BlueMultiplier = cfg->color.b / 255.0f;

        xModelBucket_Add(model, false);
    }

    if (state == TARGET || state == FIRE || state == EXPLODE || state == FADE) {
        xMat4x3& mat = *(xMat4x3*)orb_model_inner->Mat;
        mat = g_I3;
        mat.pos = end;

        F32 orb_scale = explosion_size * (cfg->orb_size_multiplier * cfg->explosion_size_multiplier);
        mat.pos.y += cfg->orb_y_offset * orb_scale;

        xVec3 size = { orb_scale, orb_scale, orb_scale };
        xMat3x3 scale;
        xMat3x3Scale(&scale, &size);

        xMat3x3Mul(&mat, &mat, &scale);

        if (explosion_alpha >= cfg->min_alpha) {
            xMat4x3Copy((xMat4x3*)orb_model_outer->Mat, (xMat4x3*)orb_model_inner->Mat);

            size.assign(0.9f);

            xMat3x3 scale;
            xMat3x3Scale(&scale, &size);

            xMat3x3Mul(&mat, &mat, &scale);

            orb_model_inner->Alpha = explosion_alpha;
            xModelBucket_Add(orb_model_inner, false);

            orb_model_outer->RedMultiplier = cfg->color.r / 255.0f;
            orb_model_outer->GreenMultiplier = cfg->color.g / 255.0f;
            orb_model_outer->BlueMultiplier = cfg->color.b / 255.0f;
            orb_model_outer->Alpha = 0.5f;
            xModelBucket_Add(orb_model_outer, false);
        }
    }
}

static S32 laser_count;

void uber_laser::PostRenderStart()
{
    laser_count = 0;
    zRenderState(eRenderStateUberLaser);
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, (void*)beam_raster);

    xFXHighDynamicRangeBrighten(true);

    xASSERT_L(733, vert != 0);
}

inline void set_vert(RwIm3DVertex& vert, const xVec3& loc, F32 u, F32 v, const xColor& color)
{
    RwIm3DVertexSetPos(&vert, loc.x, loc.y, loc.z);
    RwIm3DVertexSetU(&vert, u);
    RwIm3DVertexSetV(&vert, v);
    RwIm3DVertexSetRGBA(&vert, color.r, color.g, color.b, color.a);
}

void uber_laser::PostRender2d() const
{
    if ((state == FIRE || state == TARGET) && laser_render_type == CARD) {
        xASSERT_FMT_L(748, (0 != beam_raster), "Attempt to add_laser to uber laser system when laser system is disabled!");

        xVec3 end_loc;
        end_loc.AddScale(start, direction, length);
        const xMat4x3& cam_mat = globals.cam->mat;
        const xVec3& dir = direction;
        xVec3 right;
        right.cross(dir, cam_mat.at);
        F32 right_mag2 = right.length2();

        if (right_mag2 < 0.01f)
            right.assign(1.0f, 0.0f, 0.0f);
        else
            right *= 1.0f / xsqrt(right_mag2);

        xVec3 half_right;
        half_right.Scale(right, 0.5f * cfg->thickness * width);

        xVec3 vertPos;
        vertPos.Sub(start, half_right);
        set_vert(vert[laser_count * 6], vertPos, 0.001f, 0.001f, cfg->color);
        vertPos.Sub(end_loc, half_right);
        set_vert(vert[laser_count * 6 + 1], vertPos, 0.001f, 0.999f, cfg->color);
        vertPos.Add(start, half_right);
        set_vert(vert[laser_count * 6 + 2], vertPos, 0.999f, 0.001f, cfg->color);

        vert[laser_count * 6 + 3] = vert[laser_count * 6 + 2];
        vert[laser_count * 6 + 4] = vert[laser_count * 6 + 1];

        vertPos.Add(end_loc, half_right);
        set_vert(vert[laser_count * 6 + 5], vertPos, 0.999f, 0.999f, cfg->color);

        laser_count++;
    }
}

void uber_laser::PostRenderEnd()
{
    if (laser_count > 0) {
        size_t size = laser_count * 6;
        xIMRenderLegacy(vert, size, NULL, rwPRIMTYPETRILIST);
    }

    xFXHighDynamicRangeBrighten(false);
}

} // namespace z
