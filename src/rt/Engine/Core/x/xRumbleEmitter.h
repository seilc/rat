#ifndef XRUMBLEEMITTER_H
#define XRUMBLEEMITTER_H

#include "xBase.h"
#include "xDynAsset.h"
#include "xVec3.h"

// xRumble::effectAsset::type
// GUESSED NAMES
#define k_XRUMBLE_EFFECT_CONSTANT 0
#define k_XRUMBLE_EFFECT_PULSE 1
#define k_XRUMBLE_EFFECT_SINE 2
#define k_XRUMBLE_EFFECT_FADE_OUT 3
#define k_XRUMBLE_EFFECT_FADE_IN 4

namespace xRumble {

struct effectAsset : xDynAsset
{
    enum { VERSION = 3 };

    F32 time;
    F32 intensity;
    U32 id;
    U8 priority;
    U8 type;
    U8 rumbleInPause;
    U8 pad;
    F32 param1;
    F32 param2;
    F32 shakeMagnitude;
    F32 shakeCycleMax;
    F32 shakeRotationalMagnitude;
    bool shakeY;

#if DEBUG || RELEASE
    void AddTweaks(const char* prefix);
#endif

    F32 GetIntensity(F32 currentTime, F32 totalTime) const;
};

struct emitterBase : xBase
{
    effectAsset* pEffectAsset;

    virtual bool GetIntensity(const xVec3& playerPos, F32& intensity) const
    {
        intensity = pEffectAsset->intensity;
        return true;
    }

    virtual void SetIntensity(F32 intensity) const
    {
        pEffectAsset->intensity = intensity;
    }
};

struct effect : emitterBase
{
    static void Init(xBase& data, xDynAsset& asset, size_t asset_size);

    effect(effectAsset* pAsset);

#if DEBUG || RELEASE
    void AddTweaks();
#endif
};

struct compositeEffect : emitterBase
{
    effectAsset asset;

    compositeEffect()
    {
        pEffectAsset = &asset;
        memset(&asset, 0, sizeof(asset));
    }
};

struct boxEmitterAsset : xDynAsset
{
    enum { VERSION = 1 };

    U32 effectID;
    xVec3 minCorner;
    xVec3 maxCorner;
    bool onlyOnFloor;
};

struct boxEmitter : emitterBase
{
    boxEmitterAsset* pAsset;

    static void Init(xBase& data, xDynAsset& asset, size_t asset_size);

    boxEmitter(boxEmitterAsset* pAsset);

    virtual bool GetIntensity(const xVec3& playerPos, F32& intensity) const;
};

struct sphericalEmitterAsset : xDynAsset
{
    enum { VERSION = 1 };

    U32 effectID;
    F32 radius;
    xVec3 position;
    bool onlyRumbleOnY;
    bool fallOff;
    bool onlyOnFloor;
};

struct sphericalEmitter : emitterBase
{
    sphericalEmitterAsset* pAsset;
    F32 radiusSqrd;

    static void Init(xBase& data, xDynAsset& asset, size_t asset_size);

    sphericalEmitter(sphericalEmitterAsset* pAsset);

    virtual bool GetIntensity(const xVec3& playerPos, F32& intensity) const;
    virtual void UpdatePosition(const xVec3& playerPos) const;
    F32 GetTimeLeft(); // UNUSED
};

// UNUSED (code from RotU GC)
struct FreezableObjectEffect : emitterBase
{
    sphericalEmitterAsset mModifiableAsset;
    sphericalEmitterAsset* mDefaultSphericalEmitterAsset;
    F32 mRadiusSqrd;

    FreezableObjectEffect();
    void Init(U32 sphereEmitterID);

    virtual bool GetIntensity(const xVec3& position, F32& intensity) const;
    virtual void UpdatePosition(xVec3& newPosition);
};

}

#endif
