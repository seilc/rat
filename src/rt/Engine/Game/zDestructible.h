#ifndef ZDESTRUCTIBLE_H
#define ZDESTRUCTIBLE_H

#include "xSpacePartitionTree.h"
#include "zShrapnelAsset.h"
#include "xDestructibleAsset.h"
#include "xSnd.h"

struct xBase;
struct xEnt;
struct xScene;
struct zParEmitter;

namespace xRumble {
struct sphericalEmitter;
}

struct zDestructibleStateAttachedAnimList
{
    U32 nanimations;
    void** animData;
};

struct zDestructibleStateFXParams
{
    F32 timer;
    U32 flags;
    zParEmitter* emitter;
    U32 (*fn)(F32);
};

struct zDestructibleStateFXList
{
    U32 nfx;
    zDestructibleStateFXParams* fxParams;
};

struct zDestructibleState
{
    xModelInstance* model;
    zShrapnelAsset* shrapnel;
    zShrapnelAsset* shrapnelhit;
    U32 percent;
    xSndGroupHandle sg_handle_idle;
    xSndGroupHandle sg_handle_hit;
    xSndGroupHandle sg_handle_hit_switch;
    xSndHandle sh_handle_idle;
    xSndHandle sh_handle_hit;
    xSndHandle sh_handle_hit_switch;
    U32 sg_fx_id;
    U32 sg_fx_id_switch;
    xRumble::sphericalEmitter* rumbleHit;
    xRumble::sphericalEmitter* rumbleSwitch;
    zDestructibleStateAttachedAnimList* animList;
    zDestructibleStateFXList fxList;
};

struct zDestructible
{
    xDestructibleAsset* asset;
    U32 id;
    U32 cur_hit_pts;
    U32 curstateidx;
    U32 nstates;
    U32 hit_pts;
    U32 hit_filter;
    U32 hit_filter_excluded;
    U32 healthPoints;
    U32 expPoints;
    F32 healthChance;
    F32 expChance;
    U32 launch_flag;
    U32 behaviour;
    U32 base_modelID;
    xSndGroupHandle sg_handle_idle;
    xSndHandle sh_handle_idle;
    xModelInstance* base_model;
    xModelInstance* base_collision;
    zDestructibleState* dstates;
    F32 hit_to_destroy_timer;
    F32 timer;
    F32 respawn_time;
    void(*destroy_notify)(zDestructible*, void*);
    void* notify_context;
    xEnt* root_ent;
    U32 flags;
    S32 owner;
    bool has_animation;
    bool active;
    xModelInstance** baseChildrenList;
    S32 baseChildrenCount;
};

void zDestructibleAsset_Reset(zDestructible*& dest, xEnt* ent);
void zDestructibleAsset_ReReset(zDestructible*& dest, xEnt*);
void zDestructibleAsset_Init(U32 assetID, zDestructible*& dest, xEnt* ent, U32);
void zDestructibleAsset_CopyLODDistances(xEnt* ent, zDestructible* destructible);
void zDestructibleAsset_EventCB(xBase* from, xBase* root_base, zDestructible* to, U32 toEvent, const F32* toParam,
                                xBase*, U32);
void zDestructibleAsset_Update(xEnt* ent, zDestructible* dest, xScene* sc, F32 dt);
zDestructible* zDestructibleGetFromEntity(xEnt* ent);
#if DEBUG || RELEASE
void add_tweaks_destructible(const char* prefix);
#endif

template <class T>
void zDestructibleValidate(T& ent)
{
    if (ent.destructible) {
        U32 i;
        S32 numAtomicsInBaseModel = xModelGetNumAtomics(*ent.model->Data);
        for (i = 0; i < ent.destructible->asset->nstates; i++) {
            S32 numAtomicsInDestructibleModel = xModelGetNumAtomics(*ent.destructible->dstates[i].model->Data);
            xASSERT_FMT_L(217, numAtomicsInDestructibleModel <= numAtomicsInBaseModel,
                          "The destructible model %s has more atomics (%d) than base model %s (%d) for %s (0x%X)",
                          xSTAssetName(ent.destructible->dstates[i].model->modelID), numAtomicsInDestructibleModel,
                          xSTAssetName(ent.model->modelID), numAtomicsInBaseModel, xSTAssetName(ent.id), ent.id);
        }
    }
}

template <class T>
void zDestructibleFixBaseModelPointers(T& ent)
{
    if (ent.destructible) {
        S32 i;
        xModelInstance* model = ent.model;
        for (i = 0; i < ent.destructible->baseChildrenCount; i++) {
            model->Next = ent.destructible->baseChildrenList[i];
            model = model->Next;
        }
        model->Next = NULL;
    }
}

#endif
