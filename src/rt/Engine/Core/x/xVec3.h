#ifndef XVEC3_H
#define XVEC3_H

#include "xMath.h"
#include "xDebug.h"

#include <rwcore.h>

struct xVec3
{
    union
    {
        RwV3d m_RwV3d;
        struct
        {
            F32 x, y, z;
        };
        F32 a[3];
    };

    static const xVec3 m_Null;
    static const xVec3 m_Ones;
    static const xVec3 m_NegOnes;
    static const xVec3 m_UnitAxisX;
    static const xVec3 m_UnitAxisY;
    static const xVec3 m_UnitAxisZ;
    static const xVec3 m_HalfVec;
    static const xVec3 m_NegHalfVec;
    static const xVec3 m_DoubleVec;
    static const xVec3 m_NegDoubleVec;

    xVec3& assign(F32 x, F32 y, F32 z) { this->x = x; this->y = y; this->z = z; return *this; }
    xVec3& assign(F32 v) { return assign(v, v, v); }
    xVec3& operator+=(const xVec3& v) { x += v.x; y += v.y; z += v.z; return *this; }
    xVec3& operator-=(const xVec3& v) { x -= v.x; y -= v.y; z -= v.z; return *this; }
    xVec3& operator+=(F32 f) { x += f; y += f; z += f; return *this; }
    xVec3& operator-=(F32 f) { x -= f; y -= f; z -= f; return *this; }
    xVec3& operator*=(F32 f) { x *= f; y *= f; z *= f; return *this; }
    xVec3& operator/=(F32 f) { F32 i = 1.0f / f; x *= i; y *= i; z *= i; return *this; }
    xVec3& operator=(F32 f) { x = y = z = f; return *this; }
    bool operator==(const xVec3& v) const { return x == v.x && y == v.y && z == v.z; }
    bool operator!=(const xVec3& v) const { return !(*this == v); }

    xVec3& cross(const xVec3& c0, const xVec3& c1)
    {
        x = c0.y * c1.z - c1.y * c0.z;
        y = c0.z * c1.x - c1.z * c0.x;
        z = c0.x * c1.y - c1.x * c0.y;
        return *this;
    }

    void cross_xpos(const xVec3& c0) { x = 0.0f; y = c0.z; z = -c0.y; }
    void cross_ypos(const xVec3& c0) { x = -c0.z; y = 0.0f; z = c0.x; }

    F32 dot(const xVec3& c) const { return x * c.x + y * c.y + z * c.z; }
    F32 length() const { return xsqrt(length2()); }
    F32 length2() const { return x * x + y * y + z * z; }
    xVec3& negate() { x = -x; y = -y; z = -z; return *this; }

    F32 normalize()
    {
        F32 len2 = length2();
        xASSERT_L(86, len2 > 0.f);

        F32 len = xsqrt(len2);
        *this *= 1.0f / len;

        return len;
    }

    xVec3& set_abs() { x = xabs(x); y = xabs(y); z = xabs(z); return *this; }

    F32 safe_normalize(const xVec3& safety)
    {
        F32 len = length();
        if (len < EPSILON)
            *this = safety;
        else
            *this *= 1.0f / len;
        return len;
    }

    F32 right_normalize() { return safe_normalize(m_UnitAxisX); }
    F32 up_normalize() { return safe_normalize(m_UnitAxisY); }
    F32 at_normalize() { return safe_normalize(m_UnitAxisZ); }
    xVec3& rotateY(const F32& fRadians);
    void AddScale(const xVec3& p, const xVec3& d, F32 s);
    void AddScale(const xVec3& d, F32 s);
    void Sub(const xVec3& a);
    void Sub(const xVec3& a, const xVec3& b);
    void ScaleDiff(const xVec3& a, const xVec3& b, F32 scale);
    inline void ScaleDiffAdd(const xVec3& a, const xVec3& b, F32 scale, const xVec3& c); // UNUSED
    void Add(const xVec3& a);
    void Add(const xVec3& a, const xVec3& b);
    void AddSub(const xVec3& a, const xVec3& b, const xVec3& c);
    void AddSub(const xVec3& a, const xVec3& b);
    void Lerp(const xVec3& start, const xVec3& end, F32 percent);
    void Scale(F32 scalar);
    void Scale(const xVec3& a, F32 scalar);
    F32 Distance(const xVec3& other) const;
    F32 Distance2(const xVec3& other) const;
    F32 DistanceXZ(const xVec3& other) const;
    F32 Distance2XZ(const xVec3& other) const;
    void Negate();
    void Negate(const xVec3& a);
    void SubAdd(const xVec3& a, const xVec3& b, const xVec3& c);
    void SubAddAdd(const xVec3& a, const xVec3& b, const xVec3& c, const xVec3& d);
    void SubAddSub(const xVec3& a, const xVec3& b, const xVec3& c, const xVec3& d);
    void AddAddAdd(const xVec3& a, const xVec3& b, const xVec3& c, const xVec3& d);
    void AddAddSub(const xVec3& a, const xVec3& b, const xVec3& c, const xVec3& d);
    void ScaleComponents(const xVec3& scale);
    void Combine(const xVec3& a, F32 scale0, const xVec3& b, F32 scale1);
    void AddCombine(const xVec3& a, F32 scale0, const xVec3& b, F32 scale1);
    void AddCombine(const xVec3& v, const xVec3& a, F32 scale0, const xVec3& b, F32 scale1);
    void Average(const xVec3& a, const xVec3& b, const xVec3& c);
    void Average(const xVec3& a, const xVec3& b);
    inline F32 NormalizeSafe(); // UNUSED
};

// GUESSED NAMES
#define xVec3AddMacro(o, a, b) ((o)->x = (a)->x + (b)->x, (o)->y = (a)->y + (b)->y, (o)->z = (a)->z + (b)->z)
#define xVec3SubMacro(o, a, b) ((o)->x = (a)->x - (b)->x, (o)->y = (a)->y - (b)->y, (o)->z = (a)->z - (b)->z)
#define xVec3AddToMacro(a, b) ((a)->x += (b)->x, (a)->y += (b)->y, (a)->z += (b)->z)
#define xVec3SMulByMacro(v, s) ((v)->x *= (s), (v)->y *= (s), (v)->z *= (s))

// GUESSED NAME
#define xVec3AddScaleMacro(o, a, b, s)          \
{                                               \
    (o)->x = (a)->x + (s) * (b)->x;             \
    (o)->y = (a)->y + (s) * (b)->y;             \
    (o)->z = (a)->z + (s) * (b)->z;             \
}

// GUESSED NAME
#define xVec3NormalizeMacro(o, v, outlen)                                                         \
{                                                                                                 \
    F32 len2 = xsqr((v)->x) + xsqr((v)->y) + xsqr((v)->z);                                        \
    if (xeq(len2, 1.0f, EPSILON)) {                                                               \
        (o)->x = (v)->x;                                                                          \
        (o)->y = (v)->y;                                                                          \
        (o)->z = (v)->z;                                                                          \
        *(outlen) = 1.0f;                                                                         \
    } else if (xeq(len2, 0.0f, EPSILON)) {                                                        \
        (o)->x = 0.0f;                                                                            \
        (o)->y = 1.0f;                                                                            \
        (o)->z = 0.0f;                                                                            \
        *(outlen) = 0.0f;                                                                         \
    } else {                                                                                      \
        *(outlen) = xsqrt(len2);                                                                  \
        F32 len_inv = 1.0f / *(outlen);                                                           \
        (o)->x = (v)->x * len_inv;                                                                \
        (o)->y = (v)->y * len_inv;                                                                \
        (o)->z = (v)->z * len_inv;                                                                \
    }                                                                                             \
}

// GUESSED NAME
#define xVec3NormalizeXZMacro(o, v, outlen)     \
{                                               \
    F32 len2 = xsqr((v)->x) + xsqr((v)->z);     \
    if (xeq(len2, 1.0f, EPSILON)) {             \
        (o)->x = (v)->x;                        \
        (o)->z = (v)->z;                        \
        *(outlen) = 1.0f;                       \
    } else if (xeq(len2, 0.0f, EPSILON)) {      \
        (o)->x = 0.0f;                          \
        (o)->z = 0.0f;                          \
        *(outlen) = 0.0f;                       \
    } else {                                    \
        *(outlen) = xsqrt(len2);                \
        F32 len_inv = 1.0f / *(outlen);         \
        (o)->x = (v)->x * len_inv;              \
        (o)->z = (v)->z * len_inv;              \
    }                                           \
}

// GUESSED NAME
#define xVec3HdngMacro(o, a, b, outlen)                                                           \
do {                                                                                              \
    F32 dx__ = (b)->x - (a)->x;                                                                   \
    F32 dy__ = (b)->y - (a)->y;                                                                   \
    F32 dz__ = (b)->z - (a)->z;                                                                   \
    F32 dist2 = dx__*dx__ + dy__*dy__ + dz__*dz__;                                                \
    if (xeq(dist2, 1.0f, EPSILON)) {                                                              \
        (o)->x = dx__;                                                                            \
        (o)->y = dy__;                                                                            \
        (o)->z = dz__;                                                                            \
        *(outlen) = 1.0f;                                                                         \
    } else if (xeq(dist2, 0.0f, EPSILON)) {                                                       \
        (o)->x = 0.0f;                                                                            \
        (o)->y = 1.0f;                                                                            \
        (o)->z = 0.0f;                                                                            \
        *(outlen) = 0.0f;                                                                         \
    } else {                                                                                      \
        *(outlen) = xsqrt(dist2);                                                                 \
        F32 dist_inv = 1.0f / *(outlen);                                                          \
        (o)->x = dx__ * dist_inv;                                                                 \
        (o)->y = dy__ * dist_inv;                                                                 \
        (o)->z = dz__ * dist_inv;                                                                 \
    }                                                                                             \
} while (0)

// GUESSED NAME
#define xVec3DistMacro(a, b, outlen)                                                              \
do {                                                                                              \
    F32 dx__ = (a)->x - (b)->x;                                                                   \
    F32 dy__ = (a)->y - (b)->y;                                                                   \
    F32 dz__ = (a)->z - (b)->z;                                                                   \
    *(outlen) = xsqrt(dx__ * dx__ + dy__ * dy__ + dz__ * dz__);                                   \
} while (0)

// GUESSED NAME
#define xVec3DistFastMacro(a, b, outlen)                                                          \
do {                                                                                              \
    F32 dx__ = (a)->x - (b)->x;                                                                   \
    F32 dy__ = (a)->y - (b)->y;                                                                   \
    F32 dz__ = (a)->z - (b)->z;                                                                   \
    xsqrtfast(*(outlen), dx__ * dx__ + dy__ * dy__ + dz__ * dz__);                                \
} while (0)

// GUESSED NAME
#define xVec3Dist2Macro(a, b, outlen)                                                             \
do {                                                                                              \
    F32 dx__ = (a)->x - (b)->x;                                                                   \
    F32 dy__ = (a)->y - (b)->y;                                                                   \
    F32 dz__ = (a)->z - (b)->z;                                                                   \
    *(outlen) = dx__ * dx__ + dy__ * dy__ + dz__ * dz__;                                          \
} while (0)

#define v3dot(a, b) (a##x * b##x + a##y * b##y + a##z * b##z)
#define v3maddto(o, v, s) (o##x += v##x * (s), o##y += v##y * (s), o##z += v##z * (s))
#define v3msubto(o, v, s) (o##x -= v##x * (s), o##y -= v##y * (s), o##z -= v##z * (s)) // GUESSED NAME
#define v3cross(o, a, b)                        \
    (o##x = a##y * b##z - b##y * a##z, o##y = a##z * b##x - b##z * a##x, o##z = a##x * b##y - b##x * a##y)

#define v3quantize(o, v, t)                                                                       \
{                                                                                                 \
    F32 inv_t = 1.0f / (t);                                                                       \
    if (v##x < 0.0f) {                                                                            \
        o##x = (t) * (S32)(v##x * inv_t - 0.5f);                                                  \
    } else {                                                                                      \
        o##x = (t) * (S32)(v##x * inv_t + 0.5f);                                                  \
    }                                                                                             \
    if (v##y < 0.0f) {                                                                            \
        o##y = (t) * (S32)(v##y * inv_t - 0.5f);                                                  \
    } else {                                                                                      \
        o##y = (t) * (S32)(v##y * inv_t + 0.5f);                                                  \
    }                                                                                             \
    if (v##z < 0.0f) {                                                                            \
        o##z = (t) * (S32)(v##z * inv_t - 0.5f);                                                  \
    } else {                                                                                      \
        o##z = (t) * (S32)(v##z * inv_t + 0.5f);                                                  \
    }                                                                                             \
}

F32 xVec3Normalize(xVec3* o, const xVec3* v);
F32 xVec3NormalizeFast(xVec3* o, const xVec3* v); // UNUSED
void xVec3Copy(xVec3* o, const xVec3* v);
U32 xVec3Equals(const xVec3* a, const xVec3* b);
F32 xVec3Dot(F32 ax, F32 ay, F32 az, F32 bx, F32 by, F32 bz); // UNUSED
F32 xVec3Dot(const xVec3* vec1, const xVec3* vec2);

void xVec3Init(xVec3* v, F32 _x, F32 _y, F32 _z);
void xVec3Init(xVec3& v, F32 _x, F32 _y, F32 _z);
void xVec3AddC(xVec3* o, const xVec3* a, F32 _x, F32 _y, F32 _z);
void xVec3Add(xVec3* o, const xVec3* a, const xVec3* b);
void xVec3Add(xVec3& o, const xVec3& a, const xVec3& b);
void xVec3Add(xVec3& o, const xVec3& a);
void xVec3AddTo(xVec3& a, const xVec3& b);
void xVec3AddTo(xVec3* a, const xVec3* b);
void xVec3AddScaled(xVec3* a, const xVec3* b, F32 scale);
void xVec3AddScaled(xVec3& a, const xVec3& b, F32 scale);
void xVec3AddScaled(xVec3& o, const xVec3& a, const xVec3& b, F32 scale);
void xVec3Sub(xVec3* o, const xVec3* a, const xVec3* b);
void xVec3Sub(xVec3& o, const xVec3& a, const xVec3& b);
void xVec3SubFrom(xVec3* a, const xVec3* b);
void xVec3SubFrom(xVec3& a, const xVec3& b);
void xVec3SMul(xVec3* o, const xVec3* v, F32 s);
void xVec3SMul(xVec3& o, const xVec3& v, F32 s);
void xVec3SMulBy(xVec3* v, F32 s);
void xVec3SMulBy(xVec3& v, F32 s);
void xVec3Cross(xVec3* o, const xVec3* a, const xVec3* b);
void xVec3Cross(xVec3& o, const xVec3& a, const xVec3& b);
F32 xVec3Length(F32 _x, F32 _y, F32 _z);
F32 xVec3Length(const xVec3* v);
F32 xVec3LengthFast(F32 _x, F32 _y, F32 _z);
F32 xVec3LengthFast(const xVec3* v); // UNUSED
F32 xVec3Length2(const xVec3* v);
void xVec3Inv(xVec3* o, const xVec3* v);
void xVec3Inv(xVec3& o, const xVec3& v);
void xVec3Inv(xVec3& v);
void xVec3ScaleC(xVec3& o, F32 scale);
void xVec3ScaleC(xVec3& o, const xVec3& v, F32 scale);
F32 xVec3Hdng(xVec3* hdng, const xVec3* a, const xVec3* b);
F32 xVec3Dist(const xVec3* a, const xVec3* b);
F32 xVec3DistFast(const xVec3* a, const xVec3* b);
F32 xVec3Dist2(const xVec3* a, const xVec3* b);
void xVec3Lerp(xVec3* o, const xVec3* a, const xVec3* b, F32 f);
F32 xVec3NormalizeSafe(xVec3& v);
F32 xVec3NormalizeSafe(xVec3& o, const xVec3& v);

inline xVec3& xVec3::rotateY(const F32& fRadians)
{
    F32 fSin = isin(fRadians);
    F32 fCos = icos(fRadians);

    F32 fTemp10 = z * fSin + x * fCos;
    F32 fTemp20 = z * fCos - x * fSin;

    x = fTemp10;
    z = fTemp20;

    return *this;
}

inline void xVec3::AddScale(const xVec3& p, const xVec3& d, F32 s)
{
    x = p.x + d.x * s;
    y = p.y + d.y * s;
    z = p.z + d.z * s;
}

inline void xVec3::AddScale(const xVec3& d, F32 s)
{
    x += d.x * s;
    y += d.y * s;
    z += d.z * s;
}

inline void xVec3::Sub(const xVec3& a)
{
    x -= a.x;
    y -= a.y;
    z -= a.z;
}

inline void xVec3::Sub(const xVec3& a, const xVec3& b)
{
    x = a.x - b.x;
    y = a.y - b.y;
    z = a.z - b.z;
}

inline void xVec3::SubAdd(const xVec3& a, const xVec3& b, const xVec3& c)
{
    x = a.x - b.x + c.x;
    y = a.y - b.y + c.y;
    z = a.z - b.z + c.z;
}

inline void xVec3::SubAddAdd(const xVec3& a, const xVec3& b, const xVec3& c, const xVec3& d)
{
    x = a.x - b.x + c.x + d.x;
    y = a.y - b.y + c.y + d.y;
    z = a.z - b.z + c.z + d.z;
}

inline void xVec3::SubAddSub(const xVec3& a, const xVec3& b, const xVec3& c, const xVec3& d)
{
    x = a.x - b.x + c.x - d.x;
    y = a.y - b.y + c.y - d.y;
    z = a.z - b.z + c.z - d.z;
}

inline void xVec3::ScaleDiff(const xVec3& a, const xVec3& b, F32 scale)
{
    x = scale * (a.x - b.x);
    y = scale * (a.y - b.y);
    z = scale * (a.z - b.z);
}

inline void xVec3::Add(const xVec3& a, const xVec3& b)
{
    x = a.x + b.x;
    y = a.y + b.y;
    z = a.z + b.z;
}

inline void xVec3::Add(const xVec3& a)
{
    x += a.x;
    y += a.y;
    z += a.z;
}

inline void xVec3::AddSub(const xVec3& a, const xVec3& b, const xVec3& c)
{
    x = a.x + b.x - c.x;
    y = a.y + b.y - c.y;
    z = a.z + b.z - c.z;
}

inline void xVec3::AddSub(const xVec3& a, const xVec3& b)
{
    x += a.x - b.x;
    y += a.y - b.y;
    z += a.z - b.z;
}

inline void xVec3::AddAddAdd(const xVec3& a, const xVec3& b, const xVec3& c, const xVec3& d)
{
    x = a.x + b.x + c.x + d.x;
    y = a.y + b.y + c.y + d.y;
    z = a.z + b.z + c.z + d.z;
}

inline void xVec3::AddAddSub(const xVec3& a, const xVec3& b, const xVec3& c, const xVec3& d)
{
    x = a.x + b.x + c.x - d.x;
    y = a.y + b.y + c.y - d.y;
    z = a.z + b.z + c.z - d.z;
}

inline void xVec3::Scale(F32 scalar)
{
    x *= scalar;
    y *= scalar;
    z *= scalar;
}

inline void xVec3::Scale(const xVec3& a, F32 scalar)
{
    x = a.x * scalar;
    y = a.y * scalar;
    z = a.z * scalar;
}

inline void xVec3::ScaleComponents(const xVec3& scale)
{
    x *= scale.x;
    y *= scale.y;
    z *= scale.z;
}

inline F32 xVec3::Distance(const xVec3& other) const
{
    xVec3 diff;
    diff.Sub(other, *this);
    return diff.length();
}

inline F32 xVec3::Distance2(const xVec3& other) const
{
    xVec3 diff;
    diff.Sub(other, *this);
    return diff.length2();
}

inline F32 xVec3::DistanceXZ(const xVec3& other) const
{
    xVec3 diff = { other.x - x, 0.0f, other.z - z };
    return xsqrt(diff.x * diff.x + diff.z * diff.z);
}

inline F32 xVec3::Distance2XZ(const xVec3& other) const
{
    xVec3 diff = { other.x - x, 0.0f, other.z - z };
    return diff.x * diff.x + diff.z * diff.z;
}

inline void xVec3::Negate()
{
    x = -x;
    y = -y;
    z = -z;
}

inline void xVec3::Negate(const xVec3& a)
{
    x = -a.x;
    y = -a.y;
    z = -a.z;
}

inline void xVec3::Lerp(const xVec3& start, const xVec3& end, F32 percent)
{
    x = percent * (end.x - start.x) + start.x;
    y = percent * (end.y - start.y) + start.y;
    z = percent * (end.z - start.z) + start.z;
}

inline void xVec3::Combine(const xVec3& a, F32 scale0, const xVec3& b, F32 scale1)
{
    x = a.x * scale0 + b.x * scale1;
    y = a.y * scale0 + b.y * scale1;
    z = a.z * scale0 + b.z * scale1;
}

inline void xVec3::AddCombine(const xVec3& a, F32 scale0, const xVec3& b, F32 scale1)
{
    x += a.x * scale0 + b.x * scale1;
    y += a.y * scale0 + b.y * scale1;
    z += a.z * scale0 + b.z * scale1;
}

inline void xVec3::AddCombine(const xVec3& v, const xVec3& a, F32 scale0, const xVec3& b, F32 scale1)
{
    x = v.x + a.x * scale0 + b.x * scale1;
    y = v.y + a.y * scale0 + b.y * scale1;
    z = v.z + a.z * scale0 + b.z * scale1;
}

inline void xVec3::Average(const xVec3& a, const xVec3& b, const xVec3& c)
{
    x = (a.x + b.x + c.x) * 0.3333333f;
    y = (a.y + b.y + c.y) * 0.3333333f;
    z = (a.z + b.z + c.z) * 0.3333333f;
}

inline void xVec3::Average(const xVec3& a, const xVec3& b)
{
    x = (a.x + b.x) * 0.5f;
    y = (a.y + b.y) * 0.5f;
    z = (a.z + b.z) * 0.5f;
}

#if !DEBUG
#include "xVec3Inlines.h"
#endif

#endif
