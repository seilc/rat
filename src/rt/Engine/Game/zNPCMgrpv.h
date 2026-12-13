#ifndef ZNPCMGRPV_H
#define ZNPCMGRPV_H

#include "xBase.h"
#include "xordarray.h"
#include "xRMemData.h"
#include "zNPCMgr.h"
#include "zNPCSquad.h"
#include "zNPCTypes.h"

struct xScene;
struct zCommonPlayer;

namespace xRumble {
struct sphericalEmitter;
}

namespace zNPC {
class zNPCBaseIN2;
class zNPCInstance;
}

#define k_MAX_RUMBLE_PER_TYPE 5 // GUESSED NAME
#define k_POSSIBLE_ACTOR_MAX 16

struct zNPCRumble
{
    xRumble::sphericalEmitter* emitter;
};

struct zNPCMgr : RyzMemData
{
    st_XORDEREDARRAY npclist;
    xBase selfbase;
    zNPCSquadMeleeAttack meleeAttackSquad[4];
    void* npcPool[NPC_TYPE_COUNT];
    S32 poolCount[NPC_TYPE_COUNT];
    void* instanceList[NPC_TYPE_COUNT];
    S32 instanceCount[NPC_TYPE_COUNT];
    F32 npcOutOfRangeTimer;
    zNPCRumble rumblePool[ezNPCRT_Total][k_MAX_RUMBLE_PER_TYPE];

    zNPCMgr() {}
    ~zNPCMgr() {}

    void SwitchedNavmeshes();
    void Startup();
    void Shutdown();
    void FindRumbleFx();
    zNPCRumble* GetFreeRumble(ezNPCRumbleType type); // UNUSED
    void StartRumble(ezNPCRumbleType type, xVec3* pos); // UNUSED
    void StartRumbleWithTime(xVec3* pos, F32 inTime); // UNUSED
    void SceneInit();
    void ScenePrepare(S32 cnt);
    void SceneFinish();
    void SceneExit();
    void SceneReset();
    void FillInAllocOrder(zNPC::zNPCInstance** array, en_npctyp type);
    void ScenePostInit();
    void SceneSetup();
    void ScenePostRender();
    void ScenePostRenderCleanup();
    void SceneRender();
    void SceneRenderFreezing();
#if DEBUG || RELEASE
    void KillAll();
    void ResetAll(); // UNUSED
#endif
    zNPC::zNPCInstance* FindNPC(U32 aid); // UNUSED
    void PreCreate();
    void PostCreate(zNPC::zNPCInstance* npc);
    S32 PreCreateNPCs();
    // UNUSED: needed to match (code from RotU GC)
    S32 GetInstanceCount(S32 type) { return instanceCount[type]; }
    zNPC::zNPCInstance* GetInstance(en_npctyp type, S32 index);
    zNPC::zNPCBaseIN2* GetData(en_npctyp type, S32 index);
    xBase* CreateDynNPC(const xEntAsset* ent_asset, const xDynAsset* dyn_asset, S32 siz_dynass);
    S32 FindFreeData(zNPC::zNPCBaseIN2** array, en_npctyp type, const xVec3& pos);
    void CalculateUsefulInfo(xScene*, F32);
    bool GetFreePoolData(zNPC::zNPCInstance* inst, S32 freeIndex);
    void SceneTimestep(xScene* xscn, F32 dt);
    void PlayerDefeated(zCommonPlayer* player); // UNUSED
    void NPCProjectileCollisionOnAll(); // UNUSED
    void NPCProjectileCollisionOffAll(); // UNUSED
};

void zNPCIncidentalAddPossibleFromType(en_npctyp npcType, zNPC::zNPCCommon** possibleActor, S32* totalPossible); // UNUSED

#endif
