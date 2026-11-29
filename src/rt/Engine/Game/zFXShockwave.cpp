#include "xCommon.h"
#include "zFXShockwave.h"

#include "xDebugTweak.h"
#include "xFont.h"
#include "xMath.h"
#include "xModel.h"
#include "xModelBucket.h"
#include "xstransvc.h"
#include "zNPCProjectileGrub.h"
#include "zNPCProjectileTrackingGrub.h"
#include "zNPCProjectileMetalSheet.h"
#include "zPlayer.h"
#include "zShrapnel.h"

namespace {

class zFXShockwave
{
public:
    void FreeModel();
    void SceneExit();
    void Reset();
    void Start(zFXShockwaveConfig* cfg, const xVec3& pos, F32 instanceScale, bool killProj);
    bool Update(F32 dt);
    void Render();

    zFXShockwave()
    {
        model = NULL;
        Reset();
    }

protected:
    xModelInstance* model;
    F32 time, scale;
    zFXShockwaveConfig* config;
    bool killProjectiles;

public:
    zFXShockwave* next;
};

void zFXShockwave::FreeModel()
{
    if (model != NULL) {
        xModelInstanceFree_L(model, true, 54);
        model = NULL;
    }
}

void zFXShockwave::SceneExit()
{
    FreeModel();
}

void zFXShockwave::Reset()
{
    FreeModel();
    config = NULL;
    time = 0.0f;
}

void zFXShockwave::Start(zFXShockwaveConfig* cfg, const xVec3& pos, F32 instanceScale, bool killProj)
{
    scale = instanceScale;
    config = cfg;
    model = xModelInstanceAlloc(config->modelFile, NULL, 0);
    if (model == NULL)
        return;

    xModelInstanceSetID_L(78, model, (U32)0);
    model->Surf = config->surface;
    xVec3Copy((xVec3*)&model->Mat->pos, &pos);
    model->Pipe.AlphaDiscard = 1;
    model->Pipe.Flags |= ePIPEZBUFFER_DISABLE | (ePIPEBLEND_SRCALPHA << eSRCBLEND_SHIFT) | (ePIPEBLEND_INVSRCALPHA << eDESTBLEND_SHIFT);
    killProjectiles = killProj;
}

bool zFXShockwave::Update(F32 dt)
{
    time += dt;
    if (time > config->maxTime) {
        Reset();
        return false;
    }

    if (model == NULL) {
        Reset();
        return false;
    }

    model->Scale.Scale(config->maxScale, scale * (time / config->maxTime));
    model->Alpha = 1.0f - time / config->maxTime;

    if (killProjectiles) {
        zNPCProjectileGrub::GetSystem()->KillProjectilesInRangeOfPos((const xVec3&)model->Mat->pos, model->Scale.x);
        zNPCProjectileTrackingGrub::GetSystem()->KillProjectilesInRangeOfPos((const xVec3&)model->Mat->pos, model->Scale.x);
        zNPCProjectileMetalSheet::GetSystem()->KillProjectilesInRangeOfPos((const xVec3&)model->Mat->pos, model->Scale.x);
    }

    return true;
}

void zFXShockwave::Render()
{
    if (model != NULL) {
        if (!xfeq0(model->Scale.x) && !xfeq0(model->Scale.y) && !xfeq0(model->Scale.z))
            xModelBucket_Add(model, false);
    }
}

S32 shockwavesSize;
zFXShockwave* shockwaves;
zFXShockwave* freeList;
zFXShockwave* usedList;

void ListPush(zFXShockwave*& list, zFXShockwave* element)
{
    element->next = list;
    list = element;
}

zFXShockwave* ListPop(zFXShockwave*& list)
{
    if (list == NULL) {
        return NULL;
    }

    zFXShockwave* element = list;
    list = list->next;
    return element;
}

zFXShockwave* ListRemove(zFXShockwave*& list, zFXShockwave* element, zFXShockwave* prev)
{
    if (prev != NULL) {
        prev->next = element->next;
        element->next = NULL;
        return prev->next;
    } else {
        list = element->next;
        element->next = NULL;
        return list;
    }
}

void FreeAllShockwaves()
{
    usedList = NULL;
    freeList = NULL;
    for (S32 i = shockwavesSize - 1; i >= 0; i--) {
        ListPush(freeList, &shockwaves[i]);
    }
}

} // namespace

#if DEBUG || RELEASE
void zFXShockwaveConfig::AddTweaks(const char* prefix)
{
    xAUTOTWEAK(prefix, "maxTime", &maxTime, 0.0f, 1000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK(prefix, "maxScale", &maxScale, 0, 0, NULL, NULL, 0, true);
}
#endif

void zFXShockwaveSceneEnter(S32 maxInScene)
{
    shockwavesSize = maxInScene;
    shockwaves = new (eMemStaticType_0, eMemMgrTag_PlayerFX) zFXShockwave[shockwavesSize];
    FreeAllShockwaves();
}

void zFXShockwaveSceneReset()
{
    FreeAllShockwaves();
    for (S32 i = 0; i < shockwavesSize; i++) {
        shockwaves[i].Reset();
    }
}

void zFXShockwaveUpdate(F32 dt)
{
    zFXShockwave* currWave = usedList, *prevWave = NULL;
    while (currWave != NULL) {
        if (currWave->Update(dt)) {
            prevWave = currWave;
            currWave = currWave->next;
            continue;
        }

        zFXShockwave* next = ListRemove(usedList, currWave, prevWave);
        ListPush(freeList, currWave);
        currWave = next;
    }
}

bool zFXShockwaveStart(zFXShockwaveConfig* config, const xVec3& pos, F32 scale, bool killproj)
{
    zFXShockwave* newWave = ListPop(freeList);
    if (newWave != NULL) {
        newWave->Start(config, pos, scale, killproj);
        ListPush(usedList, newWave);
        return true;
    }

    return false;
}

void zFXShockwaveRender()
{
    for (zFXShockwave* currWave = usedList; currWave != NULL; currWave = currWave->next) {
        currWave->Render();
    }
}

void zFXShockwaveSceneExit()
{
    for (S32 i = 0; i < shockwavesSize; i++) {
        shockwaves[i].SceneExit();
    }
}
