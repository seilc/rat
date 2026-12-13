#ifndef ZHUDCOMPASS_H
#define ZHUDCOMPASS_H

#include "xBase.h"
#include "xMath3.h"
#include "xVec3.h"
#include "zHUDCompassAsset.h"

struct RwTexture;
struct xEnt;
class zHUDCompassObject;
class zHUDCompassSystem;

class zHUDCompassController
{
public:
    static void Init();
    static void UpdateAll(F32 dt);
    static void RenderAll();
    static S32 AddToObjectCount();
    static void InsertInObjectArray(zHUDCompassObject* inObj, S32 idx);
    static S32 AddToSystemCount();
    static void InsertInSystemArray(zHUDCompassSystem* inSys, S32 idx);

private:
    static S32 objectCount;
    static S32 systemCount;
    static zHUDCompassObject** objectArray;
    static zHUDCompassSystem** systemArray;
};

class zHUDCompassSystem : public xBase
{
    struct PrivateFlags
    {
        bool on : 1;
        U32 pad : 31;
    };

protected:
    PrivateFlags privateFlags;
    F32 compassCenterX;
    F32 compassCenterY;
    F32 compassRadius;
    RwTexture* compassTexture;
    F32 maxDistance;
    F32 minBeadSize;
    F32 maxBeadSize;
    U32 systemOpacity;
    U32 beadOpacity;
    S32 systemArrayIdx;

public:
    zHUDCompassSystem(zHUDCompassSystemAsset* theAsset);

    static void Init(xBase& data, xDynAsset& asset, size_t asset_size);
    void EventCB(xBase*, U32 toEvent, const F32*, xBase* toParamWidget, U32);
    static void EventCB(xBase* from, xBase* to, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32 toParamWidgetID);
    void Update(F32);
    void Render();
    bool IsOn() { return privateFlags.on; }
    F32 GetCompassCenterX() { return compassCenterX; }
    F32 GetCompassCenterY() { return compassCenterY; }
    F32 GetCompassRadius() { return compassRadius; }
    F32 GetMaxDistance() { return maxDistance; }
    F32 GetMinBeadSize() { return minBeadSize; }
    F32 GetMaxBeadSize() { return maxBeadSize; }
    U32 GetBeadOpacity() { return beadOpacity; }
};

// zHUDCompassObject::timerState
enum
{
    // GUESSED NAMES, except eCompassObjectTimerOff
    eCompassObjectTimerStopped,
    eCompassObjectTimerRunning,
    eCompassObjectTimerOff = 3
};

class zHUDCompassObject : public xBase
{
    struct PrivateFlags
    {
        bool on : 1;
        bool outOfRange : 1;
        bool updatedThisFrame : 1;
        U32 pad : 29;
    };

protected:
    U32 timerState;
    F32 secondsLeft;
    F32 maxSeconds;
    PrivateFlags privateFlags;
    S32 objectArrayIdx;
    xEnt* object;
    xVec3 location;
    RwTexture* objectTexture;
    zHUDCompassSystem* compassSystem;
    xFRect screenSpace;
    xVec3 beadLoc;

public:
    zHUDCompassObject(zHUDCompassObjectAsset* theAsset);

    static void Init(xBase& data, xDynAsset& asset, size_t asset_size);
    void EventCB(xBase*, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32);
    static void EventCB(xBase* from, xBase* to, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32 toParamWidgetID);
    void Render();
    void Update(F32 dt);
    F32 GetSize() { return screenSpace.w; }
};

#endif
