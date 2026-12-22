#ifndef XMATH_H
#define XMATH_H

#include "iMath.h"
#include "xDebug.h"

#include <cmath>

#define EPSILON 1e-5f
#define M_PI 3.14159265358979323846f
#define M_PI_2 1.57079632679489661923f // GUESSED NAME
#define M_PI_4 0.78539816339744830962f
#define M_1_PI 0.31830988618379067154f // GUESSED NAME
#define M_SQRT1_2 0.70710678118654752440f // GUESSED NAME
#define DEG2RAD(x) ((x) * (M_PI / 180.0f)) // GUESSED NAME
#define RAD2DEG(x) ((x) * (180.0f / M_PI)) // GUESSED NAME
#define HUGE 1e38f

#define xabs(x) iabs(x)
#define xeq(a,b,e) (xabs((a) - (b)) <= (e))
#define xfeq0(x) (((x) >= -EPSILON) && ((x) <= EPSILON))
#define MIN(a,b) ((a) < (b) ? (a) : (b))
#define MAX(a,b) ((a) > (b) ? (a) : (b))
// GUESSED NAMES
#define MIN3(a,b,c) (MIN(MIN((a), (b)), (c)))
#define MAX3(a,b,c) (MAX(MAX((a), (b)), (c)))
#define CLAMP(x,a,b) MAX((a), MIN((x), (b)))
#define xsqr(x) ((x) * (x))
#define xsignbit(x) ((x) < 0.0f ? 1 : 0)
#define xsamesign(a,b) (xsignbit(a) == xsignbit(b))
#define xMATCH_SIGN(x, s)                       \
do {                                            \
    if ((s) < 0.0f) {                           \
        if ((x) > 0.0f) {                       \
            (x) = -(x);                         \
        }                                       \
    } else if ((x) < 0.0f) {                    \
        (x) = -(x);                             \
    }                                           \
} while (0)

inline F32 xrmod(F32 ang)
{
    F32 frac = (1.0f / (2.0f * M_PI)) * ang;
    if (frac < 0.0f) return 2.0f * M_PI * (1.0f + (frac - std::ceilf(frac)));
    else if (frac >= 1.0f) return 2.0f * M_PI * (frac - std::floorf(frac));
    return ang;
}

inline S32 log2ceil(S32 value)
{
    S32 power = 0;
    for (S32 v = value; v > 1; v >>= 1)
        power++;
    if ((1 << power) < value)
        power++;
    return power;
}

template <class T>
T range_limit(T v, T minv, T maxv)
{
    return v <= minv ? minv : (v >= maxv ? maxv : v);
}

enum { MAX_BINOM_SIZE = 528 };
extern S32 binom_triangle[MAX_BINOM_SIZE];

inline S32 xBinom(S32 n, S32 r)
{
    xASSERT_L(733, n < MAX_BINOM_SIZE);
    xASSERT_L(734, r <= n);
    return binom_triangle[n * (n + 1) / 2 + r];
}

struct tweak_callback;
struct tweak_info;

struct xFuncPiece
{
    F32 coef[5];
    F32 end;
    S32 order;
    xFuncPiece* next;
};

void xMathInit();
void xMathExit();
S32 xMathInited(); // UNUSED
S32 xMathExited(); // UNUSED
void xMathTest(); // UNUSED
void xcossin3fast(F32&, F32&, F32&, F32&, F32&, F32&, F32, F32, F32); // UNUSED
S32 xeqtwt(F32 a, F32 b, F32 x); // UNUSED
F32 xquant(F32 x, F32 t); // UNUSED
U32 xMathSolveQuadratic(F32 a, F32 b, F32 c, F32* x1, F32* x2);
U32 xMathSolveCubic(F32 a, F32 b, F32 c, F32 d, F32* x1, F32* x2, F32* x3); // UNUSED
F32 xMathS0(F32 t); // UNUSED
F32 xMathS1(F32 t); // UNUSED
F32 xMathC0(F32 t); // UNUSED
F32 xMathC1(F32 t); // UNUSED
F32 xHump(F32 c, F32 r, F32 x); // UNUSED
F32 xAngleClamp(F32 a);
F32 xAngleClampFast(F32 a);
F32 xDangleClamp(F32 a);
F32 xDangleClampFast(F32 a); // UNUSED
void xAccelMove(F32& x, F32& v, F32 a, F32 dt, F32 endx, F32 maxv);
void xAccelMove2(F32& x, F32& v, F32 decel, F32 accel, F32 dt, F32 endx, F32 maxv); // UNUSED
F32 xAccelMoveTime(F32 dx, F32 a, F32, F32 maxv); // UNUSED
void xAccelMove(F32& x, F32& v, F32 a, F32 dt, F32 maxv); // UNUSED
void xAccelMoveRange(F32& x, F32& v, F32 accel_min, F32 accel_max, F32 dt, F32 endx, F32 maxv); // UNUSED
void xAccelStop(F32& x, F32& v, F32 a, F32 dt); // UNUSED
F32 xFuncPiece_Eval(xFuncPiece* func, F32 param, xFuncPiece** iterator = NULL);
void xFuncPiece_Derivative(xFuncPiece* deriv, xFuncPiece* func);
void xFuncPiece_Integral(xFuncPiece* integ, xFuncPiece* func); // UNUSED
void xFuncPiece_EndPoints(xFuncPiece* func, F32 pi, F32 pf, F32 fi, F32 ff);
F32 xFuncPiece_MaxParamNoRoots(F32 fi, F32 ff, F32 vi, F32 vf); // UNUSED
void xFuncPiece_EndPointsAndSlopes(xFuncPiece* func, F32 pi, F32 pf, F32 fi, F32 ff, F32 vi, F32 vf);
void xFuncPiece_EndPointsAllInitial(xFuncPiece* func, F32 pi, F32 pf, F32 fi, F32 ff, F32 vi, F32 ai);
void xFuncPiece_ShiftPiece(xFuncPiece* shift, xFuncPiece* func, F32 newZero);
void xFuncPiece_NewEndpointsPiece(xFuncPiece* move, xFuncPiece* func, F32 oldEnd1, F32 oldEnd2, F32 newEnd1, F32 newEnd2); // UNUSED

F32 xsqrt(F32 x);
F32 xinvsqrt(F32 fVal);
F32 xlog(F32 x);
F32 xexp(F32 x);
F32 xpow(F32 x, F32 y);
F32 xacos(F32 x);
F32 xasin(F32 x);
F32 xatan(F32 x); // UNUSED
F32 xatan2(F32 y, F32 x);
F32 xmin(F32 a, F32 b); // UNUSED
F32 xfmod(F32 x, F32 y);
void xsqrtfast(F32& o, F32 fVal);
void xsinfast(F32& fResult, F32 fAngle);

inline F32 xSCurve(F32 t)
{
    xASSERT_L(757, (t >= 0.0f) && (t <= 1.0f));
    if (t <= 0.5f) {
        return 2.0f * t * t;
    }
    t = 1.0f - t; return 1.0f - 2.0f * t * t;
}

inline F32 xDampSpringCoeff(F32 dt, F32 k)
{
    return xexp(-k * dt);
}
inline void xDampSpring(F32& s, F32& v, F32 dt, F32 k, F32 e)
{
    F32 c1 = s;
    F32 c2 = v + k * s;
    s = e * (c1 + c2 * dt);
    v = c2 * e - k * s;
}
inline void xDampSpring(F32& s, F32& v, F32 dt, F32 k)
{
    xDampSpring(s, v, dt, k, xDampSpringCoeff(dt, k));
}

struct xResponseCurve
{
    struct node
    {
        F32 t;
    };

    struct inode : node
    {
        F32 value[1];
    };

#if DEBUG || RELEASE
    struct debug_data;
#endif

    void reset(U32 values, const void* curve, U32 nodes);
    void eval_linear(F32 t, F32* value) const;
    void eval_smooth(F32 t, F32* value) const;
#if DEBUG || RELEASE
    bool sorted() const; // UNUSED
    void add_tweaks(const char* tweak_prefix, const char** value_names, const tweak_callback* cb = NULL, void* cb_context = NULL);
    void update_node_tweaks();
    void format_curve();
#else
    void add_tweaks(const char* tweak_prefix, const char** value_names, const tweak_callback* cb = NULL, void* cb_context = NULL) {}
#endif

    inode* get_node(size_t index) const
    {
        return (inode*)((U8*)curve + index * (_values * sizeof(F32) + sizeof(node)));
    }

    bool valid() const { return curve && _nodes >= 2 && _values; }
    U32 values() const
    {
        return _values;
    }

    F32 start_t() const { xASSERT_L(1007, valid()); return curve->t; }

    F32 end_t() const { xASSERT_L(1010, valid()); return get_node(_nodes - 1)->t; }

    F32 clamp_t_min_max(F32 t) const
    {
        return range_limit(t, min_t(), max_t());
    }

    F32 min_t() const
    {
        F32 min = get_node(0)->t;
        for (U32 i = 1; i < _nodes; i++) {
            F32 next_t = get_node(i)->t;
            if (min > next_t)
                min = next_t;
        }
        return min;
    }

    F32 max_t() const
    {
        F32 max = get_node(0)->t;
        for (U32 i = 1; i < _nodes; i++) {
            F32 next_t = get_node(i)->t;
            if (max < next_t)
                max = next_t;
        }
        return max;
    }

private:
    void find_active_node(F32 t, size_t stride) const
    {
        U32 max_active_node = _nodes - 2;
        const U8* it = (const U8*)curve + stride * active_node;
        while (true) {
            inode& n = *(inode*)it;
            inode& next = *(inode*)(it + stride);
            if (t < n.t) {
                if (active_node == 0) break;
                it -= stride;
                active_node--;
            }
            else if (t > next.t) {
                if (active_node >= max_active_node) break;
                it += stride;
                active_node++;
            } else {
                break;
            }
        }
    }

#if DEBUG || RELEASE
    static void on_change_nodes(const tweak_info& info);
    static void on_change_t(const tweak_info& info);
#endif

    U32 _values;
    const inode* curve;
    U32 _nodes;
    mutable U32 active_node;
#if DEBUG || RELEASE
    debug_data* debug;
#endif
};

#if !DEBUG
#include "xMathInlines.h"
#endif

#endif
