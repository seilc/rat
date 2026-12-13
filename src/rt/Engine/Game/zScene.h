#ifndef ZSCENE_H
#define ZSCENE_H

#include "xScene.h"
#include "xEnt.h"
#include "zBase.h"
#include "zPortal.h"
#include "zEnv.h"
#include "xDynAsset.h"

struct zPlayerCheckPoint;

struct zSceneParameters : xDynAsset
{
    U32 idle03ExtraCount;
    xAnimFile** idle03Extras;
    U32 idle04ExtraCount;
    xAnimFile** idle04Extras;
    U8 bombCount;
    U8 extraIdleDelay;
    U8 hdrGlow;
    U8 hdrDarken;
    U32 uDefaultMusicHash;
    U32 flags;
    F32 waterTileWidth;
    F32 lodFadeDistance;
    F32 waterTileOffsetX;
    F32 waterTileOffsetZ;
    U8 numCheckpoints;
    U8 pad1[3];
    F32 grassDistFade;
    F32 grassDistCull;
    U32 piggybank;
    U32 maxAnimationMem;
    U32 maxArtMem;
    U32 maxDesignMem;
    U32 maxProgrammingMem;
    U32 pad[3];

    static const char* type_name() { return "Property:Scene"; }

    enum { VERSION = 1 };
};

struct zScene : xScene
{
    zPortal* pendingPortal;
    S32 num_base;
    xBase** base;
    U32 num_update_base;
    xBase** update_base;
    S32 baseCount[eBaseTypeCount];
    xBase* baseList[eBaseTypeCount];
    zEnv* zen;
    zSceneParameters* parameters;
    bool enableDrawing;
};

typedef xBase*(*zSceneCallback)(xBase*, zScene*, void*); // GUESSED NAME

extern const char** all_entity_labels;
extern U32* all_entity_ids;
extern U32 all_entity_count;
extern const char** all_texture_labels;
extern U32* all_texture_ids;
extern U32 all_texture_count;
#if DEBUG || RELEASE
extern S32 g_idx_reloadTweaks;
#endif
extern bool gInSceneResetOrInit;
extern zEnv* gCurEnv;
extern F32 gSceneUpdateTime;

bool zSceneIsLoadingPackFile();
void zSceneSet(xBase* b, S32 idx);
void zScenePipeForAllNonSceneModels(); // UNUSED
void zSceneInit(U32 theSceneID, S32 reloadInProgress);
void zScene_SetMinVSync();
void zSceneExit(S32 beginReload);
void zSceneSwitch(zPortal* p, S32 forceSameScene, bool sameScene, S32 playerNum);
void zSceneSave(zScene* ent);
void zSceneLoad(zScene* ent);
void zSceneSetup();
void zSceneSetObjectLightKit(xLightKit* objLightKit);
void zSceneResetLightKits();
S32 zSceneSetup_serialTraverseCB(U32 clientID, xSerial* xser);
void zSceneUpdate(F32 elapsedSec);
void zSceneSpecialRenderSet(void (*callback)()); // UNUSED
void zSceneRenderPreFX();
void zSceneObjHashtableAdd(U32 id, xBase* base);
xBase* zSceneFindObject(U32 gameID);
bool zSceneLoadPackFile(U32 id, S32 options, bool noLocalized, const char* filename = NULL);
bool zSceneUpdateAsset(xBase& sceneObject, void* asset, U32 assetSize);
char* zSceneGetName(U32 gameID);
char* zSceneGetName(xBase* b);
U32 zSceneLeavingLevel();
U32 zSceneLeavingWorld(); // UNUSED
const char* zSceneGetLevelName(U32 sceneID);
const char* zSceneGetAreaName(U32 sceneID);
U32 zSceneGetLevelIndex();
S32 zRayHitsPlayer(xRay3* r); // UNUSED
U32 zSceneCalcProgress();
void zSceneCardCheckStartup_set(S32 needed, S32 available, S32 files); // UNUSED
void zSceneEnableVisited(zScene* s);
void zSceneForAllBase(zSceneCallback func, void* data);
void zSceneForAllBase(zSceneCallback func, S32 baseType, void* data = NULL);
void zScene_UpdateFlyToInterface(F32 dt);
void zScene_ScreenAdjustMode_SetMenuOffset();
bool zScene_ScreenAdjustMode_WasAdjusted();
void zSceneResetScreenAdj();
U32 zScene_ScreenAdjustMode();
void zSceneRender();
#if DEBUG || RELEASE
U32 zSceneGetTextureTweakMap(const char**& labels, const U32*& ids);
U32 zSceneGetModelTweakMap(const char**& labels, const U32*& ids);
U32 zSceneGetEntityTweakMap(const char**& labels, const U32*& ids);
U32 zSceneGetWidgetTweakMap(const char**& labels, const U32*& ids, S32 type);
U32 zSceneGetAssetTweakMap(const char**& labels, const U32*& ids, U32 asset_type, U32 dyn_type);
U32 zSceneGetTextureIDFromRaster(RwRaster* raster);
#endif
void zSceneSetLastSceneID(U32 value);
void zSceneRestorePlayersOnInit(); // UNUSED
bool zSceneSwitchedPlayersOnInit(); // UNUSED
void zSceneBlastDoorReset();
void zSceneReset();
void zSceneStoreCheckPoint(U32 initialCameraID);
void zSceneStoreCheckPoint(zPlayerCheckPoint* checkPoints, U32 initialCameraID);
void zSceneEnableScreenAdj(U32 enable);
void zSceneSetOldScreenAdj();
#if DEBUG
void zSceneDebugModeCB();
#endif
void zSceneMemLvlChkCB();

inline void zSceneEnableDrawing(zScene* s, bool enabled)
{
    s->enableDrawing = enabled;
}

inline void zSceneLoadPackFile(const char* id, S32 options, bool noLocalized, const char* filename = NULL)
{
    U32 iid = IDTAG(id[0], id[1], id[2], id[3]);
    zSceneLoadPackFile(iid, options, noLocalized, filename);
}

#endif
