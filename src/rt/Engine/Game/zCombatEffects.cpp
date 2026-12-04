#include "xCommon.h"
#include "zCombatEffects.h"

#include "containers.h"
#include "xDebugTweak.h"
#include "xDecal.h"
#include "xEntMotion.h"
#include "xFX.h"
#include "xGlobals.h"
#include "xHud.h"
#include "xMath.h"
#include "xParticleBatch.h"
#include "xPtankPool.h"
#include "xRand.h"
#include "xScrFx.h"
#include "xSpacePartitionTree.h"
#include "xstransvc.h"
#include "xSurface.h"
#include "zAnimCache.h"
#include "zAutoTweak.h"
#include "zBase.h"
#include "zCombatAttack.h"
#include "zCommonPlayer.h"
#include "zFXRibbonPool.h"
#include "zGlobals.h"
#include "zNPCCommon.h"
#include "zPlayer.h"
#include "zScene.h"
#include "zSurface.h"
#include "zSurfAsset.h"

#include <stdio.h>
#include <string.h>

#define MAX_DECAL_EMITTERS 1
#define MAX_PAR_EMITTERS 3
#define MAX_SLAM_LAND_RIBBONS 3

namespace {

struct decal_data
{
    F32 size;
    U8 emitter;
    U8 first;
    U8 last;
    U8 pad;
};

struct proj_decal_data
{
    U8 type;
    U8 pad1;
    U8 pad2;
    U8 pad3;
};

struct par_data
{
    U8 emitter;
    U8 pad1;
    U8 pad2;
    U8 pad3;
};

struct hit_effect_data
{
    decal_data decal_splash;
    proj_decal_data decal_mark;
    par_data par_splash;
};

hit_effect_data hit_effects[3][zAHE_COUNT] = {
    {
        { { 0.0f, 1, 0, 0 }, { 3 }, { 3 } },
        { { 0.3f, 0, 0, 255 }, { 0 }, { 0 } },
        { { 0.5f, 0, 0, 255 }, { 1 }, { 0 } },
        { { 0.65f, 0, 0, 255 }, { 2 }, { 0 } },
        { { 0.5f, 0, 0, 255 }, { 0 }, { 0 } },
        { { 1.0f, 0, 0, 255 }, { 1 }, { 0 } },
        { { 2.0f, 0, 0, 255 }, { 2 }, { 0 } },
        { { 0.5f, 0, 0, 255 }, { 0 }, { 3 } },
        { { 1.0f, 0, 0, 255 }, { 1 }, { 3 } },
        { { 2.0f, 0, 0, 255 }, { 2 }, { 3 } },
    },
    {
        { { 0.0f, 1, 0, 0 }, { 3 }, { 3 } },
        { { 0.3f, 0, 0, 255 }, { 0 }, { 1 } },
        { { 0.5f, 0, 0, 255 }, { 1 }, { 1 } },
        { { 0.65f, 0, 0, 255 }, { 2 }, { 1 } },
        { { 0.5f, 0, 0, 255 }, { 0 }, { 1 } },
        { { 1.0f, 0, 0, 255 }, { 1 }, { 1 } },
        { { 2.0f, 0, 0, 255 }, { 2 }, { 1 } },
        { { 0.5f, 0, 0, 255 }, { 0 }, { 3 } },
        { { 1.0f, 0, 0, 255 }, { 1 }, { 3 } },
        { { 2.0f, 0, 0, 255 }, { 2 }, { 3 } },
    },
    {
        { { 0.0f, 1, 0, 0 }, { 3 }, { 3 } },
        { { 0.3f, 0, 0, 255 }, { 0 }, { 2 } },
        { { 0.5f, 0, 0, 255 }, { 1 }, { 2 } },
        { { 0.65f, 0, 0, 255 }, { 2 }, { 2 } },
        { { 0.5f, 0, 0, 255 }, { 0 }, { 2 } },
        { { 1.0f, 0, 0, 255 }, { 1 }, { 2 } },
        { { 2.0f, 0, 0, 255 }, { 2 }, { 2 } },
        { { 0.5f, 0, 0, 255 }, { 0 }, { 3 } },
        { { 1.0f, 0, 0, 255 }, { 1 }, { 3 } },
        { { 2.0f, 0, 0, 255 }, { 2 }, { 3 } },
    },
};

const xDecalEmitter::curve_node splash_curve[3] = {
    { 0.0f, { 255, 255, 255, 128 }, 0.1f },
    { 0.5f, { 255, 255, 255, 128 }, 5.0f },
    { 1.0f, { 255, 255, 255, 0 }, 10.0f },
};

xDecalEmitter::config decal_config[MAX_DECAL_EMITTERS] = {
    {
        xDecalEmitter::FLAG_NOZTEST | xDecalEmitter::FLAG_ORIENT_CAMERA,
        0.15f,
        rwBLENDSRCALPHA,
        rwBLENDONE,
        { { { 0.0f, 0.0f }, { 1.0f, 1.0f } }, 1, 1, xDecalEmitter::TM_RANDOM },
    },
};

struct decal_emitter_data
{
    const char* debug_name;
    S32 max_size;
    const char* texture;
    const xDecalEmitter::curve_node* curve;
    size_t curve_size;
    xDecalEmitter emitter;
};

decal_emitter_data decal_emitters[MAX_DECAL_EMITTERS] = {
    { "Attack Splash", 32, "Hit_Flash", splash_curve, ARRAY_LENGTH(splash_curve) },
};

xTWEAKABLE F32 rock_alpha = 1.0f;
xTWEAKABLE F32 rock_size = 0.18f;
xTWEAKABLE F32 rock_velocity = 2.0f;
xTWEAKABLE F32 rock_random_velocity = 4.0f;
xTWEAKABLE F32 rock_lifetime = 1.6f;
xTWEAKABLE F32 rock_emit_rate = 100.0f;
xTWEAKABLE F32 rock_min_y_vel = 1.5f;
xTWEAKABLE F32 rock_gravity = 20.0f;
xTWEAKABLE F32 rock_color = 1.0f;
xTWEAKABLE F32 rock_bounce_factor = 0.5f;
xTWEAKABLE F32 rock_system_emit_time = 0.1f;

class RockParticleSystem : public zCombatEffects::ParticleSystem
{
    struct RockParticle
    {
        xVec3 pos;
        F32 size;
        xVec3 vel;
        F32 rot;
        F32 a;
        F32 c;
        F32 life;
        F32 pad;
    };

    S32 system_id;
    F32 emit_remaining;
    F32 bounce_y;
    RwTexture* texture;
    xParticleBatchSystem batch_system;

    virtual const char* tweak_name() { return "rocks"; }

    virtual void setup()
    {
        texture = (RwTexture*)xSTFindAsset(xStrHash("combat_hit_rocks"), NULL);

        if (!texture) {
            return;
        }

        batch_system.context = this;
        batch_system.update = update;
        batch_system.order_group = 'HOBO';
        batch_system.order_index = 10;
        batch_system.pool_type = PGT_POS_COLOR_SIZE_ROT;
        batch_system.rs.src_blend = rwBLENDSRCALPHA;
        batch_system.rs.dst_blend = rwBLENDINVSRCALPHA;
        batch_system.rs.flags = 0;
        batch_system.rs.texture = texture;
        batch_system.stride = sizeof(RockParticle);
        system_id = xPARTICLEBATCHADDSYSTEM_NAMED(batch_system, "CombatEffects:Rock");
    }

    virtual void reset(const xVec3& loc, const xVec3& dir)
    {
        if (!texture) {
            return;
        }

        ParticleSystem::reset(loc, dir);
        emit_remaining = 0.0f;
        time = rock_system_emit_time;

        if (CURPLAYERS[0]->IsFloorColliding())
            bounce_y = CURPLAYERS[0]->GetFloorPosition()->y;
        else
            bounce_y = -HUGE;
    }

    virtual void add_tweaks(const char* prefix)
    {
        xAUTOTWEAK_VAR(prefix, rock_alpha, 0.0f, 1.0f, NULL, NULL, 0, true);
        xAUTOTWEAK_VAR(prefix, rock_bounce_factor, 0.0f, 1.0f, NULL, NULL, 0, true);
        xAUTOTWEAK_VAR(prefix, rock_size, 0.0f, 1000.0f, NULL, NULL, 0, true);
        xAUTOTWEAK_VAR(prefix, rock_velocity, 0.0f, 1000.0f, NULL, NULL, 0, true);
        xAUTOTWEAK_VAR(prefix, rock_gravity, 0.0f, 1000.0f, NULL, NULL, 0, true);
        xAUTOTWEAK_VAR(prefix, rock_min_y_vel, 0.0f, 1000.0f, NULL, NULL, 0, true);
        xAUTOTWEAK_VAR(prefix, rock_random_velocity, 0.0f, 1000.0f, NULL, NULL, 0, true);
        xAUTOTWEAK_VAR(prefix, rock_lifetime, 0.0f, 1000.0f, NULL, NULL, 0, true);
        xAUTOTWEAK_VAR(prefix, rock_emit_rate, 0.0f, 1000.0f, NULL, NULL, 0, true);
        xAUTOTWEAK_VAR(prefix, rock_color, 0.0f, 1.0f, NULL, NULL, 0, true);
        xAUTOTWEAK_VAR(prefix, rock_system_emit_time, 0.0f, 1000.0f, NULL, NULL, 0, true);
    }

    virtual void emit(F32 dt)
    {
        if (!texture) {
            return;
        }

        F32 time_passed = (1.0f - emit_remaining) / rock_emit_rate;
        emit_remaining = emit_remaining + rock_emit_rate * dt;

        S32 emit = emit_remaining;

        while (emit > 0) {
            RockParticle* p;
            S32 count = xParticleBatchEmit(system_id, emit, (U8**)&p);

            if (count == 0) {
                emit_remaining = 0.0f;
                break;
            }

            RockParticle* end = p + count;

            while (p != end) {
                if (p == end) {
                    break;
                }

                p->a = rock_alpha;
                p->c = rock_color;
                p->size = rock_size * xurand();
                p->vel.x = rock_random_velocity * (xurand() - 0.5f);
                p->vel.y = rock_random_velocity * (xurand() - 0.5f);
                p->vel.z = rock_random_velocity * (xurand() - 0.5f);
                p->vel.AddScale(dir, rock_velocity);

                p->vel.y = MAX(rock_min_y_vel, p->vel.y);

                p->rot = M_PI * xurand();
                p->life = rock_lifetime - time_passed;

                p->pos = loc;
                p->pos.AddScale(p->pos, p->vel, time_passed);
                p->pos.y -= 0.5f * rock_gravity * time_passed * time_passed;

                time_passed += 1.0f / rock_emit_rate;
                p++;
            }

            emit_remaining -= count;
            emit -= count;
        }
    }

    static S32 update(U8* mem, S32 count, ptank_pool& pool_, F32 dt, void* context)
    {
        RockParticleSystem* system = (RockParticleSystem*)context;
        ptank_pool__pos_color_size_rot& pool = (ptank_pool__pos_color_size_rot&)pool_;

        RockParticle* p = (RockParticle*)mem;

        RockParticle* end = p + count;

        while (p != end) {
            F32 bounce_y = system->bounce_y + p->size / 2.0f;
            p->vel.y -= rock_gravity * dt;

            p->pos.AddScale(p->vel, dt);

            if (p->pos.y < bounce_y) {
                p->pos.y = bounce_y + (bounce_y - p->pos.y);
                p->vel.y = -p->vel.y;
                p->vel *= rock_bounce_factor;
            }

            p->life -= dt;

            if (p->life < 0.0f) {
                *p = *--end;
                continue;
            }

            xIF_SPHERE_VISIBLE(p->pos.m_RwV3d, p->size) {
                pool.next();
                if (!pool.valid()) {
                    end = p;
                    break;
                }

                *pool.pos = p->pos;

                pool.SetRot(p->rot);

                pool.color->b = 255.0f * p->c;
                pool.color->g = 255.0f * p->c;
                pool.color->r = 255.0f * p->c;
                pool.color->a = 255.0f * p->a;

                pool.size->assign(p->size, p->size);
            }

            p++;
        }

        return end - (RockParticle*)mem;
    }
};

} // namespace

void zCombatEffects::SparkParticleSystem::setup()
{
    texture = (RwTexture*)xSTFindAsset(xStrHash("spark_single"), NULL);

    if (!texture) {
        return;
    }

    batch_system.context = this;
    batch_system.update = update;
    batch_system.order_group = 'HOBO';
    batch_system.order_index = 8;
    batch_system.pool_type = PGT_POS_COLOR_SIZE;
    batch_system.rs.flags = ptank_pool::FLAG_BRIGHT;
    batch_system.rs.src_blend = rwBLENDSRCALPHA;
    batch_system.rs.dst_blend = rwBLENDONE;
    batch_system.rs.texture = texture;
    batch_system.stride = sizeof(SparkParticle);
    system_id = xPARTICLEBATCHADDSYSTEM_NAMED(batch_system, "CombatEffects:Spark");
    cfg.set_defaults();
}

void zCombatEffects::SparkParticleSystem::reset(const xVec3& loc, const xVec3& dir)
{
    ParticleSystem::reset(loc, dir);
    emit_remaining = 0.0f;
    time = cfg.spark_system_emit_time;
}

void zCombatEffects::SparkParticleSystem::add_tweaks(const char* prefix)
{
    xAUTOTWEAK_MEMBER(prefix, cfg., spark_min_life, 0.0f, 1000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_MEMBER(prefix, cfg., spark_max_life, 0.0f, 1000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_MEMBER(prefix, cfg., spark_gravity, 0.0f, 1000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_MEMBER(prefix, cfg., spark_slow, 0.0f, 1000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_MEMBER(prefix, cfg., spark_max_size, 0.0f, 1000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_MEMBER(prefix, cfg., spark_min_size, 0.0f, 1000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_MEMBER(prefix, cfg., spark_velocity, 0.0f, 1000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_MEMBER(prefix, cfg., spark_r, 0, 255, NULL, NULL, 0, true);
    xAUTOTWEAK_MEMBER(prefix, cfg., spark_g, 0, 255, NULL, NULL, 0, true);
    xAUTOTWEAK_MEMBER(prefix, cfg., spark_b, 0, 255, NULL, NULL, 0, true);
    xAUTOTWEAK_MEMBER(prefix, cfg., spark_emit_rate, 0.0f, 1000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_MEMBER(prefix, cfg., spark_system_emit_time, 0.0f, 1000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_MEMBER(prefix, cfg., spark_glow, 0.0f, 1.0f, NULL, NULL, 0, true);
}

void zCombatEffects::SparkParticleSystem::emit(F32 dt)
{
    if (!texture) {
        return;
    }

    F32 time_passed = (1.0f - emit_remaining) / cfg.spark_emit_rate;
    emit_remaining = emit_remaining + cfg.spark_emit_rate * dt;

    S32 emit = emit_remaining;

    while (emit > 0) {
        SparkParticle* p;
        S32 count = xParticleBatchEmit(system_id, emit, (U8**)&p);

        if (count == 0) {
            emit_remaining = 0.0f;
            break;
        }

        SparkParticle* end = p + count;

        while (p != end) {
            if (p == end) {
                break;
            }

            p->cfg = &cfg;
            p->life = (cfg.spark_max_life - cfg.spark_min_life) * xurand() + cfg.spark_min_life - time_passed;
            p->size = (cfg.spark_max_size - cfg.spark_min_size) * xurand() + cfg.spark_min_size;
            p->vel.x = cfg.spark_velocity * (xurand() - 0.5f);
            p->vel.y = cfg.spark_velocity * (xurand() - 0.5f);
            p->vel.z = cfg.spark_velocity * (xurand() - 0.5f);

            F32 dir_dot = p->vel.dot(dir);
            if (dir_dot < 0.0f) {
                p->vel.AddScale(dir, 2.0f * -dir_dot);
            }

            F32 vel_length = p->vel.length();
            p->vel.Scale(MAX(vel_length - cfg.spark_slow * dt, 0.0f) / vel_length);

            p->pos = loc;

            p->pos.AddScale(p->pos, p->vel, time_passed);

            time_passed += 1.0f / cfg.spark_emit_rate;
            p++;
        }

        emit_remaining -= count;
        emit -= count;
    }
}

S32 zCombatEffects::SparkParticleSystem::update(U8* mem, S32 count, ptank_pool& pool_, F32 dt, void*)
{
    ptank_pool__pos_color_size& pool = (ptank_pool__pos_color_size&)pool_;

    SparkParticle* p = (SparkParticle*)mem;

    SparkParticle* end = p + count;

    while (p != end) {
        p->vel.y -= p->cfg->spark_gravity * p->life;

        F32 vel_length = p->vel.length();
        p->vel.Scale(MAX(vel_length - p->cfg->spark_slow * dt, 0.0f) / vel_length);

        p->pos.AddScale(p->vel, dt);

        p->life -= dt;

        if (p->life < 0.0f) {
            *p = *--end;
            continue;
        }

        xIF_SPHERE_VISIBLE(p->pos.m_RwV3d, p->size) {
            pool.next();
            if (!pool.valid()) {
                end = p;
                break;
            }

            *pool.pos = p->pos;

            pool.color->b = p->cfg->spark_b;
            pool.color->g = p->cfg->spark_g;
            pool.color->r = p->cfg->spark_r;

            F32 alpha = MIN(p->cfg->spark_glow * ((p->life - p->cfg->spark_fade_start) / p->cfg->spark_fade_start), 1.0f);
            pool.color->a = 255.0f * alpha;

            pool.size->assign(p->size, p->size);
        }

        p++;
    }

    return end - (SparkParticle*)mem;
}

namespace {

xTWEAKABLE F32 bits_min_life = 0.7f;
xTWEAKABLE F32 bits_max_life = 1.0f;
xTWEAKABLE F32 bits_min_size = 0.05f;
xTWEAKABLE F32 bits_max_size = 0.1f;
xTWEAKABLE F32 bits_rot_max = 50.0f;
xTWEAKABLE F32 bits_rot_min = -50.0f;
xTWEAKABLE F32 bits_rot_slow = 1.0f;
xTWEAKABLE F32 bits_velocity = 7.0f;
xTWEAKABLE F32 bits_emit_rate = 50.0f;
xTWEAKABLE F32 bits_gravity = 30.0f;
xTWEAKABLE U8 bits_r = 0x9B;
xTWEAKABLE U8 bits_g = 0x9B;
xTWEAKABLE U8 bits_b = 0x9B;
xTWEAKABLE F32 bits_system_emit_time = 0.1f;
xTWEAKABLE F32 bits_bounce_factor = 0.0f;

class BitsParticleSystem : public zCombatEffects::ParticleSystem
{
    struct BitParticle
    {
        xVec3 pos;
        F32 size;
        xVec3 vel;
        F32 life;
        F32 rot;
        F32 rot_change;
        F32 u;
        F32 v;
    };

    S32 system_id;
    F32 emit_remaining;
    F32 bounce_y;
    RwTexture* texture;
    xParticleBatchSystem batch_system;

    virtual const char* tweak_name() { return "bits"; }

    virtual void setup()
    {
        texture = (RwTexture*)xSTFindAsset(xStrHash("combat_hit_bits"), NULL);

        if (!texture) {
            return;
        }

        batch_system.context = this;
        batch_system.update = update;
        batch_system.order_group = 'HOBO';
        batch_system.order_index = 9;
        batch_system.pool_type = PGT_POS_COLOR_SIZE_ROT_UV2;
        batch_system.rs.flags = 0;
        batch_system.rs.src_blend = rwBLENDSRCALPHA;
        batch_system.rs.dst_blend = rwBLENDINVSRCALPHA;
        batch_system.rs.texture = texture;
        batch_system.stride = sizeof(BitParticle);
        system_id = xPARTICLEBATCHADDSYSTEM_NAMED(batch_system, "CombatEffects:Bits");
    }

    virtual void reset(const xVec3& loc, const xVec3& dir)
    {
        if (!texture) {
            return;
        }

        ParticleSystem::reset(loc, dir);
        emit_remaining = 0.0f;
        time = bits_system_emit_time;

        if (CURPLAYERS[0]->IsFloorColliding())
            bounce_y = CURPLAYERS[0]->GetFloorPosition()->y;
        else
            bounce_y = -HUGE;
    }

    virtual void add_tweaks(const char* prefix)
    {
        xAUTOTWEAK_VAR(prefix, bits_min_life, 0.0f, 1000.0f, NULL, NULL, 0, true);
        xAUTOTWEAK_VAR(prefix, bits_max_life, 0.0f, 1000.0f, NULL, NULL, 0, true);
        xAUTOTWEAK_VAR(prefix, bits_gravity, 0.0f, 1000.0f, NULL, NULL, 0, true);
        xAUTOTWEAK_VAR(prefix, bits_rot_max, -10000.0f, 1000.0f, NULL, NULL, 0, true);
        xAUTOTWEAK_VAR(prefix, bits_rot_min, -10000.0f, 1000.0f, NULL, NULL, 0, true);
        xAUTOTWEAK_VAR(prefix, bits_rot_slow, 0.0f, 1000.0f, NULL, NULL, 0, true);
        xAUTOTWEAK_VAR(prefix, bits_max_size, 0.0f, 1000.0f, NULL, NULL, 0, true);
        xAUTOTWEAK_VAR(prefix, bits_min_size, 0.0f, 1000.0f, NULL, NULL, 0, true);
        xAUTOTWEAK_VAR(prefix, bits_velocity, 0.0f, 1000.0f, NULL, NULL, 0, true);
        xAUTOTWEAK_VAR(prefix, bits_r, 0, 255, NULL, NULL, 0, true);
        xAUTOTWEAK_VAR(prefix, bits_g, 0, 255, NULL, NULL, 0, true);
        xAUTOTWEAK_VAR(prefix, bits_b, 0, 255, NULL, NULL, 0, true);
        xAUTOTWEAK_VAR(prefix, bits_bounce_factor, 0.0f, 1000.0f, NULL, NULL, 0, true);
        xAUTOTWEAK_VAR(prefix, bits_emit_rate, 0.0f, 1000.0f, NULL, NULL, 0, true);
        xAUTOTWEAK_VAR(prefix, bits_system_emit_time, 0.0f, 1000.0f, NULL, NULL, 0, true);
    }

    virtual void emit(F32 dt)
    {
        if (!texture) {
            return;
        }

        F32 time_passed = (1.0f - emit_remaining) / bits_emit_rate;
        emit_remaining = emit_remaining + bits_emit_rate * dt;

        S32 emit = emit_remaining;

        while (emit > 0) {
            BitParticle* p;
            S32 count = xParticleBatchEmit(system_id, emit, (U8**)&p);

            if (count == 0) {
                emit_remaining = 0.0f;
                break;
            }

            BitParticle* end = p + count;

            while (p != end) {
                if (p == end) {
                    break;
                }

                p->rot_change = (bits_rot_max - bits_rot_min) * xurand() + bits_rot_min;
                p->rot = 2.0f * M_PI * xurand() - M_PI;

                p->life = (bits_max_life - bits_min_life) * xurand() + bits_min_life - time_passed;

                p->u = xurand() > 0.5f ? 0.5f : 0.0f;
                p->v = xurand() > 0.5f ? 0.5f : 0.0f;

                p->size = (bits_max_size - bits_min_size) * xurand() + bits_min_size;

                p->vel.x = bits_velocity * (xurand() - 0.5f);
                p->vel.y = bits_velocity * (xurand() - 0.5f);
                p->vel.z = bits_velocity * (xurand() - 0.5f);

                F32 dir_dot = p->vel.dot(dir);
                if (dir_dot < 0.0f) {
                    p->vel.AddScale(dir, 2.0f * -dir_dot);
                }

                p->pos = loc;

                p->pos.AddScale(p->pos, p->vel, time_passed);
                p->pos.y -= 0.5f * bits_gravity * time_passed * time_passed;
                p->vel.y -= bits_gravity * time_passed;

                time_passed += 1.0f / bits_emit_rate;
                p++;
            }

            emit_remaining -= count;
            emit -= count;
        }
    }

    static S32 update(U8* mem, S32 count, ptank_pool& pool_, F32 dt, void* context)
    {
        BitsParticleSystem* system = (BitsParticleSystem*)context;
        ptank_pool__pos_color_size_rot_uv2& pool = (ptank_pool__pos_color_size_rot_uv2&)pool_;

        BitParticle* p = (BitParticle*)mem;

        BitParticle* end = p + count;

        while (p != end) {
            p->vel.y -= bits_gravity * dt;
            p->rot += p->rot_change * dt;
            p->rot = xrmod(M_PI + p->rot) - M_PI;

            F32 bounce_y = system->bounce_y + p->size / 2.0f;

            p->pos.AddScale(p->vel, dt);

            if (p->pos.y < bounce_y) {
                p->pos.y = bounce_y + (bounce_y - p->pos.y);
                p->vel.y = -p->vel.y;
                p->rot_change *= bits_bounce_factor;
                p->vel *= bits_bounce_factor;
            }

            p->life -= dt;

            if (p->life < 0.0f) {
                *p = *--end;
                continue;
            }

            xIF_SPHERE_VISIBLE(p->pos.m_RwV3d, p->size) {
                pool.next();
                if (!pool.valid()) {
                    end = p;
                    break;
                }

                *pool.pos = p->pos;

                pool.color->b = bits_b;
                pool.color->g = bits_g;
                pool.color->r = bits_r;
                pool.color->a = 255;

                *pool.rot = p->rot;

                pool.uv[0].assign(p->u, p->v);
                pool.uv[1].assign(0.5f + p->u, 0.5f + p->v);

                pool.size->assign(p->size, p->size);
            }

            p++;
        }

        return end - (BitParticle*)mem;
    }
};

zCombatEffects::ParticleSystem* par_emitters[MAX_PAR_EMITTERS];
xResponseCurve proj_curve;

#if DEBUG || RELEASE
void add_decal_tweaks(const char* prefix, decal_data& decal)
{
    static char* emitter_labels[] = { "Attack Splash" };

    zAUTOTWEAK(prefix, "size", &decal.size, 0.0f, 100.0f, NULL, NULL, 2);
    zAUTOTWEAK_SELECT(prefix, "emitter", &decal.emitter, (const char**)emitter_labels, NULL, ARRAY_LENGTH(emitter_labels), NULL, NULL, 2);
    zAUTOTWEAK(prefix, "index-first", &decal.first, 0, 255, NULL, NULL, 2);
    zAUTOTWEAK(prefix, "index-last", &decal.last, 0, 255, NULL, NULL, 2);
}

void add_effect_tweaks()
{
    static char* labels[zAHE_COUNT] = {
        "00 - none",
        "01 - punch_small",
        "02 - punch_normal",
        "03 - punch_huge",
        "04 - kick_small",
        "05 - kick_normal",
        "06 - kick_huge",
        "07 - down_smash_small",
        "08 - down_smash_normal",
        "09 - down_smash_huge",
    };

    char prefix[128];
    for (S32 i = 0; i < zAHE_COUNT; i++) {
        sprintf(prefix, "FX|Combat Hits|%s|", labels[i]);
        char* tail = prefix + strlen(prefix);
        hit_effect_data& effect = hit_effects[0][i];
        strcpy(tail, "decal_splash|");
        add_decal_tweaks(prefix, effect.decal_splash);
    }
}
#else
void add_effect_tweaks() {}
#endif

void init_decal_emitters()
{
    for (S32 i = 0; i < MAX_DECAL_EMITTERS; i++) {
        decal_emitter_data& ded = decal_emitters[i];
        ded.emitter.init(ded.max_size, ded.debug_name);
        ded.emitter.cfg = decal_config[i];
        ded.emitter.set_texture(ded.texture);
        ded.emitter.set_curve(ded.curve, ded.curve_size);
        ded.emitter.refresh_config();
    }

    static const xDecal::curve_node proj_decal_curve[3] = {
        { 0.0f, { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f } },
        { 0.9f, { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f } },
        { 1.0f, { 1.0f, 1.0f, 1.0f, 0.0f, 1.0f, 1.0f } },
    };

    proj_curve.reset(6, proj_decal_curve, ARRAY_LENGTH(proj_decal_curve));
}

void emit_decal(const decal_data& decal, const xVec3& loc, const xVec3& dir)
{
    if (decal.emitter >= MAX_DECAL_EMITTERS) return;
    xDecalEmitter& emitter = decal_emitters[decal.emitter].emitter;

    S32 first = range_limit<S32>(decal.first, 0, emitter.texture_units());
    S32 last = range_limit<S32>(decal.last, 0, emitter.texture_units());
    if (first >= last) return;
    S32 which = first + (xrand_RandomInt32() >> 13) % (last - first);

    xMat4x3 mat;
    xMat3x3LookVec2(&mat, &dir);
    mat.pos.AddScale(loc, dir, 0.05f);

    xVec3 decalsize;
    decalsize.assign(decal.size);
    emitter.emit(mat, decalsize, which);
}

void emit_surface_decal(const xVec3& loc, const xVec3& dir, const zHitDecalData& data)
{
    xMat4x3 mat;
    xMat3x3LookVec2(&mat, &dir);

    mat.pos.AddScale(loc, dir, 1.0f);

    xDecal::emit_context ec;
    memset(&ec, 0, sizeof(ec));

    ec.blend_mode = xDecal::BLEND_MODE_ADDITIVE;
    ec.curve = &proj_curve;
    ec.life = 60.0f;
    ec.max_dist = 2.0f;
    ec.size.x = data.x_size;
    ec.size.y = data.y_size;
    ec.texture = (RwTexture*)xSTFindAsset(data.texture, NULL);
    ec.uv[0].x = 0.0f;
    ec.uv[0].y = 0.0f;
    ec.uv[1].x = 1.0f;
    ec.uv[1].y = 1.0f;

    xDecal::emit_env(ec, mat);
}

void init_par_emitters()
{
    static zCombatEffects::SparkParticleSystem sparkSystem;
    static RockParticleSystem rockSystem;
    static BitsParticleSystem bitsSystem;

    par_emitters[0] = &bitsSystem;
    par_emitters[1] = &sparkSystem;
    par_emitters[2] = &rockSystem;

    for (S32 i = 0; i < MAX_PAR_EMITTERS; i++) {
        zCombatEffects::ParticleSystem& ed = *par_emitters[i];
        ed.setup();

#if DEBUG || RELEASE
        char temp[100];
        sprintf(temp, "Combat|Effects|particle_systems|%s|", ed.tweak_name());
        ed.add_tweaks(temp);
#endif
    }
}

} // namespace

void zCombatEffects::init_emitters()
{
    init_decal_emitters();
    init_par_emitters();

    add_effect_tweaks();
}

void zCombatEffects::hit_effect(const zCombatAttack* runningAttack, xSurface* surface, const xVec3* hit_loc,
                                const xVec3* hit_norm, const xVec3*, const xEnt* target, bool connect)
{
    if (runningAttack->hitEffect != zAHE_NONE && runningAttack->hitEffect < zAHE_COUNT) {
        bool no_hit_effect = false;
        const zSurfaceProps* sp = surface == NULL ? NULL : (const zSurfaceProps*)surface->moprops;
        U32 hitSurfaceType = 0;
        if (sp && sp->asset) {
            U32 surfaceType = sp->asset->surf_type;
            if (surfaceType == 9 || surfaceType == 10) {
                hitSurfaceType = 1;
            } else if (surfaceType == 13 || surfaceType == 12 || surfaceType == 11) {
                hitSurfaceType = 2;
            }
        } else if (target && target->baseType == eBaseTypeNPC) {
            const zNPC::zNPCCommon* npc = (const zNPC::zNPCCommon*)target;
        }

        hit_effect_data& hit_effect = hit_effects[hitSurfaceType][runningAttack->hitEffect];

        if (sp && sp->asset) {
            const zHitDecalData& decalData = sp->asset->hit_decal_data[hit_effect.decal_mark.type];
            if (decalData.texture) {
                emit_surface_decal(*hit_loc, *hit_norm, decalData);
            }
        }

        if (connect) {
            emit_decal(hit_effect.decal_splash, *hit_loc, *hit_norm);
        }
        if (!no_hit_effect && hit_effect.par_splash.emitter < MAX_PAR_EMITTERS)
            par_emitters[hit_effect.par_splash.emitter]->reset(*hit_loc, *hit_norm);
    }
    if (runningAttack->flashEffect.alpha && !xfeq0(runningAttack->flashEffect.time)) {
        xColor start = { 255, 255, 255, runningAttack->flashEffect.alpha };
        xColor end = { 255, 255, 255, 0 };
        xScrFxFade(&start, &end, runningAttack->flashEffect.time, 0);
    }
    if (runningAttack->flashEffect.alpha && !xfeq0(runningAttack->flashEffect.time)) {
        xColor start = { 255, 255, 255, runningAttack->flashEffect.alpha };
        xColor end = { 255, 255, 255, 0 };
        xScrFxFade(&start, &end, runningAttack->flashEffect.time, 0);
    }
}

void zCombatEffects::update_hit_effects(F32 dt)
{
    for (S32 i = 0; i < MAX_PAR_EMITTERS; i++) {
        if (par_emitters[i]->time > 0.0f) {
            par_emitters[i]->emit(dt);
            par_emitters[i]->time -= dt;
        }
    }
}

namespace {

struct spiral_config
{
    U32 flags;
    F32 life_time;
    F32 duration;
    xVec3 offset;
    F32 freq;
    F32 radius_inner;
    F32 radius_outer;
    F32 orient;
    F32 ang_offset;
    F32 fade;
    F32 taper;
    F32 rate;
};

struct spiral_data
{
    U32 ribbon_flags;
    F32 emit_frac;
    F32 time;
};

// UNUSED: needed to match (code from RotU GC)
void add_spiral_ribbon_tweaks(spiral_config& cfg, const char* debug_name)
{
#if DEBUG || RELEASE
    char prefix[128];
    sprintf(prefix, "Combat|Effects|Spiral Ribbon|%s|", debug_name);

    zAUTOTWEAK(prefix, "duration", &cfg.duration, 0.0f, 5.0f, NULL, NULL, 2);
    zAUTOTWEAK(prefix, "offset", &cfg.offset, 0, 0, NULL, NULL, 2);
    zAUTOTWEAK(prefix, "freq", &cfg.freq, 0.0f, 50.0f, NULL, NULL, 2);
    zAUTOTWEAK(prefix, "radius_inner", &cfg.radius_inner, 0.0f, 10.0f, NULL, NULL, 2);
    zAUTOTWEAK(prefix, "radius_outer", &cfg.radius_outer, 0.0f, 10.0f, NULL, NULL, 2);
    zAUTOTWEAK(prefix, "orient", &cfg.orient, -M_PI, M_PI, NULL, NULL, 2);
    zAUTOTWEAK(prefix, "ang_offset", &cfg.ang_offset, 0.0f, 2.0f * M_PI, NULL, NULL, 2);
    zAUTOTWEAK(prefix, "fade", &cfg.fade, 0.0f, 1.0f, NULL, NULL, 2);
    zAUTOTWEAK(prefix, "taper", &cfg.taper, 0.0f, 1.0f, NULL, NULL, 2);
    zAUTOTWEAK(prefix, "rate", &cfg.rate, 0.0f, 500.0f, NULL, NULL, 2);
#endif
}

// UNUSED: needed to match (speculative code)
void init_spiral_ribbons()
{
    xTWEAK_REMOVE("Combat|Effects|Spiral Ribbon");
}

void start_spiral_ribbon(xFXRibbon&, spiral_config&, spiral_data& data)
{
    data.ribbon_flags = 1;
    data.emit_frac = 0.0f;
    data.time = 0.0f;
}

void spiral_ribbon_emit(xFXRibbon& ribbon, spiral_config& cfg, spiral_data& data, const xVec3& center, F32 frac)
{
    F32 ang = 2.0f * M_PI * (frac * cfg.freq) + cfg.ang_offset;
    F32 rfrac = (cfg.flags & 0x1) ? isin(M_PI * frac) : frac;
    F32 radius = cfg.radius_inner + rfrac * (cfg.radius_outer - cfg.radius_inner);
    xVec3 tan = { isin(ang), 0.0f, icos(ang) }, loc;
    loc.AddScale(center, tan, radius);

    F32 alpha = 1.0f - cfg.fade * frac;
    F32 scale = 1.0f - cfg.taper * frac;
    F32 so = isin(cfg.orient), co = icos(cfg.orient);
    xVec3 otan = { tan.x * co, so, tan.z * co };
    ribbon.insert(loc, otan, scale, alpha, data.ribbon_flags);

    data.ribbon_flags = 0;
}

void update_spiral_ribbon(xFXRibbon& ribbon, spiral_config& cfg, spiral_data& data, const xVec3& center, F32 dt)
{
    if (!(cfg.flags & 0x2) && data.time + dt > cfg.duration) {
        return;
    }

    const F32 oldtime = data.time; data.time += dt;

    data.emit_frac += cfg.rate * dt;
    S32 emit = data.emit_frac;
    if (emit <= 0) return;
    data.emit_frac -= emit;
    xVec3 loc;
    loc.Add(center, cfg.offset);
    F32 iduration = 1.0f / cfg.duration;
    F32 frac = oldtime * iduration;
    F32 newfrac = data.time * iduration;
    F32 inc = (newfrac - frac) / emit;
    for (S32 i = 0; i < emit; i++, frac += inc)
        spiral_ribbon_emit(ribbon, cfg, data, loc, frac);
}

xFXRibbon slam_drop_ribbon;
spiral_config slam_drop_cfg = { 3, 1.0f, 4.0f, { 0.0f, 1.0f, 0.0f }, 10.0f, 0.2f, 1.0f, DEG2RAD(70.0f), 0.0f, 0.0f, 0.0f, 60.0f };
spiral_data slam_drop_data;

} // namespace

void zCombatEffects::init_slam_drop_ribbon()
{
}

void zCombatEffects::start_slam_drop_ribbon() { start_spiral_ribbon(slam_drop_ribbon, slam_drop_cfg, slam_drop_data); }

void zCombatEffects::update_slam_drop_ribbon(const xVec3& center, F32 dt) { update_spiral_ribbon(slam_drop_ribbon, slam_drop_cfg, slam_drop_data, center, dt); }

namespace {

xFXRibbon slam_land_ribbon[MAX_SLAM_LAND_RIBBONS];
spiral_config slam_land_cfg[MAX_SLAM_LAND_RIBBONS] = {
    { 0, 0.3f, 0.3f, { 0.0f, 0.5f, 0.0f }, 3.0f, 0.0f, 5.0f, DEG2RAD(70.0f), 0.0f, 1.0f, 0.75f, 180.0f },
    { 0, 0.3f, 0.4f, { 0.0f, 0.5f, 0.0f }, 3.1f, 0.0f, 5.0f, DEG2RAD(70.0f), DEG2RAD(120.0f), 1.0f, 0.75f, 180.0f },
    { 0, 0.3f, 0.4f, { 0.0f, 0.5f, 0.0f }, 2.8f, 0.0f, 5.0f, DEG2RAD(70.0f), DEG2RAD(240.0f), 1.0f, 0.75f, 180.0f },
};
spiral_data slam_land_data[MAX_SLAM_LAND_RIBBONS];

} // namespace

void zCombatEffects::init_slam_land_ribbon()
{
    char name[64];
    for (S32 i = 0; i < MAX_SLAM_LAND_RIBBONS; i++) {
        sprintf(name, "Body Slam Land %d", i);
    }
}

void zCombatEffects::start_slam_land_ribbon()
{
    for (S32 i = 0; i < MAX_SLAM_LAND_RIBBONS; i++)
        start_spiral_ribbon(slam_land_ribbon[i], slam_land_cfg[i], slam_land_data[i]);
}

void zCombatEffects::update_slam_land_ribbon(const xVec3& center, F32 dt)
{
    for (S32 i = 0; i < MAX_SLAM_LAND_RIBBONS; i++)
        update_spiral_ribbon(slam_land_ribbon[i], slam_land_cfg[i], slam_land_data[i], center, dt);
}

namespace {

xFXRibbon::curve_node punch_streak_ribbon_curve[3] = {
    { 0.0f, { 255, 255, 255, 32 }, 1.0f },
    { 0.6f, { 255, 255, 255, 60 }, 0.4f },
    { 1.0f, { 255, 255, 255, 0 }, 0.0f },
};

inline void default_ribbon(xFXRibbon* effect)
{
    static xFXRibbon::config_type cfg;
    cfg.flags = 5;
    cfg.blend_src = rwBLENDSRCALPHA;
    cfg.blend_dst = rwBLENDONE;
    cfg.life_time = 0.25f;
    cfg.pivot = 0.5f;
    cfg.curve = punch_streak_ribbon_curve;
    cfg.curve_size = ARRAY_LENGTH(punch_streak_ribbon_curve);
    cfg.raster = xFXRibbon::get_raster("Punch_streak");
    effect->set_config(&cfg);
}

void fix_punch_streak_ribbon(xFXRibbon* effect, const xVec3* volatile diff)
{
    for (xFXRibbon::joint_iterator it = effect->begin(); it != effect->end(); ++it) {
        xVec3 dir;
        if (effect->size() > 1) {
            if (it + 1 == effect->end()) {
                dir.Sub(it->loc, (it - 1)->loc);
            }
            else if (it == effect->begin()) {
                dir.Sub((it + 1)->loc, it->loc);
            } else {
                dir.Sub((it + 1)->loc, (it - 1)->loc);
            }

            dir.safe_normalize(xVec3::m_Null);
            it->norm.cross(dir, globals.cam->mat.at);
        }

        if (diff) {
            it->loc += *diff;
        }
    }
}

xTWEAKABLE F32 streakHeadScale = 1.0f;
xTWEAKABLE F32 segmentLayDist = 0.2f;
xTWEAKABLE S32 averagePrevNormals = 4;
#if DEBUG || RELEASE
xFXRibbon debugStreakRibbon;
#endif

} // namespace

void zCombatEffects::PunchEffect::SetPunchEffectColor(xColor color)
{
    for (S32 i = 0; i < ARRAY_LENGTH(punch_streak_ribbon_curve); i++) {
        punch_streak_ribbon_curve[i].color.r = color.r;
        punch_streak_ribbon_curve[i].color.g = color.g;
        punch_streak_ribbon_curve[i].color.b = color.b;
    }

#if DEBUG || RELEASE
    default_ribbon(&debugStreakRibbon);
#endif
}

void zCombatEffects::PunchEffect::Init()
{
#if DEBUG || RELEASE
    debugStreakRibbon.create();
    static xFXRibbon::config_type debug_ribbon_cfg;
    xFXRibbon::load_default_config(debug_ribbon_cfg);
    debugStreakRibbon.set_config(&debug_ribbon_cfg);
    debugStreakRibbon.add_tweaks("punch_streak", NULL, NULL, NULL);
    default_ribbon(&debugStreakRibbon);

    xTWEAK("Combat|Effects|Streak Head Scale", &streakHeadScale, 0.0f, 1000.0f, NULL, NULL, 0);
    xTWEAK("Combat|Effects|minimum segment distance for ribbons", &segmentLayDist, 0.0f, 3.0f, NULL, NULL, 0);
    xTWEAK("Combat|Effects|Average with N previous normals", &averagePrevNormals, 0, 10, NULL, NULL, 0);
#endif
}

void zCombatEffects::PunchEffect::Start(const zCombatAttack* runningAttack)
{
    time = 0.0f;
    lastTime = 0.0f;

    for (U32 i = 0; i < MAXIMUM_BONE_FX; i++) {
        zFXRibbonPoolDelete(up[i]);

        if (runningAttack->effectBones[i].bone != 0xFFFF) {
            up[i] = zFXRibbonPoolNew();
            if (up[i]) {
#if DEBUG || RELEASE
                debugStreakRibbon.copy_parameters(up[i]);
#else
                default_ribbon(up[i]);
#endif
            }
        }
    }
}

void zCombatEffects::PunchEffect::Continue(const zCombatAttack*)
{
    time = 0.0f;
    lastTime = 0.0f;
}

void zCombatEffects::PunchEffect::Stop()
{
    time = -1.0f;
}

void zCombatEffects::PunchEffect::updateRibbon(U32 index, const xVec3* cacheElement, const xEntFrame* frame, U32 addCount)
{
    xASSERT_FMT_L(1422, up[index], "the up ribbon for a punch effect must be defined at least. ");

    xVec3 prevElement;
    if (up[index]->size()) {
        xMat3x3RMulVec(&prevElement, &frame->mat, cacheElement - 1);
        xVec3Add(&prevElement, &prevElement, &frame->oldmat.pos);
    }

    xQuat oldOrient, newOrient;
    xQuatFromMat(&oldOrient, &frame->oldmat);
    xQuatFromMat(&newOrient, &frame->mat);

    for (U32 i = 0; i < addCount; i++) {
        xVec3 center;
        F32 percent = 1.0f;
        xVec3 pos;
        if (addCount > 1) {
            percent = (F32)i / (addCount - 1);
        }
        pos.Lerp(frame->oldmat.pos, frame->mat.pos, percent);

        xQuat orient;
        xMat3x3 orientMat;
        xQuatSlerp(&orient, &oldOrient, &newOrient, percent);
        xQuatToMat(&orient, &orientMat);
        xMat3x3RMulVec(&center, &orientMat, cacheElement);
        xVec3Add(&center, &center, &pos);

        if (up[index]->size() == 0) {
            up[index]->insert(center, xVec3::m_Null, 0.0f, 0.0f, 0);
            xASSERT_L(1451, index < MAXIMUM_BONE_FX);
            distance[index] = 0.0f;
            averageWidth[index] = xVec3::m_Null;
        } else {
            xVec3 dir;
            dir.Sub(center, prevElement);
            distance[index] += center.Distance(prevElement);

            xVec3* prevWidth = &up[index]->begin()->norm;

            if (xfeq0(dir.length2())) {
                continue;
            }

            xVec3 widthDir, negWidthDir;
            dir.normalize();
            widthDir.cross(dir, globals.cam->mat.at);
            if (xfeq0(widthDir.length2())) {
                continue;
            }

            widthDir.normalize();
            averageWidth[index] += widthDir;
            if (distance[index] >= segmentLayDist) {
                averageWidth[index].safe_normalize(widthDir);
                negWidthDir.Negate(averageWidth[index]);
                xVec3 norm;
                if (xVec3Dot(prevWidth, &negWidthDir) > xVec3Dot(prevWidth, &averageWidth[index])) {
                    norm = negWidthDir;
                } else {
                    norm = averageWidth[index];
                }

                for (S32 count = 0; count < (S32)up[index]->size() && count < averagePrevNormals; count++) {
                    norm += (up[index]->begin() + count)->norm;
                }

                xASSERT_L(1485, norm.length() > .0001f);
                norm.normalize();
                up[index]->insert(center, norm, 1.0f, 1.0f, 0);
                averageWidth[index] = xVec3::m_Null;
                distance[index] = 0.0f;
            }
        }

        prevElement = center;
        cacheElement++;
    }
}

void zCombatEffects::PunchEffect::Update(const zCombatAttack* runningAttack, xEnt* attacker, F32 dt)
{
    U32 cachePos = lastTime / (1.0f / 240.0f);
    time += dt;

    U32 addCount = (time - lastTime) / (1.0f / 240.0f);
    for (U32 i = 0; i < MAXIMUM_BONE_FX; i++) {
        if (!up[i]) {
            continue;
        }

        xVec3 diff;
        if (runningAttack->flags & zASF_STREAK_FOLLOWS_ATTACKER) {
            diff.Sub(attacker->frame->mat.pos, attacker->frame->oldmat.pos);
            fix_punch_streak_ribbon(up[i], &diff);
        } else {
            fix_punch_streak_ribbon(up[i], NULL);
        }

        xASSERT_FMT_L(1517, ( runningAttack->effectBones[i].positionCache ), "Just crashed on dereferencing 0 ptr !");
        updateRibbon(i, &runningAttack->effectBones[i].positionCache->data[cachePos], attacker->frame, addCount);
    }

    lastTime += (1.0f / 240.0f) * addCount;
}

void zCombatEffects::PunchEffect::RenderModels()
{
}

void zCombatEffects::PunchEffect::RenderEffects()
{
    U32 effectCount = 0;
    xFXRibbon* ribbons[MAXIMUM_BONE_FX];
    for (U32 i = 0; i < MAXIMUM_BONE_FX; i++) {
        if (up[i]) {
            if (up[i]->size() == 0) {
                if (IsFinished()) {
                    zFXRibbonPoolDelete(up[i]);
                }
            } else {
                ribbons[effectCount] = up[i];
                effectCount++;
            }
        }
    }
}
