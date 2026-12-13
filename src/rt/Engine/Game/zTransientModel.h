#ifndef ZTRANSIENTMODEL_H
#define ZTRANSIENTMODEL_H

#include "xColor.h"
#include "xMath3.h"

struct tweak_callback;

// zTransientModelEmitter::spawn::flags
#define k_ZTRANSIENT_MODEL_SPAWN_GROUNDED 0x1 // GUESSED NAME

class zTransientModelEmitter
{
public:
    struct config_type
    {
        S32 max_active;
        S32 overlap_max;
        F32 overlap_radius;
        F32 kill_dist;
        F32 fade_in_time;
        F32 fade_out_time;
        F32 max_life;
        F32 scale_min;
        F32 scale_max;
        F32 intensity_min;
        F32 intensity_max;
        xFColor color;
        const U32* models;
        S32 models_size;
    };

    struct activity_data;

    static void set_default_config(config_type& cfg);
    void create();
    void reset(); // UNUSED
    S32 size() const;
    void activate(const config_type& cfg);
    void deactivate();
    void set_config(const config_type& cfg);
    const config_type& get_config() const; // UNUSED
    void spawn(const xMat4x3& mat, F32 fade_in_time, U32 flags);
    void update(F32 dt);
    void render();
    bool active() const { return act != NULL; }

    activity_data* alloc_activity();
    void free_activity(activity_data* v);
    static void add_config_tweaks(const char* prefix, config_type& cfg, const tweak_callback* cb, void* context);

    activity_data* act;
};

void zTransientModelSceneEnter();
void zTransientModelSceneExit();
void zTransientModelReset();
void zTransientModelUpdate(F32 dt);
void zTransientModelRender();

#endif
