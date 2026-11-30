#ifndef ZSMASHRING_H
#define ZSMASHRING_H

#include "xColor.h"
#include "xMath3.h"

struct tweak_callback;

class zSmashRingEmitter
{
public:
    struct config_type
    {
        U32 texture;
        S32 texture_repeats;
        F32 radius_inner;
        F32 radius_outer;
        F32 radial_vel;
        F32 emit_dist;
        F32 gravity_rise;
        F32 gravity_fall;
        F32 max_height;
        F32 height_damp;
        S32 ring_segments;
        xColor color_lower;
        xColor color_upper;
    };

    struct activity_data;

    static void load_default_config(config_type& cfg);
    void create();
    void start(const config_type& cfg, const xVec3& center);
    void move(const xVec3& center); // UNUSED
    void stop();
    bool active() const { return act != NULL; }
    void update(F32 dt);

    static activity_data* alloc_activity();
    static void free_activity(activity_data* v);
    void activate();
    void deactivate();
    static void add_config_tweaks(const char* prefix, config_type& cfg, const tweak_callback* cb, void* context);

    activity_data* act;
};

void zSmashRingSceneEnter();
void zSmashRingSceneExit();
void zSmashRingReset();
void zSmashRingUpdate(F32 dt);
void zSmashRingRender();

#endif
