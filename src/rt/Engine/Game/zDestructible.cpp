#include "xCommon.h"
#include "zDestructible.h"

#include "xBound.h"
#include "xCollide.h"
#include "xEvent.h"
#include "xFont.h"
#include "xGlobals.h"
#include "xModel.h"
#include "xModelPipe.h"
#include "xQuickCull.h"
#include "xRand.h"
#include "xRumbleEmitter.h"
#include "xScene.h"
#include "xSndMgr.h"
#include "xSoundFX.h"
#include "xString.h"
#include "xstransvc.h"
#include "zAutoTweak.h"
#include "zBase.h"
#include "zCombo.h"
#include "zEntSimpleObj.h"
#include "zEvent.h"
#include "zGrid.h"
#include "zHashes.h"
#include "zHitParameters.h"
#include "zPad.h"
#include "zParEmitter.h"
#include "zPickup.h"
#include "zPlatform.h"
#include "zPlayer.h"
#include "zScene.h"

#include "decomp.h"

#include <cmath>
#include <string.h>

namespace
{

F32 DEG_TO_RAD = 3.142857f / 180.0f;
F32 LAUNCH_ANGLE = 70.0f;
F32 LAUNCH_VEL = 10.0f;
F32 DAMAGE_RADIUS = 1.0f;
F32 MAX_TIME_NO_COLLISIONS = 0.5f;
F32 HIT_TO_DESTROY_TIME = 0.5f;
F32 Y_VELOCITY = 40.0f;
F32 RESPAWN_THRESHOLD = EPSILON;

void UpdateModelBound(xEnt* ent, xModelInstance* model, bool gridUpdate)
{
    xBoxForModelLocal(ent->bound.box.box, model, true);
    ent->bound.mat = (xMat4x3*)model->Mat;
    xQuickCullForBound(&ent->bound.qcd, &ent->bound);
    xBoundUpdate(&ent->bound);
    if (gridUpdate) {
        zGridUpdateEnt(ent);
    }
}

void LoadModel(xEnt* ent, zDestructible* dest, bool gridUpdate)
{
    U32 modelID = dest->base_model->modelID;
    RpAtomic* imodel = (RpAtomic*)xSTFindAsset(modelID);
    if (imodel) {
        RwV3d temp_pos = ent->model->Mat->pos;
        if (ent->model) {
            ent->model = NULL;
        }
        ent->model = xEntLoadModel(NULL, imodel, dest->base_model);
        if (ent->model) {
            ent->model->Mat->pos = temp_pos;
            xASSERT_L(80, ent->model);
            ent->model->Flags &= (U16)~ModelInstance_NoRender;
            ent->model->modelID = modelID;
            if (gridUpdate)
                UpdateModelBound(ent, ent->collModel ? ent->collModel : ent->model, true);
        }
    }
}

void SwapModelThroughState(xEnt* ent, zDestructibleState* state, zDestructible* dest)
{
    if (ent->model->modelID != state->model->modelID) {
        state->model->Scale = ent->model->Scale;
        state->model->BoneIndex = ent->model->BoneIndex;
        state->model->BoneCount = ent->model->BoneCount;
        state->model->Anim = ent->model->Anim;
        state->model->animBound = ent->model->animBound;
        state->model->anim_coll = ent->model->anim_coll;
        *state->model->Mat = *ent->model->Mat;
        state->model->Flags &= (U16)~ModelInstance_NoRender;
        if ((state->model->Pipe.Flags & eLIGHT_MASK) == ePIPELIGHT_PRELIGHTONLY) {
            state->model->LightKit = NULL;
        } else {
            xModelInstance* curr;
            for (curr = ent->model; curr; curr = curr->Next) {
                if ((curr->Pipe.Flags & eLIGHT_MASK) != ePIPELIGHT_PRELIGHTONLY) {
                    state->model->LightKit = curr->LightKit;
                    break;
                }
            }
            xASSERT_FMT_L(116, curr, "I'm sorry, but a destructible is going from something with no light kits to something with a light kit. This is not supported. Entity \"%s\" will appear incorrectly.", xSceneID2Name(xglobals->sceneCur, ent->id));
        }
        state->model->Surf = ent->model->Surf;
        *ent->model = *state->model;
        xASSERT_FMT_L(122, ent->model->modelID, "Model ID should be valid, not zero");
        if (ent->collModel) {
            if (state->model->Data == dest->base_model->Data && dest->base_collision) {
                *ent->collModel = *dest->base_collision;
            } else {
                *ent->collModel = *state->model;
            }
        }
        UpdateModelBound(ent, ent->collModel ? ent->collModel : ent->model, false);
    }
}

F32 DOBJ_STD_BOUND_VAR = 0.5f;

void zDestructible_Launch(xEnt* ent, xVec3& direction)
{
    xVec3 vec;
    ent->pflags |= k_XENT_HAS_VELOCITY;
    ent->pflags |= k_XENT_HAS_GRAVITY;
    ent->frame->vel.x = direction.x;
    ent->frame->vel.y = 0.0f;
    ent->frame->vel.z = direction.z;

    vec = ent->frame->vel;
    xVec3 y_axis;
    y_axis.x = 0.0f;
    y_axis.y = 1.0f;
    y_axis.z = 0.0f;
    xMat3x3 rot;
    xVec3Rotate(&rot, &vec, &y_axis, LAUNCH_ANGLE * DEG_TO_RAD);
    xMat3x3RMulVec(&vec, &rot, &vec);
    xVec3Normalize(&vec, &vec);
    ent->frame->vel = vec;
    ent->frame->vel *= LAUNCH_VEL;
}

void DOBJ_alwaysUseSphere(xEnt* ent, xVec3*)
{
    xEnt* dobj = ent;
    xVec3 bndcent = { 0.0f, 0.0f, 0.0f };

    xVec3Copy(&bndcent, xEntGetPos(dobj));
    dobj->bound.type = k_XBOUNDTYPE_SPHERE;
    xVec3Copy(&dobj->bound.sph.center, &bndcent);
    dobj->bound.sph.center.y += DOBJ_STD_BOUND_VAR;
    dobj->bound.sph.r = DOBJ_STD_BOUND_VAR;
    if (dobj->bound.type) {
        xQuickCullForBound(&dobj->bound.qcd, &dobj->bound);
    }
    xBoundUpdate(&dobj->bound);
    zGridUpdateEnt(ent);
}

void zDestructible_SendEvent(xEnt* ent, xBase* dest)
{
    if (dest) {
        S32 hit_sourcetype = zHS_GENERAL;
        for (const zHitSourceMapEntry* damage_type_map = zHitSourceMap; damage_type_map->name;) {
            hit_sourcetype = damage_type_map->sourcetype;
            break;
        }

        F32 params[6] = { 0.0f, hit_sourcetype, 1.0f, ent->frame->vel.x, ent->frame->vel.y, ent->frame->vel.z };
        zEntEvent(ent, dest, eEventHit, params);
    }
}

void zDestructible_AffectAll(xEnt* ent, zDestructible* dest, xScene* sc, F32 dt)
{
    if (!(dest->behaviour & 0x8)) {
        for (S32 i = 0; i < CURPLAYERS.size(); i++) {
            xVec3 dist;
            dist.Sub(ent->frame->mat.pos, CURPLAYERS[i]->frame->mat.pos);
            if (xsqr(dist.x) + xsqr(dist.y) + xsqr(dist.z) < xsqr(DAMAGE_RADIUS)) {
                zDestructible_SendEvent(ent, CURPLAYERS[i]);
            }
        }
    }

    xEntBoundUpdateCallback bak_bupdate = ent->bupdate;
    ent->bupdate = DOBJ_alwaysUseSphere;
    xEntCollis ent_collis_rec = { 0 };
    memset(&ent_collis_rec, 0, sizeof(xEntCollis));
    ent_collis_rec.post = NULL;
    ent_collis_rec.pen = 0;
    ent_collis_rec.depenq = NULL;
    ent_collis_rec.chk = k_XENT_COLLTYPE_STAT | k_XENT_COLLTYPE_DYN | k_XENT_COLLTYPE_NPC | k_XENT_COLLTYPE_PC | k_XENT_COLLTYPE_ENV;
    ent->collis = &ent_collis_rec;

    DOBJ_STD_BOUND_VAR = 0.5f;
    xEntCollide(ent, sc, dt);

    if (ent->collis->env_sidx != ent->collis->env_eidx || ent->collis->npc_sidx != ent->collis->npc_eidx ||
        ent->collis->dyn_sidx != ent->collis->dyn_eidx) {
        dest->hit_to_destroy_timer = 0.0f;
        dest->launch_flag = 0;
        zDestructibleAsset_EventCB(ent, dest->root_ent, dest, eEventDestroy, NULL, NULL, 0);

        memset(&ent_collis_rec, 0, sizeof(xEntCollis));
        ent_collis_rec.post = NULL;
        ent_collis_rec.chk = k_XENT_COLLTYPE_DYN | k_XENT_COLLTYPE_NPC;
        ent_collis_rec.pen = 0;
        ent_collis_rec.depenq = NULL;
        ent->collis = &ent_collis_rec;

        DOBJ_STD_BOUND_VAR = DAMAGE_RADIUS;
        xEntCollide(ent, sc, dt);

        if (ent->collis->dyn_sidx != ent->collis->dyn_eidx) {
            for (S32 i = ent->collis->dyn_sidx; i < ent->collis->dyn_eidx; i++)
                zDestructible_SendEvent(ent, (xBase*)ent->collis->colls[i].optr);
        }
        if (ent->collis->npc_sidx != ent->collis->npc_eidx) {
            for (S32 i = ent->collis->npc_sidx; i < ent->collis->npc_eidx; i++)
                zDestructible_SendEvent(ent, (xBase*)ent->collis->colls[i].optr);
        }
    }

    if (dest->hit_to_destroy_timer > MAX_TIME_NO_COLLISIONS) {
        dest->hit_to_destroy_timer = 0.0f;
        dest->launch_flag = 0;
        zDestructibleAsset_EventCB(ent, dest->root_ent, dest, eEventDestroy, NULL, NULL, 0);
    }

    ent->bupdate = bak_bupdate;
    ent->collis = NULL;
}

U32 BurnSinRateCallback(F32 time)
{
    return 500.0f * isin(-M_PI * ((6.0f - time) / 6.0f) + M_PI);
}

} // namespace

void zDestructibleAsset_Reset(zDestructible*& dest, xEnt* ent)
{
    if (!dest) {
        return;
    }

    if (!dest->asset) {
        return;
    }

    if (dest->dstates[dest->curstateidx].model && dest->dstates[dest->curstateidx].model->LightKit) {
        xASSERT_L(325, ent && ent->model);
        ent->model->LightKit = dest->dstates[dest->curstateidx].model->LightKit;
        UpdateModelBound(ent, ent->collModel ? ent->collModel : ent->model, true);
    }

    dest->cur_hit_pts = 0;
    dest->curstateidx = 0;
    dest->hit_pts = dest->asset->hit_points;
    dest->nstates = dest->asset->nstates;
    dest->hit_filter = dest->asset->hit_filter;
    dest->hit_filter_excluded = dest->asset->hit_filter_excluded;
    dest->healthPoints = dest->asset->healthPoints;
    dest->expPoints = dest->asset->expPoints;
    dest->healthChance = dest->asset->healthChance / 100.0f;
    dest->expChance = dest->asset->expChance / 100.0f;
    dest->launch_flag = dest->asset->launch_flag;
    dest->behaviour = dest->asset->behaviour;
    dest->respawn_time = dest->asset->respawn;
    dest->timer = 0.0f;
    dest->destroy_notify = NULL;
    dest->notify_context = NULL;
    dest->flags = dest->asset->flags;
    dest->sg_handle_idle = xSndMgrGetSoundGroup(dest->asset->soundgroupidleID);

    dest->hit_to_destroy_timer = 0.0f;
    dest->root_ent = NULL;
    dest->has_animation = false;
    dest->active = true;
    dest->base_modelID = ent->model->modelID;

#if DEBUG
    static U32 check_ent_id = HASH_spotlight_hanging_ni01;
    if (ent->id == check_ent_id) {
        S32 asdf = 1234;
    }
#endif

    xASSERT_L(366, dest->dstates[0].model);
    if (dest->dstates[0].model) {
        ent->model->FadeEnd = dest->dstates[0].model->FadeEnd;
        ent->model->FadeStart = dest->dstates[0].model->FadeStart;
    }

    xDestructibleAssetState* d_states = (xDestructibleAssetState*)&dest->asset->states;
    for (U32 i = 0; i < dest->asset->nstates; i++) {
        xASSERT_FMT_L(378, d_states->modelID, "Must have a model for state %i for destructable asset 0x%X tied to entity 0x%x",
                      i, dest->asset->id, ent->asset->id);
        RpAtomic* imodel = (RpAtomic*)xSTFindAsset(d_states->modelID);
        if (imodel) {
            xASSERT_L(383, dest->dstates[i].model);
            *dest->dstates[i].model->Mat = *ent->model->Mat;
            dest->dstates[i].model->Surf = ent->model->Surf;
            dest->dstates[i].model->Flags &= (U16)~ModelInstance_NoRender;
            dest->dstates[i].model->modelID = d_states->modelID;
        }

        if (d_states->shrapnelID)
            dest->dstates[i].shrapnel = (zShrapnelAsset*)xSTFindAsset(d_states->shrapnelID);
        else
            dest->dstates[i].shrapnel = NULL;
        if (d_states->shrapnelhitID)
            dest->dstates[i].shrapnelhit = (zShrapnelAsset*)xSTFindAsset(d_states->shrapnelhitID);
        else
            dest->dstates[i].shrapnelhit = NULL;

        dest->dstates[i].percent = d_states->percent;

        U32 fx_count = 0;
        if (d_states->fx_flags & 0x1)
            fx_count++;
        if (d_states->fx_flags & 0x2)
            fx_count++;
        if (d_states->fx_flags & 0x4)
            fx_count++;
        if (d_states->fx_flags & 0x8) {
            fx_count++;
        }

        xASSERT_L(417, !dest->dstates[i].fxList.nfx || dest->dstates[i].fxList.nfx == fx_count);

        if (dest->dstates[i].fxList.nfx) {
            for (U32 j = 0; j < dest->dstates[i].fxList.nfx; j++) {
                zDestructibleStateFXParams* fx_Param = &dest->dstates[i].fxList.fxParams[j];
                fx_Param->timer = 0.0f;
                fx_Param->flags = 0;
                fx_Param->flags |= 0x1;
                fx_Param->flags |= 0x2;
                fx_Param->fn = BurnSinRateCallback;
                fx_Param->emitter = zParEmitterFind("PAREMIT_FIRESMOKE");
            }
        }

        xDestructibleAssetAttachedAnimList* ds_state_anim_list = (xDestructibleAssetAttachedAnimList*)&d_states->animlist;
        if (ds_state_anim_list && ds_state_anim_list->nanimations) {
            U32* animListIDs = (U32*)&ds_state_anim_list->animationIDs;
            xASSERT_L(446, dest->dstates[i].animList->nanimations == ds_state_anim_list->nanimations);
            for (U32 j = 0; j < ds_state_anim_list->nanimations; j++) {
                xASSERT_L(449, animListIDs[j] || ( !animListIDs[j] && dest->dstates[i].animList->animData[j] ));
                dest->dstates[i].animList->animData[j] = xSTFindAsset(animListIDs[j]);
                xASSERT_FMT_L(451, (dest->dstates[i].animList->animData[j]), "animation %08X can't be found ", animListIDs[j]);
            }
        }

        dest->dstates[i].sg_handle_idle = xSndMgrGetSoundGroup(d_states->soundgroupidleID);
        dest->dstates[i].sh_handle_idle = XSNDMGR_INVALID_SND_HANDLE;

        dest->dstates[i].sg_handle_hit = xSndMgrGetSoundGroup(d_states->soundgrouphitID);
        dest->dstates[i].sh_handle_hit = XSNDMGR_INVALID_SND_HANDLE;
        dest->dstates[i].sg_handle_hit_switch = xSndMgrGetSoundGroup(d_states->soundgrouphitIDswitch);
        dest->dstates[i].sh_handle_hit_switch = XSNDMGR_INVALID_SND_HANDLE;

        dest->dstates[i].sg_fx_id = d_states->soundgroupfxID;
        dest->dstates[i].sg_fx_id_switch = d_states->soundgroupfxIDswitch;

        if (d_states->rumbleIDhit)
            dest->dstates[i].rumbleHit = (xRumble::sphericalEmitter*)zSceneFindObject(d_states->rumbleIDhit);
        if (d_states->rumbleIDswitch) {
            dest->dstates[i].rumbleSwitch = (xRumble::sphericalEmitter*)zSceneFindObject(d_states->rumbleIDswitch);
        }

        xDestructibleAssetNextState(d_states, ds_state_anim_list);
    }
}

void zDestructibleAsset_ReReset(zDestructible*& dest, xEnt*)
{
    xASSERT_L(491, dest && dest->asset);
    xDestructibleAssetState* d_states = (xDestructibleAssetState*)&dest->asset->states;

    for (U32 i = 0; i < dest->asset->nstates; i++) {
        xDestructibleAssetAttachedAnimList* ds_state_anim_list = (xDestructibleAssetAttachedAnimList*)&d_states->animlist;
        if (d_states->rumbleIDhit)
            dest->dstates[i].rumbleHit = (xRumble::sphericalEmitter*)zSceneFindObject(d_states->rumbleIDhit);
        if (d_states->rumbleIDswitch) {
            dest->dstates[i].rumbleSwitch = (xRumble::sphericalEmitter*)zSceneFindObject(d_states->rumbleIDswitch);
        }

        xDestructibleAssetNextState(d_states, ds_state_anim_list);
    }
}

void zDestructibleAsset_Init(U32 assetID, zDestructible*& dest, xEnt* ent, U32)
{
    xASSERT_L(517, assetID);
    if (!assetID)
        return;

#if DEBUG || RELEASE
    add_tweaks_destructible("Destructible");
#endif

    dest = (zDestructible*)xMEMALLOC_L(sizeof(zDestructible), 0, eMemMgrTag_Destructible, 0, 524);
    dest->asset = (xDestructibleAsset*)xSTFindAsset(assetID);
    xASSERT_L(526, dest->asset);
    xDestructibleAssetState* d_states = (xDestructibleAssetState*)&dest->asset->states;
    xASSERT_L(528, d_states);

    dest->dstates = (zDestructibleState*)xMEMALLOC_L(dest->asset->nstates * sizeof(zDestructibleState), 0, eMemMgrTag_Destructible, 0, 530);

    dest->baseChildrenCount = xModelGetNumAtomics(*ent->model->Data) - 1;

    U32 i;
    if (dest->baseChildrenCount > 0) {
        dest->baseChildrenList = (xModelInstance**)xMEMALLOC_L(dest->baseChildrenCount * sizeof(xModelInstance*), 0, eMemMgrTag_Destructible, 0, 540);
        xModelInstance* baseModel = ent->model;
        for (i = 0; i < dest->baseChildrenCount; i++) {
            dest->baseChildrenList[i] = baseModel->Next;
            baseModel = baseModel->Next;
        }
    }

    for (i = 0; i < dest->asset->nstates; i++) {
        U32 fx_count = 0;
        if (d_states->fx_flags & 0x1)
            fx_count++;
        if (d_states->fx_flags & 0x2)
            fx_count++;
        if (d_states->fx_flags & 0x4)
            fx_count++;
        if (d_states->fx_flags & 0x8) {
            fx_count++;
        }

        if (fx_count) {
            dest->dstates[i].fxList.nfx = fx_count;
            dest->dstates[i].fxList.fxParams = (zDestructibleStateFXParams*)xMEMALLOC_L(fx_count * sizeof(zDestructibleStateFXParams), 0, eMemMgrTag_Destructible, 0, 573);
        } else {
            dest->dstates[i].fxList.nfx = 0;
        }

        xDestructibleAssetAttachedAnimList* ds_state_anim_list = (xDestructibleAssetAttachedAnimList*)&d_states->animlist;
        if (ds_state_anim_list && ds_state_anim_list->nanimations) {
            dest->dstates[i].animList = (zDestructibleStateAttachedAnimList*)xMEMALLOC_L(sizeof(zDestructibleStateAttachedAnimList), 0, eMemMgrTag_Destructible, 0, 585);
            xASSERT_L(586, ds_state_anim_list->nanimations &&"we should have some animations here");
            dest->dstates[i].animList->animData = (void**)xMEMALLOC_L(ds_state_anim_list->nanimations * sizeof(void*), 0, eMemMgrTag_Destructible, 0, 587);
            dest->dstates[i].animList->nanimations = ds_state_anim_list->nanimations;
        }

        U32 modelID = d_states->modelID;
        RpAtomic* imodel = (RpAtomic*)xSTFindAsset(modelID);
        if (!imodel) {
            modelID = xStrHashCat(d_states->modelID, ".dff");
            imodel = (RpAtomic*)xSTFindAsset(modelID);
        }

        xASSERT_L(601, imodel);
        if (imodel) {
            dest->dstates[i].model = xEntLoadModel(NULL, imodel);
            dest->dstates[i].model->modelID = modelID;
            xASSERT_FMT_L(608, modelID, "Model ID should be valid, not zero");
        }

        xDestructibleAssetNextState(d_states, ds_state_anim_list);
    }

    zDestructibleAsset_Reset(dest, ent);
}

void zDestructibleAsset_CopyLODDistances(xEnt* ent, zDestructible* destructible)
{
#if DEBUG
    static U32 check_ent_id = HASH_spotlight_hanging_ni01;
    if (ent->id == check_ent_id) {
        S32 asdf = 1234;
    }
#endif

    for (U32 state = 0; state < destructible->asset->nstates; state++) {
        xModelInstance* model = destructible->dstates[state].model;
        model->FadeEnd = ent->model->FadeEnd;
        model->FadeStart = ent->model->FadeStart;
    }
}

static zEntAnimData* zDestructible_GetOwnerAnimData(xEnt* ent, S32 ownerID)
{
    switch (ownerID) {
    case 0: return (zEntSimpleObj*)ent;
    case 1: return (zPlatform*)ent;
    default: xASSERT_L(645, 0); return NULL;
    }
}

static void zDestructible_SetAnimation(xEnt* ent, zDestructible* dest, zDestructibleState* state, S32 idx)
{
    zEntAnimData* ent_animdata = zDestructible_GetOwnerAnimData(ent, dest->owner);
    if (state->animList)
        ent_animdata->SetAnim(state->animList->animData[idx]);
    else
        ent_animdata->ClearAnim();

    ent_animdata->ClearTime();
}

static void zDestructible_SwapAnimations(xEnt* ent, zDestructible* dest)
{
    xASSERT_L(662, dest->dstates[dest->curstateidx].model);
    zDestructibleState* state = &dest->dstates[dest->curstateidx];
    xASSERT_L(664, state);

    zDestructible_SetAnimation(ent, dest, state, 0);
}

static void zDestructible_Swap(xEnt* ent, zDestructible* dest, xVec3& initial_velocity, S32 pad_port, bool state_change)
{
    xASSERT_L(672, dest->dstates[dest->curstateidx].model);
    zDestructibleState* state = &dest->dstates[dest->curstateidx];
    xASSERT_L(674, state);
    SwapModelThroughState(ent, state, dest);
    if (dest->has_animation) {
        zDestructible_SwapAnimations(ent, dest);
    }

    if (state->rumbleHit && state->rumbleHit->pAsset) {
        state->rumbleHit->pAsset->position = ent->frame->mat.pos;
        zEntEvent(state->rumbleHit, eEventStartRumbleEffect, (S8)pad_port);
    }

    if (!state_change || !state->shrapnel) {
        if (state->shrapnelhit && state->shrapnelhit->initCB)
            state->shrapnelhit->initCB(state->shrapnelhit, state->model, NULL, &initial_velocity, NULL);
    }
}

static void zDestructible_StopSwitchStatesSounds(xEnt* ent, zDestructible* dest); // UNUSED

static void zDestructible_StartSwitchStatesSounds(xEnt* ent, zDestructible* dest)
{
    xASSERT_L(717, ent && dest && dest->dstates);

    if (dest->dstates[dest->curstateidx].sh_handle_hit_switch == XSNDMGR_INVALID_SND_HANDLE)
        dest->dstates[dest->curstateidx].sh_handle_hit_switch = xSndMgrPlay(dest->dstates[dest->curstateidx].sg_handle_hit_switch, xSnd_FOLLOW, &ent->frame->mat.pos, NULL, ent);
    if (dest->dstates[dest->curstateidx].sg_fx_id_switch) {
        xSoundFX* soundfxswitch = xSoundFXGet(dest->dstates[dest->curstateidx].sg_fx_id_switch);
        xASSERT_FMT_L(725, (soundfxswitch), "Can't find soundfx with assetid %u!", dest->dstates[dest->curstateidx].sg_fx_id_switch);
        xSoundFXEventCB(ent, soundfxswitch, eEventPlay);
    }
}

static void zDestructible_StateChange(xEnt* ent, zDestructible* dest, S32 pad_port)
{
    xASSERT_L(733, dest->dstates[dest->curstateidx].model);
    zDestructibleState* state = &dest->dstates[dest->curstateidx];
    xASSERT_L(735, state);

    zDestructible_StartSwitchStatesSounds(ent, dest);

    if (state->rumbleSwitch && state->rumbleSwitch->pAsset) {
        state->rumbleSwitch->pAsset->position = ent->frame->mat.pos;
        zEntEvent(state->rumbleSwitch, eEventStartRumbleEffect, (S8)pad_port);
    }

    if (state->shrapnel && state->shrapnel->initCB) {
        *state->model->Mat = *ent->model->Mat;
        state->shrapnel->initCB(state->shrapnel, state->model, NULL, NULL, NULL);
    }
}

static void zDestructible_StopSounds(xEnt* ent, zDestructible* dest)
{
    xASSERT_L(755, ent && dest && dest->dstates);

    S32 lastidx = dest->curstateidx - 1;
    if (lastidx >= 0) {
        xSndMgrStop(dest->dstates[lastidx].sh_handle_idle);
        xSndMgrStop(dest->dstates[lastidx].sh_handle_hit);

        if (dest->dstates[lastidx].sg_fx_id) {
            xSoundFX* soundfx = xSoundFXGet(dest->dstates[dest->curstateidx].sg_fx_id);
            xASSERT_FMT_L(766, (soundfx), "Can't find soundfx with assetid %u!", dest->dstates[dest->curstateidx].sg_fx_id);
            xSoundFXEventCB(ent, soundfx, eEventStop);
        }
    }
}

static void zDestructible_StopAllIdleSounds(xEnt* ent, zDestructible* dest)
{
    xASSERT_L(774, ent && dest && dest->dstates);

    if (dest->sh_handle_idle != XSNDMGR_INVALID_SND_HANDLE) {
        xSndMgrStop(dest->sh_handle_idle);
    }

    for (U32 i = 0; i < dest->nstates; i++) {
        if (dest->dstates[i].sh_handle_idle != XSNDMGR_INVALID_SND_HANDLE)
            xSndMgrStop(dest->dstates[i].sh_handle_idle);
    }
}

static void zDestructible_StartSounds(xEnt* ent, zDestructible* dest)
{
    xASSERT_L(790, ent && dest && dest->dstates);
    if (dest->dstates[dest->curstateidx].sh_handle_idle == XSNDMGR_INVALID_SND_HANDLE) {
        dest->dstates[dest->curstateidx].sh_handle_idle = xSndMgrPlay(dest->dstates[dest->curstateidx].sg_handle_idle, xSnd_FOLLOW, &ent->frame->mat.pos, NULL, ent);
    }

    if (dest->dstates[dest->curstateidx].sh_handle_hit == XSNDMGR_INVALID_SND_HANDLE) {
        dest->dstates[dest->curstateidx].sh_handle_hit = xSndMgrPlay(dest->dstates[dest->curstateidx].sg_handle_hit, xSnd_FOLLOW, &ent->frame->mat.pos, NULL, ent);
    }

    if (dest->dstates[dest->curstateidx].sg_fx_id) {
        xSoundFX* soundfx = xSoundFXGet(dest->dstates[dest->curstateidx].sg_fx_id);
        xASSERT_FMT_L(800, (soundfx), "Can't find soundfx with assetid %u!", dest->dstates[dest->curstateidx].sg_fx_id);
        xSoundFXEventCB(ent, soundfx, eEventPlay);
    }
}

// UNUSED: needed to match (speculative code)
static void zDestructible_UpdateFX(xEnt* ent, zDestructible* dest, F32 dt)
{
    xASSERT(ent && dest && dest->dstates);

    zDestructibleStateFXList* fx_List = &dest->dstates[dest->curstateidx].fxList;

    for (U32 i = 0; i < fx_List->nfx; i++) {
        xASSERT(fx_List->fxParams[i].emitter);

        if (fx_List->fxParams[i].flags & 0x1) {
            fx_List->fxParams[i].timer += dt;

            xParEmitterCustomSettings info;
            memset(&info, 0, sizeof(info));
            info.custom_flags = 0x110;
            info.pos = *xEntGetPos(ent);
            info.rate.set(fx_List->fxParams[i].fn(fx_List->fxParams[i].timer));
            xParEmitterEmitCustom(fx_List->fxParams[i].emitter, dt, &info);
        }
    }
}

static void zDestructible_StateProcess(xEnt* ent, zDestructible* dest, U32 damage, U32 idx, const F32* toParam,
                                       xVec3& initial_velocity, S32 pad_port, bool state_change)
{
    xASSERT_L(844, dest);

    if (idx >= dest->nstates) {
        dest->curstateidx--;

        zDestructible_StateChange(ent, dest, pad_port);

        for (xModelInstance* curr = ent->model; curr; curr = curr->Next) {
            if ((curr->Pipe.Flags & eLIGHT_MASK) != ePIPELIGHT_PRELIGHTONLY) {
                dest->dstates[dest->curstateidx].model->LightKit = curr->LightKit;
                break;
            }
        }

        if (dest->launch_flag)
            zDestructibleAsset_EventCB(ent, dest->root_ent, dest, eEventDestructibleLaunch, toParam, NULL, 0);
        else
            zDestructibleAsset_EventCB(ent, dest->root_ent, dest, eEventDestroy, toParam, NULL, 0);
        return;
    }

    dest->cur_hit_pts += damage;
    U32 _percent = 100.0f * dest->cur_hit_pts / dest->hit_pts;

    if (_percent >= dest->dstates[dest->curstateidx].percent) {
        damage = std::ceil(0.01f * (dest->hit_pts * (_percent - dest->dstates[dest->curstateidx].percent)));
        dest->cur_hit_pts -= damage;

        zDestructible_StateProcess(ent, dest, damage, ++dest->curstateidx, toParam, initial_velocity, pad_port, true);
        return;
    }

    zDestructible_StopSounds(ent, dest);
    zDestructible_StartSounds(ent, dest);

    if (state_change) {
        dest->curstateidx--;
        zDestructible_StateChange(ent, dest, pad_port);
        dest->curstateidx++;
    }

    zDestructible_Swap(ent, dest, initial_velocity, pad_port, state_change);
}

static void zDestructible_PlayAnim(xEnt* ent, zDestructible* dest, zDestructibleState* state, S32 idx)
{
    if (dest->has_animation) {
        zDestructible_SetAnimation(ent, dest, state, idx);
    }
}

void zDestructibleAsset_EventCB(xBase* from, xBase* root_base, zDestructible* to, U32 toEvent, const F32* toParam,
                                xBase*, U32)
{
    xEnt* ent = (xEnt*)from;
    xEnt* root_ent = (xEnt*)root_base;
    zDestructible* dest = to;
    xASSERT_L(916, dest);

    zDestructibleState* dstates = dest->dstates;
    xASSERT_L(919, dstates);
    zDestructibleState* cstate = &dstates[dest->curstateidx];
    xASSERT_L(921, cstate);

    switch (toEvent) {
    case eEventSceneBegin:
        dest->sh_handle_idle = xSndMgrPlay(dest->sg_handle_idle, 0, &ent->frame->mat.pos, NULL, ent);
        break;
    case eEventAnimPlayRandom:
    {
        if (!cstate->animList) {
            break;
        }

        xASSERT_L(936, cstate->animList->nanimations);

        S32 low = 1;
        S32 up = cstate->animList->nanimations;
        S32 idx = low + (S32)xrand_RandomInt32() % (up - low + 1);
        xASSERT_L(940, idx > 0 && idx <= (int)cstate->animList->nanimations &&"incorrect index of the animation !");
        zDestructible_PlayAnim(ent, dest, cstate, idx - 1);
        break;
    }
    case eEventAnimPlay:
    case eEventAnimPlayLoop:
    {
        if (!cstate->animList) {
            break;
        }
        S32 idx = (S32)toParam[0];
        xASSERT_L(952, idx > 0 && idx <= (int)cstate->animList->nanimations &&"incorrect index of the animation !");
        zDestructible_PlayAnim(ent, dest, cstate, idx - 1);
        break;
    }
    case eEventDestructibleRespawn:
        dest->timer = RESPAWN_THRESHOLD;
        break;
    case eEventDestructibleLaunch:
    {
        dest->hit_to_destroy_timer = 0.000001f;

        xVec3 dir;
        dir.x = toParam[2];
        dir.y = Y_VELOCITY;
        dir.z = toParam[3];
        zDestructible_Launch(ent, dir);

        zEntEvent(ent, ent, eEventCollisionOn);
        zEntEvent(ent, ent, eEventVisible);
        break;
    }
    case eEventDestroy:
    {
        if (dest->destroy_notify) {
            dest->destroy_notify(dest, dest->notify_context);
        }

        zDestructible_StopSounds(ent, dest);
        zDestructible_StopAllIdleSounds(ent, dest);

        S32 padport = -1;
        if (CURPLAYERS.IsPlayer(dest->root_ent)) {
            zPlayerInput pinput = ((zPlayer*)dest->root_ent)->GetPlayerInput();
            padport = pinput.GetPad()->GetPadPort();

            if (dest->healthPoints) {
                if (xrand_RandomChance(dest->healthChance)) {
                    xVec3 loc = { ent->frame->mat.pos.x, ent->frame->mat.pos.y, ent->frame->mat.pos.z };
                }
            }

            if (dest->expPoints) {
                if (xrand_RandomChance(dest->expChance)) {
                    xVec3 loc = { ent->frame->mat.pos.x, ent->frame->mat.pos.y, ent->frame->mat.pos.z };
                }
            }
        }

        zDestructible_Swap(ent, dest, ent->frame->vel, padport, false);

        if (dest->dstates[dest->curstateidx].percent != 100) {
            xSurface* surf = ent->model->Surf;
            LoadModel(ent, dest, false);
            ent->model->Surf = surf;

            zEntAnimData* ent_animdata = zDestructible_GetOwnerAnimData(ent, dest->owner);
            ent_animdata->ClearAnim();

            zEntEvent(ent, ent, eEventCollisionOff);
            zEntEvent(ent, ent, eEventInvisible);
        } else {
            zDestructible_StartSounds(ent, dest);
        }

        dest->active = false;
        dest->root_ent = NULL;
        zEntEvent(from, from, eEventDestroy);
        dest->timer = RESPAWN_THRESHOLD;

        if (dest->flags & 0x2) {
            zCombo_Add(1.0f, eComboType_NonDecreasing);
        }

        if (dest->dstates[dest->curstateidx].percent != 100) {
            zEntEvent(ent, ent, eEventDisable);
        }
        break;
    }
    case eEventHit:
    case eEventHit_Melee:
    case eEventHit_BubbleBash:
    case eEventHit_BubbleBowl:
    case eEventHit_PatrickSlam:
    case eEventHit_Throw:
    case eEventHit_Cruise:
    case UNUSED_eEventHit_Cartwheel:
    {
        if (!dest->active) {
            xBaseDisable(from);
            break;
        }

        dest->root_ent = root_ent;

        U32 hit_source_flag = 1 << (S32)toParam[1];
        U32 damage = (U32)toParam[0];

        for (S32 i = 0; i < CURPLAYERS.size(); i++) {
        }

        if ((dest->hit_filter & 0x2) || (dest->hit_filter & hit_source_flag)) {
            if (dest->hit_filter_excluded & hit_source_flag) {
                break;
            }

            xVec3 kickback = { toParam[2], 3.0f, toParam[3] };

            S32 padport = -1;
            if (CURPLAYERS.IsPlayer(ent)) {
                zPlayerInput pinput = ((zPlayer*)ent)->GetPlayerInput();
                padport = pinput.GetPad()->GetPadPort();
            }

            xSndMgrStop(dest->sh_handle_idle);
            zDestructible_StateProcess(ent, dest, damage, dest->curstateidx, toParam, kickback, padport, false);

            bool isEnabled = xBaseIsEnabled(from);
            if (!isEnabled) {
                xBaseEnable(from);
            }

            zEntEvent(from, from, eEventHit);

            if (!isEnabled)
                xBaseDisable(from);
        }
        break;
    }
    case eEventVisible:
    case eEventCollision_Visible_On:
    case eEventFastVisible:
        if (dest->sh_handle_idle == XSNDMGR_INVALID_SND_HANDLE) {
            dest->sh_handle_idle = xSndMgrPlay(dest->sg_handle_idle, 0, &ent->frame->mat.pos, NULL, ent);
        }

        zDestructible_StartSounds(ent, dest);
        break;
    case eEventInvisible:
    case eEventCollision_Visible_Off:
    case eEventFastInvisible:
        xSndMgrStop(dest->sh_handle_idle);
        zDestructible_StopSounds(ent, dest);
        break;
    default:
        DBprintf(DBML_VDBG, "zDestructible: Unknown event %d\n", toEvent);
        break;
    }
}

void zDestructibleAsset_Update(xEnt* ent, zDestructible* dest, xScene* sc, F32 dt)
{
    if (((dest->behaviour & 0x1) || (dest->behaviour & 0x8)) && dest->hit_to_destroy_timer) {
        if ((dest->behaviour & 0x8) && dest->hit_to_destroy_timer > 0.3f) {
            dest->behaviour = dest->behaviour & ~0x8;
        }

        dest->hit_to_destroy_timer += dt;

        if (dest->behaviour & 0x2) {
            zDestructible_AffectAll(ent, dest, sc, dt);
        } else {
            if (dest->hit_to_destroy_timer > HIT_TO_DESTROY_TIME) {
                dest->hit_to_destroy_timer = 0.0f;
                dest->launch_flag = 0;
                zDestructibleAsset_EventCB(ent, dest->root_ent, dest, eEventDestroy, NULL, NULL, 0);
            }
        }
    }

    if (dest->respawn_time && dest->timer) {
        dest->timer += dt;
        if (dest->timer > dest->respawn_time) {
            dest->timer = 0.0f;
            if (!xBaseIsEnabled(ent)) {
                xBaseEnable(ent);
            }

            zEntEvent(ent, ent, eEventCollisionOn);
            zEntEvent(ent, ent, eEventVisible);
            zEntEvent(ent, ent, eEventReset);
        }
    }
}

zDestructible* zDestructibleGetFromEntity(xEnt* ent)
{
    switch (ent->baseType) {
    case eBaseTypeStatic:
        return ((zEntSimpleObj*)ent)->destructible;
    case eBaseTypePlatform:
        return ((zPlatform*)ent)->destructible;
    default:
        return NULL;
    }
}

#if DEBUG || RELEASE
void add_tweaks_destructible(const char* prefix)
{
    zAUTOTWEAK(prefix, "|launch angle", &LAUNCH_ANGLE, 0.001f, 90.0f, NULL, NULL, 2);
    zAUTOTWEAK(prefix, "|launch velocity", &LAUNCH_VEL, 0.001f, 100.0f, NULL, NULL, 2);
    zAUTOTWEAK(prefix, "|damage radius", &DAMAGE_RADIUS, 0.001f, 10.0f, NULL, NULL, 2);
    zAUTOTWEAK(prefix, "|max time no collisions", &MAX_TIME_NO_COLLISIONS, 0.001f, 10.0f, NULL, NULL, 2);
    zAUTOTWEAK(prefix, "|hit to destroy time", &HIT_TO_DESTROY_TIME, 0.001f, 10.0f, NULL, NULL, 2);
    zAUTOTWEAK(prefix, "|vertical velocity", &Y_VELOCITY, 0.001f, 100.0f, NULL, NULL, 2);
}
#endif

static xDestructibleAsset* zDestructible_GetDestructible(U32 assetID, U32& destructibleAssetID); // UNUSED

DECOMP_FORCEACTIVE("_destruct");
