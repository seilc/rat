#include "xCommon.h"
#include "zFlameThrower.h"

#include "xBound.h"
#include "xCollide.h"
#include "xDebugTweak.h"
#include "xDraw.h"
#include "xEntMotion.h"
#include "xGlobals.h"
#include "xHud.h"
#include "xMath.h"
#include "xMemMgr.h"
#include "xPtankPool.h"
#include "xRand.h"
#include "xScene.h"
#include "xString.h"
#include "xstransvc.h"
#include "zBase.h"
#include "zBomb.h"
#include "zCam.h"
#include "zCombat.h"
#include "zEvent.h"
#include "zFXFireTrail.h"
#include "zGlobals.h"
#include "zPlayer.h"
#include "zScene.h"

#include "decomp.h"

#include <stdio.h>

struct FlameThrowerCollisionInfo
{
    xVec3 hitDir;
    F32 knockBackSpeed;
    xSndGroupHandle soundHit;
};

void zFlameThrowerWidget::Init(xBase& data, xDynAsset& asset, size_t asset_size)
{
    xDynAssetValidate_L(52, asset, asset_size, zFlameThrowerAsset, "Effect:FlameThrower");
    ((zFlameThrowerWidget&)data).Init((zFlameThrowerAsset*)&asset);
}

void zFlameThrowerWidget::Init(zFlameThrowerAsset* a)
{
    xBaseInit(this, a);

    asset = a;

    xMat3x3 mat;
    a->rotation.x = DEG2RAD(a->rotation.x); a->rotation.y = DEG2RAD(a->rotation.y); a->rotation.z = DEG2RAD(a->rotation.z); xMat3x3Euler(&mat, &a->rotation);
    a->direction = mat.at;
    xFIX_NAN_VEC3_L(70, a->direction);

    eventFunc = EventCB;

    if (a->visible) {
        flamethrower ft(asset->position, asset->direction, asset->on_length, 0.0f, a->color, a->damage, a->knockback, a->damage_radius);
        flamethrower_handle = flamethrower::Add(ft);
        length = asset->on_length;
    }
}

void zFlameThrowerWidget::EventCB(xBase*, xBase* to, U32 toEvent, const F32* toParam, xBase*, U32)
{
    xASSERT_L(85, to);
    zFlameThrowerWidget& flameThrowerWidget = *(zFlameThrowerWidget*)to;
    xASSERT_L(87, flameThrowerWidget.baseType == eBaseTypeFlamethrower);

    switch (toEvent) {
    case eEventReset:
    case eEventDebugReset:
    case eEventSceneReset:
    {
        flamethrower* f = flamethrower::Get(flameThrowerWidget.flamethrower_handle);
        if (f) {
            f->kill();
        }

        if (flameThrowerWidget.asset->visible) {
            flamethrower ft(flameThrowerWidget.asset->position, flameThrowerWidget.asset->direction,
                            flameThrowerWidget.asset->on_length, 0.15f, flameThrowerWidget.asset->color,
                            flameThrowerWidget.asset->damage, flameThrowerWidget.asset->knockback,
                            flameThrowerWidget.asset->damage_radius);
            flameThrowerWidget.flamethrower_handle = flamethrower::Add(ft);
            flameThrowerWidget.length = flameThrowerWidget.asset->on_length;
        }
    }
        break;

    case eEventFlamethrowerStart:
    {
        flamethrower* f = flamethrower::Get(flameThrowerWidget.flamethrower_handle);
        if (f) {
            f->kill();
        }

        flamethrower ft(flameThrowerWidget.asset->position, flameThrowerWidget.asset->direction,
                        flameThrowerWidget.asset->on_length, 0.15f, flameThrowerWidget.asset->color,
                        flameThrowerWidget.asset->damage, flameThrowerWidget.asset->knockback,
                        flameThrowerWidget.asset->damage_radius);
        flameThrowerWidget.flamethrower_handle = flamethrower::Add(ft);
        flameThrowerWidget.length = flameThrowerWidget.asset->on_length;
        break;
    }

    case eEventFlamethrowerStop:
    {
        flamethrower* ft = flamethrower::Get(flameThrowerWidget.flamethrower_handle);
        if (ft) {
            ft->set_length(flameThrowerWidget.asset->off_length);
        }

        flameThrowerWidget.length = flameThrowerWidget.asset->off_length;
        break;
    }

    case eEventFlamethrowerSetLength:
    {
        flamethrower* ft = flamethrower::Get(flameThrowerWidget.flamethrower_handle);
        if (ft) {
            ft->set_length(toParam[0]);
        }

        flameThrowerWidget.length = toParam[0];
        break;
    }

    case eEventInvisible:
    {
        flamethrower* ft = flamethrower::Get(flameThrowerWidget.flamethrower_handle);
        if (ft) {
            ft->kill();
        }
        break;
    }

    case eEventVisible:
    {
        flamethrower* f = flamethrower::Get(flameThrowerWidget.flamethrower_handle);
        if (f) {
            f->kill();
        }

        flamethrower ft(flameThrowerWidget.asset->position, flameThrowerWidget.asset->direction,
                        flameThrowerWidget.length, 0.0f, flameThrowerWidget.asset->color,
                        flameThrowerWidget.asset->damage, flameThrowerWidget.asset->knockback,
                        flameThrowerWidget.asset->damage_radius);
        flameThrowerWidget.flamethrower_handle = flamethrower::Add(ft);
        break;
    }
    }
}

static fire_trail::config flamethrower_config;
static F32 length_modifier = 1.0f;
static F32 radius_modifier = 1.0f;
bool draw_damage;

void flamethrower::Setup()
{
    fire_trail::setup();
    flamethrower_config.emit_rate = 130.0f;
    flamethrower_config.fade_start = 0.2f;
    flamethrower_config.glow = 0.2f;
    flamethrower_config.max_life = 0.65f;
    flamethrower_config.min_life = 0.3f;
    flamethrower_config.max_size = 0.35f;
    flamethrower_config.min_size = 0.36f;
    flamethrower_config.size_delta = 0.8f;
    flamethrower_config.size_delta2 = 1.0f;
    flamethrower_config.start_speed = 19.0f;
    flamethrower_config.velocity = 1.4f;
    flamethrower_config.slow = 25.0f;
    flamethrower_config.color.r = 0x69;
    flamethrower_config.color.g = 0x69;
    flamethrower_config.color.b = 0x69;

    const char* prefix = "FX|flamethrower|";

    fire_trail::add_tweaks(prefix, &flamethrower_config);

    xAUTOTWEAK_BOOL_VAR(prefix, draw_damage, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, length_modifier, 0.0f, 1000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, radius_modifier, 0.0f, 1000.0f, NULL, NULL, 0, true);
}

flamethrower::flamethrower(const xVec3& position, const xVec3& direction, F32 length, F32 burst_time,
                           const xColor& color, S32 damage, F32 knockback, F32 damage_radius)
    : zLightweight<flamethrower, MAX_FLAMETHROWERS>(true), emit_remaining(0.0f), position(position),
      direction(direction), length(length), time(burst_time), color(color), coll_emit_remaining(0.0f),
      coll_emit_rate(8.0f), damage(damage), knockback(knockback), damage_radius(damage_radius)
{
    xFIX_NAN_VEC3_L(199, this->direction);
    collision_particle* end = coll_particle + max_coll_particle;
    for (collision_particle* p = coll_particle; p != end; p++) {
        p->life = 0.0f;
    }
}

flamethrower::flamethrower() : zLightweight<flamethrower, MAX_FLAMETHROWERS>(false)
{}

void flamethrower::Update(F32 dt)
{
    time -= dt;

    F32 length_mod = length * length_modifier / 6.0f;

    flamethrower_config.max_life = 0.65f * length_mod;
    flamethrower_config.min_life = 0.3f * length_mod;

    fire_trail::emit(position, direction, emit_remaining, g_O3, dt, NULL, &flamethrower_config);
    collision_emit(position, direction, g_O3, dt);
    collision_update(dt);
    collide();
}

void flamethrower::collide()
{
    collision_particle* p = coll_particle;
    collision_particle* end = coll_particle + max_coll_particle;

    while (p != end) {
        if (p->life <= 0.0f) {
            p++;
            continue;
        }

        sphere_damage(NULL, p->pos, damage_radius * radius_modifier, damage, 0, knockback, 1.0f, zHS_EXPLOSION, zHT_GENERAL);

        if (draw_damage) {
            xDrawSetColor(g_RED);
            xDrawSphere(&p->pos, damage_radius * radius_modifier);
        }

        p++;
    }
}

void flamethrower::collision_emit(const xVec3& position, const xVec3& direction, const xVec3& velocity, F32 dt)
{
    xFIX_NAN_VEC3_L(245, (xVec3&)direction);
    F32 time_passed = coll_emit_remaining / flamethrower_config.emit_rate;
    coll_emit_remaining += coll_emit_rate * dt;
    dt -= time_passed;

    collision_particle* p = coll_particle;
    collision_particle* end = coll_particle + max_coll_particle;

    while (coll_emit_remaining > 1.0f) {
        while (p->life > 0.0f && p < end) p++;

        if (p >= end) {
            break;
        }

        p->size = flamethrower_config.max_size;
        p->vel.Scale(direction, flamethrower_config.start_speed);

        p->size += flamethrower_config.size_delta * dt;
        p->life = flamethrower_config.max_life;

        F32 vel_length = p->vel.length();
        if (vel_length != 0.0f) {
            p->vel.Scale(MAX(vel_length - flamethrower_config.slow * dt, 0.0f) / vel_length);
        }
        xFIX_NAN_VEC3_L(273, p->vel);

        p->pos.AddScale(position, velocity, time_passed);
        p->pos.AddScale(p->pos, p->vel, dt);

        dt -= 1.0f / flamethrower_config.emit_rate;
        time_passed += 1.0f / flamethrower_config.emit_rate;
        coll_emit_remaining -= 1.0f;
        p++;
    }
}

void flamethrower::collision_update(F32 dt)
{
    collision_particle* p = coll_particle;
    collision_particle* end = coll_particle + max_coll_particle;

    while (p != end) {
        if (p->life <= 0.0f) {
            p++;
            continue;
        }

        p->life -= dt;

        xFIX_NAN_VEC3_L(300, p->vel);
        F32 vel_length = p->vel.length();
        if (vel_length != 0.0f) {
            p->vel.Scale(MAX(vel_length - flamethrower_config.slow * dt, 0.0f) / vel_length);
        }
        xFIX_NAN_VEC3_L(305, p->vel);
        p->pos.AddScale(p->vel, dt);
        p->size += flamethrower_config.size_delta * dt;

        p++;
    }
}

xTWEAKABLE S32 NUM_ANIM_TEXTURES = 32;
xTWEAKABLE S32 DO_COLLISION = 1;

FlameThrowerCollisionInfo flameThrowerCollisionInfo;
RwTexture* particleTex;

void zFlameThrower::operator delete(void* mem)
{
    zFlameThrowerMgr* mgr = zFlameThrowerMgr::Get();
    mgr->FreeMem((zFlameThrower*)mem);
}

#if DEBUG || RELEASE
DECOMP_FORCEACTIVE("xVec3.h", "len2 > 0.f");
#endif

zFlameThrower::~zFlameThrower()
{
    RemoveTweaks(count);
}

inline bool zFlameThrower::IsMgrUpdate()
{
    return doMgrUpdate;
}

inline bool zFlameThrower::IsShutDown()
{
    return isShutDown;
}

void zFlameThrower::Update(F32 dt, xVec3 velocity)
{
    isCulled = Cull();

    if (enabled) {
        UpdateParticles(dt, velocity);

        if (!isCulled) {
            UpdatePTankPool();
        }

        if (DO_COLLISION) {
            UpdateCollision();
        }

        doRender = true;
    } else {
        doRender = false;
    }
}

xTWEAKABLE F32 FLAMETHROWER_FADE_DIST = 70.0f;
xTWEAKABLE F32 FLAMETHROWER_CULL_DIST = 100.0f;

bool zFlameThrower::Cull()
{
    xMat4x3 mat = zCamGetMatrix();
    xVec3 pos = emitterMat.pos;
    F32 dist2 = xVec3Dist2(&pos, &mat.pos);

    if (dist2 > xsqr(FLAMETHROWER_CULL_DIST)) {
        return true;
    }

    if (dist2 > xsqr(FLAMETHROWER_FADE_DIST)) {
        cullFade = 1.0f - (dist2 - xsqr(FLAMETHROWER_FADE_DIST)) / (xsqr(FLAMETHROWER_CULL_DIST) - xsqr(FLAMETHROWER_FADE_DIST));
    } else {
        cullFade = 1.0f;
    }

    return false;
}

DECOMP_FORCEACTIVE(
    "FX|FlameThrower%d|",
    "Enable",
    "Do Collision",
    "Spring Speed Pos",
    "Spring Speed Quat",
    "Particle_a_gravity",
    "Particle_a_friction",
    "Particle_a_emitrate",
    "Particle_a_animrate",
    "Particle_a_speed",
    "Particle_a_life",
    "Particle_a_startsize",
    "Particle_a_start",
    "Particle_a_sizeinc",
    "Particle_a_upvel",
    "Particle_a_ExpRange",
    "Particle_a_ExpShift",
    "Particle_a_fadetime",
    "Particle_a_alpha",
    "Particle_b_prob",
    "Particle_b_gravity",
    "Particle_b_friction",
    "Particle_b_emitrate",
    "Particle_b_animrate",
    "Particle_b_speed",
    "Particle_b_life",
    "Particle_b_life_range",
    "Particle_b_startsize",
    "Particle_b_upvel",
    "Particle_b_upvel_range",
    "Particle_b_ExpRange",
    "Particle_b_ExpShift",
    "Particle_a_extend",
    "Particle_b_fadetime",
    "Particle_b_alpha"
);

void zFlameThrower::RemoveTweaks(U32 number)
{
    char name[64];
    sprintf(name, "FX|FlameThrower%d", number);
    xTWEAK_REMOVE(name);
}

void zFlameThrower::UpdatePTankPool()
{
    ptank_pool__pos_color_size_uv2 pool;
    pool.rs.texture = particleTex;
    pool.rs.src_blend = rwBLENDSRCALPHA;
    pool.rs.dst_blend = rwBLENDONE;
    pool.rs.flags = 0;
    pool.reset();

    S32 p = 0;
    while (p < FLAMETHROWER_MAX_PARTICLES) {
        FTParticle& particle = particles[p];
        if (particle.isActive) {
            F32 u, v;

            xASSERT_L(845, ((U32)&particle.pos & 0xf) == 0);

            xIF_SPHERE_VISIBLE(particle.pos.m_RwV3d, 1.0f) {
                pool.next();
                if (!pool.valid()) {
                    break;
                }

                *pool.pos = particle.pos;
                *pool.color = particle.col;
                pool.size->assign(particle.w, particle.h);

                u = (particle.animFrame & 7) / 8.0f;
                v = ((particle.animFrame >> 3) & 7) / 4.0f;

                pool.uv[0].assign(u, v);
                pool.uv[1].assign(u + 0.125f, v + 0.25f);
            }
        }
        p++;
    }

    pool.flush();
}

F32 zFlameThrower::get_collide_distance(const xVec3& position, const xVec3& direction)
{
    xRay3 ray;
    ray.origin = position;
    ray.dir = direction;
    ray.min_t = 0.0f;
    ray.max_t = 20.0f;
    ray.flags = XRAY3_USE_MIN | XRAY3_USE_MAX;

    xCollis collision_record;
    collision_record.flags = 0;
    collision_record.dist = HUGE;
    collision_record.optr = NULL;
    collision_record.mptr = NULL;

    xRayHitsSceneFlags(globals.sceneCur, &ray, &collision_record, k_XENT_COLLTYPE_NPC, k_XENT_COLLTYPE_ENV);

    if (collision_record.flags & k_HIT_IT) {
        return collision_record.dist;
    }

    return HUGE;
}

void zFlameThrower::UpdateParticles(F32 dt, xVec3 velocity)
{
    xMat4x3& mat = emitterMat;

    F32 collide_distance = get_collide_distance(mat.pos, mat.at);

    bool isActive = false;

    emitTimeB += dt;

    for (S32 p = 0; p < FLAMETHROWER_MAX_PARTICLES; p++) {
        FTParticle& particle = particles[p];

        if (particle.isActive) {
            particle.life -= dt;

            F32 use_dt = CLAMP(dt, 0.0f, particle.life);
            isActive = true;

            if (particle.freeze_time > 0.0f) {
                particle.pos.AddScale(particle.vel, use_dt);
            }

            particle.vel.y -= particle.gravity * use_dt;
            particle.vel.AddScale(particle.vel, -cfg.PARTICLE_A_FRICTION * use_dt);

            F32 time = MAX(0.0f, 1.0f - particle.life / particle.lifeAtStart);

            F32 size;
            if (particle.type == TYPE_B) {
                size = particle.startSize + xexp(time * cfg.PARTICLE_B_EXPRANGE + cfg.PARTICLE_B_EXPSHIFT);
            }
            else if (particle.isExtendedTime) {
                size = particle.extendedStartSize + xexp(time * cfg.PARTICLE_A_EXPRANGE + cfg.PARTICLE_A_EXPSHIFT);
            } else {
                size = particle.startSize + xexp(time * cfg.PARTICLE_A_EXPRANGE + cfg.PARTICLE_A_EXPSHIFT);
            }

            U8 alpha;
            if (particle.type == TYPE_A) {
                if (particle.isExtendedTime) {
                    xASSERT_L(960, (cfg.PARTICLE_A_FADETIME - 1.0f) + 1.0f);
                    alpha = cullFade * (cfg.PARTICLE_A_ALPHA * (1.0f + (1.0f - cfg.PARTICLE_A_FADETIME) / (cfg.PARTICLE_A_FADETIME - 1.0f)));
                }
                else if (time < cfg.PARTICLE_A_FADETIME) {
                    alpha = cfg.PARTICLE_A_ALPHA * cullFade;
                } else {
                    xASSERT_L(971, (cfg.PARTICLE_A_FADETIME - 1.0f) + 1.0f);
                    alpha = cullFade * (cfg.PARTICLE_A_ALPHA * (1.0f + (time - cfg.PARTICLE_A_FADETIME) / (cfg.PARTICLE_A_FADETIME - 1.0f)));
                }
            }
            else if (time < cfg.PARTICLE_B_FADETIME) {
                alpha = cfg.PARTICLE_B_ALPHA * cullFade;
            } else {
                alpha = cullFade * (cfg.PARTICLE_B_ALPHA * (1.0f + (time - cfg.PARTICLE_B_FADETIME) / (cfg.PARTICLE_B_FADETIME - 1.0f)));
            }

            if (particle.type == TYPE_B) {
                if (particle.life <= 0.0f) {
                    particle.isActive = false;
                } else {
                    particle.life -= dt;
                    particle.freeze_time -= dt;
                }
            }
            else if (particle.life <= 0.0f) {
                if (!particle.isExtendedTime) {
                    if (emitTimeB > 0.0f) {
                        particle.type = TYPE_B;
                        emitTimeB -= 1.0f / cfg.PARTICLE_B_EMITRATE;

                        F32 vel_length = particle.vel.length();
                        if (vel_length > 0.0f)
                            particle.vel /= vel_length;
                        else
                            particle.vel = g_O3;

                        particle.vel *= cfg.PARTICLE_B_SPEED;
                        particle.vel.y = cfg.PARTICLE_B_UPVEL + cfg.PARTICLE_B_UPVEL_RANGE * xurand();
                        particle.vel.x += velocity.x;
                        particle.vel.y += velocity.y;
                        particle.vel.z += velocity.z;
                        particle.pos.AddScale(particle.vel, -particle.life);

                        F32 life = cfg.PARTICLE_B_LIFE * length + cfg.PARTICLE_B_LIFE_RANGE * (2.0f * (xurand() - 0.5f));
                        particle.freeze_time = collide_distance / cfg.PARTICLE_B_SPEED - 0.2f;
                        particle.freeze_time += particle.life;
                        particle.life += life;
                        particle.lifeAtStart = life;
                        particle.animFrame = 0;
                        particle.animTime = 1.0f / cfg.PARTICLE_B_ANIMRATE;
                        particle.startSize = cfg.PARTICLE_B_STARTSIZE;
                        particle.isExpSizeIncrease = true;
                        particle.gravity = cfg.PARTICLE_B_GRAVITY;
                        particle.isExtendedTime = false;
                    } else {
                        particle.isExtendedTime = true;
                        particle.extendedStartSize = particle.startSize + xexp(time * cfg.PARTICLE_A_EXPRANGE + cfg.PARTICLE_A_EXPSHIFT);
                        particle.life = cfg.PARTICLE_A_EXTEND;
                    }
                } else {
                    particle.isActive = false;
                }
            }

            particle.w = particle.h = size;
            particle.col.a = alpha;

            if (particle.type == TYPE_B) {
                particle.animTime -= dt;
                if (particle.animTime <= 0.0f) {
                    particle.animTime += 1.0f / cfg.PARTICLE_A_ANIMRATE;
                    particle.animFrame++;
                    if (particle.animFrame == NUM_ANIM_TEXTURES) {
                        particle.animFrame = 0;
                    }
                }
            }
        }
    }

    if (doShutDown && !isActive) {
        isShutDown = true;
    }

    velLast.x = 0.0f;
    velLast.y = cfg.PARTICLE_A_UPVEL;
    velLast.z = cfg.PARTICLE_A_SPEED;
    xMat3x3RMulVec(&velLast, &matLast, &velLast);
    posLast = matLast.pos;

    if (!doShutDown) {
        S32 count = 0;
        F32 diffTime;
        FTParticle* particle = particles;
        FTParticle* end = particle + FLAMETHROWER_MAX_PARTICLES;
        F32 t;
        xVec3 pos;

        totalTime += dt;
        while (emitTimeA < totalTime) {
            while (particle != end && particle->isActive) {
                particle++;
            }

            if (particle == end) {
                xASSERT_L(1110, 0);
                break;
            }

            diffTime = totalTime - emitTimeA;

            if (!particle->isActive) {
                particle->vel.x = 0.0f;
                particle->vel.y = cfg.PARTICLE_A_UPVEL;
                particle->vel.z = cfg.PARTICLE_A_SPEED;
                xMat3x3RMulVec(&particle->vel, &mat, &particle->vel);
                particle->vel.x += velocity.x;
                particle->vel.y += velocity.y;
                particle->vel.z += velocity.z;

                t = diffTime / dt;
                particle->vel.Lerp(velLast, particle->vel, t);
                pos.Lerp(posLast, mat.pos, t);
                particle->pos.AddCombine(particle->vel, diffTime - dt, velocity, dt);

                particle->col = color;

                particle->life = cfg.PARTICLE_A_LIFE * length - diffTime;
                particle->lifeAtStart = cfg.PARTICLE_A_LIFE * length;
                particle->animFrame = 2;
                particle->animTime = 1.0f / cfg.PARTICLE_A_ANIMRATE;
                particle->startSize = cfg.PARTICLE_A_STARTSIZE;
                particle->isExpSizeIncrease = false;
                particle->gravity = cfg.PARTICLE_A_GRAVITY;
                particle->type = TYPE_A;
                particle->freeze_time = HUGE;
                particle->isExtendedTime = false;
                particle->isActive = true;
            }

            emitTimeA += 1.0f / cfg.PARTICLE_A_EMITRATE;
        }
    }

    matLast = emitterMat;
}

void zFlameThrower::UpdateCollision()
{
    xBound bound;
    xMat4x3 mat;

    bound.type = k_XBOUNDTYPE_OBB;

    for (S32 p = 0; p < FLAMETHROWER_MAX_PARTICLES - 1; p += 3) {
        FTParticle& particle = particles[p];
        if (particle.isActive) {
            flameThrowerCollisionInfo.hitDir = particle.vel;
            xMat3x3LookVec3(mat, flameThrowerCollisionInfo.hitDir);
            bound.mat = &mat;
            bound.mat->pos = particle.pos;

            F32 width = particle.w / 5.0f, height = particle.h / 5.0f;

            bound.box.box.upper.x = width;
            bound.box.box.upper.y = width;
            bound.box.box.upper.z = height;
            bound.box.box.lower.x = -width;
            bound.box.box.lower.y = -width - 0.5f;
            bound.box.box.lower.z = 0.0f;

            Collide(bound);
        }
    }
}

void zFlameThrower::Collide(const xBound& bound)
{
    for (S32 i = 0; i < CURPLAYERS.size(); i++) {
        if (xSphereHitsBound(CURPLAYERS[i]->bound.sph, bound)) {
            CollisionCB(*CURPLAYERS[i]);
        }
    }
}

bool zFlameThrower::CollisionCB(xEnt& ent)
{
    xVec3 dir = flameThrowerCollisionInfo.hitDir;
    dir.y = 0.0f;
    dir.normalize();
    dir *= 4.0f;

    zCombatDamage(&ent, zCombatDamageInfo(NULL, 10, zHS_MELEE_MID, zHT_GENERAL, dir, xVec3::m_Null, xVec3::m_Null, 0));

    return true;
}

zFlameThrowerMgr* zFlameThrowerMgr::flameThrowerMgr;

inline zFlameThrowerMgr* zFlameThrowerMgr::Get()
{
    if (!flameThrowerMgr) {
        flameThrowerMgr = new (eMemStaticType_0, eMemMgrTag_FlameThrower) zFlameThrowerMgr;
        particleTex = (RwTexture*)xSTFindAsset(xStrHash("FlameThrowerAnims"), NULL);
        if (xglobals->fromLauncher) xASSERT_L(1313, particleTex);
    }
    return flameThrowerMgr;
}

#if DEBUG || RELEASE
DECOMP_FORCEACTIVE(
    "flameThrowerMgr == NULL",
    "Attempted to create the flame thrower manager when it has already been created"
);
#endif

void zFlameThrowerMgr::Remove()
{
    if (flameThrowerMgr) {
        flameThrowerMgr = NULL;
    }
}

void zFlameThrowerMgr::Reset()
{
    if (flameThrowerMgr) {
        while (flameThrowerMgr->usedList) {
            flameThrowerMgr->FreeMem(flameThrowerMgr->usedList);
        }
    }
}

zFlameThrowerMgr::zFlameThrowerMgr()
{
    isFirstGet = true;
}

#if DEBUG || RELEASE
DECOMP_FORCEACTIVE(
    "mem != NULL",
    "Out of memory for flamethrower",
    "freeList != NULL",
    "Too many flame throwers active at the same time"
);
#endif

void zFlameThrowerMgr::FreeMem(zFlameThrower* mem)
{
    xASSERT_MSG_L(1458, usedList != NULL, "usedList != NULL");

    if (mem->next) {
        mem->next->prev = mem->prev;
    }

    if (mem->prev) {
        mem->prev->next = mem->next;
    } else {
        usedList = mem->next;
    }

    if (freeList) {
        freeList->prev = mem;
    }

    mem->prev = NULL;
    mem->next = freeList;
    freeList = mem;
}

void zFlameThrowerMgr::Update(F32 dt)
{
    if (flameThrowerMgr) {
        flameThrowerMgr->_Update(dt);
    }
}

void zFlameThrowerMgr::_Update(F32 dt)
{
    zFlameThrower* flameThrower = usedList;

    while (flameThrower) {
        if (flameThrower->IsMgrUpdate()) {
            xVec3 velocity = g_O3;
            flameThrower->Update(dt, velocity);

            zFlameThrower* mem = flameThrower;
            flameThrower = flameThrower->next;
            if (mem->IsShutDown()) {
                delete mem;
            }
        } else {
            flameThrower = flameThrower->next;
        }
    }
}
