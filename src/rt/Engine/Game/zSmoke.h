#ifndef ZSMOKE_H
#define ZSMOKE_H

#include "xBase.h"
#include "xColor.h"
#include "xMath2.h"
#include "xMath3.h"

struct xDynAsset;
struct RwTexture;
struct tweak_info;

struct zSmokeSphereVolume
{
    xVec3 center;
    F32 radius;
    F32 size_min;
    F32 size_max;
    F32 life_min;
    F32 life_max;
    F32 vel_min;
    F32 vel_max;
    F32 growth;
    xVec3 vel_dir;
    F32 vel_dir_vary;
    F32 wind;
    xColor color_birth;
    xColor color_death;
    S32 texture_columns;
    S32 texture_rows;
};

class zSmokeEmitter : private xBase
{
public:
    struct asset_type;

#if DEBUG || RELEASE
    struct debug_info;
#endif

    static void load(xBase& data, xDynAsset& asset, size_t asset_size);
    void load(const asset_type& a);
    void debug_reset();
    void reset();
    void update(F32 dt);
    void prepare_volume(zSmokeSphereVolume& volume) const;
    RwTexture* get_texture() const;
    void create_system();
    void refresh_mat();
    static void update_all(F32 dt);
    static void cb_dispatch(xBase*, xBase* to, U32 event, const F32*, xBase*, U32);
#if DEBUG || RELEASE
    void debug_init();
    void debug_update(F32);
    void add_tweaks();
    static void enable_hilight(const tweak_info& info);
    static void disable_hilight(const tweak_info&);
    static void on_move(const tweak_info& info);
    static void on_change_frame(const tweak_info& info);
    static void on_change_life(const tweak_info& info);
    static void on_change_vel_dir(const tweak_info& info);
    static void on_change_color(const tweak_info& info);
#else
    void debug_init() {}
    void debug_update(F32) {}
#endif

    S32 system_id;

private:
    asset_type* asset;
    xMat4x3 emit_mat;
    F32 emitted;
    S32 flags;
    xVec3 vel_dir;
    S32 max_frame;
    F32 du;
    F32 dv;
    F32 age_rate_min;
    F32 age_rate_range;
    F32 dr;
    F32 dg;
    F32 db;
    F32 da;
#if DEBUG || RELEASE
    debug_info* debug;
#endif
};

struct zSmokeGenom
{
    xVec3 loc;
    F32 size;
    F32 life;
    xVec3 vel;
    xVec2 uv[2];
    xColor color;
    F32 growth;
    F32 wind;
};

void zSmokeSceneEnter();
void zSmokeSceneExit();
void zSmokeUpdate(F32 dt);
void zSmokeEmit(S32 system_id, const zSmokeGenom* genom, S32 amount); // UNUSED
void zSmokeEmitSphere(S32 system_id, const zSmokeSphereVolume& volume, S32 amount);

#endif
