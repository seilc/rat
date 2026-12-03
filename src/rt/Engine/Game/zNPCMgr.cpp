#include "xCommon.h"
#include "zNPCMgr.h"

#include "xEnt.h"
#include "xModelAsset.h"
#include "xMovePoint.h"
#include "zAssetTypes.h"
#include "zAutoTweak.h"
#include "zBase.h"
#include "zCombat.h"
#include "zEvent.h"
#include "zGlobals.h"
#include "zLOD.h"
#include "zNPCBaseIN2.h"
#include "xCam.h"
#include "xDebugTweak.h"
#include "xRand.h"
#include "xRumbleEmitter.h"
#include "xString.h"
#include "zNPCAsset.h"
#include "xstransvc.h"
#include "zNPCChef.h"
#include "zNPCDodgeList.h"
#include "zNPCFootsteps.h"
#include "zNPCLevelSpecific.h"
#include "zNPCMgrpv.h"
#include "zNPCNavigation.h"
#include "zEnt.h"
#include "zNPCOneLiner.h"
#include "zNPCPerception.h"
#include "zOneLinerSystem.h"
#include "zNPCProjectileFrozen.h"
#include "zNPCThiefOld.h"
#include "zNPCTypesIN2.h"
#include "zPlayer.h"
#include "zScene.h"

#include "decomp.h"

#include <alloca.h>
#include <cstring>
#include <stdio.h>
#include <stdlib.h>

using namespace zNPC;

struct zNPCMgrGroupTarget
{
    bool valid;
    xVec3 center;
    F32 distance2;
};

enum ezIncidentalState
{
    ezINCIDENTALSTATE_Waiting,
    ezINCIDENTALSTATE_Testing,
    ezINCIDENTALSTATE_InProgress,
    ezINCIDENTALSTATE_Completed,
    ezINCIDENTALSTATE_Total
};

#define k_MAX_INCIDENTALS 1

struct zNPCMgrIncidental
{
    ezIncidentalState state;
    zNPCCommon* actor[1];
    S32 actorTotal;
    F32 waitTime;
    S32 lastTestedIdx;
};

bool gNotSentPoolCreatedEvent = true;
zNPCMgrGroupTarget gNPCMgrGroupTarget;
zNPCMgrIncidental gNPCIncidental[k_MAX_INCIDENTALS];
zSurroundedBy gSurroundedBy[k_MAX_SURROUNDED_BY];
S32 gSurroundedByTotal;
F32 zNPCFreezeTimeTable[NPC_TYPE_COUNT][2];
F32 zNPCThawTimeTable[NPC_TYPE_COUNT][2];

namespace {

struct creationData
{
#if DEBUG || RELEASE
    void (*addStaticTweaks)();
#endif
    void (*createTable)(xAnimTable*);
    void (*initCombatDamage)();
    zNPCInstance* (*createInstance)(void*, const xModelAssetInfo*, U32, zNPCAssetIN2*, S32);
    U32 instanceSize;
    U32 dataSize;
};

template <class T>
inline zNPCInstance* create(void* object, const xModelAssetInfo* model_asset, U32 type, zNPCAssetIN2* npc_asset, S32 npc_asset_size)
{
    return new (object) T(model_asset, type, npc_asset, npc_asset_size);
}

creationData g_creationData[NPC_TYPE_COUNT] = {
    {},
    {
#if DEBUG || RELEASE
        zNPCThiefOld::AddStaticTweaks,
#endif
        zNPCThiefOld::create_anim_table,
        zNPCThiefOld::InitCombatAttacks,
        create<zNPCThiefOld::inst_type>,
        sizeof(zNPCThiefOld::inst_type),
        sizeof(zNPCThiefOld),
    },
    {
#if DEBUG || RELEASE
        zNPCChef::AddStaticTweaks,
#endif
        zNPCChef::create_anim_table,
        zNPCChef::InitCombatAttacks,
        create<zNPCChef::inst_type>,
        sizeof(zNPCChef::inst_type),
        sizeof(zNPCChef),
    },
};

S32 g_poolSize[NPC_TYPE_COUNT] = { 0, 10, 10 };
S32 g_modinit;
zNPCMgr* g_npcmgr;
#if DEBUG || RELEASE
F32 ONE_LINER_NO_ENEMIES_TIME = 10.0f;
#else
const F32 ONE_LINER_NO_ENEMIES_TIME = 10.0f;
#endif

} // namespace

void zNPCSetupFreezeAndThawTimeTable()
{
    zNPCFreezeTimeTable[NPC_TYPE_THIEF][0] = 0.0f;
    zNPCFreezeTimeTable[NPC_TYPE_THIEF][1] = 0.0f;
    zNPCThawTimeTable[NPC_TYPE_THIEF][0] = 0.0f;
    zNPCThawTimeTable[NPC_TYPE_THIEF][1] = 0.0f;
}

namespace {

template <class T>
inline T* pushTempArray(S32 size)
{
    return (T*)xMEMPUSHTEMP_L(size * sizeof(T), 0, 174);
}

void event_wrapper(xBase* from, xBase* to, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32 toParamWidgetID)
{
    zNPCInstance* inst = (zNPCInstance*)to;

    switch (toEvent) {
    case eEventVisibilityCullOn:
        inst->set_visibility_cull(true);
        inst->ShouldHaveData();
        return;
    case eEventVisibilityCullOff:
        inst->set_visibility_cull(false);
        if (inst->ShouldHaveData() && inst->get_flags().activated && inst->get_data()) {
            inst->get_data()->activate();
        }
        return;
    case eEventEnable:
        inst->set_living(true);

        if (!inst->get_flags().visibilityCull) {
            if (!inst->get_data()) {
                zNPCMgr* mgr = zNPCMgrSelf();
                mgr->GetFreePoolData(inst, 0);
            }
        }
        return;
    case eEventDisable:
        inst->set_living(false);
        inst->set_activated(false);
        if (inst->get_data()) {
            inst->get_data()->deactivate();
        }
        return;
    case eEventNPCIgnoreAllDamageOn:
        inst->SetIngoreAllDamage(true);
        return;
    case eEventNPCIgnoreAllDamageOff:
        inst->SetIngoreAllDamage(false);
        return;
    case eEventNPCNukeOn:
        inst->SetNuke(true);
        return;
    case eEventNPCNukeOff:
        inst->SetNuke(false);
        return;
    case eEventNPCDetectOn:
        inst->SetDetect(true);
        return;
    case eEventNPCDetectOff:
        inst->SetDetect(false);
        return;
    case eEventNPCChaseOn:
        inst->SetChase(true);
        return;
    case eEventNPCChaseOff:
        inst->SetChase(false);
        return;
    case eEventNPCAttackOn:
        inst->SetAttack(true);
        return;
    case eEventNPCAttackOff:
        inst->SetAttack(false);
        return;
    case eEventNPCNoMovementRadius:
        inst->SetMovementRadius(1000.0f);
        return;
    case eEventNPCSetMovementRadius:
    {
        xASSERT_FMT_L(301, toParam[ 0 ] > 0.f, "NPCSetMovementRadius on %s has invalid radius parameter.", xSceneID2Name(xglobals->sceneCur, inst->id));

        xVec3* pos;
        if (toParamWidget->baseType == eBaseTypeMovePoint) {
            pos = xMovePointGetPos((xMovePoint*)toParamWidget);
        } else {
            pos = xEntGetPos((xEnt*)toParamWidget);
        }
        inst->SetManualMovementRadiusCenter(pos);

        inst->SetMovementRadius(toParam[0]);
        return;
    }
    case eEventReset:
    case eEventDebugReset:
        inst->reset_last_frame();
        inst->squelch_spawning(false);
        if (!(inst->get_npc_asset()->ent_asset.baseFlags & k_XBASE_IS_ENABLED)) {
            inst->set_living(false);
            inst->set_activated(false);
            if (inst->get_data()) {
                inst->get_data()->reset();
                inst->get_data()->deactivate();
            }
            return;
        } else {
            inst->set_living(true);
            inst->set_activated(true);
            if (!inst->get_data()) {
                zNPCMgr* mgr = zNPCMgrSelf();
                mgr->GetFreePoolData(inst, 0);
            }

            if (inst->get_data()) {
                inst->get_data()->reset();
                inst->get_data()->activate();
            }
        }
        break;
    }

    zNPCBaseIN2* data = inst->get_data();
    if (data && inst->ShouldHaveData()) {
        data->systemEvent(from, to, toEvent, toParam, toParamWidget, toParamWidgetID);
    }
}

} // namespace

zNPCMgr* zNPCMgrSelf()
{
    xASSERT_L(372, g_npcmgr);
    return g_npcmgr;
}

void zNPCMgr_findRumbles()
{
    zNPCMgrSelf()->FindRumbleFx();
}

st_XORDEREDARRAY* zNPCMgr_GetNPCList()
{
    zNPCMgr* mgr = zNPCMgrSelf();
    return &mgr->npclist;
}

void zNPCMgr_Startup()
{
    if (g_modinit++ != 0) {
        return;
    }

    g_npcmgr = new (IDTAG('N','P','C','M'), eMemMgrTag_Enemy, NULL) zNPCMgr;
    xASSERT_L(404, g_npcmgr);

    g_npcmgr->Startup();

    zNPCSetupFreezeAndThawTimeTable();
}

void zNPCMgr_Shutdown()
{
    zNPCMgr* mgr = NULL;
    if (--g_modinit == 0) {
        mgr = zNPCMgrSelf();
        if (mgr) {
            mgr->Shutdown();
            delete mgr;
            g_npcmgr = NULL;
        }

        // BUG: calls itself
        zNPCMgr_Shutdown();
    }
}

void zNPCMgr_scenePrepare(S32 npccnt)
{
    zNPCMgr* mgr = zNPCMgrSelf();
    mgr->ScenePrepare(npccnt);
}

void zNPCMgr_sceneInit()
{
    zNPCMgr* mgr = zNPCMgrSelf();
    mgr->SceneInit();
}

void zNPCMgr_sceneSetup()
{
    zNPCMgr* mgr = zNPCMgrSelf();
    mgr->SceneSetup();
}

void zNPCMgr_sceneFinish()
{
    zNPCMgr* mgr = zNPCMgrSelf();
    mgr->SceneFinish();
}

void zNPCMgr_sceneExit()
{
    zNPCMgr* mgr = zNPCMgrSelf();
    mgr->SceneExit();
}

void zNPCMgr_sceneReset()
{
    zNPCMgr* mgr = zNPCMgrSelf();
    mgr->SceneReset();
}

void zNPCMgr_scenePostInit()
{
    zNPCMgr* mgr = zNPCMgrSelf();
    mgr->ScenePostInit();
}

void zNPCMgr_sceneTimestep(xScene* xscn, F32 dt)
{
    zNPCMgr* mgr = zNPCMgrSelf();
    mgr->SceneTimestep(xscn, dt);
}

void zNPCMgr_switchedNavmeshes()
{
    zNPCMgr* mgr = zNPCMgrSelf();
    mgr->SwitchedNavmeshes();
}

void zNPCMgr::SwitchedNavmeshes()
{
    for (en_npctyp type = NPC_TYPE_UNKNOWN; type < NPC_TYPE_COUNT; ((S32&)type)++) {
        for (S32 i = 0; i < instanceCount[type]; i++) {
            zNPCInstance* inst = GetInstance(type, i);
            zNPCCommon* data = (zNPCCommon*)inst->get_data();
            if (data) {
                if (data->navigation_behavior) {
                    data->navigation_behavior->findChangedNavMesh();
                }
            }
        }
    }
}

void zNPCMgr_sceneRender()
{
    zNPCMgr* mgr = zNPCMgrSelf();
    mgr->SceneRender();
}

void zNPCMgr_sceneRenderFreezing()
{
    zNPCMgr* mgr = zNPCMgrSelf();
    mgr->SceneRenderFreezing();
}

void zNPCMgr_scenePostRender()
{
    zNPCMgr* mgr = zNPCMgrSelf();
    mgr->ScenePostRender();
}

void zNPCMgr_scenePostRenderCleanup()
{
    zNPCMgr* mgr = zNPCMgrSelf();
    mgr->ScenePostRenderCleanup();
}

S32 zNPCMgr_preCreateNPCs()
{
    zNPCMgr* mgr = zNPCMgrSelf();
    return mgr->PreCreateNPCs();
}

#if DEBUG || RELEASE
void zNPCMgr_KillAll()
{
    zNPCMgr* mgr = zNPCMgrSelf();
    mgr->KillAll();
}
#endif

xBase* zNPCMgr_createDynNPCInst(const xEntAsset* assdat, const xDynAsset* dynass, S32 siz_dynass)
{
    zNPCMgr* mgr = zNPCMgrSelf();
    return mgr->CreateDynNPC(assdat, dynass, siz_dynass);
}

void zNPCMgr::Startup()
{
    selfbase.id = IDTAG('N','P','C','M');
    selfbase.baseType = 171;
}

void zNPCMgr::Shutdown()
{
}

void zNPCMgr::FindRumbleFx()
{
    char txt[128];
    U32 rumbleEmitID;

    for (S32 i = 0; i < k_MAX_RUMBLE_PER_TYPE; i++) {
        sprintf(txt, "NME_RUMBLE_EMIT_TINY_0%d", i + 1);
        rumbleEmitID = xStrHash(txt);
        rumblePool[ezNPCRT_Tiny][i].emitter = (xRumble::sphericalEmitter*)zSceneFindObject(rumbleEmitID);
    }

    for (S32 i = 0; i < k_MAX_RUMBLE_PER_TYPE; i++) {
        sprintf(txt, "NME_RUMBLE_EMIT_SMALL_0%d", i + 1);
        rumbleEmitID = xStrHash(txt);
        rumblePool[ezNPCRT_Small][i].emitter = (xRumble::sphericalEmitter*)zSceneFindObject(rumbleEmitID);
    }

    for (S32 i = 0; i < k_MAX_RUMBLE_PER_TYPE; i++) {
        sprintf(txt, "NME_RUMBLE_EMIT_MEDIUM_0%d", i + 1);
        rumbleEmitID = xStrHash(txt);
        rumblePool[ezNPCRT_Medium][i].emitter = (xRumble::sphericalEmitter*)zSceneFindObject(rumbleEmitID);
    }

    for (S32 i = 0; i < k_MAX_RUMBLE_PER_TYPE; i++) {
        sprintf(txt, "NME_RUMBLE_EMIT_LARGE_0%d", i + 1);
        rumbleEmitID = xStrHash(txt);
        rumblePool[ezNPCRT_Large][i].emitter = (xRumble::sphericalEmitter*)zSceneFindObject(rumbleEmitID);
    }

    for (S32 i = 0; i < k_MAX_RUMBLE_PER_TYPE; i++) {
        sprintf(txt, "NME_RUMBLE_EMIT_TIME_0%d", i + 1);
        rumbleEmitID = xStrHash(txt);
        rumblePool[ezNPCRT_Time][i].emitter = (xRumble::sphericalEmitter*)zSceneFindObject(rumbleEmitID);
    }
}

// UNUSED: needed to match (code from RotU GC)
zNPCRumble* zNPCMgr::GetFreeRumble(ezNPCRumbleType type)
{
    S32 lowestTimeLeftIdx = -1;
    F32 lowestTimeLeft = 0.0f;

    for (S32 i = 0; i < k_MAX_RUMBLE_PER_TYPE; i++) {
        if (rumblePool[type][i].emitter) {
            F32 effectTimeLeft = rumblePool[type][i].emitter->GetTimeLeft();
            if (effectTimeLeft <= 0.0f) {
                return &rumblePool[type][i];
            }

            if (effectTimeLeft <= lowestTimeLeft) {
                lowestTimeLeft = effectTimeLeft;
                lowestTimeLeftIdx = i;
            }
        }
    }

    if (lowestTimeLeftIdx >= 0) {
        return &rumblePool[type][lowestTimeLeftIdx];
    }

    return NULL;
}

// UNUSED: needed to match (code from RotU GC)
void zNPCMgr::StartRumble(ezNPCRumbleType type, xVec3* pos)
{
    zNPCRumble* rumble = GetFreeRumble(type);
    S32 port = 0;
    if (rumble && rumble->emitter) {
        rumble->emitter->pAsset->position = *pos;
        rumble->emitter->pAsset->radius = 10.0f;
        rumble->emitter->radiusSqrd = xsqr(rumble->emitter->pAsset->radius);
        zEntEvent(rumble->emitter, eEventStartRumbleEffect, port);
    }
}

void zNPCMgr::SceneInit()
{
    zNPCFootstepsManager::Init();

    zNPCCommon::SceneSetup();

    const zNPCTypeInfoIN2* npctype = zNPCTypesGetInfo();
    for (; npctype->id; npctype++) {
        if (npctype->scene_init)
            npctype->scene_init();
    }
}

void zNPCMgr::ScenePrepare(S32 cnt)
{
    gNotSentPoolCreatedEvent = true;

    zNPCLevelSpecificSetup();

    zNPCOneLinerSceneReset();

    XOrdInit(&npclist, cnt, eMemMgrTag_Enemy);

    const zNPCTypeInfoIN2* npctype = zNPCTypesGetInfo();
    for (; npctype->id; npctype++) {
        if (npctype->scene_enter)
            npctype->scene_enter();
    }
}

void zNPCMgr::SceneFinish()
{
    S32 i = 0;
    zNPCInstance* npc = NULL;

    for (i = 0; i < npclist.cnt; i++) {
        DECOMP_FORCEVREGS(npc);
    }

    XOrdDone(&npclist);
}

void zNPCMgr::SceneExit()
{
#if DEBUG || RELEASE
    xTWEAK_REMOVE("NPC OLD|List All Types");
    xTWEAK_REMOVE("NPC OLD|Anim Viewer");
    xTWEAK_REMOVE("NPC OLD|Bones-N-Verts");
#endif

    const zNPCTypeInfoIN2* npctype = zNPCTypesGetInfo();
    for (; npctype->id; npctype++) {
        if (npctype->scene_exit)
            npctype->scene_exit();
    }
}

void zNPCMgr::SceneReset()
{
    gNotSentPoolCreatedEvent = true;
    zNPCIncidentalReset();
    zNPCDodgeListReset();

    const zNPCTypeInfoIN2* npctype = zNPCTypesGetInfo();
    for (; npctype->id; npctype++) {
        if (npctype->reset)
            npctype->reset();
    }

    for (en_npctyp type = NPC_TYPE_UNKNOWN; type < NPC_TYPE_COUNT; ((S32&)type)++) {
        if (instanceCount[type] > 0) {
            zNPCInstance** instanceArray = (zNPCInstance**)alloca(instanceCount[type] * sizeof(zNPCInstance*));

            for (S32 i = 0; i < instanceCount[type]; i++) {
                GetInstance(type, i)->reset_last_frame();
                GetInstance(type, i)->storedSpawn.valid = FALSE;
            }

            FillInAllocOrder(instanceArray, type);

            for (S32 i = 0; i < poolCount[type]; i++) {
                zNPCBaseIN2* data = GetData(type, i);
                data->set_instance(NULL);
            }

            for (S32 i = 0; i < poolCount[type]; i++) {
                zNPCBaseIN2* data = GetData(type, i);

                instanceArray[i]->set_data(data);
                instanceArray[i]->Reset();
                data->reset();
                if (instanceArray[i]->get_flags().living && instanceArray[i]->get_flags().activated) {
                    instanceArray[i]->get_data()->activate();
                } else {
                    instanceArray[i]->get_data()->deactivate();
                }

                xASSERT_FMT_L(870, data->get_instance() && data->get_instance()->get_data() && (data->get_instance()->get_data() == data), "Something is majorly wrong with the NPC pool");
            }

            for (S32 i = poolCount[type]; i < instanceCount[type]; i++) {
                instanceArray[i]->surrender_data();
            }
        } else {
            npcPool[type] = NULL;
        }
    }
}

namespace {

xVec3 sNPCMgrSortCamPosition;

bool instanceCloser(const zNPCInstance* elem1, const zNPCInstance* elem2, const xVec3& pos)
{
    if (elem1->get_flags().living) {
        if (!elem2->get_flags().living) {
            return true;
        }

        return pos.Distance2(elem1->get_last_pos()) < pos.Distance2(elem2->get_last_pos());
    }

    if (elem2->get_flags().living) {
        return false;
    }

    return pos.Distance2(elem1->get_last_pos()) < pos.Distance2(elem2->get_last_pos());
}

S32 instanceClosestFirstSort(const void* elem1, const void* elem2)
{
    S32 icVal = instanceCloser(*(const zNPCInstance**)elem1, *(const zNPCInstance**)elem2, sNPCMgrSortCamPosition);
    if (icVal) {
        return 1;
    }

    return -1;
}

S32 dataFurthestFirstSort(const void* elem1, const void* elem2)
{
    const zNPCBaseIN2** elem1Base = (const zNPCBaseIN2**)elem1;
    const zNPCBaseIN2** elem2Base = (const zNPCBaseIN2**)elem2;

    S32 icVal = !instanceCloser((*elem1Base)->get_instance(), (*elem2Base)->get_instance(), sNPCMgrSortCamPosition);
    if (icVal) {
        return 1;
    }

    return -1;
}

} // namespace

void zNPCMgr::FillInAllocOrder(zNPCInstance** array, en_npctyp type)
{
    for (S32 i = 0; i < instanceCount[type]; i++) {
        array[i] = GetInstance(type, i);
    }
    sNPCMgrSortCamPosition = globals.cam->mat.pos;
    qsort(array, instanceCount[type], sizeof(zNPCInstance*), instanceClosestFirstSort);
}

static void _AnimViewerSelectedCB(const tweak_info& info)
{
#if DEBUG || RELEASE
    zNPCCommon* npc = (zNPCCommon*)info.context;

    npc->manager.setBehavior((behavior*)npc->animTestState);

    behavior* curBehavior = npc->manager.getCurrentBehavior();
    xASSERT_L(958, curBehavior);

    char* fullName = (char*)info.name.text;
    char* animName = std::strrchr(fullName, '|');
    animName++;

    curBehavior->setAnimState(animName, 0.3f, NULL);

    xAnimState* astate = npc->model->Anim->Single->State;

    astate->Flags &= ~AnimState_EndTransition;
    astate->Flags |= AnimState_EndLoop;
    astate->UserFlags &= ~0x0C000000;
#endif
}

static void _LogDebugInfoSelectedCB(const tweak_info& info)
{
#if DEBUG || RELEASE
    zNPCCommon* npc = (zNPCCommon*)info.context;

    iprintf("============= %s =============\n", xSTAssetName(npc));

    if (!npc->manager.getCurrentBehavior())
        iprintf("INVALID current behavior\n");
    else
        iprintf("current behavior is %s\n", npc->manager.getCurrentBehavior()->getName());

    if (xEntIsVisible(npc))
        iprintf("Visible\n");
    else
        iprintf("Not Visible\n");

    if (xEntIsEnabled(npc))
        iprintf("Enabled\n");
    else
        iprintf("Not Enabled\n ");

    if (npc->navigation_behavior->HasNavmesh())
        iprintf("On Navmesh\n");
    else
        iprintf("Off Navmesh\n");

    iprintf(" \n");
#endif
}
#if DEBUG || RELEASE
static const tweak_callback animViewerTestCB = { _AnimViewerSelectedCB };
static const tweak_callback logDebugInfoCB = { _LogDebugInfoSelectedCB };
#endif
static void _OnExpandListAllTypes(const tweak_info&)
{
#if DEBUG || RELEASE
    for (en_npctyp type = NPC_TYPE_UNKNOWN; type < NPC_TYPE_COUNT; ((S32&)type)++) {
        if (zNPCMgrSelf()->instanceCount[type] > 0) {
            for (S32 i = 0; i < zNPCMgrSelf()->poolCount[type]; i++) {
                zNPCBaseIN2* data = zNPCMgrSelf()->GetData(type, i);
                char prefix[512];

                sprintf(prefix, "NPC OLD|List All Types|%s", xSTAssetName(data->id));
                xTWEAK_BOOL(prefix, &data->npc_selection, &logDebugInfoCB, data, 2);

                sprintf(prefix, "NPC OLD|Bones-N-Verts|%s|%s|%s|", ((zNPCCommon*)data)->get_type_name(), xSTAssetName(data->id), "Bones-N-Verts");

                static tweak_callback cb_active_model = tweak_callback::create(on_change_active_model, on_select_debug_me);

                static tweak_callback cb_debug_me = tweak_callback::create(NULL, on_select_debug_me);

                static tweak_callback cb_show_vertex = tweak_callback::create(on_change_show_vertex, on_select_debug_me);

                zAUTOTWEAK(prefix, "Active Model", &gEnt_ActiveModel, 0, 127, &cb_active_model, data, 2);

                zAUTOTWEAK(prefix, "Show Bone", &gEnt_ShowBone, -1, (S32)data->model->BoneCount, &cb_debug_me, data, 2);
                zAUTOTWEAK(prefix, "Show Bone Pos", &gEnt_ShowBoneLoc, 0, 0, &cb_debug_me, data, 3);

                zAUTOTWEAK(prefix, "Show Vertex", &gEnt_ShowVertex, -1, 0x7FFF, &cb_show_vertex, data, 2);
                zAUTOTWEAK(prefix, "Vertex Pos", &gEnt_ShowVertexLoc, 0, 0, &cb_debug_me, data, 3);
            }
        }
    }
#endif
}

static void _OnSelectListAllToggle(const tweak_info&)
{
#if DEBUG || RELEASE
    for (en_npctyp type = NPC_TYPE_UNKNOWN; type < NPC_TYPE_COUNT; ((S32&)type)++) {
        if (zNPCMgrSelf()->instanceCount[type] > 0) {
            for (S32 i = 0; i < zNPCMgrSelf()->poolCount[type]; i++) {
                zNPCBaseIN2* data = zNPCMgrSelf()->GetData(type, i);
                data->npc_selection = !data->npc_selection;
            }
        }
    }
#endif
}

static void _OnExpandBonesNVerts(const tweak_info&)
{
#if DEBUG || RELEASE
    for (en_npctyp type = NPC_TYPE_UNKNOWN; type < NPC_TYPE_COUNT; ((S32&)type)++) {
        if (zNPCMgrSelf()->instanceCount[type] > 0) {
            for (S32 i = 0; i < zNPCMgrSelf()->poolCount[type]; i++) {
                zNPCBaseIN2* data = zNPCMgrSelf()->GetData(type, i);

                char prefix[128] = { 0 };
                sprintf(prefix, "NPC OLD|Bones-N-Verts|%s|%s|%s|", ((zNPCCommon*)data)->get_type_name(), xSTAssetName(data->id), "Bones-N-Verts");

                static tweak_callback cb_active_model = tweak_callback::create(on_change_active_model, on_select_debug_me);

                static tweak_callback cb_debug_me = tweak_callback::create(NULL, on_select_debug_me);

                static tweak_callback cb_show_vertex = tweak_callback::create(on_change_show_vertex, on_select_debug_me);

                zAUTOTWEAK(prefix, "Active Model", &gEnt_ActiveModel, 0, 127, &cb_active_model, data, 2);

                zAUTOTWEAK(prefix, "Show Bone", &gEnt_ShowBone, -1, (S32)data->model->BoneCount, &cb_debug_me, data, 2);
                zAUTOTWEAK(prefix, "Show Bone Pos", &gEnt_ShowBoneLoc, 0, 0, &cb_debug_me, data, 3);

                zAUTOTWEAK(prefix, "Show Vertex", &gEnt_ShowVertex, -1, 0x7FFF, &cb_show_vertex, data, 2);
                zAUTOTWEAK(prefix, "Vertex Pos", &gEnt_ShowVertexLoc, 0, 0, &cb_debug_me, data, 3);
            }
        }
    }
#endif
}

#if DEBUG || RELEASE
static const tweak_callback listAllTypeTweakCB = { _OnExpandListAllTypes };
static const tweak_callback listAllToggleTweakCB = { _OnSelectListAllToggle };
static const tweak_callback bonesNVertsTweakCB = { _OnExpandBonesNVerts };
#endif

void zNPCMgr::ScenePostInit()
{
    zNPCProjectileFrozenInit(20);

    const zNPCTypeInfoIN2* npctype = zNPCTypesGetInfo();
    for (; npctype->id; npctype++) {
        if (npctype->setup)
            npctype->setup();
    }

    xTWEAK_MESSAGE("NPC OLD|List All Types|Expand", (const char*)NULL, &listAllTypeTweakCB, NULL, 2);
    xTWEAK_MESSAGE("NPC OLD|List All Types|Toggle All", (const char*)NULL, &listAllToggleTweakCB, NULL, 2);
    xTWEAK_MESSAGE("NPC OLD|Bones-N-Verts|Expand", (const char*)NULL, &bonesNVertsTweakCB, NULL, 2);

    for (en_npctyp type = NPC_TYPE_UNKNOWN; type < NPC_TYPE_COUNT; ((S32&)type)++) {
        if (instanceCount[type] > 0) {
            poolCount[type] = g_poolSize[type];
            if (poolCount[type] > instanceCount[type]) {
                iprintf("NPC POOL IS TOO LARGE: type %i instances %i pool size %i\n", type, instanceCount[type], g_poolSize[type]);
                poolCount[type] = instanceCount[type];
            }

            npcPool[type] = xMEMALLOC_L(poolCount[type] * g_creationData[type].dataSize, 0, eMemMgrTag_Enemy, 0, 1166);
            zNPCInstance** instanceArray = (zNPCInstance**)alloca(instanceCount[type] * sizeof(zNPCInstance*));
            FillInAllocOrder(instanceArray, type);

            for (S32 i = 0; i < poolCount[type]; i++) {
                zNPCBaseIN2* data = GetData(type, i);

                instanceArray[i]->create_data(data);
                if (instanceArray[i]->get_flags().living && instanceArray[i]->get_flags().activated) {
                    instanceArray[i]->get_data()->activate();
                } else {
                    instanceArray[i]->get_data()->deactivate();
                }

#if DEBUG || RELEASE
                if (!globals.skipAnimViewer) {
                    xAnimState* animNext = data->model->Anim->Table->StateList;
                    while (animNext) {
                        char prefix[512];
                        sprintf(prefix, "NPC OLD|Anim Viewer|%s|%s", xSTAssetName(data->id), animNext->Name);
                        xTWEAK_MESSAGE(prefix, "GO!", &animViewerTestCB, data, 2);

                        animNext = animNext->Next;
                    }
                }
#endif
            }
        } else {
            npcPool[type] = NULL;
            poolCount[type] = 0;
        }
    }
}

namespace {

bool render_npc(zNPCBaseIN2* npc)
{
    zNPCInstance* inst = npc->get_instance();
    return inst->ShouldHaveData() && inst->get_flags().activated && (!npc->model || !(npc->model->Flags & ModelInstance_NoRender));
}

} // namespace

void zNPCMgr::SceneSetup()
{
    zNPCBaseIN2* npc = NULL;
    for (en_npctyp type = NPC_TYPE_UNKNOWN; type < NPC_TYPE_COUNT; ((S32&)type)++) {
        for (S32 i = 0; i < poolCount[type]; i++) {
            npc = GetData(type, i);
            npc->scene_setup();
            zLODTable* lod = zLOD_Get(npc);

            if (lod) {
                if (lod->lodBucket[2]) {
                    npc->entShadow->shadowModel = lod->lodBucket[2][0]->Data;
                } else if (lod->lodBucket[1]) {
                    npc->entShadow->shadowModel = lod->lodBucket[1][0]->Data;
                }
            }
        }
    }

    const char* prefix = "Player|One Liner|";
    xAUTOTWEAK_VAR(prefix, ONE_LINER_NO_ENEMIES_TIME, 0.0f, 1000.0f, NULL, NULL, 0, true);
}

void zNPCMgr::ScenePostRender()
{
    zNPCBaseIN2* npc = NULL;
    for (en_npctyp type = NPC_TYPE_UNKNOWN; type < NPC_TYPE_COUNT; ((S32&)type)++) {
        for (S32 i = 0; i < poolCount[type]; i++) {
            npc = GetData(type, i);

            if (render_npc(npc)) {
                npc->render_extra();

                npc->post_render_cleanup();
            }
        }
    }
}

void zNPCMgr::ScenePostRenderCleanup()
{
    zNPCBaseIN2* npc = NULL;
    for (en_npctyp type = NPC_TYPE_UNKNOWN; type < NPC_TYPE_COUNT; ((S32&)type)++) {
        for (S32 i = 0; i < poolCount[type]; i++) {
            npc = GetData(type, i);

            if (render_npc(npc)) {
                npc->post_render_cleanup();
            }
        }
    }
}

void zNPCMgr::SceneRender()
{
    zNPCBaseIN2* npc = NULL;
    for (en_npctyp type = NPC_TYPE_UNKNOWN; type < NPC_TYPE_COUNT; ((S32&)type)++) {
        for (S32 i = 0; i < poolCount[type]; i++) {
            npc = GetData(type, i);

            if (render_npc(npc)) {
                npc->render_npc();
            }
        }
    }
}

void zNPCMgr::SceneRenderFreezing()
{
    zNPCBaseIN2* npc = NULL;
    for (en_npctyp type = NPC_TYPE_UNKNOWN; type < NPC_TYPE_COUNT; ((S32&)type)++) {
        for (S32 i = 0; i < poolCount[type]; i++) {
            npc = GetData(type, i);

            if (render_npc(npc)) {
                npc->render_npc_freezing();
            }
        }
    }
}

#if DEBUG || RELEASE
void zNPCMgr::KillAll()
{
    for (en_npctyp type = NPC_TYPE_UNKNOWN; type < NPC_TYPE_COUNT; ((S32&)type)++) {
        for (S32 i = 0; i < instanceCount[type]; i++) {
            zNPCInstance* inst = GetInstance(type, i);
            if (inst->ShouldHaveData()) {
                zNPCBaseIN2* data = inst->get_data();
                if (data && inst->ShouldHaveData() && inst->get_flags().activated) {
                    data->ForceEnterDeathState();
                }
            }
        }
    }
}
#endif

void zNPCMgr::PreCreate()
{
}

void zNPCMgr::PostCreate(zNPCInstance* npc)
{
    npc->eventFunc = event_wrapper;

    XOrdAppend(&npclist, npc);

    if (npclist.cnt == npclist.max) {
        XOrdSort(&npclist, zNPCMgr_OrdComp_npcid);
    }
}

S32 zNPCMgr::PreCreateNPCs()
{
    S32 count = zNPCAsset_CountNPCs(instanceCount);
    for (S32 i = 0; i < NPC_TYPE_COUNT; i++) {
        if (instanceCount[i] > 0) {
            instanceList[i] = xMEMALLOC_L(instanceCount[i] * g_creationData[i].instanceSize, 0, eMemMgrTag_Enemy, 0, 1435);
            instanceCount[i] = 0;
        } else {
            instanceList[i] = NULL;
        }
    }
    return count;
}

zNPCInstance* zNPCMgr::GetInstance(en_npctyp type, S32 index)
{
    eBrainType brainType = (eBrainType)type;
    xASSERT_FMT_L(1461, index < instanceCount[ type ] && index >= 0, "There are only %i total instances for type \"%s\" and you are trying to get %i", instanceCount[type], GetBrainName(brainType), index);
    return (zNPCInstance*)((U8*)instanceList[type] + index * g_creationData[type].instanceSize);
}

zNPCBaseIN2* zNPCMgr::GetData(en_npctyp type, S32 index)
{
    eBrainType brainType = (eBrainType)type;
    xASSERT_FMT_L(1470, index < poolCount[ type ] && index >= 0, "There are only %i total data copies for type \"%s\" and you are trying to get %i", poolCount[type], GetBrainName(brainType), index);
    return (zNPCBaseIN2*)((U8*)npcPool[type] + index * g_creationData[type].dataSize);
}

xBase* zNPCMgr::CreateDynNPC(const xEntAsset* ent_asset, const xDynAsset* dyn_asset, S32 siz_dynass)
{
    PreCreate();

    xASSERT_L(1493, ent_asset);

    xASSERT_FMT_L(1496, ent_asset->modelInfoID, "'0x%08X' not assigned a model", ent_asset->id);

    U32 size, aid_minf = xStrHashCat(ent_asset->modelInfoID, ".MINF");
    void* thing = xSTFindAsset(aid_minf, &size);
    const xModelAssetInfo* modelInfoAsset = (const xModelAssetInfo*)thing;

    xASSERT_FMT_L(1515, modelInfoAsset, "'0x%08X' missing model (MINF: 0x%08X)", ent_asset->id, aid_minf);

    xEntAsset* hackiness = (xEntAsset*)ent_asset;
    hackiness->modelInfoID = aid_minf;

    en_npctyp nt = (en_npctyp)GetBrainType(modelInfoAsset->BrainID, dyn_asset->id);

    S32 prevCount = instanceCount[nt];
    instanceCount[nt]++;
    zNPCInstance* npc = GetInstance(nt, prevCount);
    g_creationData[nt].createInstance(npc, modelInfoAsset, nt, (zNPCAssetIN2*)dyn_asset, siz_dynass);

    PostCreate(npc);
    return npc;
}

S32 zNPCMgr::FindFreeData(zNPCBaseIN2** array, en_npctyp type, const xVec3& pos)
{
    S32 count = 0;
    for (S32 i = 0; i < poolCount[type]; i++) {
        zNPCBaseIN2* data = GetData(type, i);
        zNPCInstance* inst = data->get_instance();
        if (inst->ShouldHaveData()) {
            xASSERT_FMT_L(1549, (inst->get_surrender_dist2()) > (inst->get_update_dist2()), "The surrender distance must be greater than the update distance to prevent situations where NPCs are fighting over a pool instance");
            F32 dist2 = pos.Distance2(inst->get_last_pos());
            if (inst->get_surrender_dist2() < dist2) {
                array[count] = data;
                count++;
            }
        } else {
            array[count] = data;
            count++;
        }
    }
    return count;
}

void zNPCMgr::CalculateUsefulInfo(xScene*, F32)
{
    gNPCMgrGroupTarget.valid = false;

    if (CURPLAYERS.size() == 2) {
        xVec3 pos0 = *xEntGetPos(CURPLAYERS[0]);
        xVec3 pos1 = *xEntGetPos(CURPLAYERS[1]);
        F32 dist2 = pos0.Distance2(pos1);
        if (dist2 <= xsqr(5.5f)) {
            gNPCMgrGroupTarget.distance2 = dist2;
            gNPCMgrGroupTarget.valid = true;

            gNPCMgrGroupTarget.center.Average(pos0, pos1);
        }
    }
}

bool zNPCMgr::GetFreePoolData(zNPCInstance* inst, S32 freeIndex)
{
    sNPCMgrSortCamPosition = globals.cam->mat.pos;
    const xVec3& centerPos = globals.cam->mat.pos;

    S32 freeCount = -1;
    zNPCBaseIN2** freeArray = NULL;
    for (S32 i = 0; i < instanceCount[inst->get_type()]; i++) {
        F32 update_dist = inst->get_update_dist2();
        F32 dist = centerPos.Distance2(inst->get_last_pos());
        if (inst->ShouldHaveData() && dist < update_dist) {
            if (!inst->get_data()) {
                if (!freeArray) {
                    freeArray = pushTempArray<zNPCBaseIN2*>(instanceCount[inst->get_type()]);
                    freeCount = FindFreeData(freeArray, (en_npctyp)inst->get_type(), centerPos);

                    xASSERT_DESIGN_L(1616, freeCount != 0, "There are no available NPCs. Consider increasing the pool size for type %i or explicity disable some npcs", inst->get_type());

                    qsort(freeArray, freeCount, sizeof(zNPCBaseIN2*), dataFurthestFirstSort);
                }

                if (freeIndex < freeCount) {
                    inst->set_data(freeArray[freeIndex]);

                    if (inst->ShouldHaveData() && inst->get_flags().activated) {
                        inst->get_data()->activate();
                    } else {
                        inst->get_data()->deactivate();
                    }
                } else {
                    xASSERT_DESIGN_L(1637, false, "There are no available NPCs. Consider increasing the pool size for type %i or explicity disable some npcs", inst->get_type());
                    if (freeArray) {
                        xMEMPOPTEMP(freeArray);
                    }
                    return false;
                }
            }

            zNPCBaseIN2* data = inst->get_data();
        }
    }

    if (freeArray) {
        xMEMPOPTEMP(freeArray);
    }
    return true;
}

void zNPCMgr::SceneTimestep(xScene* xscn, F32 dt)
{
    zNPCPerception::ResetCompleteUpdateCount();

    zNPCOneLinerSystemPreUpdate(dt);

    S32 playerSize = CURPLAYERS.size();
    for (S32 i = 0; i < playerSize; i++) {
        CURPLAYERS[i]->NPCAttackerReset();
    }

    zNPCMgr_SurroundedReset();

    CalculateUsefulInfo(xscn, dt);

    zNPCIncidentalUpdate(dt);

    for (en_npctyp type = NPC_TYPE_UNKNOWN; type < NPC_TYPE_COUNT; ((S32&)type)++) {
        for (S32 i = 0; i < instanceCount[type]; i++) {
            zNPCInstance* npcinst = GetInstance(type, i);
            zNPCBaseIN2* data = npcinst->get_data();
            if (data && npcinst->get_flags().activated && npcinst->ShouldHaveData()) {
                data->preupdate(dt);
            }
        }
    }

    sNPCMgrSortCamPosition = globals.cam->mat.pos;
    const xVec3& centerPos = globals.cam->mat.pos;

    bool NPCInUpdateRange = false;

    for (en_npctyp type = NPC_TYPE_UNKNOWN; type < NPC_TYPE_COUNT; ((S32&)type)++) {
        S32 freeIndex = 0;
        S32 freeCount = -1;
        zNPCBaseIN2** freeArray = NULL;
        for (S32 i = 0; i < instanceCount[type]; i++) {
            zNPCInstance* inst = GetInstance(type, i);

            F32 update_dist = inst->get_update_dist2();
            F32 dist = centerPos.Distance2(inst->get_last_pos());

            if (inst->ShouldHaveData() && dist < update_dist) {
                if (!inst->get_data()) {
                    if (!freeArray) {
                        freeArray = pushTempArray<zNPCBaseIN2*>(instanceCount[type]);
                        freeCount = FindFreeData(freeArray, type, centerPos);

                        xASSERT_DESIGN_L(1728, freeCount != 0, "There are no available NPCs. Consider increasing the pool size for type %i", type);

                        qsort(freeArray, freeCount, sizeof(zNPCBaseIN2*), dataFurthestFirstSort);
                    }

                    if (freeIndex < freeCount) {
                        inst->set_data(freeArray[freeIndex]);

                        if (inst->ShouldHaveData() && inst->get_flags().activated) {
                            inst->get_data()->activate();
                        } else {
                            inst->get_data()->deactivate();
                        }

                        freeIndex++;
                    } else {
                        xASSERT_DESIGN_L(1750, false, "There are no available NPCs. Consider increasing the pool size for type %i", type);
                    }
                }
            }
        }
        if (freeArray) {
            xMEMPOPTEMP(freeArray);
        }
    }

    if (gNotSentPoolCreatedEvent) {
        gNotSentPoolCreatedEvent = false;

        zEntEventAll(NULL, 0, eEventNPCPoolCreated);
    }

    for (en_npctyp type = NPC_TYPE_UNKNOWN; type < NPC_TYPE_COUNT; ((S32&)type)++) {
        for (S32 i = 0; i < instanceCount[type]; i++) {
            zNPCInstance* inst = GetInstance(type, i);

            F32 update_dist = inst->get_update_dist2();
            F32 dist = centerPos.Distance2(inst->get_last_pos());

            if (inst->ShouldHaveData() && dist < update_dist) {
                zNPCBaseIN2* data = inst->get_data();
                if (data && inst->ShouldHaveData() && inst->get_flags().activated) {
                    data->timestep(xscn, dt);
                    if (globals.cam->mat.pos.Distance2(inst->get_last_pos()) > inst->get_update_dist2()) {
                        data->PastUpdateDistCleanup();
                    } else {
                        NPCInUpdateRange = true;
                    }
                }
            }
        }
    }

    if (NPCInUpdateRange) {
        npcOutOfRangeTimer = 0.0f;
    } else {
        npcOutOfRangeTimer += dt;
        if (npcOutOfRangeTimer > ONE_LINER_NO_ENEMIES_TIME) {
            zOneLinerSystemPlay(NULL, (zOneLinerTypes)0x1B);
            npcOutOfRangeTimer -= ONE_LINER_NO_ENEMIES_TIME;
        }
    }

    zNPCMgr_SurroundedUpdate(dt);

    zNPCOneLinerSystemPostUpdate(dt);
}

// UNUSED: needed to match (code from RotU GC)
void zNPCMgr::NPCProjectileCollisionOnAll()
{
    for (en_npctyp type = NPC_TYPE_UNKNOWN; type < NPC_TYPE_COUNT; ((S32&)type)++) {
        for (S32 i = 0; i < instanceCount[type]; i++) {
            zNPCInstance* npcinst = GetInstance(type, i);
            zNPCBaseIN2* data = npcinst->get_data();
            if (data && npcinst->get_flags().activated && npcinst->ShouldHaveData()) {
                data->ProjectileCollisionOn();
            }
        }
    }
}

// UNUSED: needed to match (code from RotU GC)
void zNPCMgr::NPCProjectileCollisionOffAll()
{
    for (en_npctyp type = NPC_TYPE_UNKNOWN; type < NPC_TYPE_COUNT; ((S32&)type)++) {
        for (S32 i = 0; i < instanceCount[type]; i++) {
            zNPCInstance* npcinst = GetInstance(type, i);
            zNPCBaseIN2* data = npcinst->get_data();
            if (data && npcinst->get_flags().activated && npcinst->ShouldHaveData()) {
                data->ProjectileCollisionOff();
            }
        }
    }
}

void zNPCMgr_SurroundedReset()
{
    gSurroundedByTotal = 0;
}

// UNUSED: needed to match (code from RotU GC)
void zNPCMgr_SurroundedAdd(zNPCCommon* npc, xVec3* pos)
{
    xASSERT(gSurroundedByTotal < k_MAX_SURROUNDED_BY);

    gSurroundedBy[gSurroundedByTotal].npc = npc;
    gSurroundedBy[gSurroundedByTotal].moveToPos = *pos;
    gSurroundedByTotal++;

    npc->surroundedValid = false;
}

void zNPCMgr_SurroundedUpdate(F32)
{
    for (S32 a = 0; a < gSurroundedByTotal; a++) {
        zSurroundedBy* npcA = &gSurroundedBy[a];
        for (S32 b = 0; b < gSurroundedByTotal; b++) {
            if (a != b) {
                zSurroundedBy* npcB = &gSurroundedBy[b];

                xVec3 vec;
                vec.Sub(npcB->moveToPos, npcA->moveToPos);
                F32 dist2 = vec.length2();

                if (dist2 <= xsqr(4.0f)) {
                    F32 dist, distHalf = 0.5f;
                    if (dist2 > 0.0f) {
                        dist = vec.normalize();
                        distHalf = 0.5f * dist;
                    } else {
                        vec.assign(1.0f, 0.0f, 0.0f);
                    }

                    xVec3 midPoint = npcA->moveToPos;

                    (midPoint.x += vec.x * distHalf, midPoint.y += vec.y * distHalf, midPoint.z += vec.z * distHalf);
                    npcA->moveToPos = midPoint;
                    (npcA->moveToPos.x -= vec.x * 2.0f, npcA->moveToPos.y -= vec.y * 2.0f, npcA->moveToPos.z -= vec.z * 2.0f);
                    npcB->moveToPos = midPoint;
                    (npcB->moveToPos.x += vec.x * 2.0f, npcB->moveToPos.y += vec.y * 2.0f, npcB->moveToPos.z += vec.z * 2.0f);
                }
            }
        }
    }

    for (S32 i = 0; i < gSurroundedByTotal; i++) {
        gSurroundedBy[i].npc->surroundedMoveTo = gSurroundedBy[i].moveToPos;
        gSurroundedBy[i].npc->surroundedValid = true;
    }
}

void zNPCIncidentalReset()
{
    for (S32 i = 0; i < k_MAX_INCIDENTALS; i++) {
        gNPCIncidental[i].state = ezINCIDENTALSTATE_Waiting;
        gNPCIncidental[i].waitTime = 30.0f * (i + 1);
        gNPCIncidental[i].lastTestedIdx = 0;
    }
}

// UNUSED: needed to match (code from RotU GC)
void zNPCIncidentalAddPossibleFromType(en_npctyp npcType, zNPCCommon** possibleActor, S32* totalPossible)
{
    S32 instanceCount = zNPCMgrSelf()->GetInstanceCount(npcType);
    for (S32 idx = 0; idx < instanceCount; idx++) {
        zNPCInstance* inst = zNPCMgrSelf()->GetInstance(npcType, idx);
        zNPCCommon* data = (zNPCCommon*)inst->get_data();
        if (data && inst->ShouldHaveData() && inst->get_flags().activated) {
            zCombat* combat = data->get_combat();
            if (combat && combat->currentHitPoints >= combat->maximumHitPoints / 2 && data->CanBeInterruptedForIncidental()) {
                xASSERT((*totalPossible) < k_POSSIBLE_ACTOR_MAX);
                possibleActor[(*totalPossible)++] = data;
            }
        }
    }
}

void zNPCIncidentalUpdate(F32 dt)
{
    zNPCMgrIncidental* incidental = gNPCIncidental;
    for (S32 idx = 0; idx < k_MAX_INCIDENTALS; idx++) {
        switch (incidental->state) {
        case ezINCIDENTALSTATE_Waiting:
            incidental->waitTime -= dt;
            if (incidental->waitTime <= 0.0f) {
                incidental->state = ezINCIDENTALSTATE_Testing;
            }
            break;
        case ezINCIDENTALSTATE_Testing:
        {
            S32 totalPossible = 0;

            if (totalPossible <= 1) {
                incidental->state = ezINCIDENTALSTATE_Completed;
            }
            break;
        }
        case ezINCIDENTALSTATE_InProgress:
            break;
        case ezINCIDENTALSTATE_Completed:
            incidental->waitTime = xrand_RandomFloatRange(30.0f, 60.0f);
            incidental->state = ezINCIDENTALSTATE_Waiting;
            break;
        default:
            xASSERT_L(2188, !"Unknown incidental state");
        }

        incidental++;
    }
}

S32 zNPCMgr_OrdComp_npcid(void* vkey, void* vitem)
{
    S32 rc = 0;
    zNPCInstance* key = (zNPCInstance*)vkey;
    zNPCInstance* item = (zNPCInstance*)vitem;

    if (key->id < item->id) rc = -1;
    else if (key->id > item->id) rc = 1;
    else rc = 0;

    return rc;
}
