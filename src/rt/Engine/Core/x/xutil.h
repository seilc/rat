#ifndef XUTIL_H
#define XUTIL_H

#include "xDebug.h"
#include "xMath.h"
#include "xRand.h"

#define IDTAG(a,b,c,d) (((U32)(a)<<24)|((U32)(b)<<16)|((U32)(c)<<8)|((U32)(d)))
#define ARRAY_LENGTH(a) (sizeof(a) / sizeof(a[0]))

S32 xUtilStartup();
S32 xUtilShutdown();
char* xUtil_idtag2string(U32 srctag, S32 bufidx = 0);
#if DEBUG
void xUtil_niceBufDump(char* membuf, S32 bytcnt, S32 ashex, S32 rptoff);
#else
#define xUtil_niceBufDump(membuf, bytcnt, ashex, rptoff)
#endif
U32 xUtil_crc_init();
U32 xUtil_crc_update(U32 crc_accum, char* data, S32 datasize);
void strtosjis(U8* string, U8* dest);
S32 sjistostr(U8* string, U8* destination); // UNUSED
U8 BCDtoi(U8 hex); // UNUSED
U8 itoBCD(U8 dec); // UNUSED
U8 itoBCD(U16 dec); // UNUSED
S32 xUtil_yesno(F32 wt_yes);
void xUtil_wtadjust(F32* wts, S32 cnt, F32 arbref); // UNUSED
void xUtil_Sort(F32* list, S32 cnt); // UNUSED
#if DEBUG
void xUtil_spit_flagbits(char flag, S32 toScreen); // UNUSED
void xUtil_spit_flagbits(U8 flag, S32 toScreen); // UNUSED
void xUtil_spit_flagbits(S8 flag, S32 toScreen); // UNUSED
void xUtil_spit_flagbits(S16 flag, S32 toScreen); // UNUSED
void xUtil_spit_flagbits(U16 flag, S32 toScreen); // UNUSED
void xUtil_spit_flagbits(U32 flag, S32 toScreen);
void xUtil_spit_flagbits(S32 flag, S32 toScreen); // UNUSED
void xUtil_spit_flagbits(S32 flag, S32 toScreen, S32 numbytes);
#else
#define xUtil_spit_flagbits(...)
#endif
void quicksort_int(void* base, size_t num, size_t width, size_t key_offset);
void quicksort_uint(void* base, size_t num, size_t width, size_t key_offset);
void quicksort_float(void* base, size_t num, size_t width, size_t key_offset);
void quicksort_str(void* base, size_t num, size_t width, size_t key_offset); // UNUSED
void quicksort_istr(void* base, size_t num, size_t width, size_t key_offset = 0);
void isort_int(void* base, size_t num, size_t width, size_t key_offset); // UNUSED
void isort_float(void* base, size_t num, size_t width, size_t key_offset);
void isort_str(void* base, size_t num, size_t width, size_t key_offset); // UNUSED
void isort_istr(void* base, size_t num, size_t width, size_t key_offset); // UNUSED
void xTouchObject(void*); // UNUSED

template <class T>
static inline T xUtil_choose(const T* list, S32 cnt, const F32* wts)
{
    xASSERT_L(235, cnt>0);
    xASSERT_L(236, list);
    if (!list) {
        return 0;
    }
    if (cnt < 1) {
        return 0;
    }

    S32 idx = 0;
    F32 pt = xurand();

    if (!wts) idx = pt * cnt;
    else {
        F32 hi = 0.0f;
        for (S32 i = 0; i < cnt; i++) {
            xVALIDATE_L(251, wts[i]>0.0f);
            F32 lo = hi;
            hi += wts[i];
            if (pt >= lo && pt <= hi) {
                idx = i;
                break;
            }
        }
    }

    if (idx >= cnt) {
        idx = cnt - 1;
    }
    if (idx < 0) {
        idx = 0;
    }
    return list[idx];
}

template <class T>
static inline T* xUtil_select(T** list, S32 cnt, const F32* wts)
{
    S32 idx = 0;
    S32 i;
    F32 lo, hi, pt;

    xASSERT_L(280, cnt>0);
    xASSERT_L(281, list);
    if (!list) {
        return NULL;
    }
    if (cnt < 1) {
        return NULL;
    }

    pt = xurand();

    if (!wts) idx = pt * cnt;
    else {
        hi = 0.0f;
        for (i = 0; i < cnt; i++) {
            xVALIDATE_L(298, wts[i]>0.0f);
            lo = hi;
            hi += wts[i];
            if (pt >= lo && pt <= hi) {
                idx = i;
                break;
            }
        }
    }

    if (idx >= cnt) {
        idx = cnt - 1;
    }
    if (idx < 0) {
        idx = 0;
    }
    return list[idx];
}

template <class T, class V, class C>
T binary_find(T first, T last, const V& value, C cmp)
{
    const T notfound = last;
    while (first < last) {
        const T mid = first + (last - first) / 2;
        S32 c = cmp(value, *mid);
        if (c < 0)
            last = mid;
        else if (c > 0)
            first = mid + 1;
        else
            return mid;
    }
    return notfound;
}

template <class T, class V, class C>
T binary_find_partial(T first, T last, const V& value, C cmp)
{
    while (first < last) {
        const T mid = first + (last - first) / 2;
        S32 c = cmp(value, *mid);
        if (c < 0)
            last = mid;
        else if (c > 0)
            first = mid + 1;
        else
            return mid;
    }
    return first;
}

// GUESSED NAME
#define XUTIL_SWAP(a, b, width)                 \
do {                                            \
    U8* _b0 = (a);                              \
    U8* _b1 = (b);                              \
    U8* _endb0 = (a) + (width);                 \
    while (_b0 != _endb0) {                     \
        U32 _temp = *(U32*)_b0;                 \
        *(U32*)_b0 = *(U32*)_b1;                \
        *(U32*)_b1 = _temp;                     \
        _b0 += 4, _b1 += 4;                     \
    }                                           \
} while (0)

template <class T>
void quicksort(void* base, size_t num, size_t width, T cmp)
{
    size_t thresh = width * 7;
    U8* stack[40];
    U8** sp = stack;
    U8* pivot = (U8*)base;
    U8* tail = pivot + num * width;
    for (;;) {
        if (tail - pivot <= thresh) {
            U8 *v = pivot, *next = v + width;
            for (; next < tail; v = next, next += width) {
                while (cmp(v, v + width) > 0) {
                    XUTIL_SWAP(v, v + width, width);
                    if (v == pivot) {
                        break;
                    }
                    v -= width;
                }
            }

            if (sp == stack) {
                break;
            }

            pivot = sp[-2];
            tail = sp[-1]; sp -= 2;
            continue;
        }

        size_t half = (size_t)(tail - pivot) / 2;
        half -= half % width;
        XUTIL_SWAP(pivot + half, pivot, width);
        U8 *left = pivot + width, *right = tail - width;
        if (cmp(left, right) > 0) {
            XUTIL_SWAP(left, right, width);
        }
        if (cmp(pivot, right) > 0)
            XUTIL_SWAP(pivot, right, width);
        else if (cmp(left, pivot) > 0)
            XUTIL_SWAP(left, pivot, width);

        for (;;) {
            do left += width; while (cmp(left, pivot) < 0);
            do right -= width; while (cmp(right, pivot) > 0);
            if (left > right) {
                break;
            }
            XUTIL_SWAP(left, right, width);
        }
        XUTIL_SWAP(pivot, right, width);

        if (right - pivot > tail - left) {
            sp[0] = pivot; sp[1] = right;
            pivot = left;
        } else {
            sp[0] = left; sp[1] = tail;
            tail = right;
        }
        sp += 2;
    }
}

template <class T>
void isort(void* base, size_t num, size_t width, T cmp)
{
    xASSERT_L(676, (num <= 100) &&"Use quicksort, fool.");
    xASSERT_L(677, (width & 3) == 0);
    U8 *v = (U8*)base, *next = v + width, *end = v + num * width;
    for (; next != end; v = next, next += width) {
        while (cmp(v, v + width) > 0) {
            XUTIL_SWAP(v, v + width, width);
            if (v == base) {
                break;
            }
            v -= width;
        }
    }
}

inline F32 xClampAngle0_2PI(F32 angle)
{
    return angle < 0.0f ? 2.0f * M_PI + angle : angle >= 2.0f * M_PI ? angle - 2.0f * M_PI : angle;
}

inline F32 xClampAnglePI_PI(F32 angle)
{
    return angle < -M_PI ? 2.0f * M_PI + angle : angle >= M_PI ? angle - 2.0f * M_PI : angle;
}

#endif
