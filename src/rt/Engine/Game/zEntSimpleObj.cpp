#include "xCommon.h"
#include "zEntSimpleObj.h"

#include "iAnim.h"
#include "iAnimSKB.h"
#include "iCamera.h"
#include "xEntMotion.h"
#include "xFX.h"
#include "xFont.h"
#include "xGrid.h"
#include "xLight.h"
#include "xNavigationMeshAsset.h"
#include "xRenderState.h"
#include "zCollGeom.h"
#include "zContextObject.h"
#include "zDestructible.h"
#include "zEvent.h"
#include "zFXGoo.h"
#include "zGlobals.h"
#include "zGoo.h"
#include "zGrid.h"
#include "zHashes.h"
#include "zLOD.h"
#include "zMain.h"
#include "zMeshCircle.h"
#include "zNavigationMesh.h"
#include "zPlayer.h"
#include "zReactiveAnimation.h"
#include "zScene.h"
#include "zToss.h"

#define MAX_ENT_SURFS 32

static U32 sMgrCount;
static zSimpleMgr* sMgrList;
static U32 sSimpleCustomCount;
static xEnt** sSimpleCustomList;

static void zEntSimpleObj_Move(xEnt*, xScene*, F32, xEntFrame*);

namespace {
void CollisionReset(zEntSimpleObj* ent)
{
    if ((ent->sasset->flags & k_XSIMPLEOBJASSET_INHIBIT) && ent->sasset->collType != k_XENT_COLLTYPE_NONE) {
        ent->collType = k_XENT_COLLTYPE_INHIBIT;
        ent->chkby = k_XENT_COLLTYPE_INHIBIT;
        ent->penby = k_XENT_COLLTYPE_INHIBIT;
    } else {
        ent->collType = ent->sasset->collType;
        ent->chkby = ent->collType ? (k_XENT_COLLTYPE_DYN | k_XENT_COLLTYPE_NPC | k_XENT_COLLTYPE_PC) : k_XENT_COLLTYPE_NONE;
        ent->penby |= k_XENT_COLLTYPE_PC;
    }
}

void CollisionOn(zEntSimpleObj* ent)
{
    if (ent->sasset->flags & k_XSIMPLEOBJASSET_INHIBIT) {
        ent->collType = k_XENT_COLLTYPE_INHIBIT;
        ent->chkby = k_XENT_COLLTYPE_INHIBIT;
        return;
    }

    ent->collType = k_XENT_COLLTYPE_STAT;
    ent->chkby |= k_XENT_COLLTYPE_NPC | k_XENT_COLLTYPE_PC;
}
} // namespace

static S32 CmpSimpleMgr(const void* a, const void* b)
{
    const zSimpleMgr* simpA = (const zSimpleMgr*)a;
    const zSimpleMgr* simpB = (const zSimpleMgr*)b;
    if (simpA->lodAtomic[0] > simpB->lodAtomic[0]) return 1;
    if (simpA->lodAtomic[0] < simpB->lodAtomic[0]) return -1;

    xLightKitBlendInfo blendInfoA, blendInfoB;
    xLightKit_GetBlendInfo(blendInfoA, simpA->model);
    xLightKit_GetBlendInfo(blendInfoB, simpB->model);
    return xLightKit_Compare(blendInfoA, blendInfoB);
}

static void VisUpdateSimpleMgr(xEnt* ent)
{
    zEntSimpleObj* simpent = (zEntSimpleObj*)ent;
    if (simpent->smgr) {
        if (xEntIsVisible(ent) && (ent->model->Flags & ModelInstance_Render)) {
            simpent->smgr->flags |= k_ZSIMPLEMGR_VISIBLE;
        } else {
            simpent->smgr->flags &= ~k_ZSIMPLEMGR_VISIBLE;
        }
    }
}

void zEntSimpleObj_MgrInit(zEntSimpleObj** entList, U32 entCount)
{
    U32 i;

    sMgrCount = 0;
    sMgrList = NULL;
    sSimpleCustomCount = 0;
    sSimpleCustomList = NULL;

    if (!entCount)
        return;

    U32 reactiveExtras = zReactiveCountExtraModels(entList, entCount);

    U32 modelsRequired = entCount + reactiveExtras;
    zEntSimpleObj** tempEntList = (zEntSimpleObj**)RwMalloc_L(modelsRequired * sizeof(zEntSimpleObj*), rwMEMHINTDUR_NADURATION, 172);
    xASSERT_L(174, entCount == 0 || tempEntList);
    U32 tempEntCount = 0, custEntCount = 0;

    for (i = 0; i < entCount; i++) {
        zEntSimpleObj_ReReset(entList[i], globals.sceneCur);

        if (!(entList[i]->sflags & k_ZENTSIMPLEOBJ_UNMANAGED)) {
            if ((entList[i]->destructible || entList[i]->move || entList[i]->moreFlags & k_MORE_FLAGS_THROWABLE ||
                 entList[i]->moreFlags & k_MORE_FLAGS_ANIM_COLL || entList[i]->moreFlags & k_MORE_FLAGS_LEDGE_GRAB || entList[i]->miscflags & k_MISC_FLAGS_AUTO_ANIM ||
                 entList[i]->atbl || entList[i]->sflags & k_ZENTSIMPLEOBJ_TURRET || entList[i]->sflags & k_ZENTSIMPLEOBJ_CUSTOM || !entList[i]->model ||
                 entList[i]->model->Next || entList[i]->model->Anim || entList[i]->anim ||
                 entList[i]->baseType == eBaseTypeTrackPhysics || entList[i]->driver) &&
                !zReactiveIsReactive(*entList[i])) {
                tempEntList[modelsRequired - 1 - custEntCount] = entList[i];
                custEntCount++;

                if ((entList[i]->driver && !entList[i]->move) || entList[i]->moreFlags & k_MORE_FLAGS_THROWABLE) {
                    entList[i]->move = zEntSimpleObj_Move;
                    entList[i]->pflags |= k_XENT_IS_MOVING;
                    entList[i]->frame = (xEntFrame*)xMEMALLOC_L(sizeof(xEntFrame), 0, eMemMgrTag_Anim, 0xF00, 229);
                    entList[i]->frame->mat = *(xMat4x3*)entList[i]->model->Mat;
                }
            } else {
                entList[i]->baseFlags |= k_XBASE_NO_UPDATE_CULL;
                tempEntList[tempEntCount] = entList[i];
                tempEntCount++;

                if (zReactiveIsReactive(*entList[i]) && zReactiveNeedExtraModel(*entList[i])) {
                    tempEntList[tempEntCount] = entList[i];
                    tempEntCount++;
                }
            }
        }

        if (!zReactiveIsReactive(*entList[i])) {
            zEntSimpleObj* ent = entList[i];
            if (entList[i]->sasset->flags & k_XSIMPLEOBJASSET_FAST_ANIM) {
                xASSERT_FMT_L(256, ent->anim,
                              "Simple objects with fast animation must not use anim tables");
                xASSERT_L(257, !zReactiveIsReactive(*entList[i]) && "Reactive objects cannot have fast animation.");

                F32 dt = 1.0f / VBLANKS_PER_SEC;
                F32 duration = iAnimDuration(ent->anim);
                S32 frameCount = duration / dt;
                S32 boneCount = ((iAnimSKBHeader*)ent->anim)->BoneCount;
                xQuat* q0 = (xQuat*)g_iAnim_workBuffer;
                xVec3* t0 = (xVec3*)(q0 + IANIM_MAX_BONES + 1);
                F32 t;

                RwMatrix* fastMatList = (RwMatrix*)xMEMALLOC_L(boneCount * frameCount * sizeof(RwMatrix), 16, eMemMgrTag_Anim, 0, 274);

                S32 i;
                for (i = 0, t = 0.0f; i < frameCount; fastMatList += boneCount, t += dt, ++i) {
                    iAnimEval(ent->anim, t, 0, t0, q0);
                    iModelAnimMatrices(ent->model->Data, q0, t0, fastMatList);
                }
            }
        }
    }

    if (custEntCount) {
        sSimpleCustomCount = custEntCount;
        sSimpleCustomList = (xEnt**)xMEMALLOC_L(custEntCount * sizeof(xEnt*), 0, eMemMgrTag_Anim, 0, 295);
        for (i = 0; i < custEntCount; i++) {
            sSimpleCustomList[i] = tempEntList[modelsRequired - 1 - i];
        }
    } else {
        sSimpleCustomCount = 0;
        sSimpleCustomList = NULL;
    }

    entList = tempEntList;
    entCount = tempEntCount;

    if (!entCount) {
        RwFree(tempEntList);
        return;
    }

    sMgrCount = entCount;
    sMgrList = (zSimpleMgr*)xMEMALLOC_L(sMgrCount * sizeof(zSimpleMgr), 64, eMemMgrTag_EntityMisc, 0, 316);

    zSimpleMgr* smgr = sMgrList;
    for (i = 0; i < entCount; i++) {
        if (zReactiveIsReactive(*entList[i]))
            zReactivePreBucket(*entList[i]);

        RpAtomic* model = entList[i]->model->Data;
        RwSphere oldbound = model->boundingSphere;
        model->boundingSphere.radius *= 1.1f;
        iModelWorldBoundSphere(model, entList[i]->model->Mat, &smgr->worldBound);
        model->boundingSphere = oldbound;

        zLODTable* lod = zLOD_Get(entList[i]);

        if (lod) {
            F32 distscale;
            if (lod->flags & k_ZLODTABLE_IGNORE_SCALE)
                distscale = 1.0f;
            else {
                distscale = xsqr(entList[i]->model->Mat->right.x) + xsqr(entList[i]->model->Mat->right.y) +
                            xsqr(entList[i]->model->Mat->right.z);
                if (distscale < xsqr(0.01f))
                    distscale = 1.0f;
            }
            smgr->lodDist0 = lod->lodDist[0] ? lod->lodDist[0] * distscale : HUGE;
            smgr->noRenderDist = lod->noRenderDist ? lod->noRenderDist * distscale : HUGE;

            smgr->lodBucket[0] = lod->baseBucket;
            smgr->lodBucket[1] = lod->lodBucket[0];

            if (!smgr->lodBucket[1]) smgr->lodDist0 = HUGE;
        } else {
            smgr->lodDist0 = HUGE;
            smgr->noRenderDist = HUGE;
            smgr->lodBucket[0] = entList[i]->model->Bucket;
            smgr->lodBucket[1] = NULL;
        }

        smgr->flags = (*smgr->lodBucket[0])->Pipe.Flags & ~ePIPELINE_MASK;

        bool uvAnimated = ((*smgr->lodBucket[0])->Pipe.Flags & eMATFX_MASK) ? true : false;
        bool modelFlags = ((*smgr->lodBucket[0])->Pipe.Flags & ePIPELINE_MASK) == ePIPELINE_BOTH;
        if (smgr->lodBucket[1]) {
            uvAnimated = uvAnimated || (((*smgr->lodBucket[1])->Pipe.Flags & eMATFX_MASK) ? true : false);
            modelFlags = modelFlags || ((*smgr->lodBucket[1])->Pipe.Flags & ePIPELINE_MASK) == ePIPELINE_BOTH;
        }

        modelFlags = (smgr->flags & (eSRCBLEND_MASK | eDESTBLEND_MASK)) ? true : false;

        if (modelFlags || uvAnimated) {
            smgr->flags |= k_ZSIMPLEMGR_USE_BUCKET;
        } else if (((*smgr->lodBucket[0])->Pipe.Flags & ePIPELINE_MASK) == ePIPELINE_CLONE &&
                   (!smgr->lodBucket[1] || ((*smgr->lodBucket[1])->Pipe.Flags & ePIPELINE_MASK) == ePIPELINE_CLONE)) {
            smgr->flags |= k_ZSIMPLEMGR_CLONE_PIPE;
        }

        if (entList[i]->model->FadeStart < 1e19f) {
            smgr->fadeDist = xsqr(entList[i]->model->FadeStart);
        } else {
            smgr->fadeDist = HUGE;
        }
        smgr->lodAtomic[0] = (*smgr->lodBucket[0])->OriginalData;
        smgr->lodAtomic[1] = smgr->lodBucket[1] ? (*smgr->lodBucket[1])->OriginalData : NULL;
        smgr->model = entList[i]->model;
        smgr->mat = entList[i]->model->Mat;
        smgr->ent = entList[i];

        RwMatrixUpdate(smgr->mat);

        xEntUpdate(entList[i], globals.sceneCur, 0.0f);

        smgr++;
    }

    qsort(sMgrList, sMgrCount, sizeof(zSimpleMgr), CmpSimpleMgr);

    for (i = 0; i < sMgrCount; i++) {
        if (sMgrList[i].ent->smgr && zReactiveIsReactive(*sMgrList[i].ent)) {
            zReactiveAddExtraSimpleMgr(*sMgrList[i].ent, &sMgrList[i]);
        } else {
            sMgrList[i].ent->smgr = &sMgrList[i];
            if (!sMgrList[i].ent->visUpdate)
                sMgrList[i].ent->visUpdate = VisUpdateSimpleMgr;
            VisUpdateSimpleMgr(sMgrList[i].ent);
        }
    }

    RwFree(tempEntList);
}

void zEntSimpleObj_MgrUpdateRender(RpWorld*, F32 dt)
{
    U32 i;
    U32 currPipeFlags = 0;
    U32 pipeMask = eCULL_MASK | eFOGDISABLE;
    RwFogType oldfogtype = xglobals->fog.type;
    if (!oldfogtype)
        pipeMask &= ~eFOGDISABLE;
    F32 camX = globals.cam->mat.pos.x, camY = globals.cam->mat.pos.y, camZ = globals.cam->mat.pos.z;
    zSimpleMgr* smgr = sMgrList;
    for (i = sMgrCount; i; i--, smgr++) {
#if DEBUG || RELEASE
        if (!sRenderModels)
            continue;
        if ((smgr->flags & k_ZSIMPLEMGR_VISIBLE) && zReactiveIsReactive(*smgr->ent) &&
            smgr->lodAtomic[0] == ((RpAtomic**)smgr->ent->reactGenre)[2]) {
            S32 asdf = 1234;
        }
#endif
#if DEBUG
        static U32 check_ent_id = HASH_spotlight_hanging_ni01;
        if (smgr->ent->id == check_ent_id) {
            S32 asdf = 1234;
        }
#endif

        xModelUpdate(smgr->ent->model, dt);

        U32 smgrFlags = smgr->flags;
        if (!(smgrFlags & k_ZSIMPLEMGR_VISIBLE)) {
            if (smgr->ent->smgr == smgr && zReactiveIsReactive(*smgr->ent))
                zReactiveDeactivate(*smgr->ent);
            continue;
        }

#if DEBUG || RELEASE
        if (!(smgr->ent->model->Data->object.object.flags & rpATOMICRENDER))
            continue;
#endif

        F32 camdist2 = xsqr(camX - smgr->worldBound.center.x) + xsqr(camY - smgr->worldBound.center.y) +
                       xsqr(camZ - smgr->worldBound.center.z);

        if (camdist2 > smgr->noRenderDist) {
            if (zReactiveIsReactive(*smgr->ent))
                zReactiveDeactivate(*smgr->ent);
            continue;
        }

        if (xModelSphereCull(&smgr->worldBound)) {
            if (zReactiveIsReactive(*smgr->ent))
                zReactiveDeactivate(*smgr->ent);
            continue;
        }

        zEntSimpleObj* ent = smgr->ent;
        if (zReactiveIsReactive(*ent)) {
            if (zReactiveSelectLOD(*ent, camdist2))
                continue;
        }

        U32 testPipeFlags = smgrFlags & pipeMask;
        U32 xorFlags = testPipeFlags ^ currPipeFlags;
        if (xorFlags) {
            currPipeFlags = testPipeFlags;
            if (xorFlags & eFOGDISABLE) {
                if (currPipeFlags & eFOGDISABLE) {
                    iCameraSetFog(false);
                } else {
                    iCameraSetFog(true);
                }
            }
            if (xorFlags & eCULL_MASK) {
                if ((currPipeFlags & eCULL_MASK) == ePIPECULL_FRONTONLY) {
                    RwRenderStateSet(rwRENDERSTATECULLMODE, (void*)rwCULLMODECULLBACK);
                } else if ((currPipeFlags & eCULL_MASK) <= ePIPECULL_DOUBLESIDED) {
                    RwRenderStateSet(rwRENDERSTATECULLMODE, (void*)rwCULLMODECULLNONE);
                }
            }
        }

        S32 picklod = camdist2 > smgr->lodDist0;
        if ((smgrFlags & k_ZSIMPLEMGR_USE_BUCKET) || camdist2 >= smgr->fadeDist) {
            xModelInstance* minst = smgr->model;
            minst->Bucket = smgr->lodBucket[picklod];
            minst->Data = smgr->lodAtomic[picklod];
            xModelBucket_Add(minst, false);
            continue;
        }

        RpAtomic* modelData = smgr->lodAtomic[picklod];
        modelData->worldBoundingSphere = *(RwSphere*)&smgr->worldBound;
        xLightKit_Enable(*smgr->model, xglobals->currWorld);

#if DEBUG || RELEASE
        if (xModelRenderLogEnabled())
            xModelRenderLogSetEntity(smgr->ent);
#endif
        xLightAddLocal(ent->model);
        if (smgr->model->Flags & ModelInstance_ExternalColor) {
            xModelMaterialMul(smgr->model, smgr->model->RedMultiplier, smgr->model->GreenMultiplier, smgr->model->BlueMultiplier);
            iModelRender(modelData, smgr->mat);
            xModelResetMaterial(smgr->model);
        } else {
            iModelRender(modelData, smgr->mat);
        }
        xLightRemoveLocal(ent->model);
    }

    if (currPipeFlags & eFOGDISABLE)
        iCameraSetFog(true);
    if ((currPipeFlags & eCULL_MASK) > ePIPECULL_DOUBLESIDED)
        RwRenderStateSet(rwRENDERSTATECULLMODE, (void*)rwCULLMODECULLNONE);

    xRenderStateResetAlphaDiscard();
}

void zEntSimpleObj_MgrCustomUpdate(zScene* s, F32 dt)
{
    for (U32 i = 0; i < sSimpleCustomCount; i++) {
#if DEBUG
        static U32 check_ent_id = HASH_THROW_SMALLCOUCH_SIMP_01;
        if (sSimpleCustomList[i]->id == check_ent_id) {
            S32 asdf = 1234;
        }
#endif

        sSimpleCustomList[i]->update(sSimpleCustomList[i], s, dt);
    }
}
void zEntSimpleObj_MgrCustomRender()
{
    for (U32 i = 0; i < sSimpleCustomCount; i++) {
#if DEBUG
        static U32 check_ent_id = HASH_THROW_SMALLCOUCH_SIMP_01;
        if (sSimpleCustomList[i]->id == check_ent_id) {
            S32 asdf = 1234;
        }
#endif

        sSimpleCustomList[i]->render(sSimpleCustomList[i]);
    }
}

static void zEntSimpleObj_Render(xEnt* ent)
{
    if (!ent->model || !xEntIsVisible(ent))
        return;

    xModelRender(ent->model);
}

void zEntTrackPhysics_Init(void* ent, void* asset)
{
    zEntSimpleObj_Init((zEntSimpleObj*)ent, (xEntAsset*)asset, true, true);
}

void zEntSimpleObj_Init(void* ent, void* asset)
{
    zEntSimpleObj_Init((zEntSimpleObj*)ent, (xEntAsset*)asset, false, true);
}

void zEntSimpleObj_Init(zEntSimpleObj* ent, xEntAsset* asset, bool physparams, bool candestroy)
{
    zEntInit(ent, asset, 'SIMP');

    if (physparams)
        ent->baseType = eBaseTypeTrackPhysics;

    xASSERT_L(851, ent);
    xSimpleObjAsset* sasset;
    if (physparams) {
        sasset = (xSimpleObjAsset*)(asset + 1);
    } else {
        sasset = (xSimpleObjAsset*)(asset + 1);
    }
    ent->sasset = sasset;
    ent->sflags = 0;
    ent->smgr = NULL;

    if (ent->sasset->flags & 0x8)
        ent->sflags |= 0x80;
    if (ent->sasset->flags & k_XSIMPLEOBJASSET_FACE_CAMERA)
        ent->sflags |= k_ZENTSIMPLEOBJ_FACE_CAMERA;
    if (ent->sasset->flags & k_XSIMPLEOBJASSET_FACE_PLAYER)
        ent->sflags |= k_ZENTSIMPLEOBJ_FACE_PLAYER;
    if (ent->sasset->flags & k_XSIMPLEOBJASSET_WORLD_UP)
        ent->sflags |= k_ZENTSIMPLEOBJ_WORLD_UP;

    ent->pflags = 0;

    CollisionReset(ent);

    ent->move = NULL;
    ent->update = (xEntUpdateCallback)zEntSimpleObj_Update;
    ent->eventFunc = zEntSimpleObjEventCB;
    ent->render = zEntSimpleObj_Render;

    if (ent->linkCount) {
        if (physparams)
            ent->link = (xLinkAsset*)((U8*)((xSimpleObjAsset*)(ent->asset + 1) + 1) + 0x3c);
        else
            ent->link = (xLinkAsset*)((xSimpleObjAsset*)(ent->asset + 1) + 1);
    } else {
        ent->link = NULL;
    }
    ent->eventFunc = zEntSimpleObjEventCB;

    U32 tmpsize;
    RpAtomic* modelData;

    xASSERT_FMT_L(907, asset->modelInfoID, "Asset (ID: 0x%08X) has no modelInfoID", asset->id);
    if (asset->modelInfoID)
        modelData = (RpAtomic*)xSTFindAsset(asset->modelInfoID, &tmpsize);
    else
        modelData = NULL;

    void* animData = NULL;
    if (!(ent->miscflags & k_MISC_FLAGS_AUTO_ANIM) && ent->asset->modelInfoID && ent->model && ent->model->Anim &&
        ent->model->Anim->Table && !strcmp("xEntAutoEventSimple", ent->model->Anim->Table->Name)) {
        xAnimPlaySetState(ent->model->Anim->Single, ent->model->Anim->Table->StateList);
        ent->miscflags |= k_MISC_FLAGS_AUTO_ANIM;
    }
    else if (asset->animListID && !ent->atbl) {
        animData = xSTFindAsset(asset->animListID, &tmpsize);
        if (animData) {
            U32 animBoneCount = iAnimBoneCount(animData);
            if (!animBoneCount || animBoneCount != iModelNumBones(modelData)) {
#if DEBUG
                const char* name1 = xSTAssetName(asset->modelInfoID);
                const char* name2 = xSTAssetName(asset->animListID);
                if (!name1) name1 = "<unknown>";
                if (!name2) name2 = "<unknown>";
                printf("ERROR:  Bone count mismatch \"%s\" \"%s\"\n", name1, name2);
#endif
                animData = NULL;
            }
        }
    }

    ent->anim = animData;
    ent->animTime = 0.0f;

    zEntReset(ent);

    xEntOpacityInit(&ent->opacity, ent);

    if (candestroy) {
        ent->destructible = NULL;
        U32 size = 0;
        if (ent->model) {
            U32 newid = xStrHashCat(ent->model->modelID, "_destruct");
            xDestructibleAsset* destruct = (xDestructibleAsset*)xSTFindAsset(newid, &size);
            if (destruct) {
                zDestructibleAsset_Init(newid, ent->destructible, ent, ent->asset->modelInfoID);
                ent->moreFlags |= k_MORE_FLAGS_HITTABLE;
            }

            if (ent->destructible) {
                ent->destructible->owner = 0;
                ent->destructible->base_model = ent->model;
                ent->destructible->base_collision = ent->collModel;
                ent->destructible->has_animation = true;

                if (ent->destructible->dstates->animList)
                    ent->anim = *ent->destructible->dstates->animList->animData;

#if DEBUG || RELEASE
                zDestructibleValidate(*ent);
#endif
            }
        }
    }
}

static void zEntSimpleObj_Move(xEnt*, xScene*, F32, xEntFrame*)
{
}

void zEntSimpleObj_CustomMove(xEnt* ent, xScene*, F32, xEntFrame* frame)
{
    xMat4x3Copy(&frame->mat, (xMat4x3*)ent->model->Mat);
}

void zEntSimpleObj_Update(zEntSimpleObj* ent, xScene* sc, F32 dt)
{
    xEntUpdate(ent, sc, dt);

    bool use_world_up = ent->sflags & k_ZENTSIMPLEOBJ_WORLD_UP ? true : false;

    if (ent->sflags & k_ZENTSIMPLEOBJ_FACE_CAMERA)
        zEntSetOrientation(globals.cam->mat, ent->model->Mat, use_world_up);

    if (ent->sflags & k_ZENTSIMPLEOBJ_FACE_PLAYER)
        zEntSetOrientation(CURPLAYERS[0]->frame->mat, ent->model->Mat, use_world_up);

    if (ent->destructible)
        zDestructibleAsset_Update(ent, ent->destructible, sc, dt);

    if (ent->anim && !(ent->sflags & k_ZENTSIMPLEOBJ_REACTIVE)) {
        if (ent->model && !(ent->model->Flags & ModelInstance_NoRender)) {
            F32 duration = iAnimDuration(ent->anim);
            ent->animTime += dt;
            if (ent->animTime >= duration)
                ent->animTime -= duration;
            xQuat* q0 = (xQuat*)g_iAnim_workBuffer;
            xVec3* t0 = (xVec3*)(q0 + IANIM_MAX_BONES + 1);
            iAnimEval(ent->anim, ent->animTime, 0, t0, q0);
            iModelAnimMatrices(ent->model->Data, q0, t0, ent->model->Mat + 1);
        }
    }

    if (ent->model && !(ent->model->Pipe.Flags & eFORCEOPAQUE_MASK))
        xEntOpacityUpdate(&ent->opacity, ent, dt);
}

void zEntSimpleObj_Setup(zEntSimpleObj* ent)
{
    xASSERT_L(1074, ent);

    if (ent->model)
        zEntSetup(ent);

    if (ent->destructible && !ent->destructible->base_collision && ent->collModel)
        ent->destructible->base_collision = ent->collModel;
}

void zEntSimpleObj_Save(zEntSimpleObj* ent, xSerial* s)
{
    zEntSave(ent, s);

    xASSERT_L(1098, ent);
    xASSERT_L(1099, s);
}

void zEntSimpleObj_Load(zEntSimpleObj* ent, xSerial* s)
{
    zEntLoad(ent, s);

    xASSERT_L(1117, ent);
    xASSERT_L(1118, s);
}

void zEntSimpleObj_ReReset(zEntSimpleObj* ent, xScene*)
{
    U32 size = 0;
    if (ent->destructible && ent->model)
        zDestructibleAsset_ReReset(ent->destructible, ent);
}

void zEntSimpleObj_Reset(zEntSimpleObj* ent, xScene*)
{
    if (zReactiveIsReactive(*ent)) {
        S32 asdf = 1234;
    }

    U32 size = 0;
    if (ent->destructible && ent->model) {
        RpAtomic* imodel = (RpAtomic*)xSTFindAsset(ent->destructible->base_modelID);
        if (imodel) {
            xLightKit* pLightKit = ent->model->LightKit;

#if DEBUG || RELEASE
            static U32 entToCheck = HASH_S01_TERMINAL_SIMP_04;
            if (ent->id == entToCheck) {
                S32 asdf = 1234;
            }
#endif

            xSurface* surfaces[MAX_ENT_SURFS];
            S32 i, j;
            xModelInstance* model;

            if (ent->model) {
                i = 0;
                for (model = ent->model; model && i < MAX_ENT_SURFS; model = model->Next, i++) {
                    surfaces[i] = model->Surf;
                    xASSERT_FMT_L(1170, i < MAX_ENT_SURFS,
                                  "The max number of surface that %s can have is %d.\nOnly the first %d will be saved and restored!", xSTAssetName(ent->id), MAX_ENT_SURFS, MAX_ENT_SURFS);
                }
            }

            xASSERT_L(1177, ent->destructible->base_model != NULL);

            zDestructibleFixBaseModelPointers(*ent);

            ent->model = xEntLoadModel(NULL, imodel, ent->destructible->base_model);

            j = 0;
            for (model = ent->model; model && i < MAX_ENT_SURFS; model = model->Next, j++) {
                xASSERT_FMT_L(1188, (i > 0),
                              "No surface found for Model 0x%08x!\n This will crash the game ", ent->id);
                S32 k = i - 1;

                if (j > k) {
                    iprintf(
                        "Number of surfaces found for Model 0x%08x \nis less than found in the base model( destructible stuff )!\n This will not crash the game but ask for programmer's help ", ent->id);
                }
                if (j <= k)
                    model->Surf = surfaces[j];
                else
                    model->Surf = surfaces[k];
            }

            xASSERT_L(1204, ent->model != NULL);

            xModelSetLightKit(ent->model, pLightKit, 0.0f);

            ent->model->Flags &= (U16)~ModelInstance_NoRender;
            ent->model->modelID = ent->destructible->base_modelID;

            xBoxForModelLocal(ent->bound.box.box, ent->model, true);
            ent->bound.mat = (xMat4x3*)ent->model->Mat;
            xQuickCullForBound(&ent->bound.qcd, &ent->bound);
            xBoundUpdate(&ent->bound);
            zGridUpdateEnt(ent);
        }

        if (ent->destructible) {
            zDestructibleAsset_Reset(ent->destructible, ent);
            ent->destructible->base_model = ent->model;
            ent->destructible->base_collision = ent->collModel;
            ent->destructible->has_animation = true;

            if (ent->destructible->dstates->animList)
                ent->anim = *ent->destructible->dstates->animList->animData;
        }
    }

    if (ent->model)
        ent->bound.mat = (xMat4x3*)ent->model->Mat;
    else
        return;

    ent->pflags = 0;

    zEntReset(ent);

    if (ent->sasset->flags & 0x8)
        ent->sflags |= 0x80;
    if (ent->sasset->flags & k_XSIMPLEOBJASSET_FACE_CAMERA)
        ent->sflags |= k_ZENTSIMPLEOBJ_FACE_CAMERA;
    if (ent->sasset->flags & k_XSIMPLEOBJASSET_FACE_PLAYER)
        ent->sflags |= k_ZENTSIMPLEOBJ_FACE_PLAYER;
    if (ent->sasset->flags & k_XSIMPLEOBJASSET_WORLD_UP)
        ent->sflags |= k_ZENTSIMPLEOBJ_WORLD_UP;
    CollisionReset(ent);

    ent->move = NULL;
    ent->update = (xEntUpdateCallback)zEntSimpleObj_Update;
    ent->eventFunc = zEntSimpleObjEventCB;
    ent->render = zEntSimpleObj_Render;
    if (!zReactiveIsReactive(*ent))
        ent->animTime = 0.0f;

    xGridRemove(&ent->gridb);

    if (ent->bupdate) {
        ent->bupdate(ent, (xVec3*)&ent->model->Mat->pos);
    } else {
        xEntDefaultBoundUpdate(ent, (xVec3*)&ent->model->Mat->pos);
    }

    xEntOpacityInit(&ent->opacity, ent);

    if ((ent->driver && !ent->move) || ent->moreFlags & k_MORE_FLAGS_THROWABLE) {
        ent->move = zEntSimpleObj_Move;
        ent->pflags |= k_XENT_IS_MOVING;
        ent->frame->mat = *(xMat4x3*)ent->model->Mat;
    }

    if (ent->smgr)
        iModelWorldBoundSphere(ent->model->Data, ent->model->Mat, &ent->smgr->worldBound);
}

void zEntSimpleObjEventCB(xBase* from, xBase* to, U32 toEvent, const F32* toParam, xBase* toParamWidget,
                          U32 toParamWidgetID)
{
    xASSERT_L(1322, to);

    zEntSimpleObj* s = (zEntSimpleObj*)to;

    xASSERT_L(1327, s->baseType == eBaseTypeStatic || s->baseType == eBaseTypeTrackPhysics ||
                        s->baseType == eBaseTypeRubbleChunk || s->baseType == eBaseTypeCarryableObject);

    if (s->destructible && from != to)
        zDestructibleAsset_EventCB(to, from, s->destructible, toEvent, toParam, toParamWidget, toParamWidgetID);
    switch (toEvent) {
    case eEventVisible:
    case eEventFastVisible:
        xEntShow(s);
        break;

    case eEventInvisible:
    case eEventFastInvisible:
        xEntHide(s);
        break;

    case eEventCollision_Visible_On:
        CollisionOn(s);
        xEntShow(s);
        xGridRemove(&s->gridb);
        if (s->bupdate)
            s->bupdate(s, (xVec3*)&s->model->Mat->pos);
        else
            xEntDefaultBoundUpdate(s, (xVec3*)&s->model->Mat->pos);
        break;

    case eEventCollisionOn:
        CollisionOn(s);
        if (s->bupdate) {
            s->bupdate(s, (xVec3*)&s->model->Mat->pos);
        } else {
            xEntDefaultBoundUpdate(s, (xVec3*)&s->model->Mat->pos);
        }
        break;

    case eEventCollisionReset:
        CollisionReset(s);
        if (s->bupdate) {
            s->bupdate(s, (xVec3*)&s->model->Mat->pos);
        } else {
            xEntDefaultBoundUpdate(s, (xVec3*)&s->model->Mat->pos);
        }
        break;

    case eEventCollision_Visible_Off:
        s->collType = k_XENT_COLLTYPE_NONE;
        s->chkby &= (U8)~(k_XENT_COLLTYPE_NPC | k_XENT_COLLTYPE_PC | k_XENT_COLLTYPE_INHIBIT);
        xEntHide(s);
        break;

    case eEventCollisionOff:
        s->collType = k_XENT_COLLTYPE_NONE;
        s->chkby = k_XENT_COLLTYPE_NONE;
        if (s->bupdate) {
            s->bupdate(s, (xVec3*)&s->model->Mat->pos);
        } else {
            xEntDefaultBoundUpdate(s, (xVec3*)&s->model->Mat->pos);
        }
        break;

    case eEventCameraCollideOn:
        zCollGeom_CamEnable(s);
        break;
    case eEventCameraCollideOff:
        zCollGeom_CamDisable(s);
        break;

    case eEventReset:
    case eEventDebugReset:
        zEntSimpleObj_Reset(s, globals.sceneCur);
        break;

    case eEventSceneBegin:
        if (s->model) {
            s->bupdate(s, (xVec3*)&s->model->Mat->pos);
            s->bupdate(s, (xVec3*)&s->model->Mat->pos);
        }
        break;
    case eEventAnimPlay:
    case eEventAnimPlayLoop:
    case eEventAnimStop:
    case eEventAnimPause:
    case eEventAnimResume:
    case eEventAnimTogglePause:
    case eEventAnimPlayRandom:
    case eEventAnimPlayMaybe:
        zEntAnimEvent(s, toEvent, toParam);
        break;

    case eEventSetSkyDome:
        xSkyDome_AddEntity(s, toParam[0], toParam[1], toParam[2] == 0.0f, toParam[3]);
        break;

    case eEventSetGoo:
        zGooAdd(s, toParam[0], toParam[1]);
        break;
    case eEventGooSetWarb:
        zFXGooEventSetWarb(s, toParam);
        break;

    case eEventGooSetFreezeDuration:
        zFXGooEventSetFreezeDuration(s, toParam[0]);
        break;

    case eEventGooMelt:
        zFXGooEventMelt(s);
        break;

    case eEventLaunchShrapnel: {
        zShrapnelAsset* shrap = (zShrapnelAsset*)toParamWidget;
        if (shrap && shrap->initCB)
            shrap->initCB(shrap, s->model, NULL, NULL, NULL);
        break;
    }

    case eEventDestroy:
        if (s->driver) {
            s->driver->driving_count--;
            s->driver = NULL;
        }
        break;

    case eEventSetOpacity:
        if (toParam[0] < 0.0f || toParam[0] > 1.0f)
            break;
        if (toParam[1] <= 0.0f)
            break;
        if (!s->model) {
            xFAIL_FMT_L(1500,
                        "Set Opacity Event Sent to %s but this entity has no model. This event will be ignored.", xSTAssetName(s->asset->id));
            break;
        }
        s->opacity.startAlpha = s->model->Alpha;
        s->opacity.endAlpha = toParam[0];
        s->opacity.deltaOpacity = (toParam[0] - s->model->Alpha) / toParam[1];

        s->opacity.oldPipeFlags = s->model->Pipe.Flags & ePIPEZBUFFER_DISABLE;
        s->opacity.oldPipeFlags |= s->model->Pipe.Flags & ePIPEZBUFFER_ZFIRST;
        s->model->Pipe.Flags |= ePIPEZBUFFER_DISABLE;
        s->model->Pipe.Flags &= ~ePIPEZBUFFER_ZFIRST;
        break;

    case eEventSetLightKit:
        xModelSetLightKit(s->model, (xLightKit*)toParamWidget, toParam[0]);
        break;

    case eEventSetUpdateDistance:
        if (globals.updateMgr) {
            if (toParam[0] <= 0.0f) {
                xUpdateCull_SetCB(globals.updateMgr, s, xUpdateCull_AlwaysTrueCB, NULL);
            } else {
                FloatAndVoid dist;
                dist.f = xsqr(toParam[0]);
                xUpdateCull_SetCB(globals.updateMgr, s, xUpdateCull_DistanceSquaredCB, dist.v);
            }
        }
        break;

    case eEventThrow:
        if (!z::toss::find(s))
            z::toss::Add(z::toss(s, (pointer_asset*)toParamWidget, toParam[0], toParam[1], toParam[2], from));
        break;

    case eEventLaunchGrub: {
        xVec3* offset = (xVec3*)toParam;
        break;
    }

    case eEventLaunchTGrub: {
        xVec3* offset = (xVec3*)toParam;
        break;
    }

    case eEventSmashMePleaseOn:
        s->miscflags |= k_MISC_FLAGS_SMASH_ME_PLEASE;
        break;

    case eEventSmashMePleaseOff:
        s->miscflags &= (U8)~k_MISC_FLAGS_SMASH_ME_PLEASE;
        break;

    case eEventObjectNPCCollisionOn: {
        zMeshCircle* circle = zNavigationMesh::FindMeshCircleForEnt(s);
        if (circle)
            circle->SetActivate(true, toParam[0]);
        break;
    }

    case eEventObjectNPCCollisionOff: {
        zMeshCircle* circle = zNavigationMesh::FindMeshCircleForEnt(s);
        if (circle)
            circle->SetActivate(false, toParam[0]);
        break;
    }

    case eEventSetMagneticOn:
        xEntSetMagnetic(s, true);
        break;

    case eEventSetMagneticOff:
        xEntSetMagnetic(s, false);
        break;

    case eEventContextFX:
        zContextObjectManager::AddEntFX(s);
        break;
    case eEventHit:
    case eEventConnectToChild:
        break;
    default:
        DBprintf(DBML_VDBG, "zEntSimpleObj: Unknown event %d\n", toEvent);
        break;
    }
    return;
}

void zEntSimpleObj_MoveUpdate(zEntSimpleObj* object)
{
    if (object->smgr)
        iModelWorldBoundSphere(object->model->Data, object->model->Mat, &object->smgr->worldBound);
}
