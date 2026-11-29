#ifndef ZPOURSTREAM_H
#define ZPOURSTREAM_H

#include "xBase.h"
#include "xMath3.h"
#include "zPourStreamWidgetAsset.h"

struct pointer_asset;
struct ptank_pool;

namespace zFX
{

enum { MAX_POUR_TEXTURES = 8 };

class zPourStreamParticleSystem
{
public:
    struct config
    {
        F32 min_life;
        F32 max_life;
        F32 min_size;
        F32 max_size;
        F32 velocity_min;
        F32 velocity_max;
        F32 emit_rate;
        F32 slow;
        F32 fade_start;
        F32 gravity;
        U8 r;
        U8 g;
        U8 b;
        U8 cinematic_only;
        F32 system_emit_time;
        F32 glow;
        F32 min_rot;
        F32 max_rot;
        F32 size_delta;
        xVec3 start_velocity;
        xVec3 velocity_dir_scale;
    };

    struct particle
    {
        xVec3 pos;
        F32 size;
        xVec3 vel;
        F32 life;
        F32 rot;
        F32 rot_delta;
        S32 texture_index;
        config* cfg;
    };

    struct TextureSystem
    {
        S32 system_id;
        U32 texture_id;
    };

    static void setup();
    static U32 register_texture(U32 texId);
    static void scene_setup();
    static void add_tweaks(const char* prefix, config* dust);
    static void emit(const xVec3& position, const xVec3& normal, F32& emit_remaining, const xVec3& velocity, F32 dt,
                     config* cfg, F32 velocity_scale, F32 emit_scale, U32 systemIdx);
    static void emit_line(const xVec3& startPos, const xVec3& endPos, const xVec3& normal, F32& emit_remaining,
                          const xVec3& velocity, F32 dt, config* cfg, U32 systemIdx); // UNUSED
    static S32 update(U8* mem, S32 count, ptank_pool& pool_, F32 dt, void*);

    static config default_config;
    static U32 numTextureSystems;
    static TextureSystem textureSystems[MAX_POUR_TEXTURES];
    static bool need_setup;
};

} // namespace zFX

class zPourStreamWidget : public xBase
{
    zPourStreamWidgetAsset* asset;
    pointer_asset* pourPointer;
    xMat3x3 pointerMat;
    F32 numToEmit;
    F32 emitRemaining;
    U32 systemIdx;
    zFX::zPourStreamParticleSystem::config streamConfig;

public:
    zPourStreamWidget(zPourStreamWidgetAsset* theAsset);

    static void Init(xBase& data, xDynAsset& asset, size_t asset_size);
    void EventCB(xBase*, U32 toEvent, const F32* toParam, xBase*, U32);
    static void EventCB(xBase* from, xBase* to, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32 toParamWidgetID);
    void Update(F32 dt);
};

struct PourStreamList
{
    zPourStreamWidget* widget;
    PourStreamList* next;
};

class zPourStreamManager
{
public:
    static void Init();
    static void UpdateAll(F32 dt);
    static void AddPourStreamWidget(zPourStreamWidget* inWidget);
    static void ShutDown();

private:
    static PourStreamList* headList;
};

#endif
