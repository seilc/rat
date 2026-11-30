#ifndef ZDUST_H
#define ZDUST_H

#include "types.h"

struct xVec3;
struct tweak_callback;
struct tweak_info;

class zDustRingEmitter
{
public:
    enum { MAX_ACTIVE = 8 };

    struct config_type
    {
        F32 radius_inner;
        F32 radius_outer;
        F32 intensity;
        F32 alpha;
        F32 rate_scale;
    };

    static void scene_enter();
    static void reset_all();
    static void update_all(F32 dt);
    static void load_default_config(config_type& cfg);

    void create();
    void reset(); // UNUSED
    void set_config(const config_type* cfg); // UNUSED
    bool activate();
    void deactivate();

    bool active() const
    {
        return data != NULL;
    }

    void kickup(const xVec3& center, F32 force, F32 dt);
    void refresh_activity();
#if DEBUG || RELEASE
    void debug_init(const char* tweak_prefix);
    void debug_update(F32 dt);
    void add_tweaks(const char* tweak_prefix);
#endif

private:
    struct activity_data;
#if DEBUG || RELEASE
    struct debug_data;
#endif

    static activity_data* start_activity();
    static void stop_activity(activity_data* activity);
    static void add_config_tweaks(const char* prefix, config_type& cfg, const tweak_callback* cb, void* context);
    static void check_active(const tweak_info& info);
    static void on_refresh_config(const tweak_info& info);

    static activity_data* activities;
    static S32 activities_used;

    const config_type* cfg;
    activity_data* data;
#if DEBUG || RELEASE
    debug_data* debug;
#endif
};

void zDustSceneEnter();
void zDustReset();
void zDustUpdate(F32 dt);
void zDustRender();

#endif
