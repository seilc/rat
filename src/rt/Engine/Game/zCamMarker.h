#ifndef ZCAMMARKER_H
#define ZCAMMARKER_H

#include "xBase.h"
#include "zStaticCameraAsset.h"

struct xCamAsset;
struct xCamBinaryAsset;
struct xCamTransitionParams;
struct xEnt;
struct xSerial;

struct zCamMarker : xBase
{
    xCamAsset* asset;
};

struct zStaticCameraObject : xBase
{
    zStaticCameraAsset* asset;
};

struct zCamBinaryPOI : xBase
{
    const xCamBinaryAsset* mAsset;

    void Init(const xCamBinaryAsset& asset);
    static void Init(xBase& data, xDynAsset& asset, size_t);
    static void SceneExit();
    bool Activate(const xCamTransitionParams* transitionParams, bool forceRestart);
    static void EventCB(xBase*, xBase* to, U32 toEvent, const F32* toParam, xBase*, U32);
};

void zCamMarkerActivateCamera(const xCamAsset& a, xEnt* ent);
void zCamMarkerSceneEnter();
void zCamMarkerReset();
void zCamMarkerInit(xBase* b, xCamAsset* asset);
void zCamMarkerSave(zCamMarker* m, xSerial* s);
void zCamMarkerLoad(zCamMarker* m, xSerial* s);
void zCamMarkerEventCB(xBase*, xBase* to, U32 toEvent, const F32*, xBase* toParamWidget, U32);
void zStaticCameraAsset_Init(xBase& data, xDynAsset& asset, size_t);
void zStaticCameraAsset_Init(zStaticCameraObject* object, zStaticCameraAsset* asset);
void zStaticCameraAsset_EventCB(xBase*, xBase* to, U32 toEvent, const F32*, xBase* toParamWidget, U32);

#endif
