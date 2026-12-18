#include "xCommon.h"
#include "zFire.h"

#include "xCam.h"
#include "xCollideSweptSphere.h"
#include "xDebugTweak.h"
#include "xFXHighDynamicRange.h"
#include "xGrid.h"
#include "xIM.h"
#include "xParticleBatch.h"
#include "xPtankPool.h"
#include "xRand.h"
#include "xRenderState.h"
#include "xScreenWarp.h"
#include "xSndMgr.h"
#include "xstransvc.h"
#include "xTransient.h"
#include "xutil.h"
#include "zBase.h"
#include "zCheat.h"
#include "zEntSimpleObj.h"
#include "zExplosion.h"
#include "zGlobals.h"
#include "zGrid.h"
#include "zHashes.h"
#include "zParticleCustom.h"
#include "zPlatform.h"
#include "zPlayer.h"
#include "zRenderState.h"
#include "zScene.h"
#include "zSmoke.h"
#include "zTransient.h"

#include "decomp.h"

#include <string.h>

namespace {

    namespace tweak {

        xTWEAKABLE F32 alpha = 0.85f;
        xTWEAKABLE F32 flame_tall_width = 2.0f;
        xTWEAKABLE F32 flame_tall_height = 6.0f;
        xTWEAKABLE F32 flame_short_width = 2.0f;
        xTWEAKABLE F32 flame_short_height = 1.5f;
        xTWEAKABLE F32 rand_offset = 0.0f;
        xTWEAKABLE F32 overlap_max = 0.75f;
        xTWEAKABLE F32 overlap_normal = 1.0f;
        xTWEAKABLE F32 heat_spread_radius = 2.0f;
        xTWEAKABLE F32 heat_spread_factor = 0.05f;
        xTWEAKABLE F32 shrink_heat = 0.25f;
        xTWEAKABLE F32 hot = 0.25f;
        xTWEAKABLE F32 card_frame_rate = 30.0f;
        xTWEAKABLE F32 heat_decay = 1.0f;
        xTWEAKABLE F32 heat_rate_death = 0.25f;
        xTWEAKABLE F32 heat_rate_growth = 1.0f;
        xTWEAKABLE F32 heat_rate_decay = 0.3f;
        xTWEAKABLE F32 heat_rate_spread = 1.0f;
        xTWEAKABLE F32 heat_growth_max = 0.5f;
        xTWEAKABLE F32 blend_rate_down = 2.0f;
        xTWEAKABLE F32 blend_rate_up = 4.0f;
        xTWEAKABLE F32 ground_dist_max = 10.0f;
        xTWEAKABLE F32 ground_dist_bias = 0.1f;
        xTWEAKABLE F32 ground_max_tilt = M_SQRT1_2;
        xTWEAKABLE F32 clip_scale_radius = 2.0f;
        xTWEAKABLE F32 reblast_delay = 0.25f;
        xTWEAKABLE S32 brightness = 20;

        namespace smoke {

            xTWEAKABLE U32 emitter = HASH_FIRE_SMOKE_EMITTER;
            xTWEAKABLE F32 emit_radius = 0.2f;
            xTWEAKABLE F32 rate_scale_heat = 4.0f;
            xTWEAKABLE F32 rate_scale_dheat = 30.0f;
            xTWEAKABLE F32 rate_max = 40.0f;
            xTWEAKABLE F32 emit_width = 0.2f;
            xTWEAKABLE F32 y_min = -0.2f;
            xTWEAKABLE F32 y_max = 0.0f;
            xTWEAKABLE F32 vel_min = 1.2f;
            xTWEAKABLE F32 vel_max = 1.4f;
            xTWEAKABLE F32 life_min = 1.3f;
            xTWEAKABLE F32 life_max = 1.5f;
            xTWEAKABLE F32 size_min = 0.6f;
            xTWEAKABLE F32 size_max = 0.8f;

        }

        namespace wisp {

            xTWEAKABLE U32 texture = 0;
            xTWEAKABLE F32 emit_rate = 5.0f;
            xTWEAKABLE F32 emit_radius = 0.2f;
            xTWEAKABLE F32 size_min = 0.2f;
            xTWEAKABLE F32 size_max = 0.3f;
            xTWEAKABLE F32 vel_dir_vary = 20.0f;
            xTWEAKABLE F32 vel_dir_ymin = 0.8660254f; // 0.8660254f = cos(30 degrees)
            xTWEAKABLE F32 vel_min = 2.5f;
            xTWEAKABLE F32 vel_max = 3.0f;
            xTWEAKABLE F32 life_min = 0.6f;
            xTWEAKABLE F32 life_max = 0.8f;
            xTWEAKABLE F32 growth = 1.5f;
            xTWEAKABLE F32 rot_vel_min = DEG2RAD(360.0f);
            xTWEAKABLE F32 rot_vel_max = DEG2RAD(1560.0f);

        }

        namespace warp {

            xTWEAKABLE F32 intensity = 1.0f;
            xTWEAKABLE F32 freq = 1.0f;

        }

        namespace flaming_feet {

            xTWEAKABLE bool active = false;
            xTWEAKABLE bool grounded = true;
            xTWEAKABLE F32 radius = 0.3f;
            xTWEAKABLE F32 fuel = 3.0f;

        }

        namespace debug {

            xTWEAKABLE bool render_fire = true;
            xTWEAKABLE bool render_clipped_tris = false;

        }

    }

    void refresh_smoke_emitter();
    void refresh_wisp_system();

    namespace tweak {

#if DEBUG || RELEASE
        void tweak_cos_to_deg(const tweak_info&, void* value)
        {
            F32& f = *(F32*)value;
            f = RAD2DEG(xacos(f));
        }
        void tweak_deg_to_cos(const tweak_info&, void* value)
        {
            F32& f = *(F32*)value;
            f = icos(DEG2RAD(f));
        }
        void on_refresh_smoke_emitter(const tweak_info&)
        {
            refresh_smoke_emitter();
        }
        void on_refresh_wisp_system(const tweak_info&)
        {
            refresh_wisp_system();
        }
        void on_change_wisp_vel_dir_vary(const tweak_info&)
        {
            wisp::vel_dir_ymin = icos(DEG2RAD(wisp::vel_dir_vary));
        }

        void add_tweaks(const char* prefix)
        {
            static const tweak_callback cb_deg_cos = { NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, tweak_cos_to_deg, tweak_deg_to_cos };
            static const tweak_callback cb_refresh_smoke_emitter = { on_refresh_smoke_emitter };
            static const tweak_callback cb_refresh_wisp_system = { on_refresh_wisp_system };
            static const tweak_callback cb_wisp_vel_dir_vary = { on_change_wisp_vel_dir_vary };

            xAUTOTWEAK_VAR(prefix, alpha, 0.0f, 1.0f, NULL, NULL, 0, true);
            xAUTOTWEAK_VAR(prefix, flame_tall_width, 0.0f, 100.0f, NULL, NULL, 0, true);
            xAUTOTWEAK_VAR(prefix, flame_tall_height, 0.0f, 100.0f, NULL, NULL, 0, true);
            xAUTOTWEAK_VAR(prefix, flame_short_width, 0.0f, 100.0f, NULL, NULL, 0, true);
            xAUTOTWEAK_VAR(prefix, flame_short_height, 0.0f, 100.0f, NULL, NULL, 0, true);
            xAUTOTWEAK_VAR(prefix, rand_offset, 0.0f, 1.0f, NULL, NULL, 0, true);
            xAUTOTWEAK_VAR(prefix, overlap_max, 0.1f, 10.0f, NULL, NULL, 0, true);
            xAUTOTWEAK_VAR(prefix, overlap_normal, 0.1f, 10.0f, NULL, NULL, 0, true);
            xAUTOTWEAK_VAR(prefix, heat_spread_radius, 0.0f, 10.0f, NULL, NULL, 0, true);
            xAUTOTWEAK_VAR(prefix, heat_spread_factor, 0.0f, 1.0f, NULL, NULL, 0, true);
            xAUTOTWEAK_VAR(prefix, shrink_heat, 0.0f, 1.0f, NULL, NULL, 0, true);
            xAUTOTWEAK_VAR(prefix, hot, 0.0f, 1.0f, NULL, NULL, 0, true);
            xAUTOTWEAK_VAR(prefix, card_frame_rate, 0.0f, 10000.0f, NULL, NULL, 0, true);
            xAUTOTWEAK_VAR(prefix, heat_decay, 0.0f, 1e9f, NULL, NULL, 0, true);
            xAUTOTWEAK_VAR(prefix, heat_rate_death, 0.0f, 10000.0f, NULL, NULL, 0, true);
            xAUTOTWEAK_VAR(prefix, heat_rate_growth, 0.0f, 10000.0f, NULL, NULL, 0, true);
            xAUTOTWEAK_VAR(prefix, heat_rate_decay, 0.0f, 10000.0f, NULL, NULL, 0, true);
            xAUTOTWEAK_VAR(prefix, heat_rate_spread, 0.0f, 10000.0f, NULL, NULL, 0, true);
            xAUTOTWEAK_VAR(prefix, heat_growth_max, 0.0f, 10000.0f, NULL, NULL, 0, true);
            xAUTOTWEAK_VAR(prefix, blend_rate_down, 0.0f, 10000.0f, NULL, NULL, 0, true);
            xAUTOTWEAK_VAR(prefix, blend_rate_up, 0.0f, 10000.0f, NULL, NULL, 0, true);
            xAUTOTWEAK_VAR(prefix, ground_dist_max, 0.0f, 10000.0f, NULL, NULL, 0, true);
            xAUTOTWEAK_VAR(prefix, ground_dist_bias, 0.0f, 1.0f, NULL, NULL, 0, true);
            xAUTOTWEAK_VAR(prefix, ground_max_tilt, 0.0f, 89.0f, &cb_deg_cos, NULL, 0, true);
            xAUTOTWEAK_VAR(prefix, clip_scale_radius, 0.1f, 10.0f, NULL, NULL, 0, true);
            xAUTOTWEAK_VAR(prefix, reblast_delay, 0.0f, 1e9f, NULL, NULL, 0, true);
            xAUTOTWEAK_VAR(prefix, brightness, 0, 255, NULL, NULL, 0, true);

            const char** smoke_emitter_labels;
            const U32* smoke_emitter_ids;
            U32 smoke_emitters = zSceneGetWidgetTweakMap(smoke_emitter_labels, smoke_emitter_ids, eBaseTypeSmokeEmitter);

            xAUTOTWEAK_SELECT_VAR(prefix, smoke::emitter, smoke_emitter_labels, smoke_emitter_ids, smoke_emitters, &cb_refresh_smoke_emitter, NULL, 0, true);
            xAUTOTWEAK_VAR(prefix, smoke::emit_radius, 0.0f, 100.0f, NULL, NULL, 0, true);
            xAUTOTWEAK_VAR(prefix, smoke::rate_scale_heat, 0.0f, 100000.0f, NULL, NULL, 0, true);
            xAUTOTWEAK_VAR(prefix, smoke::rate_scale_dheat, 0.0f, 100000.0f, NULL, NULL, 0, true);
            xAUTOTWEAK_VAR(prefix, smoke::rate_max, 0.0f, 100000.0f, NULL, NULL, 0, true);
            xAUTOTWEAK_VAR(prefix, smoke::emit_width, 0.0f, 100000.0f, NULL, NULL, 0, true);
            xAUTOTWEAK_VAR(prefix, smoke::y_min, -100000.0f, 100000.0f, NULL, NULL, 0, true);
            xAUTOTWEAK_VAR(prefix, smoke::y_max, -100000.0f, 100000.0f, NULL, NULL, 0, true);
            xAUTOTWEAK_VAR(prefix, smoke::vel_min, -100000.0f, 100000.0f, NULL, NULL, 0, true);
            xAUTOTWEAK_VAR(prefix, smoke::vel_max, -100000.0f, 100000.0f, NULL, NULL, 0, true);
            xAUTOTWEAK_VAR(prefix, smoke::life_min, 0.0f, 100000.0f, NULL, NULL, 0, true);
            xAUTOTWEAK_VAR(prefix, smoke::life_max, 0.0f, 100000.0f, NULL, NULL, 0, true);
            xAUTOTWEAK_VAR(prefix, smoke::size_min, 0.0f, 100000.0f, NULL, NULL, 0, true);
            xAUTOTWEAK_VAR(prefix, smoke::size_max, 0.0f, 100000.0f, NULL, NULL, 0, true);

            const char** texture_labels;
            const U32* texture_ids;
            U32 textures = zSceneGetTextureTweakMap(texture_labels, texture_ids);
            xAUTOTWEAK_SELECT_VAR(prefix, wisp::texture, texture_labels, texture_ids, textures, &cb_refresh_wisp_system, NULL, 0, true);
            xAUTOTWEAK_VAR(prefix, wisp::emit_rate, 0.0f, 100.0f, NULL, NULL, 0, true);
            xAUTOTWEAK_VAR(prefix, wisp::emit_radius, 0.0f, 100.0f, NULL, NULL, 0, true);
            xAUTOTWEAK_VAR(prefix, wisp::size_min, 0.01f, 100.0f, NULL, NULL, 0, true);
            xAUTOTWEAK_VAR(prefix, wisp::size_max, 0.01f, 100.0f, NULL, NULL, 0, true);
            xAUTOTWEAK_VAR(prefix, wisp::vel_dir_vary, 0.0f, 180.0f, &cb_wisp_vel_dir_vary, NULL, 0, true);
            xAUTOTWEAK_VAR(prefix, wisp::vel_min, 0.0f, 100000.0f, NULL, NULL, 0, true);
            xAUTOTWEAK_VAR(prefix, wisp::vel_max, 0.0f, 100000.0f, NULL, NULL, 0, true);
            xAUTOTWEAK_VAR(prefix, wisp::life_min, 0.01f, 100.0f, NULL, NULL, 0, true);
            xAUTOTWEAK_VAR(prefix, wisp::life_max, 0.01f, 100.0f, NULL, NULL, 0, true);
            xAUTOTWEAK_VAR(prefix, wisp::growth, 0.0f, 100.0f, NULL, NULL, 0, true);
            xAUTOTWEAK_VAR(prefix, wisp::rot_vel_min, -1e9f, 1e9f, &cb_tweak_convert_degrees, NULL, 0, true);
            xAUTOTWEAK_VAR(prefix, wisp::rot_vel_max, -1e9f, 1e9f, &cb_tweak_convert_degrees, NULL, 0, true);

            xAUTOTWEAK_VAR(prefix, warp::intensity, 0.0f, 100000.0f, NULL, NULL, 0, true);
            xAUTOTWEAK_VAR(prefix, warp::freq, -100000.0f, 100000.0f, NULL, NULL, 0, true);

            xAUTOTWEAK_BOOL_VAR(prefix, flaming_feet::active, NULL, NULL, 0, true);
            xAUTOTWEAK_BOOL_VAR(prefix, flaming_feet::grounded, NULL, NULL, 0, true);
            xAUTOTWEAK_VAR(prefix, flaming_feet::radius, 0.0f, 10.0f, NULL, NULL, 0, true);
            xAUTOTWEAK_VAR(prefix, flaming_feet::fuel, 0.0f, 1e9f, NULL, NULL, 0, true);

            xAUTOTWEAK_BOOL_VAR(prefix, debug::render_fire, NULL, NULL, 0, true);
            xAUTOTWEAK_BOOL_VAR(prefix, debug::render_clipped_tris, NULL, NULL, 0, true);
        }
#else
        void add_tweaks(const char*) {}
#endif

    }

}

namespace zFire {

    bool _enabled;
    bool frame_changed;
    zFlame* flames;
    U32 flames_size;
    U32 flames_used;

    struct card_info
    {
        U32 textures;
        const char* format;
        S32 start_index;
        S32 rows;
        S32 cols;
        F32 bias_v0;
        F32 bias_v1;
    };

    static const card_info short_card_info = { 1, "FireShort_4volume", 0, 8, 4, 1.0f / 128.0f, -1.0f / 512.0f };
    static const card_info tall_card_info = { 1, "FireLong4Volume", 0, 8, 4, 1.0f / 1024.0f, 0.0f };

}

#define MAX_IM_FLAMES 64 // GUESSED NAME

namespace {

    RwTexture* face_texture;
    RwTexture* floor_texture;
    F32 anim_frame_time;
    S32 anim_frame;
    zFlame* im_flames[MAX_IM_FLAMES];
    S32 im_flames_size;
    S32 last_brightness;
    S32 last_background_glow;

    struct cb_flame_sphere_check
    {
        zFlame** found;
        U32 max_found;
        const xVec3* loc;
        F32 r;
        U32 total;

        cb_flame_sphere_check(zFlame** found, U32 max_found, const xVec3& loc, F32 r) : found(found), max_found(max_found), loc(&loc), r(r), total(0) {}
        bool operator()(xSpacePartitionTree2D::entry_data* entry)
        {
            if (entry->type != k_ZTRANSIENT_TYPE_FLAME) {
                return true;
            }
            if (total >= max_found) return false;
            zFlame* flame = (zFlame*)entry->value;
            xVec3 offset = *loc;
            offset -= flame->mat.pos;
            F32 max_dist = r + flame->radius;
            F32 dist2 = offset.length2();
            if (dist2 <= xsqr(max_dist)) {
                found[total] = flame;
                total++;
            }
            return total < max_found;
        }
    };
    struct cb_flame_circle_check
    {
        zFlame** found;
        U32 max_found;
        F32 x;
        F32 z;
        F32 r;
        U32 total;
        cb_flame_circle_check(zFlame** found, U32 max_found, F32 x, F32 z, F32 r) : found(found), max_found(max_found), x(x), z(z), r(r), total(0) {}
        bool operator()(xSpacePartitionTree2D::entry_data* entry)
        {
            if (entry->type != k_ZTRANSIENT_TYPE_FLAME) {
                return true;
            }
            if (total >= max_found) return false;
            zFlame* flame = (zFlame*)entry->value;
            F32 dx = x - flame->mat.pos.x;
            F32 dz = z - flame->mat.pos.z;
            F32 max_dist = r + flame->radius;
            F32 dist2 = xsqr(dx) + xsqr(dz);
            if (dist2 <= xsqr(max_dist)) {
                found[total] = flame;
                total++;
            }
            return total < max_found;
        }
    };
    zSmokeEmitter* smoke_emitter;
    RwTexture* wisp_texture;
    S32 wisp_system_id;
    S32 spawn_explosion_type;
    void refresh_smoke_emitter()
    {
        smoke_emitter = tweak::smoke::emitter == 0 ? NULL : (zSmokeEmitter*)zSceneFindObject(tweak::smoke::emitter);
    }

    zFlame* alloc_flame()
    {
        if (zFire::flames_used >= zFire::flames_size)
            return NULL;
        zFlame& flame = zFire::flames[zFire::flames_used];
        zFire::flames_used++;
        return &flame;
    }

    void free_flame(zFlame& flame)
    {
        zFire::flames_used--;
        zFlame* moved = zFire::flames + zFire::flames_used;
        if (&flame != moved) {
            flame = *moved;
            flame.relink_nearby(moved);

            flame.h.node->value = &flame;
        }
    }

    void create_anim(card_animator& anim, const zFire::card_info& info, U32 reserve); // UNUSED

#if DEBUG || RELEASE
    DECOMP_FORCEACTIVE("zFire.cpp", "(textures != 0)", "%s", "Out of Memory", "textures[j] != 0", "Could not find texture: %s", "(cells != 0)", iDebugBreak)
#else
    DECOMP_FORCEFLOAT(30.0f)
#endif

    void spread_heat(F32 dt)
    {
        F32 spread_delta = dt * tweak::heat_rate_spread;
        zFlame* flame = zFire::flames;
        zFlame* end_flame = flame + zFire::flames_used;
        for (; flame != end_flame; flame++) {
            if (flame->nearby_size != 0) {
                F32 spread = spread_delta / flame->nearby_size;
                zFlame** n = flame->nearby, **endn = n + flame->nearby_size;
                for (; n != endn; n++)
                    (*n)->heat_nearby += spread;
            }
        }
    }

    inline void apply_heat_scale(zFlame& flame)
    {
        flame.scale.x = flame.radius * (2.0f * tweak::flame_tall_width);
        flame.props->heat_magnify = flame.props->height / (flame.radius * tweak::flame_tall_height);
        flame.scale.y = flame.props->heat_magnify * (2.0f * tweak::flame_tall_height * (flame.radius * flame.effects_heat));
    }

    void update_flames(F32 dt)
    {
        F32 heat_decay = xexp(-tweak::heat_decay * dt);
        zFlame* flame = zFire::flames, *end_flame = flame + zFire::flames_used;
        while (flame != end_flame) {
            flame->update(dt, heat_decay);
            flame->update_effects(dt);
            if (zFire::frame_changed) {
                apply_heat_scale(*flame);
            }

            if (flame->ready_to_die()) {
                xTransient::space_tree.erase(flame->h.node);
                flame->destroy();
                free_flame(*flame);
                end_flame--;
                continue;
            }

            flame++;
        }
    }

    struct wisp_particle
    {
        xVec3 loc;
        F32 size;
        xVec3 vel;
        F32 life;
        F32 dsize;
        F32 alpha;
        F32 dalpha;
        F32 pad1;
        F32 rot;
        F32 drot;
        F32 pad2;
        F32 pad3;
    };

    S32 update_wisp_particles(U8* mem, S32 count, ptank_pool& apool, F32 dt, void*)
    {
        ptank_pool__pos_color_size_rot& pool = (ptank_pool__pos_color_size_rot&)apool;

        F32 glow = (1.0f / 255.0f) * tweak::brightness;

        wisp_particle* p = (wisp_particle*)mem, *end = p + count;

        while (p != end) {
            p->life -= dt;

            if (p->life <= 0.0f) {
                *p = *--end;
                continue;
            }

            p->loc.x += p->vel.x * dt;
            p->loc.y += p->vel.y * dt;
            p->loc.z += p->vel.z * dt;
            p->size += p->dsize * dt;
            p->alpha += p->dalpha * dt;
            p->rot += p->drot * dt;
            if (p->rot > M_PI) {
                p->rot -= 2.0f * M_PI;
            }
            xIF_SPHERE_VISIBLE(p->loc.m_RwV3d, p->size) {
                pool.next();
                if (!pool.valid()) {
                    end = p;
                    break;
                }

                U8 intensity = (U8)(0.5f + p->alpha);
                pool.color->r = intensity;
                pool.color->g = intensity;
                pool.color->b = intensity;
                pool.color->a = (U8)(glow * p->alpha + 0.5f);
                *pool.pos = p->loc;
                pool.size->assign(p->size, p->size);
                pool.SetRot(p->rot);
            }

            p++;
        }

        return end - (wisp_particle*)mem;
    }

    void create_wisp_system()
    {
        wisp_texture = tweak::wisp::texture == 0 ? NULL : (RwTexture*)xSTFindAsset(tweak::wisp::texture);

        xParticleBatchSystem system;
        system.pool_type = PGT_POS_COLOR_SIZE_ROT;
        system.rs.texture = wisp_texture;
        system.rs.src_blend = rwBLENDONE;
        system.rs.dst_blend = rwBLENDONE;
        system.rs.flags = ptank_pool::FLAG_ORDERED | ptank_pool::FLAG_BRIGHT;
        system.order_group = 'HOBO';
        system.order_index = 5;
        system.stride = sizeof(wisp_particle);
        system.update = update_wisp_particles;
        system.context = NULL;
        wisp_system_id = xPARTICLEBATCHADDSYSTEM_L(system, 650);
    }

    void refresh_wisp_system()
    {
        wisp_texture = tweak::wisp::texture == 0 ? NULL : (RwTexture*)xSTFindAsset(tweak::wisp::texture);

        F32 base_alpha = (1.0f / 255.0f) * tweak::brightness;
        if (wisp_texture) {
            xFXHighDynamicRangeTunePalette(RwTextureGetRaster(wisp_texture), base_alpha);
        }
        xParticleBatchSystem system;
        system.pool_type = PGT_POS_COLOR_SIZE_ROT;
        system.rs.texture = wisp_texture;
        system.rs.src_blend = rwBLENDONE;
        system.rs.dst_blend = rwBLENDONE;
        system.rs.flags = ptank_pool::FLAG_ORDERED | ptank_pool::FLAG_BRIGHT;
        system.order_group = 'HOBO';
        system.order_index = 5;
        system.stride = sizeof(wisp_particle);
        system.update = update_wisp_particles;
        system.context = NULL;
        xParticleBatchReplaceSystem(wisp_system_id, system);
    }

    void tune_textures()
    {
        S32 min_alpha = xFXHighDynamicRangeGetBackgroundGlow();
        if (tweak::brightness == last_brightness && min_alpha == last_background_glow) {
            return;
        }

        F32 base_alpha = (1.0f / 255.0f) * tweak::brightness;
        xFXHighDynamicRangeTunePalette(RwTextureGetRaster(face_texture), base_alpha);
        xFXHighDynamicRangeTunePalette(RwTextureGetRaster(floor_texture), base_alpha);
        if (wisp_texture)
            xFXHighDynamicRangeTunePalette(RwTextureGetRaster(wisp_texture), base_alpha);
        last_brightness = tweak::brightness;
        last_background_glow = min_alpha;
    }

    inline void random_sphere_offset(xVec3& offset, F32 radius)
    {
        F32 ang = (2.0f * M_PI / 4294967296.0f) * xrand_RandomInt32();
        F32 uz = (2.0f / 4294967296.0f) * xrand_RandomInt32() - 1.0f;
        F32 r = radius * xsqrt(1.0f - xsqr(uz));
        offset.assign(r * icos(ang), r * isin(ang), uz * radius);
    }

    void emit_spawn_blast(const xVec3& center, F32)
    {
        zExplosion::emit(spawn_explosion_type, center);
    }

#if DEBUG || RELEASE
    void add_status_tweaks()
    {
        const char* prefix = "FX|Fire|debug|";
        xAUTOTWEAK(prefix, "Flames Max", &zFire::flames_size, 0, 0, NULL, NULL, 0, false);
        xAUTOTWEAK(prefix, "Flames Used", &zFire::flames_used, 0, 0, NULL, NULL, 0, false);
    }

    void debug_update(F32)
    {
        if (tweak::flaming_feet::active) {
            static zFire::property_set debug_props = { 0.0f, 0.0f, 1.0f, 10.0f };
            zFire::spawn_data sd = { 0x160, xEntGetFrame(CURPLAYERS[0])->pos, { 0.0f, 1.0f, 0.0f }, tweak::flaming_feet::radius, tweak::flaming_feet::fuel, 0.0f, 0.0f, &debug_props };
            if (tweak::flaming_feet::grounded)
                sd.flags |= 0x1;
            zFire::emit(sd);
        }
    }
#else
    inline void add_status_tweaks() {}
    inline void debug_update(F32) {}
#endif

}

namespace zFire {

    void scene_enter()
    {
        char buffer[128];
        sprintf(buffer, short_card_info.format, short_card_info.start_index);
        _enabled = xSTFindAsset(xStrHash(buffer)) != NULL;

        im_flames_size = 0;

        if (!_enabled) {
            return;
        }
        tweak::add_tweaks("FX|Fire|");
        add_status_tweaks();

        flames_size = 500;
        flames_used = 0;
        flames = (zFlame*)xMEMALLOC_L(flames_size * sizeof(zFlame), 0, eMemMgrTag_Flame, 0, 784);

        anim_frame_time = 0.0f;
        anim_frame = 0;
        face_texture = (RwTexture*)xSTFindAsset(xStrHash(tall_card_info.format));
        floor_texture = (RwTexture*)xSTFindAsset(xStrHash(short_card_info.format));
        xASSERT_L(791, (face_texture != 0) && (floor_texture != 0));

        last_brightness = last_background_glow = -1;

        create_wisp_system();
    }

    void scene_exit()
    {
        if (_enabled)
            xTWEAK_REMOVE("FX|Fire");
    }

    void setup()
    {
        if (!_enabled)
            return;
        refresh_smoke_emitter();

        spawn_explosion_type = zExplosion::find_type(HASH_Spawn_Fire_Blast);
        xASSERT_L(812, spawn_explosion_type != -1);
    }

    void reset()
    {
        if (_enabled)
            flames_used = 0;
    }

    void update(F32 dt)
    {
        if (!_enabled)
            return;
        debug_update(dt);

        if (gCheats.flamingFeet) {
            static property_set debug_props = { 0.0f, 0.0f, 1.0f, 10.0f };
            spawn_data sd = { 0x161, xEntGetFrame(CURPLAYERS[0])->pos, { 0.0f, 1.0f, 0.0f }, tweak::flaming_feet::radius, tweak::flaming_feet::fuel, 0.0f, 0.0f, &debug_props };
            emit(sd);
        }
        anim_frame_time += tweak::card_frame_rate * dt;
        if (anim_frame_time >= 1.0f) {
            anim_frame++; anim_frame_time -= 1.0f;
            frame_changed = true;
        } else {
            frame_changed = false;
        }

        spread_heat(dt);
        update_flames(dt);
    }

    void pre_render()
    {
        im_flames_size = 0;
        if (!_enabled) return;
        if (!tweak::debug::render_fire) {
            return;
        }
        tune_textures();

        S32 rs_flags = 0;
        if (tweak::brightness > xFXHighDynamicRangeGetBackgroundGlow())
            rs_flags |= ptank_pool::FLAG_BRIGHT;
        S32 min_glow = xFXHighDynamicRangeGetBackgroundGlow();

        ptank_pool__color_mat_uv2 face_pool;
        face_pool.rs.flags = rs_flags;
        face_pool.rs.src_blend = rwBLENDONE;
        face_pool.rs.dst_blend = rwBLENDONE;
        face_pool.rs.texture = face_texture;
        face_pool.order_group = 'HOBO';
        face_pool.order_index = 5;
        face_pool.reset();
        ptank_pool__color_mat_uv2 floor_pool;
        floor_pool.rs.flags = rs_flags;
        floor_pool.rs.src_blend = rwBLENDONE;
        floor_pool.rs.dst_blend = rwBLENDONE;
        floor_pool.rs.texture = floor_texture;
        floor_pool.order_group = 'HOBO';
        floor_pool.order_index = 5;
        floor_pool.reset();

        const xMat4x3& cam_mat = globals.cam->mat;
        F32 Cx = cam_mat.pos.x, Cy = cam_mat.pos.y, Cz = cam_mat.pos.z;
        zFlame* flame = flames;
        zFlame* end_flame = flame + flames_used;
        while (flame != end_flame) {
            F32 Px = flame->mat.pos.x, Py = flame->mat.pos.y, Pz = flame->mat.pos.z;
            F32 PCx = Cx - Px, PCy = Cy - Py, PCz = Cz - Pz;
            F32 effect_radius = 0.5f * flame->scale.y;
            F32 xzdist2 = xsqr(PCx) + xsqr(PCz);
            F32 min_xzdist2 = xsqr(effect_radius) * xsqr(tweak::clip_scale_radius);
            static xTWEAKABLE bool always_render_im = false;
            xVec4 effect_loc = { Px, Py + effect_radius, Pz, effect_radius };
            if ((always_render_im || xzdist2 < min_xzdist2) && im_flames_size < MAX_IM_FLAMES) {
                im_flames[im_flames_size] = flame;
                im_flames_size++;
            } else {
                xIF_SPHERE_VISIBLE((RwV3d&)effect_loc, effect_loc.w) {
                    face_pool.next();
                    if (!face_pool.valid()) {
                        break;
                    }
                    S32 intensity = (S32)(255.99f * flame->alpha);
                    S32 alpha = (S32)(flame->alpha * tweak::brightness);
                    if (alpha < min_glow)
                        alpha = min_glow;
                    U32 color = alpha + (intensity << 8) + (intensity << 16) + (intensity << 24);
                    *(U32*)face_pool.color = color;
                    S32 uvindex = (flame->face_frame + anim_frame) & 31;
                    F32 u = 0.25f * (uvindex & 3U), v = 0.125f * (uvindex / 4);
                    face_pool.uv[0].assign(u, 1.0f / 1024.0f + v);
                    face_pool.uv[1].assign(0.25f + u, 0.125f + v);

                    F32 Ux = flame->mat.up.x, Uy = flame->mat.up.y, Uz = flame->mat.up.z;
                    F32 PCxUx = PCy * Uz - Uy * PCz;
                    F32 PCxUy = PCz * Ux - Uz * PCx;
                    F32 PCxUz = PCx * Uy - Ux * PCy;
                    F32 PCxUmag2 = xsqr(PCxUx) + xsqr(PCxUy) + xsqr(PCxUz);
                    F32 Rscale = PCxUmag2 < EPSILON ? 0.0f : xinvsqrt(PCxUmag2);
                    F32 Rx = PCxUx * Rscale, Ry = PCxUy * Rscale, Rz = PCxUz * Rscale;
                    F32 width = flame->scale.x, height = flame->scale.y;
                    F32 face_width = width * flame->face_flip;
                    face_pool.mat->up.assign(0.0f, height, 0.0f);
                    face_pool.mat->right.assign(Rx * face_width, Ry * face_width, Rz * face_width);
                    face_pool.mat->pos.assign(Px, Py + 0.5f * height, Pz);

                    F32 floor_width = flame->floor_flip * width * (tweak::flame_short_width / tweak::flame_tall_width);
                    F32 floor_height = width * (tweak::flame_short_height / tweak::flame_tall_width);
                    if (~flame->flags & 0x1000) {
                        floor_pool.next();
                        if (floor_pool.valid()) {
                            *(U32*)floor_pool.color = color;
                            uvindex = (flame->floor_frame + anim_frame) & 31;
                            u = 0.25f * (uvindex & 3U);
                            v = 0.125f * (uvindex / 4);
                            floor_pool.uv[0].assign(u, 1.0f / 128.0f + v);
                            floor_pool.uv[1].assign(0.25f + u, 0.125f - 1.0f / 512.0f + v);
                            F32 PCxRx = Ry * PCz - PCy * Rz;
                            F32 PCxRy = Rz * PCx - PCz * Rx;
                            F32 PCxRz = Rx * PCy - PCx * Ry;
                            F32 PCxRmag2 = xsqr(PCxRx) + xsqr(PCxRy) + xsqr(PCxRz);
                            F32 Vscale = flame->props->heat_magnify * (floor_height * (PCxRmag2 < EPSILON ? 0.0f : xinvsqrt(PCxRmag2)));
                            F32 Vx = PCxRx * Vscale, Vy = PCxRy * Vscale, Vz = PCxRz * Vscale;
                            floor_pool.mat->right.assign(Rx * floor_width, Ry * floor_width, Rz * floor_width);
                            floor_pool.mat->up.assign(Vx, Vy, Vz);
                            floor_pool.mat->pos.assign(Px + 0.5f * Vx, Py + 0.5f * Vy,
                                                       Pz + 0.5f * Vz);
                        }
                    }

                    if (~flame->flags & 0x800) {
                        floor_pool.next();
                        if (floor_pool.valid()) {
                            *(U32*)floor_pool.color = color;
                            floor_pool.uv[0].assign(u, 1.0f / 128.0f + v);
                            floor_pool.uv[1].assign(0.25f + u, 0.125f - 1.0f / 512.0f + v);

                            F32 Wx = floor_height * (Uy * Rz - Ry * Uz);
                            F32 Wy = floor_height * (Uz * Rx - Rz * Ux);
                            F32 Wz = floor_height * (Ux * Ry - Rx * Uy);
                            floor_pool.mat->right.assign(Rx * floor_width, Ry * floor_width, Rz * floor_width);
                            floor_pool.mat->up.assign(Wx, Wy, Wz);
                            floor_pool.mat->pos.assign(Px + 0.5f * Wx, Py + 0.5f * Wy, Pz + 0.5f * Wz);
                        }
                    }
                }
            }
            flame++;
        }

        face_pool.flush();
        floor_pool.flush();
    }

    void render()
    {
        if (!_enabled)
            return;
        if (!tweak::debug::render_fire)
            return;
        if (im_flames_size <= 0) {
            return;
        }

        zRenderState(eRenderStateFireCards);
        S32 min_alpha = xFXHighDynamicRangeGetBackgroundGlow();
        if (tweak::brightness > min_alpha) {
            xFXHighDynamicRangeBrighten(true);
            xFXHighDynamicRangeSetGlowClamp(min_alpha + 1);
        }

        const xMat4x3& cam_mat = globals.cam->mat;
        S32 face_verts = im_flames_size * 6;
        xIMLockContext face_lock;
        xIMLock(face_lock, XIM_TRILIST, face_verts);

        xIMLockContext floor_lock;
        S32 floor_verts = -2;
        S32 i = 0;
        do {
            zFlame* flame = im_flames[i];
            if (!(~flame->flags & 0x1800))
                floor_verts += 0;
            else if ((flame->flags & 0x1000) || (flame->flags & 0x800))
                floor_verts += 6;
            else
                floor_verts += 8;

            i++;
        } while (i < im_flames_size);
        xVec3* face_pos = face_lock.pos, *floor_pos;
        xVec2* face_uv = face_lock.uv;
        xVec2* floor_uv;
        U32* face_color = (U32*)face_lock.color;
        U32* floor_color;
        if (floor_verts > 0) {
            xIMLock(floor_lock, XIM_TRISTRIP, floor_verts);
            floor_pos = floor_lock.pos;
            floor_uv = floor_lock.uv;
            floor_color = (U32*)floor_lock.color;
        } else {
            floor_verts = 0;
        }
        bool firstVert = true;
        F32 Cx = cam_mat.pos.x, Cy = cam_mat.pos.y, Cz = cam_mat.pos.z;
        xVec3 lastPos;
        i = 0;
        while (true) {
            zFlame* flame = im_flames[i];
            F32 s, Ex, Ey, Ez;
            F32 Px = flame->mat.pos.x, Py = flame->mat.pos.y, Pz = flame->mat.pos.z;
            F32 CPx = Px - Cx, CPy = Py - Cy, CPz = Pz - Cz;

            F32 Ux = flame->mat.up.x, Uy = flame->mat.up.y, Uz = flame->mat.up.z;
            F32 UxCPx = Uy * CPz - CPy * Uz;
            F32 UxCPy = Uz * CPx - CPz * Ux;
            F32 UxCPz = Ux * CPy - CPx * Uy;
            F32 UxCPmag2 = xsqr(UxCPx) + xsqr(UxCPy) + xsqr(UxCPz);
            F32 Rscale = UxCPmag2 < EPSILON ? 0.0f : xinvsqrt(UxCPmag2);
            F32 Rx = Rscale * UxCPx, Ry = Rscale * UxCPy, Rz = Rscale * UxCPz;
            s = 0.5f * flame->scale.x * flame->face_flip;
            F32 h = flame->scale.y;
            Ex = s * Rx;
            Ey = s * Ry;
            Ez = s * Rz;
            face_pos->assign(Px + Ex, h + (Py + Ey), Pz + Ez); face_pos++;
            face_pos->assign(Px + Ex, Py + Ey, Pz + Ez); face_pos++;
            face_pos->assign(Px - Ex, h + (Py - Ey), Pz - Ez); face_pos++;
            face_pos->assign(Px + Ex, Py + Ey, Pz + Ez); face_pos++;
            face_pos->assign(Px - Ex, Py - Ey, Pz - Ez); face_pos++;
            face_pos->assign(Px - Ex, h + (Py - Ey), Pz - Ez);
            face_pos++;
            F32 Vx, Vy, Vz, Vscale;
            if (~flame->flags & 0x1800) {
                s = flame->scale.x * (0.5f * tweak::flame_short_width / tweak::flame_tall_width);
                xASSERT_L(1160, s >= 0.0f);
                s = std::fabsf(s);

                F32 Escale = s * flame->floor_flip;
                Ex = Escale * Rx;
                Ey = Escale * Ry;
                Ez = Escale * Rz;
                if (~flame->flags & 0x1000) {
                    Vx = CPy * Rz - Ry * CPz;
                    Vy = CPz * Rx - Rz * CPx;
                    Vz = CPx * Ry - Rx * CPy;
                    Vscale = xsqr(Vx) + xsqr(Vy) + xsqr(Vz);

                    Vscale = s * (Vscale < EPSILON ? 0.0f : xinvsqrt(Vscale));
                    Vx *= Vscale;
                    Vy *= Vscale * flame->props->heat_magnify;
                    Vz *= Vscale;
                    if (firstVert) {
                        firstVert = false;
                    } else {
                        *floor_pos = lastPos; floor_pos++;
                        floor_pos->assign(Px + Ex + Vx, Py + Ey + Vy, Pz + Ez + Vz); floor_pos++;
                    }

                    floor_pos->assign(Px + Ex + Vx, Py + Ey + Vy, Pz + Ez + Vz); floor_pos++;
                    floor_pos->assign(Px - Ex + Vx, Py - Ey + Vy, Pz - Ez + Vz); floor_pos++;
                } else {
                    if (firstVert) {
                        firstVert = false;
                    } else {
                        *floor_pos = lastPos; floor_pos++;
                        floor_pos->assign(Px + Ex, Py + Ey, Pz + Ez); floor_pos++;
                    }
                }

                floor_pos->assign(Px + Ex, Py + Ey, Pz + Ez); floor_pos++;
                floor_pos->assign(Px - Ex, Py - Ey, Pz - Ez);
                floor_pos++;
                if (~flame->flags & 0x800) {
                    Vx = Uy * Rz - Ry * Uz;
                    Vy = Uz * Rx - Rz * Ux;
                    Vz = Ux * Ry - Rx * Uy;
                    Vscale = xsqr(Vx) + xsqr(Vy) + xsqr(Vz);
                    s = flame->scale.x * (tweak::flame_short_height / tweak::flame_tall_width);

                    Vscale = s * (Vscale < EPSILON ? 0.0f : xinvsqrt(Vscale));
                    Vx *= Vscale;
                    Vy *= Vscale;
                    Vz *= Vscale;
                    floor_pos->assign(Px + Ex + Vx, Py + Ey + Vy, Pz + Ez + Vz); floor_pos++;
                    floor_pos->assign(Px - Ex + Vx, Py - Ey + Vy, Pz - Ez + Vz); floor_pos++;
                }
            }

            i++;
            if (i >= im_flames_size) {
                break;
            }

            if (~flame->flags & 0x800)
                lastPos.assign(Px - Ex + Vx, Py - Ey + Vy, Pz - Ez + Vz);
            else
                lastPos.assign(Px - Ex, Py - Ey, Pz - Ez);
        }

        firstVert = true;
        i = 0;
        do {
            zFlame* flame = im_flames[i];

            S32 uvindex = (flame->face_frame + anim_frame) & 31;
            F32 u0 = 0.25f * (uvindex & 3U), v0 = 0.125f * (uvindex / 4);
            F32 u1 = 0.25f + u0, v1 = 0.125f + v0;
            v0 += 1.0f / 1024.0f;

            face_uv->assign(u0, v0); face_uv++;
            face_uv->assign(u0, v1); face_uv++;
            face_uv->assign(u1, v0); face_uv++;
            face_uv->assign(u0, v1); face_uv++;
            face_uv->assign(u1, v1); face_uv++;
            face_uv->assign(u1, v0);
            face_uv++;
            if (~flame->flags & 0x1800) {
                if (firstVert)
                    firstVert = false;
                else
                    floor_uv += 2;

                uvindex = (flame->floor_frame + anim_frame) & 31;
                u0 = 0.25f * (uvindex & 3U);
                v0 = 0.125f * (uvindex / 4);
                u1 = 0.25f + u0;
                v1 = 0.125f - 1.0f / 512.0f + v0;
                v0 += 1.0f / 128.0f;
                if (~flame->flags & 0x1000) {
                    floor_uv->assign(u0, v0); floor_uv++;
                    floor_uv->assign(u1, v0); floor_uv++;
                }
                floor_uv->assign(u0, v1); floor_uv++;
                floor_uv->assign(u1, v1);
                floor_uv++;
                if (~flame->flags & 0x800) {
                    floor_uv->assign(u0, v0); floor_uv++;
                    floor_uv->assign(u1, v0); floor_uv++;
                }
            }

            i++;
        } while (i < im_flames_size);

        firstVert = true;
        i = 0;
        do {
            zFlame* flame = im_flames[i];
            S32 intensity = (S32)(255.99f * flame->alpha);
            S32 alpha = (S32)(flame->alpha * tweak::brightness);
            if (alpha < min_alpha)
                alpha = min_alpha;
            U32 color = alpha + (intensity << 8) + (intensity << 16) + (intensity << 24);
            *face_color = color; face_color++;
            *face_color = color; face_color++;
            *face_color = color; face_color++;
            *face_color = color; face_color++;
            *face_color = color; face_color++;
            *face_color = color;
            face_color++;
            if (~flame->flags & 0x1800) {
                if (firstVert)
                    firstVert = false;
                else
                    floor_color += 2;

                if (~flame->flags & 0x1000) {
                    *floor_color = color; floor_color++;
                    *floor_color = color; floor_color++;
                }

                *floor_color = color; floor_color++;
                *floor_color = color;
                floor_color++;
                if (~flame->flags & 0x800) {
                    *floor_color = color; floor_color++;
                    *floor_color = color; floor_color++;
                }
            }

            i++;
        } while (i < im_flames_size);

        xASSERT_L(1345, (face_pos - face_lock.pos) == face_verts);
        xASSERT_L(1346, (face_uv - face_lock.uv) == face_verts);
        xASSERT_L(1347, (face_color - (U32*)face_lock.color) == face_verts);
        if (floor_verts) {
            xASSERT_L(1350, (floor_pos - floor_lock.pos) == floor_verts);
            xASSERT_L(1351, (floor_uv - floor_lock.uv) == floor_verts);
            xASSERT_L(1352, (floor_color - (U32*)floor_lock.color) == floor_verts);
        }

        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, (void*)RwTextureGetRaster(face_texture));
        xIMRender(face_lock, NULL, 0);
        xIMUnlock(face_lock);
        if (floor_verts) {
            RwRenderStateSet(rwRENDERSTATETEXTURERASTER, (void*)RwTextureGetRaster(floor_texture));
            xIMRender(floor_lock, NULL, 0);
            xIMUnlock(floor_lock);
        }

        if (tweak::brightness > min_alpha) {
            xFXHighDynamicRangeBrighten(false);
            xFXHighDynamicRangeResetGlowClamp();
        }
    }

    namespace {

        struct cb_sss
        {
            xSweptSphere& sws;
            xRay3& ray;

            cb_sss(xSweptSphere& sws, xRay3& ray) : sws(sws), ray(ray) {}
            bool operator()(xEnt& ent)
            {
                if (!xEntIsVisible(&ent)) {
                    return true;
                }
                S32 type = ent.baseType;
                if (type == eBaseTypeStatic) {
                    if (((zEntSimpleObj&)ent).destructible) {
                        return true;
                    }
                } else if (type == eBaseTypePlatform) {
                    if (((zPlatform&)ent).destructible) {
                        return true;
                    }
                } else {
                    return true;
                }
                if (ent.moreFlags & k_MORE_FLAGS_HITTABLE) {
                    return true;
                }
                xSweptSphereToEnt(&sws, &ent, &ray);
                return true;
            }
        };

        struct cb_ss
        {
            xSweptSphere& sws;
            xRay3& ray;
            cb_ss(xSweptSphere& sws, xRay3& ray) : sws(sws), ray(ray) {}
            bool operator()(xEnt& ent)
            {
                if (!xEntIsVisible(&ent)) {
                    return true;
                }
                S32 type = ent.baseType;
                if (type != eBaseTypeStatic && type != eBaseTypePlatform)
                    return true;
                xSweptSphereToEnt(&sws, &ent, &ray);
                return true;
            }
        };

        bool collide_swept_sphere_statics(xSweptSphere& sws, bool check_destructibles)
        {
            xScene* scene = globals.sceneCur;
            xSweptSphereToEnv(&sws, scene->env);

            xBound bound;
            bound.type = k_XBOUNDTYPE_BOX;
            bound.box.box = sws.box;
            bound.qcd = sws.qcd;
            xVec3Add(&bound.box.center, &sws.box.lower, &sws.box.upper); xVec3SMul(&bound.box.center, &bound.box.center, 0.5f);

            xRay3 ray;
            ray.origin = sws.start;
            ray.dir = sws.dir;
            ray.min_t = 0.0f;
            ray.max_t = sws.curdist;
            ray.flags = XRAY3_USE_MIN | XRAY3_USE_MAX;

            if (check_destructibles) {
                cb_ss cb(sws, ray);
                xGridCheckBound(colls_grid, bound, bound.qcd, cb);
                xGridCheckBound(colls_oso_grid, bound, bound.qcd, cb);
            } else {
                cb_sss cb(sws, ray);
                xGridCheckBound(colls_grid, bound, bound.qcd, cb);
                xGridCheckBound(colls_oso_grid, bound, bound.qcd, cb);
            }

            return sws.curdist < sws.dist;
        }

    }

    handle emit(const spawn_data& params, bool* success)
    {
        handle h;
        h.invalidate();

        if (success) {
            *success = false;
        }
        if (!_enabled) return h;

        spawn_data d = params;

        if ((d.flags & 0x402) == 0x400) {
            F32 overlap_radius = d.radius * tweak::overlap_max;
            if (d.flags & 0x40) {
                zFlame* nearbies[6];
                S32 nearbies_size = find_in_circle(nearbies, 6, d.loc.x, d.loc.z, overlap_radius);

                if (nearbies_size > 0) {
                    zFlame** nearby = nearbies, **end_nearby = nearby + nearbies_size;
                    for (; nearby != end_nearby; nearby++)
                        (*nearby)->refuel(d.fuel, d.flags);
                    return h;
                }
            } else {
                zFlame* nearby;
                if (find_in_circle(&nearby, 1, d.loc.x, d.loc.z, overlap_radius)) {
                    return h;
                }
            }
        }
        if (d.flags & 0x1) {
            xVec3 start = d.loc;
            start.y += d.radius;
            xVec3 end = start;
            end.y -= tweak::ground_dist_max;
            xSweptSphere sws;
            xSweptSpherePrepare(&sws, &start, &end, d.radius, 0);
            collide_swept_sphere_statics(sws, params.flags & 0x100);
            if (sws.curdist >= sws.dist)
                return h;
            xSweptSphereGetResults(&sws);
            d.loc = sws.worldContact;
            d.loc.y += tweak::ground_dist_bias;
            d.up = sws.worldNormal;
            if (d.up.y < tweak::ground_max_tilt) {
                d.up.y = tweak::ground_max_tilt;
                F32 iy2 = 1.0f - xsqr(tweak::ground_max_tilt);
                F32 ixz = xsqrt(iy2 / (xsqr(d.up.x) + xsqr(d.up.z)));
                d.up.x *= ixz;
                d.up.z *= ixz;
                xASSERT_L(1553, xeq(d.up.length2(), 1.0f, 0.001f));
            }
        }
        if (!(d.flags & 0x402)) {
            F32 overlap_radius = d.radius * tweak::overlap_max;
            if (d.flags & 0x40) {
                zFlame* nearbies[6];
                S32 nearbies_size = find_in_sphere(nearbies, 6, d.loc, overlap_radius);

                if (nearbies_size > 0) {
                    zFlame** nearby = nearbies, **end_nearby = nearby + nearbies_size;
                    for (; nearby != end_nearby; nearby++)
                        (*nearby)->refuel(d.fuel, d.flags);
                    return h;
                }
            } else {
                zFlame* nearby;
                if (find_in_sphere(&nearby, 1, d.loc, overlap_radius)) {
                    return h;
                }
            }
        }

        if (xTransient::space_tree.full()) {
            xASSERT_FMT_L(1587, false,
                          "Space partition tree is full - cannot add more flames.  Current flames: (%d/%d).", flames_used, flames_size);
            return h;
        }
        zFlame* flame = alloc_flame();
        if (!flame) return h;

        if (!flame->create(d)) {
            free_flame(*flame);
            return h;
        }

        flame->refresh_nearby();

        xSpacePartitionTree2D::entry_data* node = xTransient::space_tree.insert(flame, k_ZTRANSIENT_TYPE_FLAME, flame->mat.pos.x, flame->mat.pos.z, flame->radius);
        flame->h.node = node;

        if (d.flags & 0x20) {
            emit_spawn_blast(flame->mat.pos, flame->radius);
        }
        if (success) {
            *success = true;
        }

        return (d.flags & 0xc) ? flame->h : h;
    }

    void emit_sphere(const spawn_data& params, const xVec3& center, F32 radius)
    {
        if (!_enabled) {
            return;
        }
        spawn_data d = params;

        F32 maxr = d.radius * tweak::overlap_normal;
        F32 minr = d.radius * (0.5f * tweak::overlap_max + 0.5f);
        if (maxr < minr) maxr = minr;
        S32 min_fit = (S32)(radius / maxr);
        S32 max_fit = (S32)(radius / minr);
        if (max_fit <= 0) {
            return;
        }
        S32 fit = min_fit;
        F32 r = maxr;
        F32 totalr = fit * r;
        if (max_fit > fit && totalr < radius) {
            fit++;
            totalr = radius;
            r = totalr / fit;
        }
        F32 start_theta = 2.0f * M_PI * xurand();

        xVec3 origin = center;
        if (fit % 2 == 0) {
            origin.x += r * isin(start_theta);
            origin.z += r * icos(start_theta);
        }

        S32 max_ring = fit / 2 + 1;
        F32 max_dist = 0.01f + (radius - r), max_dist2 = xsqr(max_dist);
        const F32 rr = 2.0f * r * tweak::rand_offset;
        F32 diam = 0.0f;
        S32 ring = 0;
        S32 total = 1;
        while (ring < max_ring) {
            S32 amount = 0;
            F32 theta = start_theta;
            while (amount < total) {
                xVec3 v = { origin.x + diam * isin(theta), origin.y, origin.z + diam * icos(theta) };
                theta += M_PI / 3.0f;
                xVec3 endv = { origin.x + diam * isin(theta), origin.y, origin.z + diam * icos(theta) };

                xVec3 dv;
                if (ring > 0) {
                    dv.ScaleDiff(endv, v, 1.0f / ring);
                }

                S32 i = 0;
                while (true) {
                    xVec3 voff = { v.x - center.x, v.y - center.y, v.z - center.z };
                    if (voff.length2() <= max_dist2) {
                        d.loc = v;
                        d.loc.x += rr * (xurand() - 0.5f);
                        d.loc.z += rr * (xurand() - 0.5f);
                        emit(d);
                    }

                    i++; amount++;
                    if (i >= ring) break;
                    v += dv;
                }
            }

            ring++;
            total = ring * 6;
            diam += 2.0f * r;
        }
    }

    void destroy(handle h)
    {
        if (!_enabled)
            return;
        xASSERT_L(1721, h.valid());
        zFlame& flame = *h;
        xTransient::space_tree.erase(h.node);
        flame.destroy();
        free_flame(flame);
    }

    U32 find_in_sphere(zFlame** found, U32 max_found, const xVec3& loc, F32 r)
    {
        if (!max_found) return 0;
        cb_flame_sphere_check cb(found, max_found, loc, r);
        xTransient::space_tree.intersect_circle(loc.x, loc.z, r, cb);
        return cb.total;
    }

    U32 find_in_circle(zFlame** found, U32 max_found, F32 x, F32 z, F32 r)
    {
        if (!max_found) return 0;
        cb_flame_circle_check cb(found, max_found, x, z, r);
        xTransient::space_tree.intersect_circle(x, z, r, cb);
        return cb.total;
    }

}

F32 zFlame::get_damage() const
{
    if (flags & 0x2000) {
        F32 end_heat = heat + heat_nearby;
        if (end_heat < tweak::hot)
            return 0.0f;
    }
    return props->damage;
}

bool zFlame::hits_bound(const xBound& bound) const
{
    return xBoundHitsBound(props->damageBound, bound);
}

void IntRayWithBoxFindNorm(const xVec3& BoxScale, const xVec3& RayDest, xVec3& Norm)
{
    F32 onFaceX, onFaceY, onFaceZ;
    xVec3 RayDestNorm = RayDest;
    RayDestNorm.right_normalize();

    if (RayDestNorm.x != 0.0f) {
        onFaceY = RayDestNorm.y * BoxScale.x / RayDestNorm.x;
        onFaceZ = RayDestNorm.z * BoxScale.x / RayDestNorm.x;
        if (onFaceY < 0.0f) onFaceY *= -1.0f;
        if (onFaceZ < 0.0f) onFaceZ *= -1.0f;

        if (onFaceY <= BoxScale.y && onFaceZ <= BoxScale.z) {
            Norm = xVec3::m_UnitAxisX;
            if (RayDestNorm.x < 0.0f) {
                Norm *= -1.0f;
            }
            return;
        }
    }

    if (RayDestNorm.y != 0.0f) {
        onFaceX = RayDestNorm.x * BoxScale.y / RayDestNorm.y;
        onFaceZ = RayDestNorm.z * BoxScale.y / RayDestNorm.y;
        if (onFaceX < 0.0f) onFaceX *= -1.0f;
        if (onFaceZ < 0.0f) onFaceZ *= -1.0f;

        if (onFaceX <= BoxScale.x && onFaceZ <= BoxScale.z) {
            F32 onFaceXPar = RayDest.x; if (onFaceXPar < 0.0f) onFaceXPar *= -1.0f;
            F32 onFaceZPar = RayDest.z; if (onFaceZPar < 0.0f) onFaceZPar *= -1.0f;
            if (onFaceZPar >= onFaceXPar + BoxScale.z - BoxScale.x) {
                Norm.x = 0.0f; Norm.y = M_SQRT1_2; Norm.z = M_SQRT1_2;
                if (RayDestNorm.z < 0.0f)
                    Norm.z *= -1.0f;
            } else {
                Norm.x = M_SQRT1_2; Norm.y = M_SQRT1_2; Norm.z = 0.0f;
                if (RayDestNorm.x < 0.0f) {
                    Norm.x *= -1.0f;
                }
            }
            if (RayDestNorm.y < 0.0f)
                Norm.y *= -1.0f;
            return;
        }
    }

    if (RayDestNorm.z != 0.0f) {
        onFaceX = RayDestNorm.x * BoxScale.z / RayDestNorm.z;
        onFaceY = RayDestNorm.y * BoxScale.z / RayDestNorm.z;
        if (onFaceX < 0.0f) onFaceX *= -1.0f;
        if (onFaceY < 0.0f) onFaceY *= -1.0f;

        if (onFaceX <= BoxScale.x && onFaceY <= BoxScale.y) {
            Norm = xVec3::m_UnitAxisZ;
            if (RayDestNorm.z < 0.0f) {
                Norm *= -1.0f;
            }
            return;
        }
    }

    xFAIL_MSG_L(1877, "Couldn't find the ray-box intersection!");
}

void zFlame::get_knockback(xVec3& knockBackDir, F32& knockBackAmt, const xVec3& entPos) const
{
    xVec3 entPosBox;
    xMat4x3ToLocal(&entPosBox, props->damageBound.mat, &entPos);

    xVec3 boxCenter = props->damageBound.box.box.upper;
    boxCenter += props->damageBound.box.box.lower;
    boxCenter *= 0.5f;

    xVec3 boxScale = props->damageBound.box.box.upper;
    boxScale -= boxCenter;

    entPosBox -= boxCenter;

    IntRayWithBoxFindNorm(boxScale, entPosBox, knockBackDir);

    xMat3x3RMulVec(&knockBackDir, props->damageBound.mat, &knockBackDir);
    knockBackDir.right_normalize();

    if (knockBackDir.y <= 0.0f) {
        knockBackDir.y = 0.3f;
    }
    knockBackAmt = props->knockback;
}

void zFlame::get_bound(xBound& bound) const
{
    bound = props->damageBound;
}

void zFlame::refuel(F32 fuel, S32 flags)
{
    if (this->flags & 0x8)
        return;
    if (this->fuel > fuel)
        return;
    this->flags &= ~0x2000;
    if (flags & 0x20) {
        F32 dfuel = fuel - this->fuel;
        if (dfuel >= tweak::reblast_delay)
            emit_spawn_blast(mat.pos, radius);
    }
    this->fuel = fuel;
}

void zFlame::update(F32 dt, F32 heat_decay)
{
    F32 add_heat = heat_nearby;
    heat_nearby = 0.0f;

    if (!(flags & 0x8)) {
        fuel -= dt;
        if (fuel <= 0.0f) {
            fuel = 0.0f;
            flags |= 0x2000;
        }
    }

    if (flags & 0x2000) {
        F32 dh = dt * tweak::heat_rate_death;
        heat_nearby -= dh;
        if (heat_nearby <= 0.0f) {
            heat += heat_nearby;
            heat_nearby = 0.0f;
            if (heat <= 0.0f)
                heat = 0.0f;
        }
        return;
    }

    if (flags & 0x10) {
        xASSERT_L(1969, props);
        xASSERT_L(1970, props->driver);
        xASSERT_L(1971, props->driver->frame);
        xMat4x3ToWorld(&mat.pos, &props->driver->frame->mat, &driverOffset);
    }

    if (heat < tweak::heat_growth_max) {
        F32 dh = dt * tweak::heat_rate_growth;
        if (heat + dh > tweak::heat_growth_max)
            dh = tweak::heat_growth_max - heat;
        add_heat += dh;
    }

    heat += absorb_heat(add_heat);

    if (heat > tweak::heat_growth_max) {
        F32 dh = dt * -tweak::heat_rate_decay + (heat_decay - 1.0f) * heat;
        heat += dh;
        if (heat < tweak::heat_growth_max) {
            heat = tweak::heat_growth_max;
        }
    }
    if (heat > 1.0f)
        heat = 1.0f;
}

void zFlame::update_effects(F32 dt)
{
    F32 end_heat = heat + heat_nearby;
    F32 dh = 0.0f;
    F32 diff = end_heat - effects_heat;
    if (diff < 0.0f) {
        dh = dt * -tweak::blend_rate_down;
        if (dh <= diff) {
            dh = diff;
            effects_heat = end_heat;
        } else {
            effects_heat += dh;
        }
    }
    else if (diff > 0.0f) {
        dh = dt * tweak::blend_rate_up;
        if (dh >= diff) {
            dh = diff;
            effects_heat = end_heat;
        } else {
            effects_heat += dh;
        }
    }

#if MASTERDEBUG || MASTER
    if (diff != 0.0f)
#endif
    if (warp) {
        xVec3 warp_loc = { mat.pos.x, mat.pos.y + radius, mat.pos.z };
        F32 warp_intensity = effects_heat * tweak::warp::intensity;
        xScreenWarp::modify(warp, warp_loc, 2.0f * radius, 1.0f, xScreenWarp::TYPE_HEAT_SHIMMER,
                            warp_intensity, tweak::warp::freq, xScreenWarp::FLAG_INFINITE);
    }

    alpha = end_heat * (tweak::alpha / tweak::shrink_heat);
    if (alpha > tweak::alpha) {
        alpha = tweak::alpha;
    }

    if (tweak::wisp::texture)
        emit_wisps(dh, dt);
    emit_smoke(dh, dt);
}

bool zFlame::create(const zFire::spawn_data& info)
{
    mat.pos = info.loc;
    mat.up = info.up;

    flags = info.flags;
    radius = info.radius;
    fuel = info.fuel;
    heat = info.heat;
    heat_absorb = info.heat_absorb;
    effects_heat = info.heat;
    alpha = 1.0f;
    heat_nearby = 0.0f;
    props = info.props;

    xASSERT_L(2076, radius >= 0.0f);

    U32 rval = xrand_RandomInt32();
    face_flip = 1 - (rval & 2);
    floor_flip = 1 - ((rval >> 1) & 2);
    smoke_emitted = (1.0f / 0xFFFF0000) * (rval & 0xFFFF0000);
    if (tweak::wisp::texture) {
        wisps_emitted = (1.0f / 0xFFF0) * (rval & 0xFFF0);
    }

    if (info.flags & 0x80) {
        warp = NULL;
    } else {
        xVec3 warp_loc = { mat.pos.x, mat.pos.y + radius, mat.pos.z };
        F32 warp_intensity = effects_heat * tweak::warp::intensity;
        warp = xScreenWarp::emit(warp_loc, 2.0f * radius, 1.0f, xScreenWarp::TYPE_HEAT_SHIMMER,
                                 warp_intensity, tweak::warp::freq, xScreenWarp::FLAG_INFINITE);
    }

    if (info.flags & 0x10) {
        xASSERT_L(2104, info.props);
        xASSERT_L(2105, info.props->driver);
        xASSERT_L(2106, info.props->driver->frame);
        xMat4x3ToLocal(&driverOffset, &info.props->driver->frame->mat, &mat.pos);
    }

    nearby_size = 0;
#if DEBUG
    memset(nearby, 0, sizeof(nearby));
#endif

    apply_heat_scale(*this);

    face_frame = xrand_RandomInt32() & 31;
    floor_frame = xrand_RandomInt32() & 31;
    return true;
}

void zFlame::destroy()
{
    if (sound != XSNDMGR_INVALID_SND_HANDLE) {
        xSndMgrStop(sound);
    }
    if (warp)
        xScreenWarp::remove(warp);
    unlink_nearby();
}

F32 zFlame::absorb_heat(F32 dh)
{
    if (dh >= heat_absorb) {
        dh -= heat_absorb;
        heat_absorb = 0.0f;
        return dh;
    }

    heat_absorb -= dh;
    return 0.0f;
}

void zFlame::emit_wisps(F32, F32 dt)
{
    if (!tweak::wisp::texture) {
        return;
    }

    wisps_emitted += xParticleBatchRequest(wisp_system_id, tweak::wisp::emit_rate * dt);

    S32 emit = (S32)wisps_emitted;
    if (emit <= 0)
        return;
    wisps_emitted -= emit;

    F32 cx = mat.pos.x, cy = mat.pos.y, cz = mat.pos.z;
    F32 radius = tweak::wisp::emit_radius * scale.x;
    F32 size_min = tweak::wisp::size_min * scale.x;
    F32 size_max = tweak::wisp::size_max * scale.x;
    F32 size_delta = (1.0f / 4294967296.0f) * (size_max - size_min);

    F32 vy_min = tweak::wisp::vel_dir_ymin;
    F32 vy_delta = (1.0f / 4294967296.0f) * (1.0f - vy_min);
    F32 vmag_min = tweak::wisp::vel_min;
    F32 vmag_delta = (1.0f / 4294967296.0f) * (tweak::wisp::vel_max - vmag_min);

    F32 life_min = tweak::wisp::life_min;
    F32 life_delta = (1.0f / 4294967296.0f) * (tweak::wisp::life_max - life_min);
    F32 growth = tweak::wisp::growth;

    F32 drot_min = tweak::wisp::rot_vel_min;
    F32 drot_delta = (1.0f / 4294967296.0f) * (tweak::wisp::rot_vel_max - drot_min);

    while (emit > 0) {
        U8* mem;
        S32 have = xParticleBatchEmit(wisp_system_id, emit, &mem);
        if (!have) {
            break;
        }
        wisp_particle* p = (wisp_particle*)mem, *endp = p + have;
        for (; p != endp; p++) {
            random_sphere_offset(p->loc, radius);
            p->loc.x += cx; p->loc.y += cy; p->loc.z += cz;

            F32 vang = (2.0f * M_PI / 4294967296.0f) * xrand_RandomInt32();
            F32 vy = vy_min + vy_delta * xrand_RandomInt32();
            F32 vmag = vmag_min + vmag_delta * xrand_RandomInt32();
            F32 r = vmag * xsqrt(1.0f - xsqr(vy));
            p->vel.assign(r * icos(vang), vy * vmag, r * isin(vang));

            p->size = size_min + size_delta * xrand_RandomInt32();
            p->life = props->heat_magnify * (life_min + life_delta * xrand_RandomInt32());
            F32 ilife = 1.0f / p->life;
            p->dsize = ilife * (p->size * growth);
            p->alpha = 255.0f;
            p->dalpha = -255.0f * ilife;
            p->rot = (2.0f * M_PI / 4294967296.0f) * xrand_RandomInt32() - M_PI;
            p->drot = drot_min + drot_delta * xrand_RandomInt32();
        }

        emit -= have;
    }
}

void zFlame::emit_smoke(F32 dheat, F32 dt)
{
    if (!smoke_emitter) {
        return;
    }
    F32 rate = tweak::smoke::rate_scale_heat * (1.0f - effects_heat) + -tweak::smoke::rate_scale_dheat * dheat;
    if (rate <= 0.0f)
        return;
    if (rate > tweak::smoke::rate_max)
        rate = tweak::smoke::rate_max;
    smoke_emitted += zParticleCustomRequestFireSmoke(rate * dt);

    S32 emit = (S32)smoke_emitted;
    if (emit <= 0)
        return;
    smoke_emitted -= emit;

    xVec3* buffer = (xVec3*)xMEMPUSHTEMP_L(emit * (2 * sizeof(xVec3)), 0, 2246);
    xASSERT_L(2247, buffer);

    xVec3* loc = buffer;
    xVec3* vel = buffer + emit;
    F32 cx = mat.pos.x, cy = mat.pos.y, cz = mat.pos.z;
    F32 x_min = cx + scale.x * (-0.5f * tweak::smoke::emit_width);
    F32 y_min = cy + scale.x * tweak::smoke::y_min;
    F32 z_min = cz + scale.x * (-0.5f * tweak::smoke::emit_width);
    F32 xz_range = scale.x * ((1.0f / 4294967296.0f) * tweak::smoke::emit_width);
    F32 y_range = scale.x * ((1.0f / 4294967296.0f) * (tweak::smoke::y_max - tweak::smoke::y_min));
    F32 vel_min = tweak::smoke::vel_min * scale.x;
    F32 vel_range = (1.0f / 4294967296.0f) * (tweak::smoke::vel_max * scale.x - vel_min);
    for (S32 i = 0; i < emit; i++) {
        loc[i].x = x_min + xz_range * xrand_RandomInt32();
        loc[i].y = y_min + y_range * xrand_RandomInt32();
        loc[i].z = z_min + xz_range * xrand_RandomInt32();
        vel[i].assign(0.0f, vel_min + vel_range * xrand_RandomInt32(), 0.0f);
    }

    F32 size_min = tweak::smoke::size_min * scale.x;
    F32 size_max = tweak::smoke::size_max * scale.x;
    zParticleCustomEmitFireSmoke(loc, vel, emit, tweak::smoke::life_min * props->heat_magnify,
                                 props->heat_magnify * (tweak::smoke::life_max - tweak::smoke::life_min), size_min, size_max - size_min, dt);
    xMEMPOPTEMP(buffer);
}

namespace {

    struct flame_distance_pair
    {
        F32 dist;
        zFlame* flame;
    };

}

void zFlame::unlink_nearby()
{
    zFlame** n = nearby, **endn = n + nearby_size;
    for (; n != endn; n++) {
        xASSERT_L(2344, *n != 0);
        zFlame& nf = **n;
        xASSERT_L(2346, nf.nearby_size > 0);

        zFlame** m = nf.nearby;
        for (; *m != this; m++) {
            xASSERT_L(2352, (m - nf.nearby) < nf.nearby_size);
        }

        nf.nearby_size--;
        *m = nf.nearby[nf.nearby_size];
    }
    nearby_size = 0;

#if DEBUG
    memset(nearby, 0, sizeof(nearby));
#endif
}

void zFlame::relink_nearby(zFlame* old_addr)
{
    zFlame** n = nearby, **endn = n + nearby_size;
    for (; n != endn; n++) {
        zFlame& bro = **n;
        xASSERT_L(2374, bro.nearby_size > 0);
        zFlame** m = bro.nearby;
        for (; *m != old_addr; m++) {
            xASSERT_L(2378, (m - bro.nearby) < bro.nearby_size);
        }
        *m = this;
    }
}

void zFlame::refresh_nearby()
{
    unlink_nearby();

    zFlame* found[16];
    S32 found_size = zFire::find_in_sphere(found, 16, mat.pos, radius * tweak::heat_spread_radius);
    zFlame** n, **endn;

    if (found_size > MAX_NEARBY) {
        flame_distance_pair pairs[16];
        flame_distance_pair* p = pairs;
        for (n = found, endn = n + found_size; n != endn; n++) {
            zFlame& bro = **n;
            if (bro.nearby_size >= MAX_NEARBY)
                continue;
            F32 dx = mat.pos.x - bro.mat.pos.x;
            F32 dy = mat.pos.y - bro.mat.pos.y;
            F32 dz = mat.pos.z - bro.mat.pos.z;
            p->flame = &bro;
            p->dist = xsqrt(xsqr(dx) + xsqr(dy) + xsqr(dz)) - bro.radius;
            p++;
        }

        found_size = p - pairs;
        if (found_size >= MAX_NEARBY) {
            isort_float(pairs, found_size, sizeof(flame_distance_pair), 0);
            found_size = MAX_NEARBY;
        }
        for (n = found, endn = n + found_size, p = pairs; n != endn; n++, p++)
            *n = p->flame;
    }

    for (n = found, endn = n + found_size; n != endn; n++) {
        zFlame& bro = **n;
        if (bro.nearby_size >= MAX_NEARBY)
            continue;
        xASSERT_L(2438, nearby_size < MAX_NEARBY);
        nearby[nearby_size] = &bro;
        nearby_size++;
        bro.nearby[bro.nearby_size] = this;
        bro.nearby_size++;
    }
}

#if DEBUG || RELEASE
namespace {
    DECOMP_FORCEACTIVE("textures_size > 0", "cells_size > 0", "max_cards > 0", "zFire.h", "head_link.next != &tail_link", "subframe < groups_size", "offset < (groups_size * cards_per_group)", "(U32)(card - group.cards) < group.used")
}
#endif
