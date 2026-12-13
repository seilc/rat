#include "xCommon.h"
#include "zSplash.h"

#include "xCam.h"
#include "xDebugTweak.h"
#include "xFile.h"
#include "xIM.h"
#include "xIni.h"
#include "xMath.h"
#include "xMemory.h"
#include "xParticleBatch.h"
#include "xPtankPool.h"
#include "xRand.h"
#include "xRenderState.h"
#include "xSndMgr.h"
#include "xString.h"
#include "xstransvc.h"
#include "xutil.h"
#include "zGlobals.h"
#include "zPlayer.h"
#include "zRenderState.h"
#include "zScene.h"

#include <stdlib.h>
#include <string.h>

// GUESSED NAMES
#define MAX_TEXTURES 8
#define MAX_CHAIN_LINKS 8

namespace
{
    enum
    {
        MAX_SPLASH_EMITTERS = 64,
        MAX_PLUME_EMITTERS = 16,
        MAX_BUBBLE_EMITTERS = 16,
        MAX_CHAIN_EMITTERS = 32
    };

#if DEBUG || RELEASE
    void debug_emit(const tweak_info&);
#endif
    void compute_cubic_coeff(F32& a, F32& b, F32& c, F32 S, F32 T);

    namespace tweak
    {
        xTWEAKABLE F32 emit_y_bias = 0.085f;
        xTWEAKABLE F32 zbias = 5.0f;

        namespace plume
        {
            xTWEAKABLE F32 alpha_coeff1 = 8.067227f;
            xTWEAKABLE F32 alpha_coeff2 = -14.789916f;
            xTWEAKABLE F32 alpha_coeff3 = 6.722689f;
            xTWEAKABLE F32 fade_in_time = 0.1f;
            xTWEAKABLE F32 fade_out_time = 0.1f;
        } // namespace plume

#if DEBUG || RELEASE
        namespace test
        {
            S32 type = 3;
            bool track_player;
            F32 emit_rate;
            F32 emit_random_radius = 3.0f;
            F32 emit_loc_x = 26.0f;
            F32 emit_loc_y = -1.6f;
            F32 emit_loc_z = 17.0f;
        } // namespace test

        void on_change_plume_fade(const tweak_info& info);

        const tweak_callback cb_emit = { debug_emit };
        const tweak_callback cb_plume_fade = { on_change_plume_fade };
#endif

        void add_tweaks()
        {
            const char* prefix = "FX|Splash|\001Globals|";

            xAUTOTWEAK_VAR(prefix, emit_y_bias, -1.0f, 1.0f, NULL, NULL, 0, true);
            xAUTOTWEAK_VAR(prefix, zbias, 0.0f, 1000000000.0f, NULL, NULL, 0, true);

            xAUTOTWEAK_VAR(prefix, plume::alpha_coeff1, 0.0f, 0.0f, NULL, NULL, 0, true);
            xAUTOTWEAK_VAR(prefix, plume::alpha_coeff2, 0.0f, 0.0f, NULL, NULL, 0, true);
            xAUTOTWEAK_VAR(prefix, plume::alpha_coeff3, 0.0f, 0.0f, NULL, NULL, 0, true);
            xAUTOTWEAK_VAR(prefix, plume::fade_in_time, 0.001f, 0.999f, &cb_plume_fade, NULL, 0, true);
            xAUTOTWEAK_VAR(prefix, plume::fade_out_time, 0.001f, 0.999f, &cb_plume_fade, NULL, 0, true);

            xAUTOTWEAK_MESSAGE(prefix, "test|\001Emit", "Go!", &cb_emit, NULL, 0, false);
            xAUTOTWEAK_BOOL_VAR(prefix, test::track_player, NULL, NULL, 0, true);
            xAUTOTWEAK_VAR(prefix, test::emit_rate, 0.0f, 100000.0f, NULL, NULL, 0, true);
            xAUTOTWEAK_VAR(prefix, test::emit_random_radius, 0.0f, 100000.0f, NULL, NULL, 0, true);
            xAUTOTWEAK_VAR(prefix, test::emit_loc_x, -1000000000.0f, 1000000000.0f, NULL, NULL, 0, true);
            xAUTOTWEAK_VAR(prefix, test::emit_loc_y, -1000000000.0f, 1000000000.0f, NULL, NULL, 0, true);
            xAUTOTWEAK_VAR(prefix, test::emit_loc_z, -1000000000.0f, 1000000000.0f, NULL, NULL, 0, true);
        }

#if DEBUG || RELEASE
        void on_change_plume_fade(const tweak_info& info)
        {
            F32 total_fade_time = plume::fade_in_time + plume::fade_out_time;

            if (total_fade_time > 1.0f) {
                if (info.value == &plume::fade_in_time)
                    plume::fade_in_time = 1.0f - plume::fade_out_time;
                else
                    plume::fade_out_time = 1.0f - plume::fade_in_time;
            }

            compute_cubic_coeff(plume::alpha_coeff1, plume::alpha_coeff2, plume::alpha_coeff3, plume::fade_in_time,
                                1.0f - plume::fade_out_time);
        }
#endif
    } // namespace tweak

    const char ini_filename[] = "SPLASH.INI";
    const char* texture_key_names[MAX_TEXTURES] = { "cone", "mist", "ring", "streak", "plume", "bubble", "trail", "drips" };

    struct mist_particle
    {
        xVec3 loc;
        F32 size;
        F32 age;
        F32 age_rate;
        F32 y_vel;
        F32 y_accel;
        F32 size_vel;
        xColor color;
        F32 alpha;
        F32 pad;
    };

    struct ring_particle
    {
        xVec3 loc;
        F32 size;
        F32 age;
        F32 age_rate;
        F32 rx;
        F32 rz;
        F32 size_vel;
        xColor color;
        F32 alpha;
        U8 fade_in;
        U8 pad[3];
    };

    struct streak_particle
    {
        xVec3 loc;
        F32 width;
        F32 length;
        xVec3 vel;
        F32 age;
        F32 age_rate;
        F32 length_vel;
        F32 length_max;
        F32 y_accel;
        xColor color;
        F32 alpha;
        F32 pad1;
    };

    struct plume_particle
    {
        xVec3 loc;
        F32 size;
        F32 age;
        F32 age_rate;
        F32 y_accel;
        F32 size_vel;
        xVec3 vel;
        xColor color;
    };

    RwTexture* cone_texture;

    struct splash_emitter
    {
        F32 age;
        F32 age_rate;
        xVec3 center;
        F32 radius;
        F32 radius_vel;
        F32 dxz;
        F32 dxz_vel;
        F32 dy;
        F32 dy_vel;
        F32 dy_accel;
        F32 alpha_start;
        F32 alpha_delta;
        F32 u;
        struct
        {
            F32 emit_end;
            F32 rate;
            F32 emitted;
            F32 age_rate;
            F32 size_start;
            F32 size_delta;
            F32 size_vel;
            xColor color;
            F32 y_vel;
            F32 y_accel;
        } mist;
        struct
        {
            F32 emit_begin;
            F32 emit_end;
            F32 rate;
            F32 emitted;
            F32 age_rate_min;
            F32 age_rate_delta;
            F32 size_min;
            F32 size_delta;
            xColor color;
        } ring;
        struct
        {
            F32 emit_end;
            F32 rate;
            F32 emitted;
            F32 age_rate_min;
            F32 age_rate_delta;
            F32 vel_min;
            F32 vel_delta;
            F32 width;
            F32 length;
            xColor color;
            F32 y_accel;
        } streak;
    };

    splash_emitter* splash_emitters;
    S32 splash_emitters_size;

    struct plume_emitter
    {
        F32 emit_time;
        F32 emit_end;
        F32 emitted;
        F32 rate;
        xVec3 center;
        F32 radius;
        F32 vel_min;
        F32 vel_delta;
        F32 vel_angle;
        F32 size_min;
        F32 size_delta;
        F32 size_scale;
        F32 age_rate_min;
        F32 age_rate_delta;
        F32 y_accel;
        xColor color;
    };

    plume_emitter* plume_emitters;
    S32 plume_emitters_size;

    struct bubble_emitter
    {
        F32 age;
        F32 age_rate;
        xVec3 center;
    };

    bubble_emitter* bubble_emitters;
    S32 bubble_emitters_size;

    struct chain_link
    {
        F32 time;
        S32 type;
    };

    struct chain_config
    {
        chain_link links[MAX_CHAIN_LINKS];
        chain_link ordered_links[MAX_CHAIN_LINKS];
        S32 links_size;
    };

    struct chain_emitter
    {
        const chain_config* chain;
        xVec3 loc;
        F32 time;
        S32 next_link;
    };

    chain_emitter* chain_emitters;
    S32 chain_emitters_size;
    S32 mist_system_id;
    S32 ring_system_id;
    S32 streak_system_id;
    S32 plume_system_id;
    S32 trail_system_id;
    S32 drips_system_id;

    enum type_enum
    {
        TYPE_SPLASH,
        TYPE_PLUME,
        TYPE_BUBBLE,
        TYPE_CHAIN,
        MAX_TYPE
    };

    struct splash_config
    {
        struct
        {
            F32 life;
            F32 radius_birth;
            F32 radius_death;
            F32 dxz_birth;
            F32 dxz_death;
            F32 dy_birth;
            F32 dy_max;
            F32 dy_airtime;
            S32 alpha_birth;
            S32 alpha_death;
            U32 sound_group_id;
        } cone;
        struct
        {
            F32 rate;
            F32 size_min;
            F32 size_max;
            F32 size_scale;
            F32 life;
            F32 y_vel;
            F32 y_accel;
            xColor color;
        } mist;
        struct
        {
            F32 emit_begin;
            F32 emit_end;
            F32 rate;
            F32 life_min;
            F32 life_max;
            F32 size_min;
            F32 size_max;
            xColor color;
        } ring;
        struct
        {
            F32 emit_end;
            F32 rate;
            F32 life_min;
            F32 life_max;
            F32 vel_min;
            F32 vel_max;
            F32 width;
            F32 length;
            F32 y_accel;
            xColor color;
        } streak;
        splash_emitter initial;
    };

    struct plume_config
    {
        F32 emit_end;
        F32 rate;
        F32 radius;
        F32 life_min;
        F32 life_max;
        F32 vel_min;
        F32 vel_max;
        F32 vel_angle;
        F32 size_min;
        F32 size_max;
        F32 size_scale;
        F32 y_accel;
        xColor color;
        plume_emitter initial;
    };

    struct bubble_config
    {
        F32 rate;
        F32 life;
        bubble_emitter initial;
    };

    struct splash_planner
    {
        char name[64];
        type_enum type;
        union
        {
            splash_config splash;
            plume_config plume;
            bubble_config bubble;
            chain_config chain;
        };
    };

    splash_planner* planners;

    struct type_mapping
    {
        const char* name;
        S32 type;
    };

    type_mapping* type_mappings;
    S32 types_size;
    U32 texture_ids[MAX_TEXTURES];
    S32 cone_texture_repeats = 4;

    void compute_cubic_coeff(F32& a, F32& b, F32& c, F32 S, F32 T)
    {
        F32 S2 = S * S, T2 = T * T, idenom = -1.0f / ((S - 1.0f) * S * (T2 - T));
        a = idenom * (S + T - 1.0f);
        b = idenom * (-S2 - T * S - T2 + 1.0f);
        c = -(a + b);
    }

    void refresh_splash(splash_config& cfg)
    {
        splash_emitter& initial = cfg.initial;
        F32 ilife = 1.0f / cfg.cone.life;

        initial.age = 0.0f;
        initial.age_rate = ilife;
        initial.radius = cfg.cone.radius_birth;
        initial.radius_vel = ilife * (cfg.cone.radius_death - cfg.cone.radius_birth);
        initial.dxz = cfg.cone.dxz_birth;
        initial.dxz_vel = ilife * (cfg.cone.dxz_death - cfg.cone.dxz_birth);
        initial.alpha_start = 0.5f + cfg.cone.alpha_birth;
        initial.alpha_delta = (F32)cfg.cone.alpha_death - (F32)cfg.cone.alpha_birth;
        initial.u = 0.0f;

        F32 Y0 = cfg.cone.dy_birth, Ym = cfg.cone.dy_max, Yd = Ym - Y0, T1 = cfg.cone.dy_airtime, iT1 = 1.0f / T1;
        F32 temp = xsqrt(Ym * Yd);

        initial.dy = cfg.cone.dy_birth;
        initial.dy_vel = iT1 * (2.0f * (temp + (Ym - Y0)));
        initial.dy_accel = iT1 * (iT1 * (-2.0f * (2.0f * temp + (2.0f * Ym - Y0))));

        initial.mist.emit_end = cfg.cone.dy_airtime * ilife;
        initial.mist.rate = cfg.mist.rate;
        initial.mist.emitted = 0.0f;
        initial.mist.size_start = cfg.mist.size_min;
        initial.mist.size_delta = cfg.mist.size_max - cfg.mist.size_min;
        initial.mist.size_vel = cfg.mist.size_scale * cfg.mist.life;
        initial.mist.age_rate = 1.0f / cfg.mist.life;
        initial.mist.color = cfg.mist.color;
        initial.mist.y_vel = cfg.mist.y_vel;
        initial.mist.y_accel = cfg.mist.y_accel;

        initial.ring.emit_begin = cfg.ring.emit_begin * ilife;
        initial.ring.emit_end = cfg.ring.emit_end * ilife;
        initial.ring.rate = cfg.ring.rate;
        initial.ring.emitted = 0.0f;
        initial.ring.age_rate_min = 1.0f / cfg.ring.life_max;
        F32 ring_age_rate_max = 1.0f / cfg.ring.life_min;
        initial.ring.age_rate_delta = ring_age_rate_max - initial.ring.age_rate_min;
        initial.ring.size_min = cfg.ring.size_min;
        initial.ring.size_delta = cfg.ring.size_max - cfg.ring.size_min;
        initial.ring.color = cfg.ring.color;

        initial.streak.emit_end = cfg.streak.emit_end * ilife;
        initial.streak.rate = cfg.streak.rate;
        initial.streak.emitted = 0.0f;
        initial.streak.age_rate_min = 1.0f / cfg.streak.life_max;
        F32 streak_age_rate_max = 1.0f / cfg.streak.life_min;
        initial.streak.age_rate_delta = streak_age_rate_max - initial.streak.age_rate_min;
        initial.streak.vel_min = cfg.streak.vel_min;
        initial.streak.vel_delta = cfg.streak.vel_max - cfg.streak.vel_min;
        initial.streak.width = cfg.streak.width;
        initial.streak.length = cfg.streak.length;
        initial.streak.y_accel = cfg.streak.y_accel;
        initial.streak.color = cfg.streak.color;
    }

    void refresh_plume(plume_config& cfg)
    {
        plume_emitter& initial = cfg.initial;

        initial.emit_time = 0.0f;
        initial.emit_end = cfg.emit_end;
        initial.emitted = 0.0f;
        initial.rate = cfg.rate;
        initial.radius = cfg.radius;
        initial.vel_min = cfg.vel_min;
        initial.vel_delta = cfg.vel_max - cfg.vel_min;
        initial.vel_angle = DEG2RAD(cfg.vel_angle);
        initial.size_min = cfg.size_min;
        initial.size_delta = cfg.size_max - cfg.size_min;
        initial.size_scale = cfg.size_scale;
        initial.age_rate_min = 1.0f / cfg.life_max;
        F32 age_rate_max = 1.0f / cfg.life_min;
        initial.age_rate_delta = age_rate_max - initial.age_rate_min;
        initial.y_accel = cfg.y_accel;
        initial.color = cfg.color;
    }

    void refresh_bubble(bubble_config& cfg)
    {
        bubble_emitter& initial = cfg.initial;
    }

    void refresh_chain(chain_config& chain)
    {
        xMemoryCopyUpA32(chain.ordered_links, chain.links, chain.links_size * sizeof(chain_link));
        quicksort_float(chain.ordered_links, chain.links_size, sizeof(chain_link), 0);
    }

    struct compare_ini_values
    {
        S32 operator()(const char* v1, const xIniValue& v2)
        {
            return stricmp(v1, v2.tok);
        }
    };

    inline const xIniValue* get_value(const char* name, const xIniValue* values, S32 values_size)
    {
        const xIniValue* val = binary_find(values, values + values_size, name, compare_ini_values());
        return val == values + values_size ? NULL : val;
    }

    inline void read_value(F32& v, const char* name, const xIniValue* values, S32 values_size)
    {
        const xIniValue* iv = get_value(name, values, values_size);
        if (iv)
            v = atof(iv->val);
    }

    inline void read_value(S32& v, const char* name, const xIniValue* values, S32 values_size)
    {
        const xIniValue* iv = get_value(name, values, values_size);
        if (iv)
            v = atoi(iv->val);
    }

    inline void read_value(xColor& v, const char* name, const xIniValue* values, S32 values_size)
    {
        const xIniValue* iv = get_value(name, values, values_size);
        if (!iv) return;

        char* nextoken;
        char* s = xStrTok((char*)iv->val, " \t,;{}", &nextoken);
        for (U8* c = (U8*)&v, *endc = c + 4; c != endc && s; c++) {
            *c = atoi(s);
            s = xStrTok(NULL, " \t,;{}", &nextoken);
        }
    }

    inline void read_hashed_text(U32& v, const char* name, const xIniValue* values, S32 values_size)
    {
        const xIniValue* iv = get_value(name, values, values_size);
        if (iv)
            v = xStrHash(iv->val);
    }

    void load_splash(splash_config& cfg, const xIniValue* values, S32 values_size)
    {
        read_value(cfg.cone.life, "cone.life", values, values_size);
        read_value(cfg.cone.radius_birth, "cone.radius_birth", values, values_size);
        read_value(cfg.cone.radius_death, "cone.radius_death", values, values_size);
        read_value(cfg.cone.dxz_birth, "cone.dxz_birth", values, values_size);
        read_value(cfg.cone.dxz_death, "cone.dxz_death", values, values_size);
        read_value(cfg.cone.dy_birth, "cone.dy_birth", values, values_size);
        read_value(cfg.cone.dy_max, "cone.dy_max", values, values_size);
        read_value(cfg.cone.dy_airtime, "cone.dy_airtime", values, values_size);
        read_value(cfg.cone.alpha_birth, "cone.alpha_birth", values, values_size);
        read_value(cfg.cone.alpha_death, "cone.alpha_death", values, values_size);
        read_hashed_text(cfg.cone.sound_group_id, "cone.sound_group", values, values_size);

        read_value(cfg.mist.rate, "mist.rate", values, values_size);
        read_value(cfg.mist.size_min, "mist.size_min", values, values_size);
        read_value(cfg.mist.size_max, "mist.size_max", values, values_size);
        read_value(cfg.mist.size_scale, "mist.size_scale", values, values_size);
        read_value(cfg.mist.life, "mist.life", values, values_size);
        read_value(cfg.mist.y_vel, "mist.y_vel", values, values_size);
        read_value(cfg.mist.y_accel, "mist.y_accel", values, values_size);
        read_value(cfg.mist.color, "mist.color", values, values_size);

        read_value(cfg.ring.emit_begin, "ring.emit_begin", values, values_size);
        read_value(cfg.ring.emit_end, "ring.emit_end", values, values_size);
        read_value(cfg.ring.rate, "ring.rate", values, values_size);
        read_value(cfg.ring.life_min, "ring.life_min", values, values_size);
        read_value(cfg.ring.life_max, "ring.life_max", values, values_size);
        read_value(cfg.ring.size_min, "ring.size_min", values, values_size);
        read_value(cfg.ring.size_max, "ring.size_max", values, values_size);
        read_value(cfg.ring.color, "ring.color", values, values_size);

        read_value(cfg.streak.emit_end, "streak.emit_end", values, values_size);
        read_value(cfg.streak.rate, "streak.rate", values, values_size);
        read_value(cfg.streak.life_min, "streak.life_min", values, values_size);
        read_value(cfg.streak.life_max, "streak.life_max", values, values_size);
        read_value(cfg.streak.vel_min, "streak.vel_min", values, values_size);
        read_value(cfg.streak.vel_max, "streak.vel_max", values, values_size);
        read_value(cfg.streak.width, "streak.width", values, values_size);
        read_value(cfg.streak.length, "streak.length", values, values_size);
        read_value(cfg.streak.y_accel, "streak.y_accel", values, values_size);
        read_value(cfg.streak.color, "streak.color", values, values_size);
    }

    void load_plume(plume_config& cfg, const xIniValue* values, S32 values_size)
    {
        read_value(cfg.emit_end, "emit_end", values, values_size);
        read_value(cfg.rate, "rate", values, values_size);
        read_value(cfg.radius, "radius", values, values_size);
        read_value(cfg.life_min, "life_min", values, values_size);
        read_value(cfg.life_max, "life_max", values, values_size);
        read_value(cfg.vel_min, "vel_min", values, values_size);
        read_value(cfg.vel_max, "vel_max", values, values_size);
        read_value(cfg.vel_angle, "vel_angle", values, values_size);
        read_value(cfg.size_min, "size_min", values, values_size);
        read_value(cfg.size_max, "size_max", values, values_size);
        read_value(cfg.size_scale, "size_scale", values, values_size);
        read_value(cfg.y_accel, "y_accel", values, values_size);
        read_value(cfg.color, "color", values, values_size);
    }

    void load_bubble(bubble_config& cfg, const xIniValue* values, S32 values_size)
    {
        read_value(cfg.rate, "rate", values, values_size);
        read_value(cfg.life, "life", values, values_size);
    }

    void load_chain(chain_config& chain, const xIniValue* values, S32 values_size)
    {
        chain_link* link = chain.links, *max_link = link + MAX_CHAIN_LINKS;
        const xIniValue* iv = values, *end_iv = iv + values_size;
        for (; iv != end_iv; iv++) {
            if (stricmp(iv->tok, "start") != 0) {
                continue;
            }

            char* nextoken;
            char* s = xStrTok((char*)iv->val, ",;{}", &nextoken);
            if (!s) continue;
            s = trim_ws(s);
            link->time = xStrParseFloat(s);
            s = xStrTok(NULL, ",;{}", &nextoken);
            if (!s) continue;
            s = trim_ws(s);
            link->type = zSplashFindType(s);
            if (link->type == -1)
                continue;
            link++;
        }

        chain.links_size = link - chain.links;
    }

    void load_planner(splash_planner& plan, xIniSection& sec, xIniFile& ini)
    {
        xIniValue* values = ini.Values + sec.first;
        S32 values_size = sec.count;

        const xIniValue* iv = values, *end_iv = iv + values_size;
        for (; iv != end_iv; iv++) {
            if (stricmp(iv->tok, "type") == 0)
                break;
        }
        if (iv == end_iv) {
            return;
        }

        const char* type = iv->val;

        if (stricmp(type, "chain") == 0) {
            plan.type = TYPE_CHAIN;
            load_chain(plan.chain, values, values_size);
            return;
        }

        quicksort_istr(values, sec.count, sizeof(xIniValue));

        if (stricmp(type, "splash") == 0) {
            plan.type = TYPE_SPLASH;
            load_splash(plan.splash, values, values_size);
        }
        else if (stricmp(type, "plume") == 0) {
            plan.type = TYPE_PLUME;
            load_plume(plan.plume, values, values_size);
        }
        else if (stricmp(type, "bubble") == 0) {
            plan.type = TYPE_BUBBLE;
            load_bubble(plan.bubble, values, values_size);
        }
    }

    void load_globals(xIniValue* values, S32 values_size)
    {
        quicksort_istr(values, values_size, sizeof(xIniValue));

        for (S32 i = 0; i < MAX_TEXTURES; i++)
            read_hashed_text(texture_ids[i], texture_key_names[i], values, values_size);

        read_value(cone_texture_repeats, "cone_texture_repeats", values, values_size);
    }

    void load_ini_configs()
    {
        void* mem = NULL;
        xIniFile* ini = NULL;
        xIniSection* sections = NULL;
        U32 memsize;

        types_size = 0;
        mem = iFileLoad(ini_filename, NULL, &memsize);
        if (!mem)
            return;

        ini = xIniParse((char*)mem, memsize);
        if (ini) {
            sections = (xIniSection*)RwMallocL(ini->NumSections * sizeof(xIniSection), rwMEMHINTDUR_NADURATION, 774);

            quicksort_istr(ini->Sections, ini->NumSections, sizeof(xIniSection));

            xIniSection* isec = ini->Sections;
            xIniSection* end_isec = isec + ini->NumSections;
            xIniSection* osec = sections;
            for (; isec != end_isec; isec++) {
                if (isec > ini->Sections && stricmp(isec->sec, isec[-1].sec) == 0)
                    continue;
                if (stricmp(isec->sec, "*Globals*") == 0) {
                    load_globals(ini->Values + isec->first, isec->count);
                    continue;
                }

                *osec = *isec;
                osec++;
                types_size++;
            }

            planners = new (eMemStaticType_0, eMemMgrTag_Splash) splash_planner[types_size];
            type_mappings = new (eMemStaticType_0, eMemMgrTag_Splash) type_mapping[types_size];

            splash_planner* plan = planners;
            splash_planner* end_plan = planners + types_size;
            xIniSection* sec = sections;
            type_mapping* m = type_mappings;
            for (; plan != end_plan; ++plan, ++sec, ++m) {
                strcpy(plan->name, sec->sec);
                m->name = plan->name;
                m->type = plan - planners;
            }
            quicksort_istr(type_mappings, types_size, sizeof(type_mapping));

            plan = planners; sec = sections;
            for (; plan != end_plan; ++plan, ++sec) {
                if (sec->sec)
                    load_planner(*plan, *sec, *ini);
            }
        }

        if (mem)
            RwFree(mem);

        if (ini)
            xIniDestroy(ini);

        if (sections)
            RwFree(sections);
    }

    splash_emitter* alloc_splash_emitter()
    {
        xASSERT_L(836, splash_emitters_size < MAX_SPLASH_EMITTERS);
        return &splash_emitters[splash_emitters_size++];
    }

    void free_splash_emitter(splash_emitter* emitter)
    {
        xASSERT_L(841, (emitter >= splash_emitters) && (emitter < (splash_emitters + splash_emitters_size)));
        splash_emitters_size--;
        *emitter = splash_emitters[splash_emitters_size];
    }

    plume_emitter* alloc_plume_emitter()
    {
        xASSERT_L(848, plume_emitters_size < MAX_PLUME_EMITTERS);
        return &plume_emitters[plume_emitters_size++];
    }

    void free_plume_emitter(plume_emitter* emitter)
    {
        xASSERT_L(853, (emitter >= plume_emitters) && (emitter < (plume_emitters + plume_emitters_size)));
        plume_emitters_size--;
        *emitter = plume_emitters[plume_emitters_size];
    }

    bubble_emitter* alloc_bubble_emitter()
    {
        xASSERT_L(860, bubble_emitters_size < MAX_BUBBLE_EMITTERS);
        return &bubble_emitters[bubble_emitters_size++];
    }

    void free_bubble_emitter(bubble_emitter* emitter)
    {
        xASSERT_L(865, (emitter >= bubble_emitters) && (emitter < (bubble_emitters + bubble_emitters_size)));
        bubble_emitters_size--;
        *emitter = bubble_emitters[bubble_emitters_size];
    }

    chain_emitter* alloc_chain_emitter()
    {
        xASSERT_L(872, chain_emitters_size < MAX_CHAIN_EMITTERS);
        return &chain_emitters[chain_emitters_size++];
    }

    // UNUSED: needed to match (speculative code)
    void free_chain_emitter(chain_emitter* chain_emitter)
    {
        xASSERT((chain_emitter >= chain_emitters) && (chain_emitter < (chain_emitters + chain_emitters_size)));
        chain_emitters_size--;
        *chain_emitter = chain_emitters[chain_emitters_size];
    }

    void emit_splash_internal(S32 type, const xVec3& loc)
    {
        xASSERT_L(884, (type >= 0) && (type < types_size));

        const splash_planner& plan = planners[type];

        switch (plan.type) {
        case TYPE_SPLASH:
            if (splash_emitters_size < MAX_SPLASH_EMITTERS) {
                splash_emitter& splash = *alloc_splash_emitter();
                splash = plan.splash.initial;
                splash.center = loc;
                splash.u = xurand();
                xSndMgrPlay(xSndMgrGetSoundGroup(plan.splash.cone.sound_group_id), 0, &loc);
            }
            break;
        case TYPE_PLUME:
            if (plume_emitters_size < MAX_PLUME_EMITTERS) {
                plume_emitter& plume = *alloc_plume_emitter();
                plume = plan.plume.initial;
                plume.center = loc;
            }
            break;
        case TYPE_BUBBLE:
            if (bubble_emitters_size < MAX_BUBBLE_EMITTERS) {
                bubble_emitter& bubble = *alloc_bubble_emitter();
                bubble = plan.bubble.initial;
                bubble.center = loc;
            }
            break;
        case TYPE_CHAIN:
            if (chain_emitters_size < MAX_CHAIN_EMITTERS) {
                chain_emitter& emitter = *alloc_chain_emitter();
                emitter.chain = &plan.chain;
                emitter.loc = loc;
                emitter.time = 0.0f;
                emitter.next_link = 0;
            }
        }
    }

    S32 update_mist_particles(U8* mem, S32 count, ptank_pool& apool, F32 dt, void*)
    {
        ptank_pool__pos_color_size& pool = (ptank_pool__pos_color_size&)apool;

        mist_particle* p = (mist_particle*)mem, *end = p + count;

        while (p != end) {
            p->age += p->age_rate * dt;

            F32 t = p->age;
            if (t >= 1.0f) {
                *p = *--end;
                continue;
            }

            F32 dv = p->y_accel * dt;
            p->loc.y += dt * (p->y_vel + 0.5f * dv);
            p->y_vel += dv;
            p->size += p->size_vel * dt;

            xIF_SPHERE_VISIBLE(p->loc.m_RwV3d, p->size) {
                pool.next();
                if (!pool.valid()) {
                    end = p;
                    break;
                }

                *pool.color = p->color;
                pool.color->a = p->alpha * (1.0f - t);
                *pool.pos = p->loc;
                pool.size->assign(p->size, p->size);
            }

            p++;
        }

        return end - (mist_particle*)mem;
    }

    S32 update_ring_particles(U8* mem, S32 count, ptank_pool& apool, F32 dt, void*)
    {
        ptank_pool__color_mat& pool = (ptank_pool__color_mat&)apool;

        ring_particle* p = (ring_particle*)mem, *end = p + count;

        while (p != end) {
            xASSERT_L(1067, p->age_rate > 0.0f);
            p->age += p->age_rate * dt;

            F32 t = p->age;
            if (t >= 1.0f) {
                *p = *--end;
                continue;
            }

            p->size += p->size_vel * dt;

            xIF_SPHERE_VISIBLE(p->loc.m_RwV3d, p->size) {
                pool.next();
                if (!pool.valid()) {
                    end = p;
                    break;
                }

                *pool.color = p->color;

                if (p->fade_in && t < 0.2f) {
                    F32 alpha = t / 0.2f;
                    pool.color->a = p->alpha * alpha;
                } else {
                    pool.color->a = p->alpha * (1.0f - t);
                }

                F32 rx = p->rx * p->size, rz = p->rz * p->size;
                pool.mat->right.assign(rx, 0.0f, rz);
                pool.mat->up.assign(-rz, 0.0f, rx);
                pool.mat->pos = p->loc;
            }

            p++;
        }

        return end - (ring_particle*)mem;
    }

    S32 update_streak_particles(U8* mem, S32 count, ptank_pool& apool, F32 dt, void*)
    {
        ptank_pool__color_mat& pool = (ptank_pool__color_mat&)apool;

        const xMat4x3& cam_mat = *(const xMat4x3*)RwFrameGetMatrix(RwCameraGetFrame(globals.screen->icam));
        F32 ax = cam_mat.at.x, ay = cam_mat.at.y, az = cam_mat.at.z;

        streak_particle* p = (streak_particle*)mem, *end = p + count;

        while (p != end) {
            p->age += p->age_rate * dt;

            F32 t = p->age;
            if (t >= 1.0f) {
                *p = *--end;
                continue;
            }

            p->vel.y += p->y_accel * dt;
            p->loc.x += p->vel.x * dt;
            p->loc.y += p->vel.y * dt;
            p->loc.z += p->vel.z * dt;
            p->length += p->length_vel * dt;

            xIF_SPHERE_VISIBLE(p->loc.m_RwV3d, p->width) {
                pool.next();
                if (!pool.valid()) {
                    end = p;
                    break;
                }

                if (p->length > p->length_max) {
                    p->length = p->length_max;
                }

                *pool.color = p->color;
                pool.color->a = p->alpha * (1.0f - t);

                pool.mat->right.x = p->vel.y * az - ay * p->vel.z;
                pool.mat->right.y = p->vel.z * ax - az * p->vel.x;
                pool.mat->right.z = p->vel.x * ay - ax * p->vel.y;

                F32 mag = pool.mat->right.length();
                pool.mat->right *= (mag == 0.0f) ? 0.0f : p->width / mag;

                mag = p->vel.length();
                if (mag == 0.0f) {
                    pool.mat->up.assign(0.0f, 0.0f, 0.0f);
                } else {
                    mag = p->length / mag;
                    pool.mat->up.assign(p->vel.x * mag, p->vel.y * mag, p->vel.z * mag);
                }

                pool.mat->pos.x = p->loc.x - 0.5f * pool.mat->up.x;
                pool.mat->pos.y = p->loc.y - 0.5f * pool.mat->up.y;
                pool.mat->pos.z = p->loc.z - 0.5f * pool.mat->up.z;
            }

            p++;
        }

        return end - (streak_particle*)mem;
    }

    void emit_splash_mist(splash_emitter& splash, F32 r0, F32 y0, F32 dt);
    void emit_splash_ring(splash_emitter& splash, F32 r0, F32 y0, F32 dt);
    void emit_splash_streak(splash_emitter& splash, F32 dt);

    void update_splash_emitters(F32 dt)
    {
        splash_emitter* e = splash_emitters, *ende = e + splash_emitters_size;

        while (e != ende) {
            F32 old_age = e->age;
            e->age += e->age_rate * dt;
            if (e->age >= 1.0f) {
                free_splash_emitter(e);
                ende--;
                continue;
            }

            F32 r0 = e->radius + e->dxz;
            F32 y0 = e->dy;
            e->radius += e->radius_vel * dt;
            e->dxz += e->dxz_vel * dt;

            F32 dyv = e->dy_accel * dt;
            e->dy += 0.5f * dyv * dt + e->dy_vel * dt;
            e->dy_vel += dyv;

            if (e->dy < 0.0f) e->dy = 0.0f;

            emit_splash_mist(*e, r0, y0, dt);

            if (e->age >= e->ring.emit_begin && e->age <= e->ring.emit_end) {
                emit_splash_ring(*e, r0, y0, dt);
            }

            if (e->age <= e->streak.emit_end) {
                emit_splash_streak(*e, dt);
            }

            if (e->age >= e->mist.emit_end) {
                e->mist.rate = 0.0f;
            }

            e++;
        }
    }

    inline void emit_splash_streak(splash_emitter& splash, F32 dt)
    {
        splash.streak.emitted += xParticleBatchRequest(streak_system_id, splash.streak.rate * dt);
        S32 emit = splash.streak.emitted;
        if (emit <= 0)
            return;

        splash.streak.emitted -= emit;

        F32 cx = splash.center.x, cy = splash.center.y, cz = splash.center.z;

        while (emit > 0) {
            U8* mem;
            S32 have = xParticleBatchEmit(streak_system_id, emit, &mem);
            if (!have) {
                break;
            }

            streak_particle* p = (streak_particle*)mem, *endp = p + have;
            for (; p != endp; p++) {
                F32 ang = 2.0f * M_PI * xurand(), ca = icos(ang), sa = isin(ang);
                p->loc.assign(splash.radius * ca + cx, cy, splash.radius * sa + cz);

                F32 vel = splash.streak.vel_delta * xurand() + splash.streak.vel_min;
                p->vel.assign(vel * (splash.dxz * ca), splash.dy * vel, vel * (splash.dxz * sa));

                p->width = splash.streak.width;
                p->age = 0.0f;
                p->age_rate = splash.streak.age_rate_delta * xurand() + splash.streak.age_rate_min;
                p->length = 0.0f;
                p->length_max = splash.streak.length;
                p->length_vel = vel;
                p->y_accel = splash.streak.y_accel;
                p->color = splash.streak.color;
                p->alpha = 1.0039216f * splash.streak.color.a - 0.01f;
            }

            emit -= have;
        }
    }

    inline void emit_splash_ring(splash_emitter& splash, F32 r0, F32 y0, F32 dt)
    {
        splash.ring.emitted += xParticleBatchRequest(ring_system_id, splash.ring.rate * dt);
        S32 emit = splash.ring.emitted;
        if (emit <= 0)
            return;

        splash.ring.emitted -= emit;

        F32 r1 = splash.radius + splash.dxz;
        F32 y1 = splash.dy;
        F32 dr = r1 - r0, dy = y1 - y0;
        F32 cx = splash.center.x, cy = splash.center.y, cz = splash.center.z;
        while (emit > 0) {
            U8* mem;
            S32 have = xParticleBatchEmit(ring_system_id, emit, &mem);
            if (!have) {
                break;
            }

            ring_particle* p = (ring_particle*)mem, *endp = p + have;
            for (; p != endp; p++) {
                F32 ang = 2.0f * M_PI * xurand(), ca = icos(ang), sa = isin(ang);
                F32 r = dr * xurand() + r0;

                p->loc.x = r * ca + cx;
                p->loc.y = cy;
                p->loc.z = r * sa + cz;
                p->age = 0.0f;
                p->age_rate = splash.ring.age_rate_delta * xurand() + splash.ring.age_rate_min;
                xASSERT_L(1146, p->age_rate > 0.0f);
                p->size = 0.0f;
                p->size_vel = p->age_rate * (splash.ring.size_delta * xurand() + splash.ring.size_min);
                p->color = splash.ring.color;
                p->alpha = 1.0039216f * splash.ring.color.a - 0.01f;

                F32 rot = 2.0f * M_PI * xurand();
                p->rx = icos(rot);
                p->rz = isin(rot);

                p->fade_in = 0;
            }

            emit -= have;
        }
    }

    inline void emit_splash_mist(splash_emitter& splash, F32 r0, F32 y0, F32 dt)
    {
        splash.mist.emitted += xParticleBatchRequest(mist_system_id, splash.mist.rate * dt);
        S32 emit = splash.mist.emitted;
        if (emit <= 0)
            return;

        splash.mist.emitted -= emit;

        F32 r1 = splash.radius + splash.dxz, y1 = splash.dy;
        F32 dr = r1 - r0, dy = y1 - y0;
        F32 cx = splash.center.x, cy = splash.center.y + y0, cz = splash.center.z;
        F32 size_start = splash.mist.size_start, size_delta = splash.mist.size_delta;
        F32 A = splash.mist.y_accel;
        F32 iA = 1.0f / A;
        F32 V0;
        if (splash.dy_vel <= 0.0f)
            V0 = 0.0f;
        else if (splash.dy_vel > splash.mist.y_vel)
            V0 = splash.mist.y_vel;
        else
            V0 = splash.dy_vel;

        while (emit > 0) {
            U8* mem;
            S32 have = xParticleBatchEmit(mist_system_id, emit, &mem);
            if (!have) {
                break;
            }

            mist_particle* p = (mist_particle*)mem, *endp = p + have;
            while (p != endp) {
                F32 ang = 2.0f * M_PI * xurand(), ca = icos(ang), sa = isin(ang);
                F32 t = xurand(), r = dr * t + r0;

                p->loc.x = r * ca + cx;
                p->loc.y = dy * t + cy;
                p->loc.z = r * sa + cz;

                p->size = size_delta * xurand() + size_start;
                p->size_vel = splash.mist.size_vel * p->size;

                F32 Yc = p->loc.y + 0.5f * p->size - cy;
                F32 Vc = V0 + 0.5f * p->size_vel;
                F32 det = Vc * Vc - 2.0f * A * Yc;
                if (det < 0.0f) continue;
                F32 max_age = iA * (-Vc - xsqrt(det));
                if (max_age < 1.0f && max_age > 0.001f)
                    p->age_rate = 1.0f / max_age;
                else
                    p->age_rate = splash.mist.age_rate;
                p->age = 0.0f;
                p->y_vel = V0;
                p->y_accel = A;
                p->color = splash.mist.color;
                p->alpha = 1.0039216f * splash.mist.color.a - 0.01f;

                p++;
            }

            emit -= have;
        }
    }

    S32 update_plume_particles(U8* mem, S32 count, ptank_pool& apool, F32 dt, void*)
    {
        ptank_pool__pos_color_size& pool = (ptank_pool__pos_color_size&)apool;

        F32 a1 = tweak::plume::alpha_coeff1;
        F32 a2 = tweak::plume::alpha_coeff2;
        F32 a3 = tweak::plume::alpha_coeff3;
        plume_particle* p = (plume_particle*)mem, *end = p + count;
        while (p != end) {
            p->age += p->age_rate * dt;

            F32 t1 = p->age;
            if (t1 >= 1.0f) {
                *p = *--end;
                continue;
            }

            p->vel.y += p->y_accel * dt;
            p->loc.x += p->vel.x * dt;
            p->loc.y += p->vel.y * dt;
            p->loc.z += p->vel.z * dt;
            p->size += p->size_vel * dt;

            xIF_SPHERE_VISIBLE(p->loc.m_RwV3d, p->size) {
                pool.next();
                if (!pool.valid()) {
                    end = p;
                    break;
                }

                *pool.color = p->color;

                F32 t2 = t1 * t1, t3 = t1 * t2;
                F32 alpha = a1 * t1 + a2 * t2 + a3 * t3;
                if (alpha < 1.0f)
                    pool.color->a = alpha * p->color.a + 0.5f;

                *pool.pos = p->loc;
                pool.size->assign(p->size, p->size);
            }

            p++;
        }

        return end - (plume_particle*)mem;
    }

    void update_plume_emitters(F32 dt)
    {
        plume_emitter* e = plume_emitters, *ende = e + plume_emitters_size;

        while (e != ende) {
            e->emit_time += dt;
            if (e->emit_time >= e->emit_end) {
                free_plume_emitter(e);
                ende--;
                continue;
            }

            e->emitted += xParticleBatchRequest(plume_system_id, e->rate * dt);
            S32 emit = e->emitted;
            if (emit <= 0)
                continue;

            e->emitted -= emit;

            F32 cx = e->center.x, cy = e->center.y, cz = e->center.z;

            while (emit > 0) {
                U8* mem;
                S32 have = xParticleBatchEmit(plume_system_id, emit, &mem);
                if (!have) {
                    break;
                }

                plume_particle* p = (plume_particle*)mem, *endp = p + have;
                for (; p != endp; p++) {
                    F32 ang = 2.0f * M_PI * xurand();
                    F32 ca = icos(ang), sa = isin(ang);
                    F32 rr = e->radius * xsqrt(xurand());

                    p->loc.x = rr * ca + cx;
                    p->loc.y = cy;
                    p->loc.z = rr * sa + cz;

                    F32 vel_mag = e->vel_delta * (xurand() - 0.5f) + e->vel_min;
                    F32 vel_pitch = e->vel_angle * (xurand() - 0.5f);
                    F32 vel_roll = e->vel_angle * (xurand() - 0.5f);
                    F32 svp = isin(vel_pitch), cvp = icos(vel_pitch);
                    F32 svr = isin(vel_roll), cvr = icos(vel_roll);

                    p->vel.x = svr * (vel_mag * cvp);
                    p->vel.y = cvr * (vel_mag * cvp);
                    p->vel.z = vel_mag * -svp;

                    p->age = 0.0f;
                    p->age_rate = e->age_rate_delta * xurand() + e->age_rate_min;
                    p->y_accel = e->y_accel;
                    p->color = e->color;

                    p->size = e->size_delta * xurand() + e->size_min;
                    F32 end_size = p->size * e->size_scale;
                    p->size_vel = p->age_rate * (end_size - p->size);
                }

                emit -= have;
            }

            e++;
        }
    }

    void update_bubble_emitters(F32 dt)
    {
        bubble_emitter* e = bubble_emitters, *ende = e + bubble_emitters_size;

        while (e != ende) {
            F32 old_age = e->age;
            e->age += e->age_rate * dt;
            if (e->age >= 1.0f) {
                free_bubble_emitter(e);
                ende--;
                continue;
            }

            e++;
        }
    }

    void update_chain_emitters(F32 dt)
    {
        for (chain_emitter* e = chain_emitters; e < chain_emitters + chain_emitters_size;) {
            e->time += dt;

            const chain_link* const links = e->chain->ordered_links;
            S32 links_size = e->chain->links_size;

            const chain_link* link = links + e->next_link, *end_link = links + links_size;
            for (; link != end_link && link->time <= e->time; link++)
                emit_splash_internal(link->type, e->loc);

            e->next_link = link - links;

            if (e->next_link >= links_size) {
                chain_emitters_size--;
                *e = chain_emitters[chain_emitters_size];
                continue;
            }

            e++;
        }
    }

    void refresh_system(S32& system_id, ptank_group_type pool_type, U32 texture_id, S32 stride,
                        xParticleBatchUpdateCallback update)
    {
        xParticleBatchSystem system;

        system.rs.src_blend = rwBLENDSRCALPHA;
        system.rs.dst_blend = rwBLENDONE;
        system.rs.flags = 0;
        system.pool_type = pool_type;
        system.rs.texture = !texture_id ? NULL : (RwTexture*)xSTFindAsset(texture_id);
        system.stride = stride;
        system.update = update;
#if DEBUG || RELEASE
        if (system_id != -1) xParticleBatchReplaceSystem(system_id, system);
        else system_id = xPARTICLEBATCHADDSYSTEM_L(system, 1524);
#else
        system_id = xPARTICLEBATCHADDSYSTEM(system);
#endif
    }

    void refresh_textures()
    {
        cone_texture = !texture_ids[0] ? NULL : (RwTexture*)xSTFindAsset(texture_ids[0]);

        refresh_system(mist_system_id, PGT_POS_COLOR_SIZE, texture_ids[1], sizeof(mist_particle),
                       update_mist_particles);
        refresh_system(ring_system_id, PGT_COLOR_MAT, texture_ids[2], sizeof(ring_particle), update_ring_particles);
        refresh_system(streak_system_id, PGT_COLOR_MAT, texture_ids[3], sizeof(streak_particle),
                       update_streak_particles);
        refresh_system(plume_system_id, PGT_POS_COLOR_SIZE, texture_ids[4], sizeof(plume_particle),
                       update_plume_particles);
        refresh_system(trail_system_id, PGT_COLOR_MAT, texture_ids[6], sizeof(ring_particle), update_ring_particles);
        refresh_system(drips_system_id, PGT_POS_COLOR_SIZE, texture_ids[7], sizeof(plume_particle),
                       update_plume_particles);
    }

    void begin_render_cones()
    {
        zRenderState(eRenderStateSplashCones);
        RwRaster* raster = !cone_texture ? NULL : RwTextureGetRaster(cone_texture);
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, raster);
        xRenderStateSetZBias(tweak::zbias);
    }

    void end_render_cones()
    {
        xRenderStateResetZBias();
    }

    void render_cones()
    {
        if (splash_emitters_size <= 0) {
            return;
        }

        begin_render_cones();

        S32 verts_size = splash_emitters_size * 32 + (splash_emitters_size - 1) * 2;

        xIMLockContext lock;
        xIMLock(lock, XIM_TRISTRIP, verts_size);

        xVec3* pos = lock.pos;
        xVec2* uv = lock.uv;
        U32* color = (U32*)lock.color;

        F32 du = (1.0f / 15.0f) * cone_texture_repeats;

        const splash_emitter* splash = splash_emitters;
        const splash_emitter* end_splash = splash + splash_emitters_size;
        for (; splash != end_splash; splash++) {
            F32 cx = splash->center.x, cy = splash->center.y, cz = splash->center.z;
            F32 radius = splash->radius;
            F32 dxz = splash->dxz;
            F32 dy = splash->dy;
            F32 alpha = splash->alpha_start + splash->alpha_delta * splash->age;
            U32 splash_color = 0xFFFFFF00 + (U32)alpha;
            F32 u = splash->u, s = 0.0f, c = 1.0f, Ax, Ay, Az, Bx, By, Bz;
            if (splash != splash_emitters) {
                pos->assign(cx, cy, cz + radius); pos++;
                uv++; color++;
            }
            xVec3* const end_pos = pos + 30;
            while (pos != end_pos) {
                Ax = radius * s + cx; Ay = cy; Az = radius * c + cz;
                pos->assign(Ax, Ay, Az); pos++;
                uv->assign(0.0f, u); uv++;
                *color = splash_color; color++;
                Bx = dxz * s + Ax; By = Ay + dy; Bz = dxz * c + Az;
                pos->assign(Bx, By, Bz); pos++;
                uv->assign(1.0f, u);
                uv++;
                *color = splash_color;
                color++;
                u += du;

                F32 tempc = c;
                c = 0.9135454f * c - 0.40673664f * s;
                s = 0.9135454f * s + 0.40673664f * tempc;
            }

            Ax = cx; Ay = cy; Az = cz + radius;
            pos->assign(Ax, Ay, Az); pos++;
            uv->assign(0.0f, u); uv++;
            *color = splash_color; color++;
            Bx = Ax; By = Ay + dy; Bz = Az + dxz;
            pos->assign(Bx, By, Bz); pos++;
            uv->assign(1.0f, u); uv++;
            *color = splash_color; color++;

            if (splash + 1 != end_splash) {
                pos->assign(Bx, By, Bz); pos++;
                uv++; color++;
            }
        }

        xASSERT_L(1637, (pos - lock.pos) == verts_size);
        xIMRender(lock, NULL, 0);
        xIMUnlock(lock);

        end_render_cones();
    }

    void init_globals()
    {
        cone_texture_repeats = 4;
        memset(texture_ids, 0, sizeof(texture_ids));
    }

#if DEBUG || RELEASE
    struct
    {
        F32 splashes_emitted;
        const char** type_labels;
    } debug;

    void test_emit()
    {
        F32 ang = xurand() * (2 * M_PI);
        F32 rr = tweak::test::emit_random_radius * xsqrt(xurand());
        xVec3 loc;
        loc.x = tweak::test::emit_loc_x + rr * isin(ang);
        loc.y = tweak::test::emit_loc_y;
        loc.z = tweak::test::emit_loc_z + rr * icos(ang);

        S32 type = tweak::test::type - 1;
        if (type < 0) type = xrand_RandomInt32() % types_size;
        zSplashEmit(type, loc);
    }

    void debug_emit(const tweak_info&)
    {
        test_emit();
    }

    void update_test(F32 dt)
    {
        if (tweak::test::emit_rate <= 0.0f) {
            return;
        }

        debug.splashes_emitted += tweak::test::emit_rate * dt;
        S32 emit = (S32)debug.splashes_emitted;
        if (emit < 1)
            return;

        S32 max_emit = MAX_SPLASH_EMITTERS - splash_emitters_size;
        if (emit > max_emit) emit = max_emit;
        debug.splashes_emitted -= emit;

        // BUG: subtracts emit twice
        debug.splashes_emitted -= emit;
        for (S32 i = 0; i < emit; i++)
            test_emit();
    }

    void on_change_splash_config(const tweak_info& info)
    {
        refresh_splash(*(splash_config*)info.context);
    }

    void add_splash_tweaks(splash_planner& plan)
    {
        char prefix[128];
        sprintf(prefix, "FX|Splash|%s|", plan.name);

        xAUTOTWEAK_MESSAGE(prefix, "\001type", "splash", NULL, NULL, 0x1, false);

        static tweak_callback cb_cfg = { on_change_splash_config };
        splash_config& cfg = plan.splash;

        xAUTOTWEAK(prefix, "cone|life", &cfg.cone.life, 0.01f, 100.0f, &cb_cfg, &cfg, 0, false);
        xAUTOTWEAK(prefix, "cone|radius_birth", &cfg.cone.radius_birth, 0.0f, 1000000000.0f, &cb_cfg, &cfg, 0, false);
        xAUTOTWEAK(prefix, "cone|radius_death", &cfg.cone.radius_death, 0.0f, 1000000000.0f, &cb_cfg, &cfg, 0, false);
        xAUTOTWEAK(prefix, "cone|dxz_birth", &cfg.cone.dxz_birth, -1000000000.0f, 1000000000.0f, &cb_cfg, &cfg, 0, false);
        xAUTOTWEAK(prefix, "cone|dxz_death", &cfg.cone.dxz_death, -1000000000.0f, 1000000000.0f, &cb_cfg, &cfg, 0, false);
        xAUTOTWEAK(prefix, "cone|dy_birth", &cfg.cone.dy_birth, -1000000000.0f, 1000000000.0f, &cb_cfg, &cfg, 0, false);
        xAUTOTWEAK(prefix, "cone|dy_max", &cfg.cone.dy_max, 0.0f, 1000000000.0f, &cb_cfg, &cfg, 0, false);
        xAUTOTWEAK(prefix, "cone|dy_airtime", &cfg.cone.dy_airtime, 0.0f, 1000000000.0f, &cb_cfg, &cfg, 0, false);
        xAUTOTWEAK(prefix, "cone|alpha_birth", &cfg.cone.alpha_birth, 0, 255, &cb_cfg, &cfg, 0, false);
        xAUTOTWEAK(prefix, "cone|alpha_death", &cfg.cone.alpha_death, 0, 255, &cb_cfg, &cfg, 0, false);

        xAUTOTWEAK(prefix, "mist|rate", &cfg.mist.rate, 0.0f, 100000.0f, &cb_cfg, &cfg, 0, false);
        xAUTOTWEAK(prefix, "mist|size_min", &cfg.mist.size_min, 0.0f, 100.0f, &cb_cfg, &cfg, 0, false);
        xAUTOTWEAK(prefix, "mist|size_max", &cfg.mist.size_max, 0.0f, 100.0f, &cb_cfg, &cfg, 0, false);
        xAUTOTWEAK(prefix, "mist|size_scale", &cfg.mist.size_scale, -100000.0f, 100000.0f, &cb_cfg, &cfg, 0, false);
        xAUTOTWEAK(prefix, "mist|life", &cfg.mist.life, 0.01f, 10.0f, &cb_cfg, &cfg, 0, false);
        xAUTOTWEAK(prefix, "mist|y_vel", &cfg.mist.y_vel, -1000000000.0f, 1000000000.0f, &cb_cfg, &cfg, 0, false);
        xAUTOTWEAK(prefix, "mist|y_accel", &cfg.mist.y_accel, -1000000000.0f, 1000000000.0f, &cb_cfg, &cfg, 0, false);
        xAUTOTWEAK(prefix, "mist|color", &cfg.mist.color, 0, 0, &cb_cfg, &cfg, 0, false);

        xAUTOTWEAK(prefix, "ring|emit_begin", &cfg.ring.emit_begin, 0.01f, 100.0f, &cb_cfg, &cfg, 0, false);
        xAUTOTWEAK(prefix, "ring|emit_end", &cfg.ring.emit_end, 0.01f, 100.0f, &cb_cfg, &cfg, 0, false);
        xAUTOTWEAK(prefix, "ring|rate", &cfg.ring.rate, 0.0f, 100000.0f, &cb_cfg, &cfg, 0, false);
        xAUTOTWEAK(prefix, "ring|life_min", &cfg.ring.life_min, 0.01f, 10.0f, &cb_cfg, &cfg, 0, false);
        xAUTOTWEAK(prefix, "ring|life_max", &cfg.ring.life_max, 0.01f, 100.0f, &cb_cfg, &cfg, 0, false);
        xAUTOTWEAK(prefix, "ring|size_min", &cfg.ring.size_min, 0.0f, 100.0f, &cb_cfg, &cfg, 0, false);
        xAUTOTWEAK(prefix, "ring|size_max", &cfg.ring.size_max, 0.0f, 100.0f, &cb_cfg, &cfg, 0, false);
        xAUTOTWEAK(prefix, "ring|color", &cfg.ring.color, 0, 0, &cb_cfg, &cfg, 0, false);

        xAUTOTWEAK(prefix, "streak|emit_end", &cfg.streak.emit_end, 0.01f, 100.0f, &cb_cfg, &cfg, 0, false);
        xAUTOTWEAK(prefix, "streak|rate", &cfg.streak.rate, 0.0f, 100000.0f, &cb_cfg, &cfg, 0, false);
        xAUTOTWEAK(prefix, "streak|life_min", &cfg.streak.life_min, 0.01f, 10.0f, &cb_cfg, &cfg, 0, false);
        xAUTOTWEAK(prefix, "streak|life_max", &cfg.streak.life_max, 0.01f, 10.0f, &cb_cfg, &cfg, 0, false);
        xAUTOTWEAK(prefix, "streak|vel_min", &cfg.streak.vel_min, 0.0f, 100000.0f, &cb_cfg, &cfg, 0, false);
        xAUTOTWEAK(prefix, "streak|vel_max", &cfg.streak.vel_max, 0.0f, 100000.0f, &cb_cfg, &cfg, 0, false);
        xAUTOTWEAK(prefix, "streak|width", &cfg.streak.width, 0.0f, 100.0f, &cb_cfg, &cfg, 0, false);
        xAUTOTWEAK(prefix, "streak|length", &cfg.streak.length, 0.0f, 100.0f, &cb_cfg, &cfg, 0, false);
        xAUTOTWEAK(prefix, "streak|y_accel", &cfg.streak.y_accel, -1000000000.0f, 1000000000.0f, &cb_cfg, &cfg, 0, false);
        xAUTOTWEAK(prefix, "streak|color", &cfg.streak.color, 0, 0, &cb_cfg, &cfg, 0, false);
    }

    void on_change_plume_config(const tweak_info& info)
    {
        refresh_plume(*(plume_config*)info.context);
    }

    void add_plume_tweaks(splash_planner& plan)
    {
        char prefix[128];
        sprintf(prefix, "FX|Splash|%s|", plan.name);

        xAUTOTWEAK_MESSAGE(prefix, "\001type", "plume", NULL, NULL, 0x1, false);

        static tweak_callback cb_cfg = { on_change_plume_config };
        plume_config& cfg = plan.plume;

        xAUTOTWEAK(prefix, "emit_end", &cfg.emit_end, 0.0f, 100000.0f, &cb_cfg, &cfg, 0, false);
        xAUTOTWEAK(prefix, "rate", &cfg.rate, 0.0f, 100000.0f, &cb_cfg, &cfg, 0, false);
        xAUTOTWEAK(prefix, "radius", &cfg.radius, 0.0f, 100.0f, &cb_cfg, &cfg, 0, false);
        xAUTOTWEAK(prefix, "life_min", &cfg.life_min, 0.0f, 100.0f, &cb_cfg, &cfg, 0, false);
        xAUTOTWEAK(prefix, "life_max", &cfg.life_max, 0.0f, 100.0f, &cb_cfg, &cfg, 0, false);
        xAUTOTWEAK(prefix, "vel_min", &cfg.vel_min, -100000.0f, 100000.0f, &cb_cfg, &cfg, 0, false);
        xAUTOTWEAK(prefix, "vel_max", &cfg.vel_max, -100000.0f, 100000.0f, &cb_cfg, &cfg, 0, false);
        xAUTOTWEAK(prefix, "vel_angle", &cfg.vel_angle, 0.0f, 360.0f, &cb_cfg, &cfg, 0, false);
        xAUTOTWEAK(prefix, "size_min", &cfg.size_min, 0.0f, 100.0f, &cb_cfg, &cfg, 0, false);
        xAUTOTWEAK(prefix, "size_max", &cfg.size_max, 0.0f, 100.0f, &cb_cfg, &cfg, 0, false);
        xAUTOTWEAK(prefix, "size_scale", &cfg.size_scale, -100000.0f, 100000.0f, &cb_cfg, &cfg, 0, false);
        xAUTOTWEAK(prefix, "y_accel", &cfg.y_accel, -1000000000.0f, 1000000000.0f, &cb_cfg, &cfg, 0, false);
        xAUTOTWEAK(prefix, "color", &cfg.color, 0, 0, &cb_cfg, &cfg, 0, false);
    }

    void on_change_bubble_config(const tweak_info& info)
    {
        refresh_bubble(*(bubble_config*)info.context);
    }

    void add_bubble_tweaks(splash_planner& plan)
    {
        char prefix[128];
        sprintf(prefix, "FX|Splash|%s|", plan.name);

        xAUTOTWEAK_MESSAGE(prefix, "\001type", "bubble", NULL, NULL, 0x1, false);

        static tweak_callback cb_cfg = { on_change_bubble_config };
        bubble_config& cfg = plan.bubble;

        xAUTOTWEAK(prefix, "rate", &cfg.rate, 0.0f, 100000.0f, &cb_cfg, &cfg, 0, false);
        xAUTOTWEAK(prefix, "life", &cfg.life, 0.01f, 10.0f, &cb_cfg, &cfg, 0, false);
    }

    void on_change_texture(const tweak_info&)
    {
        refresh_textures();
    }

    void add_global_tweaks()
    {
        static const tweak_callback cb_texture = { on_change_texture };

        const char* prefix = "FX|Splash|\001Globals|Textures|";
        for (S32 i = 0; i < MAX_TEXTURES; i++)
            xAUTOTWEAK_SELECT(prefix, texture_key_names[i], &texture_ids[i], all_texture_labels, all_texture_ids, all_texture_count, &cb_texture, NULL, 0, false);

        prefix = "FX|Splash|\001Globals|";

        xAUTOTWEAK_VAR(prefix, cone_texture_repeats, 1, 1000, NULL, NULL, 0, true);
    }

    void on_change_link(const tweak_info& info)
    {
        splash_planner& plan = *(splash_planner*)info.context;
        refresh_chain(plan.chain);
    }

    void add_link_tweaks(const char* prefix, splash_planner& plan, chain_link& link)
    {
        static const tweak_callback cb_link = { on_change_link };
        xAUTOTWEAK(prefix, "time", &link.time, 0.0f, 100000.0f, &cb_link, &plan, 0, false);
        xAUTOTWEAK_SELECT(prefix, "type", &link.type, debug.type_labels + 1, (S32*)NULL, types_size, &cb_link, &plan, 0, false);
    }

    void on_change_links_size(const tweak_info& info)
    {
        splash_planner& plan = *(splash_planner*)info.context;
        chain_config& chain = plan.chain;
        char prefix[128];

        sprintf(prefix, "FX|Splash|%s", plan.name);
        char* end = prefix + strlen(prefix);

        const tweak_info* parent = xDebugGetTweak(prefix);
        if (!parent) return;
        S32 tweaks = xDebugCountChildTweaks(*parent);
        S32 old_links_size = (tweaks - 2) / 2;

        S32 i;
        for (i = chain.links_size; i < old_links_size; i++) {
            sprintf(end, "|%d ", i);
            xDebugRemoveTweaks(prefix);
        }

        for (i = old_links_size; i < chain.links_size; i++) {
            sprintf(end, "|%d ", i);
            add_link_tweaks(prefix, plan, chain.links[i]);
        }

        refresh_chain(plan.chain);
    }

    void add_chain_tweaks(splash_planner& plan)
    {
        char prefix[128];
        sprintf(prefix, "FX|Splash|%s|", plan.name);
        char* end = prefix + strlen(prefix);

        xAUTOTWEAK_MESSAGE(prefix, "\001type", "chain", NULL, NULL, 0x1, false);

        static const tweak_callback cb_links_size = { on_change_links_size };
        xAUTOTWEAK(prefix, "\002Size", &plan.chain.links_size, 0, MAX_CHAIN_LINKS, &cb_links_size, &plan, 0, false);

        for (S32 i = 0; i < plan.chain.links_size; i++) {
            sprintf(end, "%d ", i);
            add_link_tweaks(prefix, plan, plan.chain.links[i]);
        }
    }

    void debug_init()
    {
        debug.splashes_emitted = 0.0f;

        S32 labels_size = types_size + 1;
        debug.type_labels = (const char**)xDebugTweak_StaticAlloc(labels_size * sizeof(const char*));
        debug.type_labels[0] = "Randomize";
        for (S32 i = 1; i < labels_size; i++)
            debug.type_labels[i] = planners[i - 1].name;

        xTWEAK_SELECT("FX|Splash|\001Globals|test|type", &tweak::test::type, debug.type_labels, NULL, labels_size, NULL, NULL, 0);

        add_global_tweaks();
        tweak::add_tweaks();

        splash_planner* plan = planners;
        splash_planner* end_plan = plan + types_size;
        for (; plan != end_plan; plan++) {
            switch (plan->type) {
            case TYPE_SPLASH:
                add_splash_tweaks(*plan);
                break;
            case TYPE_PLUME:
                add_plume_tweaks(*plan);
                break;
            case TYPE_BUBBLE:
                add_bubble_tweaks(*plan);
                break;
            case TYPE_CHAIN:
                add_chain_tweaks(*plan);
                break;
            }
        }
        const char* prefix = "FX|Splash|";

        xAUTOTWEAK(prefix, "\001Stats|Active Splashes", &splash_emitters_size, 0, 0, NULL, NULL, 0, false);
    }

    void debug_update(F32 dt)
    {
        if (tweak::test::track_player) {
            const xVec3& player_loc = xEntGetFrame(CURPLAYERS[0])->pos;
            tweak::test::emit_loc_x = player_loc.x;
            tweak::test::emit_loc_y = player_loc.y;
            tweak::test::emit_loc_z = player_loc.z;
        }

        update_test(dt);
    }
#else
    inline void debug_init() {}
    inline void debug_update(F32) {}
#endif
} // namespace

void zSplashStartup()
{
    init_globals();
    load_ini_configs();
}

void zSplashSceneEnter()
{
    splash_emitters_size = 0;
    plume_emitters_size = 0;
    bubble_emitters_size = 0;
    chain_emitters_size = 0;

    mist_system_id = -1;
    ring_system_id = -1;
    streak_system_id = -1;
    plume_system_id = -1;
    trail_system_id = -1;
    drips_system_id = -1;

    refresh_textures();

    splash_emitters = new (eMemStaticType_0, eMemMgrTag_Splash) splash_emitter[MAX_SPLASH_EMITTERS];
    plume_emitters = new (eMemStaticType_0, eMemMgrTag_Splash) plume_emitter[MAX_PLUME_EMITTERS];
    bubble_emitters = new (eMemStaticType_0, eMemMgrTag_Splash) bubble_emitter[MAX_BUBBLE_EMITTERS];
    chain_emitters = new (eMemStaticType_0, eMemMgrTag_Splash) chain_emitter[MAX_CHAIN_EMITTERS];

    splash_planner* plan = planners;
    splash_planner* end_plan = plan + types_size;
    for (; plan != end_plan; plan++) {
        switch (plan->type) {
        case TYPE_SPLASH:
            refresh_splash(plan->splash);
            break;
        case TYPE_PLUME:
            refresh_plume(plan->plume);
            break;
        case TYPE_BUBBLE:
            refresh_bubble(plan->bubble);
            break;
        case TYPE_CHAIN:
            refresh_chain(plan->chain);
        }
    }
    debug_init();
}

void zSplashSceneExit()
{
}

void zSplashUpdate(F32 dt)
{
    if (!splash_emitters)
        return;

    debug_update(dt);
    update_chain_emitters(dt);
    update_splash_emitters(dt);
    update_plume_emitters(dt);
    update_bubble_emitters(dt);
}

void zSplashRender()
{
    if (!splash_emitters)
        return;

    render_cones();
}

namespace
{
    struct compare_type_mapping
    {
        S32 operator()(const char* name, const type_mapping& m) const
        {
            return stricmp(name, m.name);
        }
    };
} // namespace

S32 zSplashFindType(const char* name)
{
    xASSERT_FMT_L(2302, name, "You must have a valid string for the splash name");

    type_mapping* end = type_mappings + types_size;
    const type_mapping* found = binary_find(type_mappings, end, name, compare_type_mapping());
    return found == end ? -1 : found->type;
}

void zSplashEmit(S32 type, const xVec3& loc)
{
    if (type == -1)
        return;

    xVec3 bias_loc = { loc.x, loc.y + tweak::emit_y_bias, loc.z };
    emit_splash_internal(type, bias_loc);
}
