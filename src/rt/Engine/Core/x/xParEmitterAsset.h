#ifndef XPAREMITTERASSET_H
#define XPAREMITTERASSET_H

#include "xBaseAsset.h"
#include "xMath3.h"

struct xPECircle
{
    F32 radius;
    F32 deflection;
    xVec3 dir;
};

struct xPESphere
{
    F32 radius;
};

struct xPERect
{
    F32 x_len;
    F32 z_len;
};

struct xPELine
{
    xVec3 pos1;
    xVec3 pos2;
    F32 radius;
};

struct xPEVolume
{
    U32 emit_volumeID;
};

struct xPEOffsetPoint
{
    xVec3 offset;
};

struct xPEVCyl
{
    F32 height;
    F32 radius;
    F32 deflection;
};

// GUESSED NAMES
enum eParBoneRegion
{
    eParBoneRegionPoint,
    eParBoneRegionSphere,
    eParBoneRegionVerticalCircle,
    eParBoneRegionRightCircle,
    eParBoneRegionUpCircle,
    eParBoneRegionAtCircle,
    eParBoneRegionSphereEdge,
    eParBoneRegionVerticalCircleEdge,
    eParBoneRegionRightCircleEdge,
    eParBoneRegionUpCircleEdge,
    eParBoneRegionAtCircleEdge
};

// xPEEntBone::flags
// GUESSED NAMES
#define k_XPEENTBONE_TRANSFORM_VELOCITY 0x1
#define k_XPEENTBONE_TRANSFORM_OFFSET 0x2
#define k_XPEENTBONE_USE_ROOT_Y 0x4

struct xPEEntBone
{
    U8 flags;
    U8 type;
    U8 bone;
    U8 pad1;
    xVec3 offset;
    F32 radius;
    F32 deflection;
};

// GUESSED NAMES
enum eParBoundRegion
{
    eParBoundRegionVolume,
    eParBoundRegionEdge
};

// xPEEntBound::flags
#define k_XPEENTBOUND_TRANSFORM_VELOCITY 0x1 // GUESSED NAME

struct xPEEntBound
{
    U8 flags;
    U8 type;
    U8 pad1;
    U8 pad2;
    F32 expand;
    F32 deflection;
};

// GUESSED NAMES
enum eParRegion
{
    eParRegionPoint,
    eParRegionXZCircleEdge,
    eParRegionXZCircle,
    eParRegionXZRectEdge,
    eParRegionXZRect,
    eParRegionLine,
    eParRegionVolume,
    eParRegionSphereEdge,
    eParRegionSphere,
    eParRegionOffsetPoint,
    eParRegionSphereEdgeUpper,
    eParRegionSphereEdgeLower,
    eParRegionVCylEdge,
    eParRegionCircleEdge,
    eParRegionCircle,
    eParRegionEntBone,
    eParRegionEntBound
};

struct xParEmitterAsset : xBaseAsset
{
    U8 emit_flags;
    U8 emit_type;
    U16 pad;
    U32 propID;
    union
    {
        xPECircle e_circle;
        xPESphere e_sphere;
        xPERect e_rect;
        xPELine e_line;
        xPEVolume e_volume;
        xPEOffsetPoint e_offsetp;
        xPEVCyl e_vcyl;
        xPEEntBone e_entbone;
        xPEEntBound e_entbound;
    };
    U32 attachToID;
    xVec3 pos;
    xVec3 vel;
    F32 vel_angle_variation;
    U32 cull_mode;
    F32 cull_dist_sqr;
};

// GUESSED NAMES
enum eParInterp
{
    eParInterpConstA,
    eParInterpConstB,
    eParInterpRandom,
    eParInterpLinear,
    eParInterpSine,
    eParInterpCosine,
    eParInterpSawTooth,
    eParInterpStep,
    eParInterpCount
};

struct xParInterp
{
    F32 val[2];
    U32 interp;
    F32 freq;
    F32 oofreq;

    void order()
    {
        if (val[1] < val[0]) {
            F32 tmp = val[1];
            val[1] = val[0];
            val[0] = tmp;
        }
    }

    void set(F32 val); // UNUSED
};

struct xParEmitterPropsAsset : xBaseAsset
{
    U32 parSysID;
    union
    {
        xParInterp rate;
        xParInterp value[1];
    };
    xParInterp life;
    xParInterp size_birth;
    xParInterp size_death;
    xParInterp color_birth[4];
    xParInterp color_death[4];
    xParInterp vel_scale;
    xParInterp vel_angle;
    xVec3 vel;
    U32 emit_limit;
    F32 emit_limit_reset_time;
};

#endif
