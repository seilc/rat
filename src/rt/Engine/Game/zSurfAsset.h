#ifndef ZSURFASSET_H
#define ZSURFASSET_H

#include "xBaseAsset.h"
#include "xVec3.h"
#include "zHitParameters.h"

// zSurfMatFX::flags
// GUESSED NAMES
#define k_ZSURFMATFX_ENVMAP 0x1
#define k_ZSURFMATFX_BUMPMAP 0x2
#define k_ZSURFMATFX_BUMPENVMAP 0x4
#define k_ZSURFMATFX_SPECULAR 0x10

struct zSurfMatFX
{
    U32 flags;
    U32 bumpmapID;
    U32 envmapID;
    F32 shininess;
    F32 bumpiness;
    U32 dualmapID;
};

struct zSurfColorFX
{
    U16 flags;
    U16 mode;
    F32 speed;
};

// zSurfTextureAnim::mode; zSurfacePropTexAnim::mode
// GUESSED NAMES
#define k_ZSURF_TEXANIM_FORWARD 0
#define k_ZSURF_TEXANIM_BACKWARD 1
#define k_ZSURF_TEXANIM_RANDOM 2

struct zSurfTextureAnim
{
    U16 pad;
    U16 mode;
    U32 group;
    F32 speed;
};

struct zSurfUVFX
{
    S32 mode;
    F32 rot;
    F32 rot_spd;
    xVec3 trans;
    xVec3 trans_spd;
    xVec3 scale;
    xVec3 scale_spd;
    xVec3 min;
    xVec3 max;
    xVec3 minmax_spd;
};

// zSurfAssetBase::phys_flags
// GUESSED NAMES
#define k_ZSURF_SLIDE 0x1
#define k_ZSURF_NOSTAND 0x8
#define k_ZSURF_OOB 0x10
#define k_ZSURF_CLIMBABLE 0x40
#define k_ZSURF_GRABBABLE 0x80

// zSurfAssetBase::surf_type
// GUESSED NAMES
#define k_ZSURF_TYPE_DEFAULT 0
#define k_ZSURF_TYPE_TILE 1
#define k_ZSURF_TYPE_CARPET 2
#define k_ZSURF_TYPE_SHORTGRASS 3
#define k_ZSURF_TYPE_LONGGRASS 4
#define k_ZSURF_TYPE_GRAVEL 5
#define k_ZSURF_TYPE_DIRT 6
#define k_ZSURF_TYPE_MUD 7
#define k_ZSURF_TYPE_THORNS 8
#define k_ZSURF_TYPE_METAL 9
#define k_ZSURF_TYPE_SHEETMETAL 10
#define k_ZSURF_TYPE_CONCRETE 11
#define k_ZSURF_TYPE_MARBLE 12
#define k_ZSURF_TYPE_STONE 13
#define k_ZSURF_TYPE_WOOD 14
#define k_ZSURF_TYPE_SNOW 15
#define k_ZSURF_TYPE_ICE 16
#define k_ZSURF_TYPE_SHALLOWWATER 17
#define k_ZSURF_TYPE_DEEPWATER 18
#define k_ZSURF_TYPE_TAR 19
#define k_ZSURF_TYPE_SPECIAL1 20
#define k_ZSURF_TYPE_DEEPACID 21
#define k_ZSURF_TYPE_NONE 22

struct zSurfAssetBase : xBaseAsset
{
    U8 game_damage_type;
    U8 game_sticky;
    U8 game_damage_flags;
    U8 surf_type;
    U8 phys_pad;
    U8 sld_start;
    U8 sld_stop;
    U8 phys_flags;
    F32 friction;
    zSurfMatFX matfx;
    zSurfColorFX colorfx;
    U32 texture_anim_flags;
    zSurfTextureAnim texture_anim[2];
    U32 uvfx_flags;
    zSurfUVFX uvfx[2];
    U8 on;
    U8 surf_pad[3];
    F32 oob_delay;
    F32 walljump_scale_xz;
    F32 walljump_scale_y;
    F32 damage_timer;
    F32 damage_bounce;
    U32 impact_sound;
};

struct zFootstepsData
{
    U32 particle_emitter;
    U32 sound;
    U32 texture;
    F32 duration;
};

struct zHitDecalData
{
    U32 texture;
    F32 x_size;
    F32 y_size;
};

struct zSurfAssetIN : zSurfAssetBase
{
    U8 dash_impact_type;
    F32 dash_impact_throw_back;
    F32 dash_spray_magnitude;
    F32 dash_cool_rate;
    F32 dash_cool_amount;
    F32 dash_pass;
    F32 dash_ramp_max_distance;
    F32 dash_ramp_min_distance;
    F32 dash_ramp_key_speed;
    F32 dash_ramp_height;
    U32 dash_ramp_target_movepoint_id;
    S32 damage_amount;
    zHitSource damage_type;
    zFootstepsData off_surface;
    zFootstepsData on_surface;
    zHitDecalData hit_decal_data[3];
    F32 off_surface_time;
    U8 swimmable_surface;
    U8 dash_fall;
    U8 need_button_press;
    U8 dash_attach;
    U8 footstep_decals;
    U8 pad1;
    U8 pad2;
    U8 pad3;
    U8 pad4;
    U8 driving_surface_type;
};

#endif
