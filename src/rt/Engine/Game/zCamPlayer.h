#ifndef ZCAMPLAYER_H
#define ZCAMPLAYER_H

#include "xCam.h"
#include "xCamSupport.h"

struct xEnt;

struct zCamPlayer : xCam
{
    struct rest_config
    {
        F32 dist;
        F32 input_center_phi;
        F32 yaw_offset;
        F32 pitch_offset;
    };

    virtual void create();
    virtual void start();
    virtual void update(xScene&, F32 dt);

    void set_rest(const rest_config& cfg, bool lazy, F32 blend_time);
    void set_rest_dist(F32 dist, bool lazy, F32 blend_time);
    F32 get_rest_dist_default() const;
    void get_rest_default(rest_config& cfg) const;
    void set_speed_input_theta(F32 new_speed);
    F32 get_speed_input_theta_default() const;
    void set_secondary_target(const xVec3& center, F32 radius, F32 margin_angle);
    F32 get_current_default_height();
    void set_current_height(F32 val);
    F32 get_current_default_pitch_offset();
    void set_current_pitch_offset(F32 val);
    void set_current_look_xz(F32 val);
    F32 get_current_default_look_xz();
    F32 get_current_default_fov();
    void set_current_fov(F32 val);
    void set_mount_min_offset_tweak(F32 tweak);
    F32 get_default_blend_speed_rest_dist();
    F32 get_default_blend_speed_collide_dist();

private:
    struct target_traits
    {
        xVec3 loc;
        xVec3 vel;
        xVec3 motion;
        xVec3 extra_motion;
    };

    struct basis_traits : xCamCoordPolar
    {
        xVec3 loc;
    };

    target_traits target_goal;
    target_traits target;
    struct
    {
        F32 phi;
        F32 vel_theta;
        F32 vel_phi;
        F32 dphi;
        F32 pitch_offset;
    } input;
    struct
    {
        F32 input_theta;
        F32 input_pitch_offset;
        F32 restore_dist;
        F32 restore_phi;
        F32 target_xz;
        F32 target_y;
        F32 pitch;
        F32 mount;
        F32 look_xz;
        F32 collide_dist;
        F32 pitch_rest;
        F32 pitch_clamp;
    } blend_vel;
    struct
    {
        F32 dtheta;
        F32 dphi;
        F32 ddist;
    } vel_drift;
    struct
    {
        F32 dist;
        F32 dist_goal;
        F32 dist_vel;
        F32 pitch_offset;
        F32 pitch_offset_goal;
        F32 pitch_offset_vel;
        F32 pitch_offset_speed;
        rest_config start;
        rest_config end;
        rest_config vel;
        rest_config cur;
        rest_config goal;
    } zone;
    struct
    {
        F32 delay_start;
        F32 precollide_theta;
        F32 theta_vel;
    } aggression;
    struct
    {
        const xEnt* ent;
        xVec3 center;
        F32 radius;
        F32 margin_angle;
    } secondary;
    struct
    {
        S32 which;
        F32 phi;
        F32 dist;
        F32 theta;
        F32 pitch_offset;
        F32 yaw_offset;
    } start_zone;
    basis_traits basis;
    basis_traits last_basis;
    basis_traits result;
    basis_traits last_result;
    F32 pitch_rest;
    F32 pitch_clamp;
    F32 result_pitch;
    xVec3 look_loc;
    xVec3 losbar_loc;
    xVec3 last_losbar_loc;
    F32 losbar_rail_yoffset;
    F32 last_losbar_rail_yoffset;
    F32 dist_extend;
    F32 dist_extend_vel;
    F32 speed_input_theta;
    F32 rest_dist;
    F32 rest_dist_vel;
    F32 rest_phi;
    F32 rest_phi_vel;
    F32 drest_phi;
    F32 look_pitch;
    xCamSupportPath path;
    xCamSupportLOSBar losbar;
    F32 floor_height;
    F32 mount_height;
    F32 mount_offset;
    F32 last_mount_offset;
    bool grounded;
    bool was_colliding;
    bool first_frame;
    xMat4x3 snap_mat;
    F32 pivot_height;
    F32 pitch_offset;
    F32 look_xz;
    F32 defaultFOV;
    struct
    {
        F32 rest_dist;
        F32 collide_dist;
    } blend_speed;

public:
#if DEBUG || RELEASE
    struct debug_info;

    debug_info* debug;

    virtual void debug_render();
    virtual void add_tweaks(const char* prefix);
#endif

    void set_start_theta(F32 theta) { start_zone.theta = theta; start_zone.which |= 4; }
    void reset_secondary_target() { flags &= ~0x20000; }
    void set_blend_speed_rest_dist(F32 rest_dist) { blend_speed.rest_dist = rest_dist; }
    void set_blend_speed_collide_dist(F32 collide_dist) { blend_speed.collide_dist = collide_dist; }
};

#endif
