#include "xCommon.h"
#include "zHUDCompass.h"

#include "xEnt.h"
#include "xEvent.h"
#include "xGlobals.h"
#include "xIM.h"
#include "xPad.h"
#include "xRenderState.h"
#include "xstransvc.h"
#include "zBase.h"
#include "zEvent.h"
#include "zMain.h"
#include "zScene.h"

#include <stdlib.h>

xMat4x3& zCamGetMatrix();

namespace {

S32 zHUDCompassObjectSort(const void* elem1, const void* elem2)
{
    if ((*(zHUDCompassObject**)elem1)->GetSize() < (*(zHUDCompassObject**)elem2)->GetSize()) {
        return 1;
    }

    return -1;
}

} // namespace

zHUDCompassObject** zHUDCompassController::objectArray;
zHUDCompassSystem** zHUDCompassController::systemArray;
S32 zHUDCompassController::objectCount;
S32 zHUDCompassController::systemCount;

void zHUDCompassController::Init()
{
    objectCount = 0;
    objectArray = NULL;
    systemCount = 0;
    systemArray = NULL;
}

void zHUDCompassController::UpdateAll(F32 dt)
{
    for (S32 j = 0; j < systemCount; j++) {
        systemArray[j]->Update(dt);
    }

    for (S32 i = 0; i < objectCount; i++) {
        objectArray[i]->Update(dt);
    }

    qsort(objectArray, objectCount, sizeof(zHUDCompassObject*), zHUDCompassObjectSort);
}

void zHUDCompassController::RenderAll()
{
    for (S32 j = 0; j < systemCount; j++) {
        systemArray[j]->Render();
    }

    for (S32 i = 0; i < objectCount; i++) {
        objectArray[i]->Render();
    }
}

S32 zHUDCompassController::AddToObjectCount()
{
    S32 t = objectCount;
    objectCount++;
    return t;
}

void zHUDCompassController::InsertInObjectArray(zHUDCompassObject* inObj, S32 idx)
{
    if (objectArray == NULL) {
        objectArray = (zHUDCompassObject**)xMEMALLOC_L(objectCount * sizeof(zHUDCompassObject*), 0, eMemMgrTag_UI, 0, 99);
    }

    xASSERT_L(101, idx < objectCount);
    objectArray[idx] = inObj;
}

S32 zHUDCompassController::AddToSystemCount()
{
    S32 t = systemCount;
    systemCount++;
    return t;
}

void zHUDCompassController::InsertInSystemArray(zHUDCompassSystem* inSys, S32 idx)
{
    if (systemArray == NULL) {
        systemArray = (zHUDCompassSystem**)xMEMALLOC_L(systemCount * sizeof(zHUDCompassSystem*), 0, eMemMgrTag_UI, 0, 116);
    }

    xASSERT_L(118, idx < systemCount);
    systemArray[idx] = inSys;
}

zHUDCompassSystem::zHUDCompassSystem(zHUDCompassSystemAsset* theAsset)
{
    xBaseInit(this, theAsset);

    eventFunc = EventCB;

    if (linkCount)
        link = (xLinkAsset*)((U8*)theAsset + sizeof(zHUDCompassSystemAsset));
    else
        link = NULL;

    privateFlags.on = false;

    compassCenterX = theAsset->centerX;
    compassCenterY = theAsset->centerY;
    compassRadius = theAsset->radius;

    xASSERT_FMT_L(144, theAsset->textureId, "The compass system \"%s\" doesn't have a texture specified", xSceneID2Name(xglobals->sceneCur, theAsset->id));
    compassTexture = (RwTexture*)xSTFindAsset(theAsset->textureId, NULL);
    xASSERT_FMT_L(146, compassTexture, "The compass system \"%s\" can't find its texture (ID=0x%08x)", xSceneID2Name(xglobals->sceneCur, theAsset->id), theAsset->textureId);

    systemArrayIdx = zHUDCompassController::AddToSystemCount();

    maxDistance = theAsset->maxDistance;
    minBeadSize = theAsset->minBeadSize;
    maxBeadSize = theAsset->maxBeadSize;
    systemOpacity = theAsset->systemOpacity;
    beadOpacity = theAsset->beadOpacity;
}

void zHUDCompassSystem::Init(xBase& data, xDynAsset& asset, size_t asset_size)
{
    xDynAssetValidate_L(159, asset, asset_size, zHUDCompassSystemAsset, "HUD_Compass_System");
    new (&data) zHUDCompassSystem((zHUDCompassSystemAsset*)&asset);
}

void zHUDCompassSystem::EventCB(xBase*, U32 toEvent, const F32*, xBase* toParamWidget, U32)
{
    switch (toEvent) {
    case eEventHUDCompassSwapTexture:
        compassTexture = (RwTexture*)toParamWidget;
        break;

    case eEventSceneEnter:
        zHUDCompassController::InsertInSystemArray(this, systemArrayIdx);
        break;

    case eEventOn:
        privateFlags.on = true;
        break;

    case eEventOff:
        privateFlags.on = false;
        break;
    }
}

void zHUDCompassSystem::EventCB(xBase* from, xBase* to, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32 toParamWidgetID)
{
    xASSERT_L(192, to);

    zHUDCompassSystem* compass = (zHUDCompassSystem*)to;

    xASSERT_L(196, compass->baseType == eBaseTypeHUDCompassSystem);
    compass->EventCB(from, toEvent, toParam, toParamWidget, toParamWidgetID);
}

void zHUDCompassSystem::Update(F32)
{
    if (!privateFlags.on) {
        return;
    }
}

void zHUDCompassSystem::Render()
{
    if (!privateFlags.on) {
        return;
    }

    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, RwTextureGetRaster(compassTexture));
    xIM2DRenderQuad(
        FB_XRES * (compassCenterX - 0.75f * compassRadius), FB_YRES * (compassCenterY - compassRadius),
        FB_XRES * (compassCenterX + 0.75f * compassRadius), FB_YRES * (compassCenterY + compassRadius),
        1.0f, 1.0f, (U8)systemOpacity, 255, 255, 255);
}

zHUDCompassObject::zHUDCompassObject(zHUDCompassObjectAsset* theAsset)
{
    xBaseInit(this, theAsset);

    if (theAsset->objectId) {
        xASSERT_FMT_L(233, theAsset->objectId, "The compass object \"%s\" doesn't have an object specified", xSceneID2Name(xglobals->sceneCur, theAsset->id));
        object = (xEnt*)zSceneFindObject(theAsset->objectId);
        xASSERT_FMT_L(235, object, "The compass object \"%s\" can't find its object (ID=0x%08x)", xSceneID2Name(xglobals->sceneCur, theAsset->id), theAsset->objectId);
    } else {
        object = NULL;
    }

    xASSERT_FMT_L(242, theAsset->compassSystemId, "The compass object \"%s\" doesn't have a compass system specified", xSceneID2Name(xglobals->sceneCur, theAsset->id));
    compassSystem = (zHUDCompassSystem*)zSceneFindObject(theAsset->compassSystemId);
    xASSERT_FMT_L(244, compassSystem, "The compass object \"%s\" can't find its compass system (ID=0x%08x)", xSceneID2Name(xglobals->sceneCur, theAsset->id), theAsset->compassSystemId);

    xASSERT_FMT_L(246, theAsset->textureId, "The compass object \"%s\" doesn't have a texture specified", xSceneID2Name(xglobals->sceneCur, theAsset->id));
    objectTexture = (RwTexture*)xSTFindAsset(theAsset->textureId, NULL);
    xASSERT_FMT_L(248, objectTexture, "The compass object \"%s\" can't find its texture (ID=0x%08x)", xSceneID2Name(xglobals->sceneCur, theAsset->id), theAsset->textureId);

    location = theAsset->location;

    eventFunc = EventCB;

    if (linkCount)
        link = (xLinkAsset*)((U8*)theAsset + sizeof(zHUDCompassObjectAsset));
    else
        link = NULL;

    privateFlags.on = true;
    privateFlags.outOfRange = false;
    privateFlags.updatedThisFrame = false;

    screenSpace.x = 0.0f;
    screenSpace.y = 0.0f;
    screenSpace.w = screenSpace.h = 0.05f;

    timerState = eCompassObjectTimerOff;

    beadLoc = xVec3::m_Null;

    objectArrayIdx = zHUDCompassController::AddToObjectCount();
}

void zHUDCompassObject::Init(xBase& data, xDynAsset& asset, size_t asset_size)
{
    xDynAssetValidate_L(277, asset, asset_size, zHUDCompassObjectAsset, "HUD_Compass_Object");
    new (&data) zHUDCompassObject((zHUDCompassObjectAsset*)&asset);
}

void zHUDCompassObject::EventCB(xBase*, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32)
{
    switch (toEvent) {
    case eEventHUDCompassSwapTexture:
        objectTexture = (RwTexture*)toParamWidget;
        break;

    case eEventSceneEnter:
        zHUDCompassController::InsertInObjectArray(this, objectArrayIdx);
        break;

    case eEventOn:
        privateFlags.on = true;
        break;

    case eEventOff:
        privateFlags.on = false;
        break;

    case eEventRun:
        xASSERT_FMT_L(309, timerState != eCompassObjectTimerOff, "The timer on compass object %s has not been set, but has been sent a run event", xSceneID2Name(xglobals->sceneCur, id));
        timerState = eCompassObjectTimerRunning;
        break;

    case eEventStop:
        if (timerState == eCompassObjectTimerRunning) {
            timerState = eCompassObjectTimerStopped;
        }
        break;

    case eEventReset:
    case eEventDebugReset:
        timerState = eCompassObjectTimerOff;
        break;

    case eEventExpired:
        timerState = eCompassObjectTimerStopped;
        break;

    case eEventTimerSet:
        secondsLeft = toParam[0];
        maxSeconds = toParam[0];
        timerState = eCompassObjectTimerStopped;
        break;

    case eEventTimerAdd:
        secondsLeft += toParam[0];
        break;
    }
}

void zHUDCompassObject::EventCB(xBase* from, xBase* to, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32 toParamWidgetID)
{
    xASSERT_L(350, to);

    zHUDCompassObject* obj = (zHUDCompassObject*)to;

    xASSERT_L(354, obj->baseType == eBaseTypeHUDCompassObject);
    obj->EventCB(from, toEvent, toParam, toParamWidget, toParamWidgetID);
}

void zHUDCompassObject::Render()
{
    if (!privateFlags.updatedThisFrame) {
        return;
    }

    privateFlags.updatedThisFrame = false;

    if (!compassSystem->IsOn() || !privateFlags.on) {
        return;
    }

    if (privateFlags.outOfRange) {
        privateFlags.outOfRange = false;
        return;
    }

    U32 r = 255, g = 255, b = 255;
    if (timerState != eCompassObjectTimerOff) {
        b = 0;
        if (secondsLeft < maxSeconds / 2.0f) {
            g = (U8)(255.0f * (secondsLeft / (maxSeconds / 2.0f)));
            if (g > 255) {
                g = 255;
            } else if (g < 0) {
                g = 0;
            }
        }

        if (secondsLeft > maxSeconds / 2.0f) {
            r = (U8)(255.0f * (1.0f - (secondsLeft - maxSeconds / 2.0f) / (maxSeconds / 2.0f)));
            if (r > 255) {
                r = 255;
            } else if (r < 0) {
                r = 0;
            }
        }
    }

    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, RwTextureGetRaster(objectTexture));
    xIM2DRenderQuad(
        screenSpace.x * FB_XRES, screenSpace.y * FB_YRES,
        FB_XRES * (screenSpace.x + screenSpace.w), FB_YRES * (screenSpace.y + screenSpace.h),
        1.0f, 1.0f, (U8)compassSystem->GetBeadOpacity(), r, g, b);
}

void zHUDCompassObject::Update(F32 dt)
{
    if (!compassSystem->IsOn() || !privateFlags.on) {
        return;
    }

    privateFlags.updatedThisFrame = true;

    xMat4x3 camMat = zCamGetMatrix();

    xVec3 facing;
    xVec3Cross(facing, xVec3::m_UnitAxisY, camMat.right);
    xASSERT_L(431, facing.y == 0);
    F32 cosTheta = xVec3Dot(&facing, &xVec3::m_UnitAxisZ);
    F32 theta = xacos(cosTheta);

    xVec3 toObj;
    if (object) {
        if (object->model) {
            xVec3Sub(&toObj, xEntGetPos(object), &camMat.pos);
        } else {
            xVec3Sub(&toObj, &object->frame->mat.pos, &camMat.pos);
        }
    } else {
        xVec3Sub(&toObj, &location, &camMat.pos);
    }

    F32 maxDist = compassSystem->GetMaxDistance();
    if (xVec3Length2(&toObj) > maxDist * maxDist) {
        privateFlags.outOfRange = true;
        return;
    }

    F32 realLength = xVec3Length(&toObj);

    toObj.y = 0.0f;
    toObj.safe_normalize(xVec3::m_UnitAxisZ);
    if (facing.x > 0.0f) {
        toObj.rotateY(-theta);
    } else {
        toObj.rotateY(theta);
    }

    F32 minBeadSize = compassSystem->GetMinBeadSize();
    F32 maxBeadSize = compassSystem->GetMaxBeadSize();
    screenSpace.h = screenSpace.w = minBeadSize + (maxBeadSize - minBeadSize) * (1.0f - realLength / compassSystem->GetMaxDistance());

    screenSpace.x = compassSystem->GetCompassCenterX() + toObj.x * (0.75f * compassSystem->GetCompassRadius()) - screenSpace.w / 2.0f;
    screenSpace.y = compassSystem->GetCompassCenterY() + toObj.z * compassSystem->GetCompassRadius() - screenSpace.h / 2.0f;

    if (timerState == eCompassObjectTimerRunning) {
        secondsLeft -= dt;
        if (secondsLeft < 0.0f) {
            zEntEvent(this, eEventExpired);
        }
    }
}
