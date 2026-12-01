#ifndef ZNPCMGR_H
#define ZNPCMGR_H

#include "xVec3.h"

struct st_XORDEREDARRAY;
struct xBase;
struct xDynAsset;
struct xEntAsset;
struct xScene;
struct zCommonPlayer;
struct zNPCMgr;

namespace zNPC {
class zNPCCommon;
}

enum ezNPCRumbleType
{
    ezNPCRT_Tiny,
    ezNPCRT_Small,
    ezNPCRT_Medium,
    ezNPCRT_Large,
    ezNPCRT_Time,
    ezNPCRT_Total
};

#define k_MAX_SURROUNDED_BY 32

struct zSurroundedBy
{
    zNPC::zNPCCommon* npc;
    xVec3 moveToPos;
};

void zNPCSetupFreezeAndThawTimeTable();
zNPCMgr* zNPCMgrSelf();
void zNPCMgr_PlayerDefeated(zCommonPlayer* player); // UNUSED
void zNPCMgr_findRumbles();
st_XORDEREDARRAY* zNPCMgr_GetNPCList();
void zNPCMgr_Startup();
void zNPCMgr_Shutdown();
void zNPCMgr_scenePrepare(S32 npccnt);
void zNPCMgr_sceneInit();
void zNPCMgr_sceneSetup();
void zNPCMgr_sceneFinish();
void zNPCMgr_sceneExit();
void zNPCMgr_sceneReset();
void zNPCMgr_scenePostInit();
void zNPCMgr_sceneTimestep(xScene* xscn, F32 dt);
void zNPCMgr_startRumble(ezNPCRumbleType type, xVec3* pos); // UNUSED
void zNPCMgr_startRumbleWithTime(xVec3* pos, F32 inTime); // UNUSED
void zNPCMgr_ProjectileCollisionOnAll(); // UNUSED
void zNPCMgr_ProjectileCollisionOffAll(); // UNUSED
void zNPCMgr_switchedNavmeshes();
void zNPCMgr_sceneRender();
void zNPCMgr_sceneRenderFreezing();
void zNPCMgr_scenePostRender();
void zNPCMgr_scenePostRenderCleanup();
S32 zNPCMgr_preCreateNPCs();
#if DEBUG || RELEASE
void zNPCMgr_KillAll();
void zNPCMgr_ResetAll(); // UNUSED
#endif
xBase* zNPCMgr_createDynNPCInst(const xEntAsset* assdat, const xDynAsset* dynass, S32 siz_dynass);
void zNPCMgr_SurroundedReset();
void zNPCMgr_SurroundedAdd(zNPC::zNPCCommon* npc, xVec3* pos); // UNUSED
void zNPCMgr_SurroundedUpdate(F32);
void zNPCIncidentalReset();
void zNPCIncidentalUpdate(F32 dt);
S32 zNPCMgr_OrdTest_npcid(const void* vkey, void* vitem); // UNUSED
S32 zNPCMgr_OrdComp_npcid(void* vkey, void* vitem);
void zNPCMgr_MGRScreenLog(); // UNUSED
void zNPCMgr_NPCScreenLog(); // UNUSED

extern F32 zNPCFreezeTimeTable[3][2];
extern F32 zNPCThawTimeTable[3][2];
extern zSurroundedBy gSurroundedBy[k_MAX_SURROUNDED_BY];
extern S32 gSurroundedByTotal;

#endif
