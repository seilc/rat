#ifndef XDECAL_H
#define XDECAL_H

#include "xMath2.h"
#include "xMath3.h"
#include "xColor.h"
#include "containers.h"

#include <rwcore.h>
#include <rpworld.h>

struct xEnt;
struct xModelInstance;
struct xResponseCurve;
struct tweak_info;

namespace xDecal
{
    enum
    {
        BLEND_MODE_INVALID = -1,
        BLEND_MODE_AVERAGE,
        BLEND_MODE_ADDITIVE,
        BLEND_MODE_BRIGHT,
        MAX_BLEND_MODE
    };

    struct animix
    {
        F32 r;
        F32 g;
        F32 b;
        F32 a;
        F32 scale_x;
        F32 scale_y;
    };

    struct curve_node
    {
        F32 t;
        animix ani;
    };

    extern char* blend_mode_labels[MAX_BLEND_MODE];
    extern char* animix_labels[6];

    struct emit_context
    {
        // flags
        enum
        {
            // GUESSED NAMES
            FLAG_NO_MOUNT = 0x1,
            FLAG_PERMANENT = 0x2,
            FLAG_CYCLE = 0x4,
            FLAG_ANIM_COLOR = 0x8,
            FLAG_ANIM_UV = 0x10,
            FLAG_LIT = 0x20,
            FLAG_PAUSE = 0x40,
            FLAG_SKIP_DESTRUCTIBLE = 0x80,
            FLAG_CONVEYOR_FADE = 0x100,
            FLAG_SKINNED = 0x10000,
            FLAG_ANIMATED = 0x20000,
            FLAG_HIDDEN = 0x40000
        };

        U32 owner;
        S32 flags;
        S32 priority;
        S32 max_owned;
        S32 hard_max_owned;
        F32 life;
        F32 pause_time;
        F32 accel_aging;
        F32 max_dist;
        F32 lod_dist;
        xVec2 size;
        S32 blend_mode;
        RwTexture* texture;
        xVec2 uv[2];
        const xResponseCurve* curve;
        void* context;
        void (*emitAtomicCB)(RpAtomic*, const xMat4x3*, const xEnt*, void*);
        void (*destAtomicCB)(RpAtomic*, void*);
        void (*emitVertListCB)(const xVec3*, const U16*, S32, const xMat4x3*, const xEnt*, void*);
    };

    void scene_enter();
    void scene_exit();
    void reset();
    void update(F32 dt);
    void render_all();
    void set_default_emit_context(emit_context& context); // UNUSED
    void emit(const emit_context& ec, const xMat4x3& mat, S32 check_flags);
    void sphere_emit(const emit_context& ec, const xVec3& center, F32 radius, S32 check_flags);
    void emit(const emit_context& ec, const xMat4x3& mat, const xModelInstance& model, bool moving_model, xEnt* driver_ent);
    void emit(const emit_context& ec, const xMat4x3& mat, RpAtomic* model, const xMat4x3* model_mat, bool moving_model,
              xEnt* driver_ent);
    void emit_env(const emit_context& ec, const xMat4x3& mat);
    void remove(U32 owner);
}

void xDecalInit();
void xDecalUpdate(F32 dt);
inline void xDecalDestroy() {}
inline void xDecalRender() {}

struct xDecalEmitter
{
    // config::flags
    enum
    {
        FLAG_NOZTEST = 0x1,
        // GUESSED NAMES
        FLAG_ORIENT_CAMERA = 0x2,
        FLAG_BRIGHT = 0x4
    };

    enum texture_mode
    {
        TM_DEFAULT,
        TM_RANDOM,
        TM_CYCLE,
        MAX_TM,
        FORCE_INT_TM = -1
    };

    struct config
    {
        U32 flags;
        F32 life_time;
        U32 blend_src;
        U32 blend_dst;
        struct
        {
            xVec2 uv[2];
            U8 rows;
            U8 cols;
            texture_mode mode;
        } texture;
    };

    struct curve_node
    {
        F32 time;
        xColor color;
        F32 scale;
    };

    struct unit_data
    {
        U8 flags;
        U8 curve_index;
        U8 u;
        U8 v;
        F32 frac;
        F32 age;
        F32 cull_size;
        xMat4x3 mat;
    };

#if DEBUG || RELEASE
    struct debug_info;
#endif

    void init(S32 max_size, const char* debug_name);
#if DEBUG || RELEASE
    void tweak_init(S32 max_size, const char* debug_name);
#endif
    void set_default_config();
    void set_texture(const char* name);
    void set_texture(U32 id);
    void set_texture(RwTexture* texture);
    void refresh_config();
    void set_curve(const curve_node* curve, size_t size);
    void emit(const xMat4x3& mat, S32 texture_index);
    void emit(const xMat4x3& mat, const xVec3& scale, S32 texture_index);
    void update(F32 dt);
    bool valid() const { return curve_size != 0 && cfg.life_time > 0.0f; }
    size_t texture_units() const { return texture.units; }
    bool need_update() const { return !units.empty() || debug_need_update(); }

    config cfg;
    struct
    {
        RwTexture* asset;
        size_t units;
        xVec2 size;
        xVec2 isize;
        S32 prev;
    } texture;
    static_queue<unit_data> units;
    const curve_node* curve;
    size_t curve_size;
    size_t curve_index;
    F32 ilife;
#if DEBUG || RELEASE
    debug_info* debug;
#endif

    void update_frac(unit_data& unit);
    void get_render_data(const unit_data& unit, F32 scale, xColor& color, xMat4x3& mat, xVec2& uv0, xVec2& uv1,
                         S32 min_alpha);
    S32 select_texture_unit();
    void debug_init(const char* debug_name);
    void debug_update(F32 dt);
    void debug_update_curve();
    bool debug_need_update() const;
#if DEBUG || RELEASE
    void add_tweaks(const char* prefix);
    void add_spiral_tweaks();
    void update_curve_tweaks();
    void create_test_curve(size_t size);
    void move_spiral_to_player();
    static void on_change_curve(const tweak_info& info);
    static void on_change_config(const tweak_info& info);
    static void on_change_node_time(const tweak_info& info);
    static void on_change_texture(const tweak_info& info);
    static void on_change_ztest(const tweak_info&);
#endif
};

#if DEBUG || RELEASE
#define MAX_CURVE_NODES 32 // GUESSED NAME

struct xDecalEmitter::debug_info
{
    const char* name;
    char prefix[128];
    curve_node curve[MAX_CURVE_NODES];
    U32 texture;
    U32 rendered;
    struct
    {
        bool active;
        bool bind_to_player;
        F32 time;
        xVec3 center;
        F32 size;
        F32 scale;
        F32 radius;
        F32 freq;
        F32 duration;
        F32 rate;
        S32 emitted;
    } spiral;
};

inline bool xDecalEmitter::debug_need_update() const
{
    return debug->spiral.active;
}
#else
inline bool xDecalEmitter::debug_need_update() const { return false; }
inline void xDecalEmitter::debug_init(const char*) {}
inline void xDecalEmitter::debug_update(F32) {}

inline void xDecalEmitter::debug_update_curve() {}
#endif

class xDecalSimple
{
public:
#if DEBUG || RELEASE
    static void AddStaticTweaks();
#endif
    void Setup(U32 textureID);
    void CastDecal(xMat4x3* Mat, F32 intensity, F32 size, bool castOnJSP, bool castOnEnts); // UNUSED
    void CastDecalBox(xMat4x3* Mat, F32 intensity, xVec2& radius, xBox& worldBox, bool castOnJSP, bool castOnEnts); // UNUSED
    void Reset(); // UNUSED
    void Render(xMat4x3* Mat, F32 intensity, F32 size); // UNUSED
    void RenderOnJSPOrEnts(xMat4x3* Mat, F32 intensity, F32 size); // UNUSED
    void RenderOnJSPAndEnts(xMat4x3* Mat, F32 intensity, F32 size, xVec2& radius, xBox* worldBox); // UNUSED

protected:
    S32 count;
    bool renderDecal;
    bool renderOnJSP;
    bool forceRenderOnBoth;
    RwRaster* raster;
    S32 numFrameSkipCount;
};

#endif
