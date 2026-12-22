#ifndef ZENERGYSTREAM_H
#define ZENERGYSTREAM_H

#include "zLightWeight.h"
#include "xMath3.h"

struct xFXRibbon;

class xNurbs;

#define MAX_ENERGY_STREAMS 12 // GUESSED NAME

class EnergyStream : public zLightweight<EnergyStream, MAX_ENERGY_STREAMS>
{
public:
    struct config
    {
        F32 speed;
        F32 distance_min;
        F32 distance_max;
        F32 ribbon_texture_repeat;
        F32 rot_change_distance;
        F32 control_rot_blend_k;
        F32 control_t_blend_k;
        F32 control_d_blend_k;
        S32 ribbon_segments;
        F32 t_change;
        F32 rot_change;
        F32 frequency_min;
        F32 frequency_max;
        F32 alpha;
        F32 target_velocity;
        F32 velocity_blend_k;
        F32 change_distance;
        F32 max_width;
        F32 min_width;
    };

private:
    xVec3* target;
    xVec3* velocity;
    F32* velocity_v;
    F32* ribbon_size;
    S32 ribbon_size_start;
    config* cfg;
    xNurbs* spline;
    F32* knots;
    F32 time;
    F32 offset;
    F32 length;
    xVec3* control;
    const xVec3* start;
    const xVec3* end;
    xVec3 direction;
    xMat3x3 mat;
    xFXRibbon* ribbon;

public:
    static config default_config;

    EnergyStream(); // UNUSED
    EnergyStream(const xVec3* start, const xVec3* end, config* use_config); // UNUSED

    EnergyStream& operator=(const EnergyStream& new_stream); // UNUSED

    static void Setup(); // UNUSED
    static void add_tweaks(const char* prefix, config* energy_stream); // UNUSED

    void create_matrix(); // UNUSED
    xVec3 get_random_point(S32 i); // UNUSED
    void Update(F32 dt); // UNUSED
    void Destroy(); // UNUSED
    void Reset(); // UNUSED
    void recalculate(); // UNUSED
    void add_dpos(const xVec3& dpos); // UNUSED
    void update_ribbon(F32 dt); // UNUSED
    void remove(); // UNUSED
};

#endif
