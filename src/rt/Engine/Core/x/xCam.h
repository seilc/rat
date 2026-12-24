#ifndef XCAM_H
#define XCAM_H

#include "xColor.h"
#include "xDebugTweak.h"
#include "xMath3.h"
#include "xPad.h"

struct xCamGroup;
struct xCamBlend;
class xCamTransition;
struct xScene;
class zCamSplineCommonMix;
class zCam2Player;
class xCamTimeBias;

#if DEBUG || RELEASE
extern bool gxCamShowDebugMessages;
#endif

enum xCamCoordType
{
    XCAM_COORD_INVALID = -1,
    XCAM_COORD_CART = 0,
    XCAM_COORD_CYLINDER,
    XCAM_COORD_SPHERE,
    XCAM_COORD_MAX
};

struct xCamCoordCylinder
{
    xVec3 origin;
    F32 dist;
    F32 height;
    F32 theta;
};

struct xCamCoordSphere
{
    xVec3 origin;
    F32 dist;
    xQuat dir;
};

struct xCamCoordPolar
{
    xVec3 origin;
    F32 theta;
    F32 phi;
    F32 dist;
};

struct xCamCoord
{
    union
    {
        xVec3 cart;
        xCamCoordCylinder cylinder;
        xCamCoordSphere sphere;
    };
};

enum xCamOrientType
{
    XCAM_ORIENT_INVALID = -1,
    XCAM_ORIENT_QUAT = 0,
    XCAM_ORIENT_EULER,
    XCAM_ORIENT_MAX
};

struct xCamOrientEuler
{
    F32 yaw;
    F32 pitch;
    F32 roll;
};

struct xCamOrient
{
    union
    {
        xQuat quat;
        xCamOrientEuler euler;
    };
};

struct xCamSpatialInfo
{
    xCamCoord coord;
    xCamOrient orient;
};

struct xCamConfigCommon
{
    U8 priority;
    U8 pad1;
    U8 pad2;
    U8 pad3;
    F32 blend_time;
};

struct xCamConfigFollow
{
    struct zone_data
    {
        xVec3 offset;
        xVec3 face;
    };

    zone_data zone_rest;
    zone_data zone_above;
    zone_data zone_below;
    F32 speed_zone_offset;
    F32 speed_zone_face;
    F32 speed_move_orbit;
};

struct xCamTransitionParams : xCamConfigCommon
{
    xCamTransition* mTransitionObject;
};

// xCam::flags
// GUESSED NAMES
#define k_XCAM_STARTED 0x1
#define k_XCAM_TRANSIENT 0x4
#define k_XCAM_NO_COLLISION 0x40
#define k_XCAM_SPRUNG 0x80

// xCam::group_flags
#define k_XCAM_GROUP_BLENDED 0x10 // GUESSED NAME

// xCam::debug.flags
// GUESSED NAMES
#define k_XCAM_DEBUG_RENDER 0x1
#define k_XCAM_DEBUG_RENDER_MASK 0x7
#define k_XCAM_DEBUG_RENDER_OVERRIDE 0x8

struct xCam
{
    xMat4x3 mat;
    xMat4x3 coll_mat;
    F32 fov;
    S32 flags;
    U32 owner;
    xCamGroup* group;
    xPad::analog_data analog;
    xCamCoordType coord_type;
    xCamOrientType orient_type;
    xCamSpatialInfo spatial;
    xCamSpatialInfo coll_spatial;
    xCamConfigCommon cfg_common;

    bool started() const { return flags & k_XCAM_STARTED; }
    bool blending() const { return blender != NULL; }
    xCamBlend* get_blender() const { return blender; }
    bool active();
    bool blendingTo() const; // UNUSED
    bool blendingFrom() const; // UNUSED

    virtual xCam* get_final_dest() { return this; }
    virtual zCamSplineCommonMix* get_common_mix() { return NULL; }
    virtual void create();
    virtual void destroy() {}
    virtual void start();
    virtual void stop();
    virtual void update(xScene& scene, F32 dt) = 0;
    virtual void pre_update(xScene&) {}
    virtual void post_update(xScene&) {}
    virtual xCam* get_next() { return flags & k_XCAM_STARTED ? this : NULL; }
    virtual xCam* find_camera(U32 ownerID) { return owner == ownerID ? this : NULL; }
    virtual zCam2Player* get_zCam2Player() const { return NULL; }
    virtual F32 getCameraPlayerAudioBias() const { return 0.0f; }
    virtual xCamConfigFollow* config_follow() { return NULL; }

    void do_update(xScene& scene, F32 dt)
    {
        pre_update(scene);
        update(scene, dt);
        post_update(scene);
    }

    static void scene_enter();
    static void scene_exit();

    void refresh_mat(xMat4x3& mat, const xCamSpatialInfo& spatial);
    void refresh_mat();
#if DEBUG || RELEASE
    void debug_init();
#else
    void debug_init() {}
#endif

    static void coord_to_local(xVec3& c, const xVec3& loc);
    static void coord_to_local(xCamCoordSphere& c, const xVec3& loc, const xVec3& origin);
    static void coord_to_world(xVec3& loc, const xVec3& c);
    static void coord_to_world(xVec3& loc, const xCamCoordCylinder& c);
    static void coord_to_world(xVec3& loc, const xCamCoordSphere& c);
    static void orient_to_local(xQuat& o, const xMat3x3& mat);
    static void orient_to_local(xCamOrientEuler& o, const xMat3x3& mat);
    static void orient_to_world(xMat3x3& mat, const xQuat& o);
    static void orient_to_world(xMat3x3& mat, const xCamOrientEuler& o);
    static xVec3& convert(xVec3& o, const xCamCoordCylinder& i);
    static xVec3& convert(xVec3& o, const xCamCoordSphere& i);
    static xVec3& convert(xVec3& o, const xCamCoordPolar& i);
    static inline xCamCoordPolar& convert(xCamCoordPolar& o, const xVec3& i); // UNUSED
    static xCamCoordCylinder& convert(xCamCoordCylinder& o, const xCamCoordSphere& i);
    static xCamCoordSphere& convert(xCamCoordSphere& o, const xCamCoordCylinder& i);
    static xQuat& convert(xQuat& o, const xCamOrientEuler& i);
    static xCamOrientEuler& convert(xCamOrientEuler& o, const xQuat& i);
    static void blend(F32& o, F32 a, F32 b, F32 s);
    static void blend_radian(F32& o, F32 a, F32 b, F32 s);
    static void blend(xVec3& o, const xVec3& a, const xVec3& b, F32 s);
    static void blend(xCamCoordCylinder& o, const xCamCoordCylinder& a, const xCamCoordCylinder& b, F32 s);
    static void blend(xCamCoordSphere& o, const xCamCoordSphere& a, const xCamCoordSphere& b, F32 s);
    static void blend(xQuat& o, const xQuat& a, const xQuat& b, F32 s);
    static void blend(xCamOrientEuler& o, const xCamOrientEuler& a, const xCamOrientEuler& b, F32 s);
    static void blend3(F32& o, F32 i0, F32 i1, F32 i2, F32 s);
    static void blend3(xVec3& o, const xVec3& i0, const xVec3& i1, const xVec3& i2, F32 s); // UNUSED
    static void blend3(xCamConfigFollow::zone_data& o, const xCamConfigFollow::zone_data& i0,
                       const xCamConfigFollow::zone_data& i1, const xCamConfigFollow::zone_data& i2, F32 s); // UNUSED
    static void spring_interp(F32& s, F32& v, F32 s0, F32 s1, F32 dt, F32 speed, F32 e);
    static void spring_interp(xVec3& s, F32& v, const xVec3& s0, const xVec3& s1, F32 dt, F32 speed, F32 e);
    static inline void spring_interp(xVec3& s, xVec3& v, const xVec3& s0, const xVec3& s1, F32 dt, F32 speed, F32 e); // UNUSED
    static void spring_interp(xQuat& s, F32& v, const xQuat& s0, const xQuat& s1, F32 dt, F32 speed, F32 e);
    template <class T, class U>
    static void spring_interp(T& s, U& v, const T& s0, const T& s1, F32 dt, F32 speed);
    static void spring_interp_xz(xVec3& s, F32& v, const xVec3& s0, const xVec3& s1, F32 dt, F32 speed, F32 e);
    static void spring_interp_xz(xVec3& s, F32& v, const xVec3& s0, const xVec3& s1, F32 dt, F32 speed);

private:
    friend struct xCamGroup;
    friend struct xCamBlend;
    friend class zCamPoolBase;

    S32 group_flags;
    xCamBlend* blender;

public:
#if DEBUG || RELEASE
    struct
    {
        S32 flags;
        xColor color[3];
    } debug;

    virtual void debug_render();
    virtual void debug_mode_draw() {}
    virtual void add_tweaks(const char* prefix) { add_tweaks_common(prefix); }

    void add_tweaks_common(const char* prefix);
    void add_tweaks_config_follow(const char* prefix);
#else
    void debug_render() {}
    void add_tweaks(const char*) {}
#endif
};

#define MAX_BLEND_CAMS 4 // GUESSED NAME

struct xCamGroup
{
    void create();
    void destroy();
    void reset();
    void update(xScene& scene, F32 dt);
    void transition_to(xCam& cam, const xCamTransitionParams* params, bool force_cut, bool force_restart);
    void add(xCam& cam, bool force_cut);
    void remove(xCam& cam, bool);
    void get_view_window(xVec2& vw); // UNUSED

    void stop(xCam& cam)
    {
        if (cam.started()) {
            cam.stop();
        }
        cam.group = NULL;
    }

    void notify_released(xCam& cam);
    void set_child_flags(S32 add, S32 remove);
#if DEBUG || RELEASE
    void debug_render(bool force, bool sparse);
    void PrintCamMsg(const char* msg, U32 ownerID) const;
    void DumpOwned(S32) const; // UNUSED
#endif

    xMat4x3 mat;
    xMat4x3 coll_mat;
    xVec3 coll_atXZ;
    F32 cameraPlayerAudioBias;
    xVec3 vel;
    F32 fov;
    F32 fov_default;
    S32 flags;
    xCam* primary;
    xPad::analog_data analog;

private:
    xCamBlend* grab_blend_cam();
    void set_primary(xCam* toCamera, bool force_restart);
    xCam* get_blend(xCamTransition* transition, xCam& to);
    xCamBlend* create_blend();

    S32 child_flags;
    S32 child_flags_mask;
    xCamBlend* blend_cam[MAX_BLEND_CAMS];
};

struct xCamScreen
{
    void create(S32 w, S32 h);
    void destroy();
    void set_scene(xScene& scene);
    void prepare_render();
    void begin_render(bool clear);
    void end_render();
    void set_world_matrix(const xMat4x3& mat);
    void get_world_matrix(xMat4x3& mat);
    void set_fov(F32 fov);
    F32 world_to_screen(xVec3& screen_loc, const xVec3& world_loc) const;
    static void create_frustum_planes(xVec4* frust_planes, const xMat4x3& ltm, const xVec2& view_offset, const xVec2& view_window, F32 near_plane, F32 far_plane); // UNUSED
    void create_frustum_planes(xVec4* frust_planes) const; // UNUSED

    RwCamera* icam;
    F32 fov;
};

class xCamBias
{
public:
    xCamBias() { mIsBiDirectional = false; }

    virtual void Start() = 0;
    virtual void Update(F32 dt) = 0;
    virtual F32 GetBias() = 0;
    virtual void Reverse() = 0;
    virtual bool IsActive() = 0;
    virtual bool DidComplete() = 0;

    static xCamBias* GetBiasObject(xCamTransition* transition, xCamTimeBias& timeBias);

protected:
    bool mIsBiDirectional;
};

class xCamTimeBias : public xCamBias
{
public:
    void Init(F32 blendTime);
    virtual void Start();
    virtual void Update(F32 dt);
    virtual F32 GetBias();
    virtual void Reverse();
    virtual bool IsActive();
    virtual bool DidComplete();
    void CalcBias();

private:
    F32 bias;
    F32 time;
    F32 blendTime;
};

struct xCamBlend : xCam
{
    virtual zCam2Player* get_zCam2Player() const { return src->get_zCam2Player(); }
    virtual xCam* get_final_dest() { return dst->get_final_dest(); }

    virtual void create();
    virtual void destroy();
    virtual void start();
    virtual void stop();
    virtual void pre_update(xScene& scene);
    virtual void post_update(xScene& scene);
    virtual void update(xScene& scene, F32 dt);
    virtual xCam* get_next();
    virtual F32 getCameraPlayerAudioBias() const;
    virtual xCam* find_camera(U32 ownerID);

    void attach(xCam& src, xCam& dst);
    void reverse();
    void blend_coord(F32 s);
    void blend_orient(F32 s);

    xVec3& convert(const xCam& cam, xVec3& c) const;
    xCamCoordCylinder& convert(const xCam& cam, xCamCoordCylinder& c) const;
    xCamCoordSphere& convert(const xCam& cam, xCamCoordSphere& c) const;
    xQuat& convert(const xCam& cam, xQuat& c) const;
    xCamOrientEuler& convert(const xCam& cam, xCamOrientEuler& c) const;
    xVec3& coll_convert(const xCam& cam, xVec3& c) const;
    xCamCoordCylinder& coll_convert(const xCam& cam, xCamCoordCylinder& c) const;
    xCamCoordSphere& coll_convert(const xCam& cam, xCamCoordSphere& c) const;
    xQuat& coll_convert(const xCam& cam, xQuat& c) const;
    xCamOrientEuler& coll_convert(const xCam& cam, xCamOrientEuler& c) const;

#if DEBUG || RELEASE
    virtual void debug_render();
    virtual void add_tweaks(const char* prefix);
#endif

    xCam* src;
    xCam* dst;
    xCamBias* bias;
    xCamTimeBias timeBias;
    xCamTransition* transition;
};

struct xCamDebug : xCam
{
    struct config : xCamConfigFollow
    {
        xVec2 stick_vel;
        xVec3 move_vel;
        F32 slow_turn;
        F32 slow_move;
    };

    virtual void create();
    virtual void start();
    virtual void update(xScene&, F32 dt);

    void refresh_input();

#if DEBUG || RELEASE
    virtual void debug_render();
    virtual void add_tweaks(const char* prefix);
#endif

    config cfg;
    xVec2 dpad;
    F32 slow_input;
};

inline void xCam::coord_to_local(xVec3& c, const xVec3& loc)
{
    c = loc;
}

inline void xCam::coord_to_local(xCamCoordSphere& c, const xVec3& loc, const xVec3& origin)
{
    xVec3 offset = { origin.x - loc.x, origin.y - loc.y, origin.z - loc.z };
    c.origin = origin;
    xMat3x3 dir_mat;
    c.dist = xMat3x3LookVec(&dir_mat, &offset);
    xQuatFromMat(&c.dir, &dir_mat);
}

inline void xCam::coord_to_world(xVec3& loc, const xVec3& c)
{
    loc = c;
}
inline void xCam::coord_to_world(xVec3& loc, const xCamCoordCylinder& c)
{
    convert(loc, c);
}
inline void xCam::coord_to_world(xVec3& loc, const xCamCoordSphere& c)
{
    convert(loc, c);
}

inline void xCam::orient_to_local(xQuat& o, const xMat3x3& mat)
{
    xQuatFromMat(&o, &mat);
}
inline void xCam::orient_to_local(xCamOrientEuler& o, const xMat3x3& mat)
{
    xMat3x3GetEuler(&mat, (xVec3*)&o);
}
inline void xCam::orient_to_world(xMat3x3& mat, const xQuat& o)
{
    xQuatToMat(&o, &mat);
}
inline void xCam::orient_to_world(xMat3x3& mat, const xCamOrientEuler& o)
{
    xMat3x3Euler(&mat, o.yaw, o.pitch, o.roll);
}

inline xVec3& xCam::convert(xVec3& o, const xCamCoordCylinder& i)
{
    o.x = i.origin.x + i.dist * isin(i.theta);
    o.y = i.origin.y + i.height;
    o.z = i.origin.z + i.dist * icos(i.theta);
    return o;
}
inline xVec3& xCam::convert(xVec3& o, const xCamCoordSphere& i)
{
    xVec3 dir;
    xQuatToLookVec(&i.dir, &dir);
    xVec3AddScaleMacro(&o, &i.origin, &dir, i.dist);
    return o;
}
inline xVec3& xCam::convert(xVec3& o, const xCamCoordPolar& i)
{
    F32 cp = i.dist * icos(i.phi);
    o.x = i.origin.x + cp * isin(i.theta);
    o.y = i.origin.y + i.dist * isin(i.phi);
    o.z = i.origin.z + cp * icos(i.theta);
    return o;
}
inline xCamCoordCylinder& xCam::convert(xCamCoordCylinder& o, const xCamCoordSphere& i)
{
    o.origin = i.origin;
    xVec3 offset;
    xQuatToLookVec(&i.dir, &offset);
    offset *= i.dist;
    o.dist = xsqrt(offset.x * offset.x + offset.z * offset.z);
    o.height = offset.y;
    o.theta = xatan2(offset.x, offset.z);
    return o;
}
inline xCamCoordSphere& xCam::convert(xCamCoordSphere& o, const xCamCoordCylinder& i)
{
    o.origin = i.origin;
    xMat3x3 mat;
    xVec3 offset = { i.dist * -isin(i.theta), -i.height, i.dist * -icos(i.theta) };
    o.dist = xMat3x3LookVec(&mat, &offset);
    xQuatFromMat(&o.dir, &mat);
    return o;
}

inline xQuat& xCam::convert(xQuat& o, const xCamOrientEuler& i)
{
    xMat3x3 mat;
    xMat3x3Euler(&mat, (const xVec3*)&i);
    xQuatFromMat(&o, &mat);
    return o;
}
inline xCamOrientEuler& xCam::convert(xCamOrientEuler& o, const xQuat& i)
{
    xMat3x3 mat;
    xQuatToMat(&i, &mat);
    xMat3x3GetEuler(&mat, (xVec3*)&o);
    return o;
}

inline void xCam::blend(F32& o, F32 a, F32 b, F32 s)
{
    o = a * (1.0f - s) + b * s;
}
inline void xCam::blend_radian(F32& o, F32 a, F32 b, F32 s)
{
    F32 diff = xrmod(M_PI + (b - a)) - M_PI;
    o = xrmod(a + diff * s);
}
inline void xCam::blend(xVec3& o, const xVec3& a, const xVec3& b, F32 s)
{
    blend(o.x, a.x, b.x, s);
    blend(o.y, a.y, b.y, s);
    blend(o.z, a.z, b.z, s);
}
inline void xCam::blend(xCamCoordCylinder& o, const xCamCoordCylinder& a, const xCamCoordCylinder& b, F32 s)
{
    blend(o.origin, a.origin, b.origin, s);
    blend(o.dist, a.dist, b.dist, s);
    blend(o.height, a.height, b.height, s);
    blend_radian(o.theta, a.theta, b.theta, s);
}
inline void xCam::blend(xCamCoordSphere& o, const xCamCoordSphere& a, const xCamCoordSphere& b, F32 s)
{
    blend(o.origin, a.origin, b.origin, s);
    blend(o.dist, a.dist, b.dist, s);
    xQuatSlerp(&o.dir, &a.dir, &b.dir, s);
}
inline void xCam::blend(xQuat& o, const xQuat& a, const xQuat& b, F32 s)
{
    xQuatSlerp(&o, &a, &b, s);
}
inline void xCam::blend(xCamOrientEuler& o, const xCamOrientEuler& a, const xCamOrientEuler& b, F32 s)
{
    blend_radian(o.yaw, a.yaw, b.yaw, s);
    blend_radian(o.pitch, a.pitch, b.pitch, s);
    blend_radian(o.roll, a.roll, b.roll, s);
}

inline void xCam::blend3(F32& o, F32 i0, F32 i1, F32 i2, F32 s)
{
    o = i1 + s * (s >= 0.0f ? i2 - i1 : i1 - i0);
}

// UNUSED (code from Incredibles GC)
inline void xCam::blend3(xVec3& o, const xVec3& i0, const xVec3& i1, const xVec3& i2, F32 s)
{
    blend3(o.x, i0.x, i1.x, i2.x, s);
    blend3(o.y, i0.y, i1.y, i2.y, s);
    blend3(o.z, i0.z, i1.z, i2.z, s);
}

// UNUSED (code from Incredibles GC)
inline void xCam::blend3(xCamConfigFollow::zone_data& o, const xCamConfigFollow::zone_data& i0,
                         const xCamConfigFollow::zone_data& i1, const xCamConfigFollow::zone_data& i2, F32 s)
{
    blend3(o.offset, i0.offset, i1.offset, i2.offset, s);
    blend3(o.face, i0.face, i1.face, i2.face, s);
}

inline void xCam::spring_interp(F32& s, F32& v, F32 s0, F32 s1, F32 dt, F32 speed, F32 e)
{
    F32 ds = s0 - s1;
    xDampSpring(ds, v, dt, speed, e);
    s = s1 + ds;
}

inline void xCam::spring_interp(xVec3& s, F32& v, const xVec3& s0, const xVec3& s1, F32 dt, F32 speed, F32 e)
{
    F32 dx = s0.x - s1.x, dy = s0.y - s1.y, dz = s0.z - s1.z;
    F32 sdist = xsqrt(dx * dx + dy * dy + dz * dz);
    if (sdist < 0.0001f) { s = s1; v = 0.0f; return; }
    F32 dist = sdist;
    xDampSpring(dist, v, dt, speed, e);
    if (v > 0.0f) v = 0.0f;
    if (dist <= 0.0f) { s = s1; return; }

    F32 u = dist / sdist;
    s.x = u * dx + s1.x;
    s.y = u * dy + s1.y;
    s.z = u * dz + s1.z;
}

inline void xCam::spring_interp_xz(xVec3& s, F32& v, const xVec3& s0, const xVec3& s1, F32 dt, F32 speed, F32 e)
{
    F32 dx = s0.x - s1.x, dz = s0.z - s1.z;
    F32 sdist = xsqrt(dx * dx + dz * dz);
    if (sdist < 0.0001f) { s.x = s1.x; s.z = s1.z; v = 0.0f; return; }
    F32 dist = sdist;
    xDampSpring(dist, v, dt, speed, e);
    if (v > 0.0f) v = 0.0f;
    if (dist <= 0.0f) { s = s1; return; }

    F32 u = dist / sdist;
    s.x = u * dx + s1.x;
    s.z = u * dz + s1.z;
}

inline void xCam::spring_interp(xQuat& s, F32& v, const xQuat& s0, const xQuat& s1, F32 dt, F32 speed, F32 e)
{
    F32 sa = xabs(xrmod(xQuatGetAngleDiff(&s0, &s1) + M_PI) - M_PI);
    if (sa < 0.001f) { s = s1; v = 0.0f; return; }
    F32 a = sa;
    xDampSpring(a, v, dt, speed, e);
    if (v > 0.0f) v = 0.0f;
    if (a <= 0.0f) { s = s1; return; }
    xQuatSlerp(&s, &s1, &s0, a / sa);
}

template <class T, class U>
void xCam::spring_interp(T& s, U& v, const T& s0, const T& s1, F32 dt, F32 speed)
{
    F32 e = xDampSpringCoeff(dt, speed);
    spring_interp(s, v, s0, s1, dt, speed, e);
}

inline void xCam::spring_interp_xz(xVec3& s, F32& v, const xVec3& s0, const xVec3& s1, F32 dt, F32 speed)
{
    F32 e = xDampSpringCoeff(dt, speed);
    spring_interp_xz(s, v, s0, s1, dt, speed, e);
}

inline xVec3& xCamBlend::convert(const xCam& cam, xVec3& c) const
{
    switch (cam.coord_type) {
    case XCAM_COORD_CART:
        return (xVec3&)cam.spatial.coord.cart;
    case XCAM_COORD_CYLINDER:
        return xCam::convert(c, cam.spatial.coord.cylinder);
    case XCAM_COORD_SPHERE:
        return xCam::convert(c, cam.spatial.coord.sphere);
    default:
        xFAIL_RETURN_VALUE_L(1010, c);
    }
}
inline xCamCoordCylinder& xCamBlend::convert(const xCam& cam, xCamCoordCylinder& c) const
{
    switch (cam.coord_type) {
    case XCAM_COORD_CYLINDER:
        return (xCamCoordCylinder&)cam.spatial.coord.cylinder;
    case XCAM_COORD_SPHERE:
        return xCam::convert(c, cam.spatial.coord.sphere);
    default:
        xFAIL_RETURN_VALUE_L(1021, c);
    }
}
inline xCamCoordSphere& xCamBlend::convert(const xCam& cam, xCamCoordSphere& c) const
{
    switch (cam.coord_type) {
    case XCAM_COORD_CYLINDER:
        return xCam::convert(c, cam.spatial.coord.cylinder);
    case XCAM_COORD_SPHERE:
        return (xCamCoordSphere&)cam.spatial.coord.sphere;
    default:
        xFAIL_RETURN_VALUE_L(1032, c);
    }
}
inline xQuat& xCamBlend::convert(const xCam& cam, xQuat& c) const
{
    switch (cam.orient_type) {
    case XCAM_ORIENT_QUAT:
        return (xQuat&)cam.spatial.orient.quat;
    case XCAM_ORIENT_EULER:
        return xCam::convert(c, cam.spatial.orient.euler);
    default:
        xFAIL_RETURN_VALUE_L(1043, c);
    }
}
inline xCamOrientEuler& xCamBlend::convert(const xCam& cam, xCamOrientEuler& c) const
{
    switch (cam.orient_type) {
    case XCAM_ORIENT_QUAT:
        return xCam::convert(c, cam.spatial.orient.quat);
    case XCAM_ORIENT_EULER:
        return (xCamOrientEuler&)cam.spatial.orient.euler;
    default:
        xFAIL_RETURN_VALUE_L(1054, c);
    }
}

inline xVec3& xCamBlend::coll_convert(const xCam& cam, xVec3& c) const
{
    switch (cam.coord_type) {
    case XCAM_COORD_CART:
        return (xVec3&)cam.coll_spatial.coord.cart;
    case XCAM_COORD_CYLINDER:
        return xCam::convert(c, cam.coll_spatial.coord.cylinder);
    case XCAM_COORD_SPHERE:
        return xCam::convert(c, cam.coll_spatial.coord.sphere);
    default:
        xFAIL_RETURN_VALUE_L(1069, c);
    }
}
inline xCamCoordCylinder& xCamBlend::coll_convert(const xCam& cam, xCamCoordCylinder& c) const
{
    switch (cam.coord_type) {
    case XCAM_COORD_CYLINDER:
        return (xCamCoordCylinder&)cam.coll_spatial.coord.cylinder;
    case XCAM_COORD_SPHERE:
        return xCam::convert(c, cam.coll_spatial.coord.sphere);
    default:
        xFAIL_RETURN_VALUE_L(1080, c);
    }
}
inline xCamCoordSphere& xCamBlend::coll_convert(const xCam& cam, xCamCoordSphere& c) const
{
    switch (cam.coord_type) {
    case XCAM_COORD_CYLINDER:
        return xCam::convert(c, cam.coll_spatial.coord.cylinder);
    case XCAM_COORD_SPHERE:
        return (xCamCoordSphere&)cam.coll_spatial.coord.sphere;
    default:
        xFAIL_RETURN_VALUE_L(1091, c);
    }
}
inline xQuat& xCamBlend::coll_convert(const xCam& cam, xQuat& c) const
{
    switch (cam.orient_type) {
    case XCAM_ORIENT_QUAT:
        return (xQuat&)cam.coll_spatial.orient.quat;
    case XCAM_ORIENT_EULER:
        return xCam::convert(c, cam.coll_spatial.orient.euler);
    default:
        xFAIL_RETURN_VALUE_L(1102, c);
    }
}
inline xCamOrientEuler& xCamBlend::coll_convert(const xCam& cam, xCamOrientEuler& c) const
{
    switch (cam.orient_type) {
    case XCAM_ORIENT_QUAT:
        return xCam::convert(c, cam.coll_spatial.orient.quat);
    case XCAM_ORIENT_EULER:
        return (xCamOrientEuler&)cam.coll_spatial.orient.euler;
    default:
        xFAIL_RETURN_VALUE_L(1113, c);
    }
}

#endif
