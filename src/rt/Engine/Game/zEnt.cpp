#include "xCommon.h"
#include "zEnt.h"

#include "iModel.h"
#include "xEvent.h"
#include "xFX.h"
#include "xMath.h"
#include "xModel.h"
#include "xModelAsset.h"
#include "xOutputMgr.h"
#include "xRand.h"
#include "xString.h"
#include "xstransvc.h"
#include "xutil.h"
#include "zAnimList.h"
#include "zAnimListAsset.h"
#include "zEvent.h"
#include "zGlobals.h"
#include "zHashes.h"
#include "zICompNPCEntity.h"
#include "zNPCBaseIN2.h"
#include "zPlayer.h"
#include "zScene.h"

#include "decomp.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum
{
    // GUESSED NAMES, except XENT_ANIM_IDLE, XENT_ANIM_NOMORE
    XENT_ANIM_IDLE,
    XENT_ANIM_ANIM02,
    XENT_ANIM_ANIM03,
    XENT_ANIM_ANIM04,
    XENT_ANIM_ANIM05,
    XENT_ANIM_NOMORE
};

#if DEBUG || RELEASE
static S32 g_dbdisp_stdlog;
static S32 g_dbdisp_showusage;

static void zEventDebugModeUsage();
static void zEventDebugModeKeystroke();
#endif

inline void checkpoint_collision_hack(zEnt* ent)
{
    static U32 model_id = HASH_checkpoint_bind;
    if (ent->asset->modelInfoID != model_id) {
        return;
    }
    static xTWEAKABLE F32 xlower = -0.5f, xupper = 0.5f;
    static xTWEAKABLE F32 ylower = 0.0f, yupper = 5.0f;
    xBound& bound = ent->bound;
    bound.type = k_XBOUNDTYPE_BOX;
    xVec3& lower = bound.box.box.lower, &upper = bound.box.box.upper;
    lower = upper = xEntGetFrame(ent)->pos;
    lower.x += xlower; lower.y += ylower; lower.z += xlower;
    upper.x += xupper; upper.y += yupper; upper.z += xupper;
    xEntDefaultBoundUpdate(ent, &xEntGetFrame(ent)->pos);

    ent->miscflags |= (U8)0x8;

    xEntAnimateCollision(*ent, false);
    xModelAnimCollStop(*(ent->collModel ? ent->collModel : ent->model));
    ent->moreFlags &= (U8)~(k_MORE_FLAGS_ANIM_COLL | k_MORE_FLAGS_MODEL_COLL);
    ent->asset->moreFlags &= (U8)~(k_MORE_FLAGS_ANIM_COLL | k_MORE_FLAGS_MODEL_COLL);

    ent->baseFlags &= (U16)~k_XBASE_RECEIVES_SHADOWS;
    ent->asset->baseFlags &= (U16)~k_XBASE_RECEIVES_SHADOWS;
}

void zEntInit(zEnt* ent, xEntAsset* asset, U32 type)
{
    xASSERT_L(RT_FIRST_PLAYABLE ? 113 : 112, ent);
    xASSERT_L(RT_FIRST_PLAYABLE ? 114 : 113, asset);

    xEntInit(ent, asset);

    ent->update = (xEntUpdateCallback)zEntUpdate;

    switch (type) {
    case 'PLYR':
        ent->collType = k_XENT_COLLTYPE_PC;
        ent->collLev = k_XENT_COLLLEV_BOUND;
        ent->bound.type = k_XBOUNDTYPE_SPHERE;
        zEntParseModelInfo(ent, asset->modelInfoID);
        break;
    case 'VIL ':
        ent->collType = k_XENT_COLLTYPE_NPC;
        ent->collLev = k_XENT_COLLLEV_BOUND;
        ent->bound.type = k_XBOUNDTYPE_SPHERE;
        ent->moreFlags |= k_MORE_FLAGS_HITTABLE;
        zEntParseModelInfo(ent, asset->modelInfoID);
        break;
    case 'ITEM':
        ent->collType = k_XENT_COLLTYPE_STAT;
        ent->collLev = k_XENT_COLLLEV_BOUND;
        ent->bound.type = k_XBOUNDTYPE_SPHERE;
        ent->eventFunc = NULL;
        zEntParseModelInfo(ent, asset->modelInfoID);
        break;
    case 'PKUP':
        ent->collType = k_XENT_COLLTYPE_NONE;
        ent->bound.type = k_XBOUNDTYPE_NONE;
        break;
    case 'ZLIN':
        ent->collType = k_XENT_COLLTYPE_DYN;
        ent->bound.type = k_XBOUNDTYPE_OBB;
        zEntParseModelInfo(ent, asset->modelInfoID);
        ent->bound.mat = (xMat4x3*)ent->model->Mat;
        break;
    case 'PLAT':
        ent->collType = k_XENT_COLLTYPE_DYN;
        if (asset->moreFlags & k_MORE_FLAGS_MODEL_COLL) {
            ent->collLev = k_XENT_COLLLEV_MODEL;
        } else {
            ent->collLev = k_XENT_COLLLEV_BOUND;
        }
        ent->bound.type = k_XBOUNDTYPE_OBB;
        zEntParseModelInfo(ent, asset->modelInfoID);
        ent->bound.mat = (xMat4x3*)ent->model->Mat;
        break;
    case 'PEND':
        ent->collType = k_XENT_COLLTYPE_DYN;
        if (asset->moreFlags & k_MORE_FLAGS_MODEL_COLL) {
            ent->collLev = k_XENT_COLLLEV_MODEL;
        } else {
            ent->collLev = k_XENT_COLLLEV_BOUND;
        }
        ent->bound.type = k_XBOUNDTYPE_OBB;
        zEntParseModelInfo(ent, asset->modelInfoID);
        ent->bound.mat = (xMat4x3*)ent->model->Mat;
        break;
    case 'TRIG':
        ent->collType = k_XENT_COLLTYPE_TRIG;
        ent->bound.type = k_XBOUNDTYPE_NONE;
        break;
    case 'HANG':
        ent->collType = k_XENT_COLLTYPE_DYN;
        ent->collLev = k_XENT_COLLLEV_BOUND;
        ent->bound.type = k_XBOUNDTYPE_SPHERE;
        zEntParseModelInfo(ent, asset->modelInfoID);
        break;
    case 'SIMP':
    case 'TRCK':
        ent->collType = k_XENT_COLLTYPE_STAT;
        ent->collType = k_XENT_COLLTYPE_DYN;
        if (asset->moreFlags & k_MORE_FLAGS_MODEL_COLL) {
            ent->collLev = k_XENT_COLLLEV_MODEL;
        } else {
            ent->collLev = k_XENT_COLLLEV_BOUND;
        }
        ent->bound.type = k_XBOUNDTYPE_OBB;
        zEntParseModelInfo(ent, asset->modelInfoID);
        if (!ent->model) {
            return;
        }
        ent->bound.mat = (xMat4x3*)ent->model->Mat;
        break;
    case 'BUTN':
        ent->collType = k_XENT_COLLTYPE_DYN;
        if (asset->moreFlags & k_MORE_FLAGS_MODEL_COLL) {
            ent->collLev = k_XENT_COLLLEV_MODEL;
        } else {
            ent->collLev = k_XENT_COLLLEV_BOUND;
        }
        ent->bound.type = k_XBOUNDTYPE_OBB;
        ent->moreFlags |= k_MORE_FLAGS_HITTABLE;
        zEntParseModelInfo(ent, asset->modelInfoID);
        ent->bound.mat = (xMat4x3*)ent->model->Mat;
        break;
    case 'DSTR':
        ent->collType = k_XENT_COLLTYPE_DYN;
        if (asset->moreFlags & k_MORE_FLAGS_MODEL_COLL) {
            ent->collLev = k_XENT_COLLLEV_MODEL;
        } else {
            ent->collLev = k_XENT_COLLLEV_BOUND;
        }
        ent->bound.type = k_XBOUNDTYPE_OBB;
        ent->moreFlags |= k_MORE_FLAGS_HITTABLE;
        zEntParseModelInfo(ent, asset->modelInfoID);
        ent->bound.mat = (xMat4x3*)ent->model->Mat;
        break;
    case 'EGEN':
        ent->collType = k_XENT_COLLTYPE_DYN;
        if (asset->moreFlags & k_MORE_FLAGS_MODEL_COLL) {
            ent->collLev = k_XENT_COLLLEV_MODEL;
        } else {
            ent->collLev = k_XENT_COLLLEV_BOUND;
        }
        ent->bound.type = k_XBOUNDTYPE_OBB;
        zEntParseModelInfo(ent, asset->modelInfoID);
        ent->bound.mat = (xMat4x3*)ent->model->Mat;
        break;
    case 'TBOX':
        ent->collType = k_XENT_COLLTYPE_STAT;
        ent->collLev = k_XENT_COLLLEV_MODEL;
        ent->bound.type = k_XBOUNDTYPE_OBB;
        zEntParseModelInfo(ent, asset->modelInfoID);
        ent->bound.mat = (xMat4x3*)ent->model->Mat;
        break;
    case 'UI  ': break;
    default:
        xFAIL_MSG_L(RT_FIRST_PLAYABLE ? 308 : 307, "unrecognized entity asset type!");
        break;
    }

    if (asset->animListID) {
        S32 num_used = zAnimListGetNumUsed(asset->animListID);
        xWARN_INVALID_L(RT_FIRST_PLAYABLE ? 315 : 314, "ENT", num_used > 0);
        if (num_used > 0) {
            ent->atbl = zAnimListGetTable(asset->animListID);
            xASSERT_L(RT_FIRST_PLAYABLE ? 319 : 318, ent->model);
            xAnimPoolAlloc(&globals.sceneCur->mempool, ent, ent->atbl, ent->model);

            xASSERT_L(RT_FIRST_PLAYABLE ? 324 : 323, ent->model->Anim);

            xAnimState* ast = xAnimTableGetState(ent->atbl, "idle");
            if (ast) {
                xAnimSingle* single = ent->model->Anim->Single;
                xASSERT_L(RT_FIRST_PLAYABLE ? 331 : 330, single);
                xAnimPlaySetState(single, ast);
                single->CurrentSpeed = 1.0f;
                xModelEval(ent->model);
            }
        } else {
            ent->atbl = NULL;
        }
    } else {
        ent->atbl = NULL;
    }

    xEntInitForType(ent);
}

void zEntSetup(zEnt* ent)
{
    xASSERT_L(RT_FIRST_PLAYABLE ? 361 : 360, ent);

    xEntSetup(ent);

    checkpoint_collision_hack(ent);
}

void zEntSave(zEnt* ent, xSerial* s)
{
    xEntSave(ent, s);

    xASSERT_L(RT_FIRST_PLAYABLE ? 382 : 381, ent);
    xASSERT_L(RT_FIRST_PLAYABLE ? 383 : 382, s);
}

void zEntLoad(zEnt* ent, xSerial* s)
{
    xEntLoad(ent, s);

    xASSERT_L(RT_FIRST_PLAYABLE ? 401 : 400, ent);
    xASSERT_L(RT_FIRST_PLAYABLE ? 402 : 401, s);
}

void zEntReset(zEnt* ent)
{
    xEntReset(ent);

    if (ent->asset->animListID && ent->atbl) {
        xAnimState* ast = xAnimTableGetState(ent->atbl, "idle");
        if (ast) {
            xASSERT_DESIGN_L(RT_FIRST_PLAYABLE ? 415 : 414, ent->model->Anim, "Bad Anim on 0x%08X (%s)\n", ent->id, xSTAssetName(ent->id));
            if (ent->model->Anim) {
                xAnimSingle* single = ent->model->Anim->Single;
                xASSERT_L(RT_FIRST_PLAYABLE ? 419 : 418, single);
                single->State = ast;
                single->Time = 0.0f;
                single->CurrentSpeed = 1.0f;
                xModelEval(ent->model);
            }
        }
    }

    if (!(ent->miscflags & 0x1) && ent->asset->modelInfoID && ent->model && ent->model->Anim && ent->model->Anim->Table && strcmp("xEntAutoEventSimple", ent->model->Anim->Table->Name) == 0) {
        xAnimPlaySetState(ent->model->Anim->Single, ent->model->Anim->Table->StateList);
        ent->miscflags |= (U8)0x1;
    }

    checkpoint_collision_hack(ent);
}

void zEntUpdate(zEnt* ent, zScene* scene, F32 elapsedSec)
{
    xEntUpdate(ent, scene, elapsedSec);
}

void zEntEventAll(xBase* from, U32 fromEvent, U32 toEvent, F32* toParam)
{
    zScene* s = globals.sceneCur;
    xASSERT_L(RT_FIRST_PLAYABLE ? 475 : 474, s);

    for (U16 i = 0; i < s->num_base; i++) {
        xASSERT_L(RT_FIRST_PLAYABLE ? 479 : 478, s->base[i]);
        if (s->base[i] && s->base[i]->baseType != eBaseTypeGroup) {
            zEntEvent(from, fromEvent, s->base[i], toEvent, toParam);
        }
    }
}

void zEntEventAllOfType(xBase* from, U32 fromEvent, U32 toEvent, F32* toParam, U32 type)
{
    zScene* s = globals.sceneCur;
    if (s) {
        for (U16 i = 0; i < s->num_base; i++) {
            xASSERT_L(RT_FIRST_PLAYABLE ? 507 : 506, s->base[i]);
            if (s->base[i] && type == s->base[i]->baseType) {
                zEntEvent(from, fromEvent, s->base[i], toEvent, toParam);
            }
        }
    }
}

void zEntEventAllOfType(U32 toEvent, U32 type)
{
    zEntEventAllOfType(NULL, 0, toEvent, NULL, type);
}

xModelInstance* zEntRecurseModelInfo(void* info, xEnt* ent)
{
    U32 i, bufsize;
    RpAtomic* imodel;
    xModelInstance* tempInst[64];
    xModelAssetInfo* zinfo = (xModelAssetInfo*)info;
    xModelAssetInst* zinst = (xModelAssetInst*)(zinfo + 1);

    memset(tempInst, 0, sizeof(tempInst));

    xASSERT_L(RT_FIRST_PLAYABLE ? 556 : 555, zinfo->NumModelInst <= 64);

    for (i = 0; i < zinfo->NumModelInst; i++) {
        imodel = (RpAtomic*)xSTFindAsset(zinst[i].ModelID, &bufsize);

        xASSERT_FMT_L(RT_FIRST_PLAYABLE ? 562 : 561, imodel != NULL, "bogus modelID %08X in MINF for ent %08X (%s)!\n", zinst[i].ModelID, ent ? ent->id : 0, ent ? xSTAssetName(ent->id) : "NONENTITY");

        if (*(U32*)imodel == 'FNIM') {
            tempInst[i] = zEntRecurseModelInfo(imodel, ent);
            if (i != 0) {
                tempInst[i]->Flags |= zinst[i].Flags;
                tempInst[i]->BoneIndex = zinst[i].Bone;
                xModelInstanceAttach(tempInst[i], tempInst[zinst[i].Parent]);
            }
        } else {
            if (i == 0) {
                tempInst[i] = xModelInstanceAlloc(imodel, ent, 0);
#if RT_FIRST_PLAYABLE
                xASSERT_FMT_L(582, tempInst[i], "The model pool has no free models anymore. This will crash");
#endif
                xModelInstanceSetID_L(RT_FIRST_PLAYABLE ? 583 : 581, tempInst[i], zinst[i].ModelID);

                while ((imodel = iModelFile_RWMultiAtomic(imodel)) != NULL) {
                    xModelInstanceAttach(xModelInstanceAlloc(imodel, ent, ModelInstance_NoMatrices), tempInst[i]);
                }
            } else {
                tempInst[i] = xModelInstanceAlloc(imodel, ent, zinst[i].Flags, zinst[i].Bone);
                xModelInstanceSetID_L(RT_FIRST_PLAYABLE ? 594 : 592, tempInst[i], zinst[i].ModelID);
                xModelInstanceAttach(tempInst[i], tempInst[zinst[i].Parent]);

                while ((imodel = iModelFile_RWMultiAtomic(imodel)) != NULL) {
                    xModelInstanceAttach(xModelInstanceAlloc(imodel, ent, ModelInstance_NoMatrices), tempInst[i]);
                }
            }
        }
    }

    if (zinfo->AnimTableID) {
        xAnimTable* table = (xAnimTable*)xSTFindAsset(zinfo->AnimTableID, &bufsize);
        tempInst[0]->Anim = xAnimPoolAlloc(&globals.sceneCur->mempool, ent, table, tempInst[0]);
    }

    return tempInst[0];
}

void zEntParseModelInfo(xEnt* ent, U32 assetID)
{
    U32 bufsize;
    void* info = xSTFindAsset(assetID, &bufsize);
    const char* cs = NULL;

    if (info) {
        if (*(U32*)info == 'FNIM') {
            ent->model = zEntRecurseModelInfo(info, ent);
        } else {
            xEntLoadModel(ent, (RpAtomic*)info);

            if (ent->model) {
                ent->model->modelID = assetID;
            }
        }
    }
}

static void zEntTransitionToState(xAnimPlay* play, xAnimState* state)
{
    xAnimTransition* trans = xAnimTempTransitionAlloc();
    xASSERT_FMT_L(RT_FIRST_PLAYABLE ? 670 : 668, trans, "Out of Temporary Transitions!");
    if (trans) {
        trans->Dest = state;
        trans->SrcTime = 0.0f;
        trans->DestTime = 0.0f;
        trans->BlendRecip = 5.0f;
        trans->Flags |= 0x1;
        xAnimPlayStartTransition(play, trans);
    } else {
        xAnimPlaySetState(play->Single, state);
    }
}

void zEntAnimEventCore(xModelInstance* model, xAnimTable* atbl, U32 animEvent, const F32* animParam, xEnt*)
{
    xAnimPlay* play = model->Anim;

    if (!play) return;
    xAnimSingle* single = play->Single;
    xASSERT_FMT_L(RT_FIRST_PLAYABLE ? 692 : 690, single, "Entity received anim event; no active anim");
    if (!single) return;

    switch (animEvent) {
    case eEventAnimPlay:
    case eEventAnimPlayLoop:
        xVALIDATE_L(697, animParam);
        if (animParam) {
            S32 anum = (S32)animParam[0] - 1;
            xVALIDATE_L(701, anum >= 0);
            xVALIDATE_L(702, anum < ZANIMLIST_NUM);
            if (anum >= 0 && anum < ZANIMLIST_NUM) {
                xVALIDATE_L(705, atbl);
                if (atbl) {
                    char name[12];
                    if (animEvent == eEventAnimPlayLoop) {
                        sprintf(name, "loop%d", anum);
                    } else {
                        sprintf(name, "stop%d", anum);
                    }
                    xAnimState* ast = xAnimTableGetState(atbl, name);
                    xVALIDATE_L(718, ast);
                    if (ast) {
                        zEntTransitionToState(play, ast);
                        if (animParam[2] == 0.0f) {
                            ast->Speed = single->CurrentSpeed = 1.0f;
                        } else {
                            ast->Speed = single->CurrentSpeed = animParam[2];
                        }

                        xAnimPlayUpdate(play, 0.0f);
                        xAnimPlayEval(play);
                    }
                }
            }
        }
        break;
    case eEventAnimStop:
    {
        char name[12];
        strcpy(name, single->State->Name);
        name[0] = 's';
        name[1] = 't';
        xAnimState* ast = xAnimTableGetState(atbl, name);
        xASSERT_L(RT_FIRST_PLAYABLE ? 748 : 746, ast);
        single->State = ast;
        break;
    }
    case eEventAnimPause:
        single->CurrentSpeed = 0.0f;
        break;
    case eEventAnimResume:
        single->CurrentSpeed = 1.0f;
        break;
    case eEventAnimTogglePause:
        if (single->CurrentSpeed) {
            single->CurrentSpeed = 0.0f;
        } else {
            single->CurrentSpeed = 1.0f;
        }
        break;
    case eEventAnimPlayRandom:
        xVALIDATE_L(771, animParam);
        if (animParam) {
            S32 anum1 = (S32)animParam[0] - 1;
            S32 anum2 = (S32)animParam[1] - 1;
            xVALIDATE_L(776, anum1 >= 0);
            xVALIDATE_L(777, anum1 <= anum2);
            xVALIDATE_L(778, anum2 < ZANIMLIST_NUM);
            if (anum1 >= 0 && anum1 <= anum2 && anum2 < ZANIMLIST_NUM) {
                xVALIDATE_L(781, atbl);
                if (atbl) {
                    S32 anum = anum1 + (S32)xrand_RandomInt32() % (anum2 - anum1 + 1);
                    char name[12];
                    // BUG: name is never filled in
                    xAnimState* ast = xAnimTableGetState(atbl, name);
                    xVALIDATE_L(789, ast);
                    if (ast) {
                        zEntTransitionToState(play, ast);
                        single->CurrentSpeed = 1.0f;

                        xAnimPlayUpdate(play, 0.0f);
                        xAnimPlayEval(play);
                    }
                }
            }
        }
        break;
    case eEventAnimPlayMaybe:
        xVALIDATE_L(804, animParam);
        if (animParam) {
            S32 anum = (S32)animParam[0] - 1;
            F32 prob = 0.01f * animParam[1];
            xVALIDATE_L(809, anum >= 0);
            xVALIDATE_L(810, anum < ZANIMLIST_NUM);
            xVALIDATE_L(811, prob > 0);
            xVALIDATE_L(812, prob < 1);
            if (anum >= 0 && anum < ZANIMLIST_NUM && xurand() < prob) {
                xVALIDATE_L(815, atbl);
                if (atbl) {
                    char name[12];
                    // BUG: name is never filled in
                    xAnimState* ast = xAnimTableGetState(atbl, name);
                    xVALIDATE_L(820, ast);
                    if (ast) {
                        single->CurrentSpeed = 1.0f;
                        zEntTransitionToState(play, ast);

                        xAnimPlayUpdate(play, 0.0f);
                        xAnimPlayEval(play);
                    }
                }
            }
        }
        break;
    }
}

void zEntAnimEvent(zEnt* ent, U32 animEvent, const F32* animParam)
{
    if (ent->miscflags & 0x1) {
        zEntAnimEvent_AutoAnim(ent, animEvent, animParam);
    } else
        zEntAnimEventCore(ent->model, ent->atbl, animEvent, animParam, ent);
}

U32 g_hash_xentanim[XENT_ANIM_NOMORE] = { 0 };
// UNUSED (code from TSSM GC, BFBB GC, BFBB PS2)
char* g_strz_xentanim[XENT_ANIM_NOMORE] = { "Idle01", "Anim02", "Anim03", "Anim04", "Anim05" };

#if DEBUG
DECOMP_FORCEACTIVE("il == ir", "XENT_ANIM_IDLE==0")
#endif
#if DEBUG || RELEASE
DECOMP_FORCEACTIVE("i==1", "deftran")
#endif

void zEntAnimEvent_AutoAnim(zEnt* ent, U32 animEvent, const F32* animParam)
{
    xAnimPlay* play = ent->model->Anim;
    xASSERT_L(RT_FIRST_PLAYABLE ? 947 : 945, play);
    xAnimSingle* single = play->Single;
    xASSERT_L(RT_FIRST_PLAYABLE ? 949 : 947, single);

    switch (animEvent) {
    case eEventAnimPlay:
    case eEventAnimPlayLoop:
    {
        xVALIDATE_L(954, animParam);
        if (!animParam) break;

        S32 anum = (S32)animParam[0] - 1;
        xASSERT_L(RT_FIRST_PLAYABLE ? 960 : 958, anum >= 0);
        xASSERT_L(RT_FIRST_PLAYABLE ? 961 : 959, anum < XENT_ANIM_NOMORE);

        if (anum < 0 || anum >= XENT_ANIM_NOMORE) break;

        xASSERT_L(RT_FIRST_PLAYABLE ? 965 : 963, ent->model->Anim->Table);
        xAnimTable* tab = ent->model->Anim->Table;
        if (!tab) {
            break;
        }

        xAnimState* ast = xAnimTableGetStateID(tab, g_hash_xentanim[anum]);
        xASSERT_FMT_L(RT_FIRST_PLAYABLE ? 972 : 970, ast, "%s missing anim state %d\n", xSceneID2Name(xglobals->sceneCur, ent->id), anum);
        if (!ast) {
            break;
        }

        if (anum != 0) {
            if (animEvent == eEventAnimPlayLoop) {
                ast->Flags &= ~AnimState_EndTransition;
                ast->Flags |= AnimState_EndLoop;
            } else {
                ast->Flags |= AnimState_EndTransition;
                ast->Flags &= ~AnimState_EndLoop;
            }
        }

        zEntTransitionToState(play, ast);
        single->CurrentSpeed = 1.0f;

        xAnimPlayUpdate(play, 0.0f);
        xAnimPlayEval(play);
        break;
    }
    case eEventAnimStop:
    {
        xASSERT_L(RT_FIRST_PLAYABLE ? 1003 : 1001, ent->model->Anim->Table);
        xAnimTable* tab = ent->model->Anim->Table;
        if (!tab) {
            break;
        }
        xAnimState* ast = xAnimTableGetStateID(tab, g_hash_xentanim[XENT_ANIM_IDLE]);
        xASSERT_L(RT_FIRST_PLAYABLE ? 1009 : 1007, ast);
        if (!ast) {
            break;
        }
        zEntTransitionToState(play, ast);
        single->CurrentSpeed = 0.0f;

        xAnimPlayUpdate(play, 0.0f);
        xAnimPlayEval(play);
        break;
    }
    case eEventAnimPause:
        single->CurrentSpeed = 0.0f;
        break;
    case eEventAnimResume:
        single->CurrentSpeed = 1.0f;
        break;
    case eEventAnimTogglePause:
        if (single->CurrentSpeed > 0.0f) single->CurrentSpeed = 0.0f;
        else single->CurrentSpeed = 1.0f;
        break;
    case eEventAnimPlayRandom:
    {
        xASSERT_L(RT_FIRST_PLAYABLE ? 1036 : 1034, animParam);
        if (!animParam) break;

        S32 anum1 = (S32)animParam[0] - 1;
        S32 anum2 = (S32)animParam[1] - 1;

        xASSERT_FMT_L(RT_FIRST_PLAYABLE ? 1043 : 1041, (anum1>=0)&&(anum2>=0),
                      "%s bad anim event - play random %d %d", xSceneID2Name(xglobals->sceneCur, ent->id), anum1, anum2);
        xASSERT_FMT_L(RT_FIRST_PLAYABLE ? 1046 : 1044, (anum1 <= anum2),
                      "%s bad anim event - play random %d %d", xSceneID2Name(xglobals->sceneCur, ent->id), anum1, anum2);
        xASSERT_FMT_L(RT_FIRST_PLAYABLE ? 1049 : 1047, (anum2 < ZANIMLIST_NUM),
                      "%s bad anim event - play random %d %d", xSceneID2Name(xglobals->sceneCur, ent->id), anum1, anum2);

        if (anum1 < 0) break;
        if (anum2 < 0) break;
        if (anum1 > anum2) break;
        if (anum2 >= XENT_ANIM_NOMORE) {
            break;
        }

        S32 anum = anum1 + (S32)xrand_RandomInt32() % (anum2 - anum1 + 1);

        xASSERT_FMT_L(RT_FIRST_PLAYABLE ? 1061 : 1059, (ent->model->Anim->Table),
                      "%s bad anim table", xSceneID2Name(xglobals->sceneCur, ent->id));
        xAnimTable* tab = ent->model->Anim->Table;
        if (!tab) {
            break;
        }
        xAnimState* ast = xAnimTableGetStateID(tab, g_hash_xentanim[anum]);
        xASSERT_FMT_L(RT_FIRST_PLAYABLE ? 1067 : 1065, ast, "%s bad anim state %d", xSceneID2Name(xglobals->sceneCur, ent->id), anum);
        if (!ast) break;

        if (anum != 0) {
            ast->Flags |= AnimState_EndTransition;
            ast->Flags &= ~AnimState_EndLoop;
        }

        zEntTransitionToState(play, ast);
        single->CurrentSpeed = 1.0f;

        xAnimPlayUpdate(play, 0.0f);
        xAnimPlayEval(play);
        break;
    }
    case eEventAnimPlayMaybe:
    {
        F32 prob = 0.01f * animParam[1];
        if (xUtil_yesno(prob)) {
            zEntAnimEvent_AutoAnim(ent, eEventAnimPlay, animParam);
        }
        break;
    }
    }
}

xModelAssetParam* zEntGetModelParams(U32 assetID, U16* size)
{
    U32 bufsize, tempsize = 0;
    void* info = xSTFindAsset(assetID, &bufsize);

    if (*(U32*)info == 'FNIM') {
        xModelAssetInfo* minf = (xModelAssetInfo*)info;
        tempsize = bufsize - (sizeof(xModelAssetInfo) + minf->NumModelInst * sizeof(xModelAssetInst));
        if (tempsize) {
            *size = tempsize;
            xASSERT_FMT_L(RT_FIRST_PLAYABLE ? 1121 : 1119, ((U32)(*size) == tempsize), "model info greater than 64k??");
            return (xModelAssetParam*)((U8*)minf + sizeof(xModelAssetInfo) + minf->NumModelInst * sizeof(xModelAssetInst));
        }
    } else {
        *size = 0;
    }
    return NULL;
}

xModelAssetParam* zParamGetNext(xModelAssetParam* param, U16* size)
{
    if (param && *size) {
        *size -= (U16)(param->WordLength * 4 + 8);
        param = (xModelAssetParam*)((U8*)param + param->WordLength * 4 + 8);
        if (*size) return param;
    }

    return NULL;
}

char* zParamGetString(xModelAssetParam* param, U32 size, const char* tok, const char* def)
{
    return zParamGetString(param, size, (char*)tok, (char*)def);
}
char* zParamGetString(xModelAssetParam* param, U32 size, char* tok, char* def)
{
    U32 testhash = xStrHash(tok);
    while (param && size) {
        if (param->HashID == testhash) {
            return (char*)param->String;
        }
        size -= param->WordLength * 4 + 8;
        param = (xModelAssetParam*)((U8*)param + param->WordLength * 4 + 8);
    }
    return def;
}

S32 zParamGetInt(xModelAssetParam* param, U32 size, const char* tok, S32 def)
{
    return zParamGetInt(param, size, (char*)tok, def);
}
S32 zParamGetInt(xModelAssetParam* param, U32 size, char* tok, S32 def)
{
    char* str = zParamGetString(param, size, tok, NULL);
    if (!str) {
        return def;
    }
    if (strcmp(xStrupr(str), "TRUE") == 0) {
        return 1;
    }
    return atoi(str);
}

F32 zParamGetFloat(xModelAssetParam* param, U32 size, const char* tok, F32 def)
{
    return zParamGetFloat(param, size, (char*)tok, def);
}
F32 zParamGetFloat(xModelAssetParam* param, U32 size, char* tok, F32 def)
{
    char* str = zParamGetString(param, size, tok, NULL);
    return str ? xStrParseFloat(str) : def;
}

void zEntGetShadowParams(xEnt* ent, xVec3* center, xVec3* radius, F32* strength, xEntShadow::radius_enum rtype)
{
#if RT_FIRST_PLAYABLE
    if (ent->baseType == eBaseTypeNPCEntity) {
        zICompNPCEntity* npc = (zICompNPCEntity*)ent;
        *strength = npc->GetShadowStrength();
    } else {
#else
    if (ent->baseType == eBaseTypeNPCEntity || ent->baseType == eBaseTypeNPC) {
        zNPC::zNPCBaseIN2* npc = (zNPC::zNPCBaseIN2*)ent;
        *strength = npc->get_shadow_strength();
    } else {
#endif
        *strength = 0.3f * ent->model->Alpha;
    }

    if (ent->model->BoneCount) {
        xBox* bbox = &ent->model->combinedAnimBound;

        radius->x = 0.5f * (bbox->upper.x - bbox->lower.x);
        radius->y = 0.5f * (bbox->upper.y - bbox->lower.y);
        radius->z = 0.5f * (bbox->upper.z - bbox->lower.z);

        center->x = 0.5f * (bbox->upper.x + bbox->lower.x);
        center->y = 0.5f * (bbox->upper.y + bbox->lower.y);
        center->z = 0.5f * (bbox->upper.z + bbox->lower.z);

        F32 cacheFudgeFactor = 1.5f;
        if (rtype == xEntShadow::RADIUS_CACHE) {
            xVec3ScaleC(*radius, *radius, cacheFudgeFactor);
        } else {
            xVec3ScaleC(*radius, *radius, 1.016f);
        }
    } else {
        *center = *xBoundCenter(&ent->bound);

        if (ent->entShadow && ent->entShadow->radius[rtype] > 0.0f) {
            *radius = ent->entShadow->radius[rtype];
        } else {
            F32 rad, r;
            if (ent->bound.type == k_XBOUNDTYPE_SPHERE) {
                r = ent->bound.sph.r;
            } else {
                xVec3* lower = &ent->bound.box.box.lower;
                xVec3* upper = &ent->bound.box.box.upper;
                r = 0.167f * (upper->x + upper->y + upper->z - lower->x - lower->y - lower->z);
            }

            rad = (r < 0.01f) ? 2.0f : 2.4f * r;

            *radius = rad;

            if (ent->baseType == eBaseTypePlayer)
                *radius *= 2.0f;
        }
    }
}

void zEntGetShadowParams(xEnt* ent, xVec3* center, F32* radius, F32* strength, xEntShadow::radius_enum rtype)
{
#if RT_FIRST_PLAYABLE
    if (ent->baseType == eBaseTypeNPCEntity) {
        zICompNPCEntity* npc = (zICompNPCEntity*)ent;
        *strength = npc->GetShadowStrength();
    } else {
#else
    if (ent->baseType == eBaseTypeNPCEntity || ent->baseType == eBaseTypeNPC) {
        zNPC::zNPCBaseIN2* npc = (zNPC::zNPCBaseIN2*)ent;
        *strength = npc->get_shadow_strength();
    } else {
#endif
        *strength = 0.3f;
    }
    if (ent->model->BoneCount) {
        xBox* bbox = &ent->model->combinedAnimBound;

        *radius = MAX(0.5f * (bbox->upper.y - bbox->lower.y), 0.5f * xsqrt(xsqr(bbox->upper.x - bbox->lower.x) + xsqr(bbox->upper.z - bbox->lower.z)));

        center->x = 0.5f * (bbox->upper.x + bbox->lower.x);
        center->y = 0.5f * (bbox->upper.y + bbox->lower.y);
        center->z = 0.5f * (bbox->upper.z + bbox->lower.z);

        F32 cacheFudgeFactor = 1.5f;

        if (ent->model->modelID == HASH_linguini_bind_dff) {
            *radius *= 0.5f;
        }
        else if (rtype == xEntShadow::RADIUS_CACHE) {
            *radius *= cacheFudgeFactor;
        } else {
            *radius *= 1.016f;
        }
    } else {
        *center = *xBoundCenter(&ent->bound);

        if (ent->entShadow && ent->entShadow->radius[rtype] > 0.0f) {
            *radius = ent->entShadow->radius[rtype];
        } else {
            F32 rad, r;
            if (ent->bound.type == k_XBOUNDTYPE_SPHERE) {
                r = ent->bound.sph.r;
            } else {
                xVec3* lower = &ent->bound.box.box.lower;
                xVec3* upper = &ent->bound.box.box.upper;
                r = 0.167f * (upper->x + upper->y + upper->z - lower->x - lower->y - lower->z);
            }

            rad = (r < 0.01f) ? 2.0f : 2.4f * r;

            *radius = rad;

            if (ent->baseType == eBaseTypePlayer)
                *radius *= 2.0f;
        }
    }
}

void zEntSetOrientation(const xMat4x3& mat, RwMatrix* modelmat, bool use_world_up)
{
    F32 right_len = xVec3Length(modelmat->right.x, modelmat->right.y, modelmat->right.z);
    F32 up_len = xVec3Length(modelmat->up.x, modelmat->up.y, modelmat->up.z);
    F32 at_len = xVec3Length(modelmat->at.x, modelmat->at.y, modelmat->at.z);

    modelmat->at.x = mat.pos.x - modelmat->pos.x; modelmat->at.y = mat.pos.y - modelmat->pos.y; modelmat->at.z = mat.pos.z - modelmat->pos.z;

    xVec3 _up_ = { 0.0f, 1.0f, 0.0f }, _at_ = { modelmat->at.x, modelmat->at.y, modelmat->at.z }, _right_; xVec3Cross(&_right_, &_up_, &_at_);
    if (use_world_up) {
        xVec3Cross(&_at_, &_right_, &_up_);
    } else {
        xVec3Cross(&_up_, &_at_, &_right_);
    }

    xVec3Normalize(&_at_, &_at_);
    xVec3Normalize(&_up_, &_up_);
    xVec3Normalize(&_right_, &_right_);

    modelmat->at.x = _at_.x * at_len;
    modelmat->at.y = _at_.y * at_len;
    modelmat->at.z = _at_.z * at_len;
    modelmat->up.x = _up_.x * up_len;
    modelmat->up.y = _up_.y * up_len;
    modelmat->up.z = _up_.z * up_len;
    modelmat->right.x = _right_.x * right_len;
    modelmat->right.y = _right_.y * right_len;
    modelmat->right.z = _right_.z * right_len;
}

#if DEBUG || RELEASE
void zEventDebugLog(xBase* from, U32 fromEvent, xBase* to, U32 toEvent, const F32*)
{
    S32 i;

    if (!zEventLogBufInit) {
        for (i = 0; i < MAX_EVENT_LOG_LINES; i++) {
            strcpy(zEventLogBuf[i], "");
        }
        zEventLogBufInit = TRUE;
    }

    for (i = 0; i < MAX_EVENT_LOG_LINES - 1; i++) {
        strcpy(zEventLogBuf[i], zEventLogBuf[i + 1]);
    }

    const char* f = from ? xSTAssetName(from->id) : "";
    const char* t = to ? xSTAssetName(to->id) : "";
    const char* fe = (fromEvent == 0) ? "<originator>" : zEventName(fromEvent);
    const char* te = zEventName(toEvent);

    char dkf[64], dkt[64];

    if (from)
        sprintf(dkf, "%s addr %08X id %08X", f, from, from->id);
    else
        sprintf(dkf, "%s addr %08X", f, from);
    if (to)
        sprintf(dkt, "%s addr %08X id %08X", t, to, to->id);
    else
        sprintf(dkt, "%s addr %08X", t, to);

    if (!from) {
        sprintf(zEventLogBuf[MAX_EVENT_LOG_LINES - 1], "%s [%s]\n", dkt, te);
    } else {
        sprintf(zEventLogBuf[MAX_EVENT_LOG_LINES - 1], "%s [%s] ---> %s [%s]\n", dkf, fe, dkt, te);
    }

    if (g_dbdisp_stdlog) {
        DBprintf(DBML_TIME, zEventLogBuf[MAX_EVENT_LOG_LINES - 1]);
    }
}

void zEventDebugModeCB()
{
    zEventDebugModeUsage();

    zEventDebugModeKeystroke();

    for (S32 i = 0; i < MAX_EVENT_LOG_LINES; i++) {
        xprintf(zEventLogBuf[i]);
    }
}

static void zEventDebugModeUsage()
{
    DBprintf(DBML_DISP, "#[Down] - Toggle Usage Display\n");
    if (g_dbdisp_showusage) {
        DBprintf(DBML_DISP, "###[Up] - Toggle Event Output to Log\n");
        DBprintf(DBML_DISP, "#[Left] - <unused>\n");
        DBprintf(DBML_DISP, "[Right] - <unused>\n");
        DBprintf(DBML_DISP, "####Tri - <unused>\n");
        DBprintf(DBML_DISP, "######O - <unused>\n");
        DBprintf(DBML_DISP, "######X - <unused>\n");
        DBprintf(DBML_DISP, "#####R1 - *reserved* Next Debug Mode\n");
        DBprintf(DBML_DISP, "#####R2 - <unused>\n");
        DBprintf(DBML_DISP, "#####L1 - *reserved* Previous Debug Mode\n");
        DBprintf(DBML_DISP, "#####L2 - <unused>\n");
        DBprintf(DBML_DISP, "#Select - *reserved* Restart Scene\n");
        DBprintf(DBML_DISP, "##Start - *reserved* Hide DBMode Text\n");
    }
    DBprintf(DBML_DISP, "#Event Logging: [%s]\n", g_dbdisp_stdlog ? "Enabled" : "Disabled");
}

static void zEventDebugModeKeystroke()
{
}
#endif
