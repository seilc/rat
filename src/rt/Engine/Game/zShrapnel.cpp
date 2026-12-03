#include "xCommon.h"
#include "zShrapnel.h"

#include "xClumpColl.h"
#include "xCollideSweptSphere.h"
#include "xDebugTweak.h"
#include "xDraw.h"
#include "xFX.h"
#include "xFile.h"
#include "xFont.h"
#include "xLight.h"
#include "xMath.h"
#include "xMemMgr.h"
#include "xModel.h"
#include "xRand.h"
#include "xScreenWarp.h"
#include "xString.h"
#include "xstransvc.h"
#include "zAutoTweak.h"
#include "zEnv.h"
#include "zFire.h"
#include "zGlobals.h"
#include "zHashes.h"
#include "zLightning.h"
#include "zParEmitter.h"
#include "zPlayer.h"
#include "zRocket.h"
#include "zScene.h"

#include "decomp.h"

#include <string.h>

#define MAX_FRAGS 150

struct zShrapnelInitTable
{
    char* name;
    zShrapnelInitCallback initCB;
    U32 ID;
};

struct zShrapnelParentList
{
    U32 parentID;
    xModelInstance* parentModel;
};

namespace
{
xTWEAKABLE bool GOO_DRAW_BOUNDING_SPHERE = false;
xTWEAKABLE F32 GOO_SLIDE_Y_THRESHOLD = 0.7f;
xTWEAKABLE F32 GOO_DECAL_EMIT_TIME = 1.0f;
xTWEAKABLE F32 GOO_DECAL_SCALE = 0.8f;
xTWEAKABLE F32 GOO_STICK_TIME = 0.7f;
xTWEAKABLE F32 GOO_FADE_TIME = 4.0f;
xTWEAKABLE F32 GOO_FADE_DELAY = 0.2f;
xTWEAKABLE F32 GOO_SLIDE_ACCEL = 0.1f;
xTWEAKABLE F32 GOO_MAX_SLIDE_SPEED = 0.7f;
xTWEAKABLE F32 GOO_FLY_GRAVITY = 6.0f;
} // namespace

static xMat4x3 tmpMat;
static S32 sNumActiveFrags;
static zFrag sFragPool[MAX_FRAGS];
static zFrag sFirstFreeFrag;
static zFrag sFirstActiveFrag;
static zFrag sProjectileList;
static zFrag sLightningList;
static zFrag sParticleList;
static zFrag sSoundList;
static zFrag sExplosionList;
static zFrag sDistortionList;
static zFrag sGooList;
xTWEAKABLE F32 cFragThrottleCeiling = 150.0f;
xTWEAKABLE F32 cFragThrottleThresholdPercent = 0.5f;
static LightningAdd sLightningAddInfo;
static zShrapnelInitTable sShrapnelTable[] = { { NULL, NULL, 0 } };

static void zFrag_DefaultExplosionUpdate(zFrag* frag, F32 dt);
static void zFrag_ExplosionManager(F32 dt);
static void zFrag_DefaultDistortionUpdate(zFrag* frag, F32 dt);
static void zFrag_DefaultFireUpdate(zFrag* frag, F32 dt);
static xLight* zFrag_InitLight(zFragLightInfo& lightInfo, F32 lifetime);
static void zFrag_FreeLight(xLight* light);
static void zFrag_UpdateLightIntensity(xLight* light, const zFragLightInfo& info, F32 lifetime);
static void zFrag_DefaultLightUpdate(zFrag* frag, F32 dt);
static void zFrag_DistortionManager(F32 dt);
static void zFrag_DefaultGooUpdate(zFrag* frag, F32 dt);
static void zFrag_GooManager(F32 dt);

// UNUSED: needed to match (speculative code)
static void drawParabola(xVec3* initPos, xVec3* initVel, F32 g, F32 minT, F32 maxT)
{
    xVec3 lastPos, currPos;
    F32 param;

    xVec3Copy(&lastPos, initPos);
    lastPos.AddScale(*initVel, minT);
    lastPos.y -= 0.5f * g * minT * minT;

    for (param = minT + 0.1f; param < maxT; param += 0.1f) {
        xVec3Copy(&currPos, initPos);
        currPos.AddScale(*initVel, param);
        currPos.y -= 0.5f * g * param * param;
        xDrawLine(&lastPos, &currPos);
        xVec3Copy(&lastPos, &currPos);
    }

    xVec3Copy(&currPos, initPos);
    currPos.AddScale(*initVel, maxT);
    currPos.y -= 0.5f * g * maxT * maxT;
    xDrawLine(&lastPos, &currPos);
}

inline void zFrag_CheckDuplicateModel(const zFrag*)
{
}

#if DEBUG || RELEASE
void zFrag_Throttler_AddTweaks(const char* prefix)
{
    zAUTOTWEAK(prefix, "Max Frags", &cFragThrottleCeiling, 15, MAX_FRAGS, NULL, NULL, 2);
    zAUTOTWEAK(prefix, "Threshold Percent", &cFragThrottleThresholdPercent, 0.1f, 1.0f, NULL, NULL, 2);
    xAUTOTWEAK(prefix, "sNumActiveFrags", &sNumActiveFrags, 0, MAX_FRAGS, NULL, NULL, 1, true);
}
#endif

bool zFrag_Throttler_Permission(zFragType type)
{
    S32 cFragThrottleThreshold = cFragThrottleCeiling * cFragThrottleThresholdPercent;

    if (sNumActiveFrags <= cFragThrottleThreshold) {
        return true;
    }

    if (type == eFragExplosion) {
        return true;
    }

    if (type == eFragSound) {
        return true;
    }

    F32 range = cFragThrottleCeiling - cFragThrottleThreshold;
    F32 t = sNumActiveFrags - cFragThrottleThreshold;
    if (t > range)
        t = range;
    F32 probability = 1.0f - t / range;
    return xrand_RandomChance(probability);
}

zFrag* zFrag_Alloc(zFragType type, bool useThrottling)
{
    if (sNumActiveFrags >= cFragThrottleCeiling) {
        if (sNumActiveFrags == MAX_FRAGS) {
            xASSERT_L(290, sFirstFreeFrag.next == NULL);
        }
        return NULL;
    }

    xASSERT_L(296, sFirstFreeFrag.next != NULL);
    if (useThrottling && !zFrag_Throttler_Permission(type)) {
        return NULL;
    }

    zFrag* result = sFirstFreeFrag.next;

    if (result->prev) result->prev->next = result->next;
    if (result->next) result->next->prev = result->prev;

    result->next = sFirstActiveFrag.next;
    result->prev = &sFirstActiveFrag;

    if (result->next) result->next->prev = result;
    if (result->prev) result->prev->next = result;

    sNumActiveFrags++;
    result->type = type;

    return result;
}

void zFrag_Free(zFrag* frag)
{
    xASSERT_L(326, frag->type != eFragInactive);
    zFrag_CheckDuplicateModel(frag);

    if (frag->destroy) {
        frag->destroy(frag);
        frag->destroy = NULL;
    }

    frag->type = eFragInactive;

    if (frag->next) frag->next->prev = frag->prev;
    if (frag->prev) frag->prev->next = frag->next;
    sNumActiveFrags--;
    xASSERT_L(341, sNumActiveFrags >= 0);

    frag->next = sFirstFreeFrag.next;
    frag->prev = &sFirstFreeFrag;

    if (frag->next) frag->next->prev = frag;
    if (frag->prev) frag->prev->next = frag;
    zFrag_CheckDuplicateModel(frag);
}

void zShrapnel_GameInit()
{
    S32 i;
    zShrapnelInitTable* curr;

    i = 0;
    curr = sShrapnelTable;
    while (curr->name) {
        curr->ID = xStrHash(curr->name);

        i++;
        curr = &sShrapnelTable[i];
    }

    sLightningAddInfo.type = eLT_Rotating;
    sLightningAddInfo.flags = f_LIGHTNING_NODECAY;
    sLightningAddInfo.total_points = 4;
    sLightningAddInfo.thickness = 0.1f;
    sLightningAddInfo.color = g_YELLOW;
    sLightningAddInfo.rand_radius = 0.25f;
    sLightningAddInfo.arc_height = 0.1f;
    sLightningAddInfo.rot_radius = 0.3f;
    sLightningAddInfo.setup_degrees = 65.0f;
    sLightningAddInfo.move_degrees = 7000.0f;

    zShrapnel_GameInit_Cinematic();
}

void zShrapnel_FragShrapnelSceneInit(zFragShrapnelAsset* asset)
{
    if (asset->shrapnelID) {
        asset->shrapAsset = (zShrapnelAsset*)xSTFindAsset(asset->shrapnelID, NULL);
    }
}

void zShrapnel_ProjectileSceneInit(zFragProjectileAsset* asset)
{
    if (asset->modelInfoID) {
        asset->modelFile = (RpAtomic*)xSTFindAsset(asset->modelInfoID, NULL);
    }

    if (asset->_scaleCurveID) {
        asset->_scaleCurve = NULL;
    }

    if (asset->childID) {
        asset->child = (zShrapnelAsset*)xSTFindAsset(asset->childID, NULL);
    }
}

static z::smoke_trail::smoke_config smoke_config;

void zShrapnel_ParticleSceneInit(zFragParticleAsset* asset)
{
    if (asset->parEmitterID) {
        asset->parEmitter = zParEmitterFind(asset->parEmitterID);
    }

    z::smoke_trail::setup();
    smoke_config = z::smoke_trail::default_config;
    smoke_config.SMOKE_ALPHA_DELTA = -0.3f;
    smoke_config.SMOKE_COLOR = 0.5f;
    smoke_config.SMOKE_EMIT_RATE = 50.0f;
    smoke_config.SMOKE_ROTATION_DELTA_MAX = 1.0f;
    smoke_config.SMOKE_ROTATION_DELTA_MIN = -1.0f;
    smoke_config.START_ALPHA = 0.3f;
    smoke_config.SMOKE_SIZE_DELTA = 1.1f;
    smoke_config.SMOKE_START_SIZE = 0.5f;

#if DEBUG || RELEASE
    z::smoke_trail::add_tweaks("FX|Shrapnel|", &smoke_config);
#endif
}

void zShrapnel_SmokeSceneInit(zFragSmokeAsset* asset)
{
    if (asset->parEmitterID) {
        asset->parEmitter = (zSmokeEmitter*)zSceneFindObject(asset->parEmitterID);
        xASSERT_FMT_L(446, asset->parEmitter, "Could not fine smoke emitter %s for Smoke Frag.", xSTAssetName(asset->parEmitterID));
    }
}

void zShrapnel_GooSceneInit(zFragGooAsset* asset)
{
    if (asset->dropModelInfoID) {
        asset->dropModelFile = (RpAtomic*)xSTFindAsset(asset->dropModelInfoID, NULL);
    }

    if (asset->splatModelInfoID) {
        asset->splatModelFile = (RpAtomic*)xSTFindAsset(asset->splatModelInfoID, NULL);
    }

    if (asset->splatSndID) {
        asset->splatSnd = (zShrapnelAsset*)xSTFindAsset(asset->splatSndID, NULL);
    }

    xTWEAK_BOOL("FX|Shrapnel|Goo|DrawBoundingSphere", &GOO_DRAW_BOUNDING_SPHERE, NULL, NULL, 0);
}

void zShrapnel_SetShrapnelAssetInitCB(zShrapnelAsset* sasset)
{
    S32 i; zShrapnelInitTable* curr;
    sasset->initCB = zShrapnel_DefaultInit;
    curr = sShrapnelTable; i = 0;
    while (curr->name) {
        if (curr->ID == sasset->shrapnelID) {
            sasset->initCB = curr->initCB;
            break;
        }

        i++;
        curr = &sShrapnelTable[i];
    }
}

void zShrapnel_SceneInit(zScene*)
{
    S32 i;

    sFirstActiveFrag.next = NULL;
    sFirstFreeFrag.next = &sFragPool[0];
    sFragPool[0].type = eFragInactive;
    for (i = 1; i < MAX_FRAGS; i++) {
        sFragPool[i - 1].next = &sFragPool[i];
        sFragPool[i].prev = &sFragPool[i - 1];
        sFragPool[i].type = eFragInactive;
    }
    sFragPool[0].prev = &sFirstFreeFrag;

    sFragPool[MAX_FRAGS - 1].next = NULL;

    sNumActiveFrags = 0;
    sProjectileList.next = NULL;
    sLightningList.next = NULL;
    sParticleList.next = NULL;
    sSoundList.next = NULL;
    sExplosionList.next = NULL;
    sDistortionList.next = NULL;
    sGooList.next = NULL;

#if DEBUG || RELEASE
    zFrag_Throttler_AddTweaks("FX|Shrapnel|Throttle|");
#endif

    zShrapnel_SceneInit_Cinematic();

    S32 numShrapnel = xSTAssetCountByType('SHRP'), j;

    for (i = 0; i < numShrapnel; i++) {
        zShrapnelAsset* sa = (zShrapnelAsset*)xSTFindAssetByType('SHRP', i, NULL);

        zShrapnel_SetShrapnelAssetInitCB(sa);

        zFragAsset* fa = (zFragAsset*)(sa + 1);
        j = 0;
        while (j < sa->fassetCount) {
            switch (fa->type) {
            case eFragProjectile:
            {
                zFragProjectileAsset* projAss = (zFragProjectileAsset*)fa;
                zShrapnel_ProjectileSceneInit(projAss);
                fa = (zFragAsset*)(projAss + 1);
                break;
            }
            case eFragParticle:
            {
                zFragParticleAsset* partAss = (zFragParticleAsset*)fa;
                zShrapnel_ParticleSceneInit(partAss);
                fa = (zFragAsset*)(partAss + 1);
                break;
            }
            case eFragSound:
            {
                zFragSoundAsset* soundAss = (zFragSoundAsset*)fa;
                fa = (zFragAsset*)(soundAss + 1);
                break;
            }
            case eFragLightning:
            {
                zFragLightningAsset* lightAss = (zFragLightningAsset*)fa;
                fa = (zFragAsset*)(lightAss + 1);
                break;
            }
            case eFragExplosion:
            {
                zFragExplosionAsset* ass = (zFragExplosionAsset*)fa;
                fa = (zFragAsset*)(ass + 1);
                break;
            }
            case eFragDistortion:
            {
                zFragDistortionAsset* ass = (zFragDistortionAsset*)fa;
                fa = (zFragAsset*)(ass + 1);
                break;
            }
            case eFragFire:
            {
                zFragFireAsset* ass = (zFragFireAsset*)fa;
                fa = (zFragAsset*)(ass + 1);
                break;
            }
            case eFragLight:
            {
                zFragLightAsset* ass = (zFragLightAsset*)fa;
                fa = (zFragAsset*)(ass + 1);
                break;
            }
            case eFragSmoke:
            {
                zFragSmokeAsset* ass = (zFragSmokeAsset*)fa;
                zShrapnel_SmokeSceneInit(ass);
                fa = (zFragAsset*)(ass + 1);
                break;
            }
            case eFragGoo:
            {
                zFragGooAsset* ass = (zFragGooAsset*)fa;
                zShrapnel_GooSceneInit(ass);
                fa = (zFragAsset*)(ass + 1);
                break;
            }
            case eFragShrapnel:
            {
                zFragShrapnelAsset* shrapAss = (zFragShrapnelAsset*)fa;
                zShrapnel_FragShrapnelSceneInit(shrapAss);
                fa = (zFragAsset*)(shrapAss + 1);
                break;
            }
            default:
                xFAIL_MSG_L(617, "Unsupported frag type was packed. This usually means there is a mismatch between your engine and editor. Get latest of both and repack");
                break;
            }

            j++;
        }
    }
}

void zShrapnel_Update(F32 dt)
{
    CheckModelsInFreeList();

    if (!sNumActiveFrags) {
        return;
    }

    zFrag* curr = sFirstActiveFrag.next;
    zFrag* next;

    while (curr) {
        next = curr->next;
        if (curr->delay > 0.0f) {
            curr->delay -= dt;
        } else if (curr->update) {
            curr->update(curr, dt);
        }

        curr = next;
    }

    if (sProjectileList.next) {
        zFrag_ProjectileManager(dt);
    }

    if (sLightningList.next) {
        zFrag_LightningManager(dt);
    }

    if (sParticleList.next) {
        zFrag_ParticleManager(dt);
    }

    if (sSoundList.next) {
        zFrag_SoundManager(dt);
    }

    if (sExplosionList.next) {
        zFrag_ExplosionManager(dt);
    }

    if (sDistortionList.next) {
        zFrag_DistortionManager(dt);
    }

    if (sGooList.next) {
        zFrag_GooManager(dt);
    }

    CheckModelsInFreeList();
}

void zShrapnel_Reset()
{
    if (sNumActiveFrags) {
        zFrag* frag = sProjectileList.next;
        while (frag) {
            zFrag* next = frag->next;
            if (frag->info.projectile.model) {
                zFrag_CheckDuplicateModel(frag);
                xModelInstanceFree_L(frag->info.projectile.model, true, 684);
                frag->info.projectile.model = NULL;
            }

            zFrag_Free(frag);
            frag = next;
        }
    }
}

void zShrapnel_Render()
{
    if (sNumActiveFrags) {
        if (sProjectileList.next) {
            zFrag_ProjectileRenderer();
        }

        if (sGooList.next) {
            zFrag_GooRenderer();
        }
    }
}

void zShrapnel_DefaultInit(zShrapnelAsset* shrap, xModelInstance* parent, xVec3* initOffset, xVec3* initVel,
                           zShrapnelFragCallback cb)
{
    zShrapnelParentList* plist;
    zFrag* frag;
    zFragAsset* fasset;
    S32 i, j, k;

    plist = (zShrapnelParentList*)xMEMPUSHTEMP_L(shrap->fassetCount * sizeof(zShrapnelParentList), 0, 741);

    fasset = (zFragAsset*)(shrap + 1);
    for (i = 0; i < shrap->fassetCount; i++) {
        frag = zFrag_Alloc(fasset->type, true);
        if (frag) {
            for (j = 0; j < 2; j++) {
                if (fasset->parentID[j] == 0) {
                    frag->parent[j] = parent;
                } else {
                    for (k = 0; k < i; k++) {
                        if (fasset->parentID[j] == plist[k].parentID) break;
                    }

                    if (k == i) {
                        xFAIL_MSG_L(756, "Parent frag not initialized beforehand");
                        frag->parent[j] = parent;
                    } else {
                        frag->parent[j] = plist[k].parentModel;
                    }
                }
            }

            if (!zFrag_DefaultInit(frag, fasset)) {
                xMEMPOPTEMP(plist);
                return;
            }

            plist[i].parentID = fasset->id;
            if (frag->type == eFragInactive) {
                plist[i].parentModel = parent;
            } else if (fasset->type == eFragProjectile) {
                plist[i].parentModel = frag->info.projectile.model;
                if (initVel && !(((zFragProjectileAsset*)fasset)->flags & k_ZFRAGPROJECTILEASSET_IGNORE_SPAWN_VELOCITY)) {
                    xVec3AddTo(&frag->info.projectile.path.initVel, initVel);
                }
                if (initOffset) {
                    xVec3AddTo(&frag->info.projectile.path.initPos, initOffset);
                }
            } else {
                plist[i].parentModel = frag->parent[0];
            }

            if (cb) {
                cb(frag, fasset);
            }
        }

        switch (fasset->type) {
        case eFragProjectile:
            fasset = (zFragAsset*)((zFragProjectileAsset*)fasset + 1);
            break;
        case eFragParticle:
            fasset = (zFragAsset*)((zFragParticleAsset*)fasset + 1);
            break;
        case eFragSound:
            fasset = (zFragAsset*)((zFragSoundAsset*)fasset + 1);
            break;
        case eFragLightning:
            fasset = (zFragAsset*)((zFragLightningAsset*)fasset + 1);
            break;
        case eFragExplosion:
            fasset = (zFragAsset*)((zFragExplosionAsset*)fasset + 1);
            break;
        case eFragDistortion:
            fasset = (zFragAsset*)((zFragDistortionAsset*)fasset + 1);
            break;
        case eFragFire:
            fasset = (zFragAsset*)((zFragFireAsset*)fasset + 1);
            break;
        case eFragLight:
            fasset = (zFragAsset*)((zFragLightAsset*)fasset + 1);
            break;
        case eFragSmoke:
            fasset = (zFragAsset*)((zFragSmokeAsset*)fasset + 1);
            break;
        case eFragGoo:
            fasset = (zFragAsset*)((zFragGooAsset*)fasset + 1);
            break;
        case eFragShrapnel:
            fasset = (zFragAsset*)((zFragShrapnelAsset*)fasset + 1);
            break;
        default:
            xFAIL_MSG_L(832, "Unsupported frag asset type was packed");
            break;
        }
    }

    xMEMPOPTEMP(plist);
}

static zFragProjectileAsset sCinProj;
static zShrapnelFragCallback sCinCB;
static zFrag* sCinFrag;
static RpAtomic* sCinModel;

inline void zShrapnel_GameInit_Cinematic()
{
    sCinProj.type = eFragProjectile;
    sCinProj.id = 0;
    for (S32 i = 0; i < 2; i++) {
        sCinProj.parentID[i] = 0;
    }
    sCinProj.lifetime = 0.0f;
    sCinProj.delay = 0.0f;

    sCinProj.modelInfoID = 0;
    sCinProj.modelFile = NULL;

    sCinProj.launch.type = eFragLocBone;
    xVec3Init(&sCinProj.launch.info.bone.offset, 0.0f, 0.0f, 0.0f);
    sCinProj.launch.info.bone.index = 0;

    sCinProj.vel.type = eFragLocBone;
    xVec3Init(&sCinProj.vel.info.bone.offset, 0.0f, 0.0f, 0.0f);
    sCinProj.vel.info.bone.index = 0;

    sCinProj.bounce = 0.0f;
    sCinProj.maxBounces = -1;
    sCinProj.flags = k_ZFRAGPROJECTILEASSET_HAS_VELOCITY | k_ZFRAGPROJECTILEASSET_HIDDEN;
    sCinProj.childID = 0;
    sCinProj.child = NULL;

    sCinProj.minScale = 1.0f;
    sCinProj.maxScale = 1.0f;
    sCinProj._scaleCurveID = 0;
    sCinProj._scaleCurve = NULL;
    sCinProj.gravity = 0.0f;
}

inline void zShrapnel_SceneInit_Cinematic()
{
    const char* dummyModel = "light_card_b_tl";
    sCinModel = (RpAtomic*)xSTFindAsset(xStrHash(dummyModel), NULL);
}

// UNUSED: needed to match (code from Incredibles GC, TSSM GC, BFBB GC)
static void CinFragCB(zFrag* frag, zFragAsset* asset)
{
    F32 time = frag->delay + frag->lifetime + 1.0f;
    if (time > sCinFrag->lifetime) {
        sCinFrag->lifetime = time;
    }

    if (sCinCB) {
        sCinCB(frag, asset);
    }
}

// UNUSED: needed to match (code from Incredibles GC, TSSM GC, BFBB GC)
void zShrapnel_CinematicInit(zShrapnelAsset* shrap, RpAtomic* cinModel, RwMatrix* animMat, xVec3* initVel,
                             zShrapnelFragCallback cb)
{
    S32 i;

    if (!cinModel || !shrap || !animMat) {
        return;
    }

    zFrag* frag = zFrag_Alloc(eFragProjectile, false);
    zFragProjectile* proj = &frag->info.projectile;

    frag->parent[0] = NULL;
    frag->parent[1] = NULL;

    if (initVel) {
        F32 spd = initVel->length();
        if (spd > 0.1f) {
            proj->axis.Scale(*initVel, 1.0f / spd);
        } else {
            proj->axis = g_Z3;
        }
    } else {
        proj->axis = g_Z3;
    }

    sCinProj.modelFile = cinModel;
    zFrag_DefaultInit(frag, &sCinProj);

    xModelInstance* model = proj->model;
    if (!model) {
        zFrag_Free(frag);
        return;
    }

    model->Data = sCinModel;
    xMat3x3Copy((xMat3x3*)model->Mat, &g_I3);
    xVec3Copy((xVec3*)&model->Mat->pos, (xVec3*)&animMat->pos);
    for (i = 1; i < model->BoneCount; i++) {
        xMat4x3Copy((xMat4x3*)&model->Mat[i], (xMat4x3*)&animMat[i]);
    }

    sCinCB = cb;
    sCinFrag = frag;
    shrap->initCB(shrap, model, initVel, NULL, CinFragCB);
    sCinCB = NULL;
    sCinFrag = NULL;
    sCinProj.modelFile = NULL;
}

void zFragLoc_Setup(zFragLocation* loc, xModelInstance* parent)
{
    if ((loc->type & ~1) == eFragLocTag) {
        iModelTagSetup(&loc->info.tag, parent->Data, loc->info.tag.v.x, loc->info.tag.v.y, loc->info.tag.v.z);
    }
}

static void random_sphere_offset(xVec3& offset, F32 radius)
{
    F32 ang = 2.0f * M_PI * xurand();
    F32 uz = 2.0f * xurand() - 1.0f;
    F32 r = xsqrt(1.0f - xsqr(uz));
    F32 rr = xurand(); rr = 1.0f - rr * rr * rr;
    rr *= radius;
    offset.assign(rr * r * icos(ang), rr * r * isin(ang), rr * uz);
}

void zFragLoc_InitMat(zFragLocation* loc, xMat4x3* mat, xModelInstance* parent, U32 flags)
{
    switch (loc->type & ~1) {
    case eFragLocBone:
    case eFragLocBoneLocal:
    {
        S32 index = loc->info.bone.index;
        if (index > parent->BoneCount) index = 0;
        if (index == 0) {
            xMat4x3 normalizedMat = *(xMat4x3*)parent->Mat;
            normalizedMat.right.safe_normalize(xVec3::m_UnitAxisX);
            normalizedMat.up.safe_normalize(xVec3::m_UnitAxisY);
            normalizedMat.at.safe_normalize(xVec3::m_UnitAxisZ);

            xMat4x3Copy(mat, &normalizedMat);
        } else {
            xMat4x3Mul(mat, (xMat4x3*)&parent->Mat[index], (xMat4x3*)&parent->Mat[0]);
        }
    }
        break;
    case eFragLocTag:
        xMat4x3Identity(mat);
        iModelTagEval(parent->Data, &loc->info.tag, parent->Mat, &mat->pos);
        break;
    }

    xVec3 offset;
    switch (loc->type & ~1) {
    case eFragLocBone:
        if (flags & k_ZFRAGPROJECTILEASSET_WORLD_OFFSETS)
            offset = loc->info.bone.offset;
        else
            xMat3x3RMulVec(&offset, (xMat3x3*)parent->Mat, &loc->info.bone.offset);
        xVec3AddTo(&mat->pos, &offset);
        break;
    case eFragLocBoneLocal:
        xMat3x3RMulVec(&offset, mat, &loc->info.bone.offset);
        xVec3AddTo(&mat->pos, &offset);
        break;
    }

    if (loc->rand_radius > 0.0f) {
        random_sphere_offset(offset, loc->rand_radius);
        mat->pos += offset;
    }
}

void zFragLoc_InitVec(zFragLocation* loc, xVec3* vec, xModelInstance* parent)
{
    xMat4x3 tmpMat;

    switch (loc->type & ~1) {
    case eFragLocBone:
    case eFragLocBoneLocal:
    {
        S32 index = loc->info.bone.index;
        if (index > parent->BoneCount) index = 0;
        if (index == 0) {
            xMat4x3Copy(&tmpMat, (xMat4x3*)parent->Mat);
        } else {
            xMat4x3Mul(&tmpMat, (xMat4x3*)&parent->Mat[index], (xMat4x3*)&parent->Mat[0]);
        }
    }
        break;
    case eFragLocTag:
        iModelTagEval(parent->Data, &loc->info.tag, parent->Mat, vec);
        return;
    }

    xVec3 offset;
    switch (loc->type & ~1) {
    case eFragLocBone:
        xMat3x3RMulVec(&offset, (xMat3x3*)parent->Mat, &loc->info.bone.offset);
        xVec3AddTo(&tmpMat.pos, &offset);
        break;
    case eFragLocBoneLocal:
        xMat3x3RMulVec(&offset, &tmpMat, &loc->info.bone.offset);
        xVec3AddTo(&tmpMat.pos, &offset);
        break;
    }

    xVec3Copy(vec, &tmpMat.pos);

    if (loc->rand_radius > 0.0f) {
        random_sphere_offset(offset, loc->rand_radius);
        *vec += offset;
    }
}

void zFragLoc_InitDir(zFragLocation* loc, xVec3* vec, xModelInstance* parent)
{
    switch (loc->type & ~1) {
    case eFragLocBone:
        xMat3x3RMulVec(vec, (xMat3x3*)parent->Mat, &loc->info.bone.offset);
        break;
    case eFragLocBoneLocal:
    {
        S32 index = loc->info.bone.index;
        if (index > parent->BoneCount) index = 0;
        if (index == 0) {
            xMat4x3Copy(&::tmpMat, (xMat4x3*)parent->Mat);
            xMat3x3RMulVec(vec, (xMat3x3*)parent->Mat, &loc->info.bone.offset);
        } else {
            xMat4x3 tmpMat;
            xMat4x3Mul(&tmpMat, (xMat4x3*)&parent->Mat[index], (xMat4x3*)&parent->Mat[0]);
            xMat3x3RMulVec(vec, &tmpMat, &loc->info.bone.offset);
        }
    }
        break;
    case eFragLocTag:
        iModelTagEval(parent->Data, &loc->info.tag, parent->Mat, vec);
        break;
    }
}

struct ParabolaData
{
    zFragProjectile* proj;
    xVec3 N;
    F32 d;
};

// UNUSED: needed to match (speculative code)
static S32 parabolaEnvFunc(xClumpCollBSPTriangle* triangles, void* data)
{
    xASSERT(triangles);
    xASSERT(data);

    ParabolaData* pd = (ParabolaData*)data;
    zFragProjectile* proj = pd->proj;

    do {
        if (xClumpColl_IsCollidableTriangle(triangles->flags)) {
            xVec3 *v0, *v1, *v2;
            U8 tester;
            F32 a, b, c, det;
            xVec3 v1p, v2p, N;
            F32 pdist, t1, t2;
            xVec3 s1, s2;
            F32 c1, c2, c0, d11, d12, d22, p1, p2;
            xVec3 pp;

            v0 = (xVec3*)&triangles->v.p[0];
            if (triangles->flags & 0x2) {
                v1 = (xVec3*)&triangles->v.p[2];
                v2 = (xVec3*)&triangles->v.p[1];
            } else {
                v1 = (xVec3*)&triangles->v.p[1];
                v2 = (xVec3*)&triangles->v.p[2];
            }

            tester = 0;
            if (xVec3Dot(&pd->N, v0) - pd->d > 0.0f) tester |= 0x1;
            else tester |= 0x2;
            if (xVec3Dot(&pd->N, v1) - pd->d > 0.0f) tester |= 0x1;
            else tester |= 0x2;
            if (xVec3Dot(&pd->N, v2) - pd->d > 0.0f) tester |= 0x1;
            else tester |= 0x2;

            if ((tester & 0x1) && (tester & 0x2)) {
                t1 = -1.0f;
                t2 = -1.0f;

                xVec3Sub(&v1p, v1, v0);
                xVec3Sub(&v2p, v2, v0);
                xVec3Cross(&N, &v1p, &v2p);
                if (xVec3Normalize(&N, &N)) {
                    pdist = -xVec3Dot(&N, v0);

                    a = 0.5f * (-N.y * proj->path.gravity);
                    b = N.x * proj->path.initVel.x + N.y * proj->path.initVel.y + N.z * proj->path.initVel.z;
                    c = pdist + (N.x * proj->path.initPos.x + N.y * proj->path.initPos.y + N.z * proj->path.initPos.z);

                    if (a < EPSILON && a > -EPSILON) {
                        if (b > EPSILON || b < -EPSILON) {
                            t1 = -c / b;
                        }
                    } else {
                        det = xsqr(b) - 4.0f * a * c;
                        if (det > 0.0f) {
                            t1 = (-b + xsqrt(det)) / (2.0f * a);
                            t2 = (-b - xsqrt(det)) / (2.0f * a);
                        } else if (det == 0.0f) {
                            t1 = -b / a;
                        }
                    }

                    d11 = xVec3Dot(&v1p, &v1p);
                    d12 = xVec3Dot(&v1p, &v2p);
                    d22 = xVec3Dot(&v2p, &v2p);

                    if (t1 >= proj->path.minTime && t1 < proj->path.maxTime && t1 < proj->tColl) {
                        xVec3Copy(&s1, &proj->path.initPos);
                        s1.AddScale(proj->path.initVel, t1);
                        s1.y -= 0.5f * proj->path.gravity * t1 * t1;

                        xVec3Sub(&pp, &s1, v0);
                        p1 = xVec3Dot(&pp, &v1p);
                        p2 = xVec3Dot(&pp, &v2p);

                        c1 = (p1 * d22 - p2 * d12) / (d11 * d22 - xsqr(d12));
                        c2 = (p2 * d11 - p1 * d12) / (d11 * d22 - xsqr(d12));
                        c0 = 1.0f - c1 - c2;

                        if (c1 >= 0.0f && c2 >= 0.0f && c0 >= 0.0f) {
                            proj->tColl = t1;
                        }
                    }

                    if (t2 >= proj->path.minTime && t2 < proj->path.maxTime && t2 < proj->tColl) {
                        xVec3Copy(&s2, &proj->path.initPos);
                        s2.AddScale(proj->path.initVel, t2);
                        s2.y -= 0.5f * proj->path.gravity * t2 * t2;

                        xVec3Sub(&pp, &s2, v0);
                        p1 = xVec3Dot(&pp, &v1p);
                        p2 = xVec3Dot(&pp, &v2p);

                        c1 = (p1 * d22 - p2 * d12) / (d11 * d22 - xsqr(d12));
                        c2 = (p2 * d11 - p1 * d12) / (d11 * d22 - xsqr(d12));
                        c0 = 1.0f - c1 - c2;

                        if (c1 >= 0.0f && c2 >= 0.0f && c0 >= 0.0f) {
                            proj->tColl = t2;
                        }
                    }
                }
            }
        }
    } while (triangles++->flags & 0x1);

    return TRUE;
}

bool zFrag_DefaultInit(zFrag* frag, zFragAsset* fasset)
{
    xASSERT_L(1276, frag);
    xASSERT_L(1277, fasset);

    frag->alivetime = 0.0f;
    frag->lifetime = fasset->lifetime;
    frag->delay = fasset->delay;
    frag->destroy = NULL;
    switch (fasset->type) {
    case eFragProjectile:
    {
        xASSERT_L(1287, frag->type == eFragProjectile);

        zFragProjectileAsset* passet = (zFragProjectileAsset*)fasset;

        frag->info.projectile.fasset = passet;
        frag->update = zFrag_DefaultProjectileUpdate;

        RpAtomic* m = passet->modelFile;
        xASSERT_MSG_L(1298, m, "Failed to locate frag projectile model");
        if (m) {
            frag->info.projectile.model = xModelInstanceAlloc(m, NULL, 0);
            xModelInstanceSetIDSafeDesign_L(1314, frag->info.projectile.model, passet->modelInfoID);
        } else {
            frag->info.projectile.model = NULL;
        }

        if (!frag->info.projectile.model) {
            zFrag_Free(frag);
            return false;
        }

        if (frag->info.projectile.model && frag->parent[0]) {
            zFragProjectile* proj = &frag->info.projectile;
            if ((frag->info.projectile.model->Pipe.Flags & eSRCBLEND_MASK) == (ePIPEBLEND_ONE << eSRCBLEND_SHIFT)) {
                passet->flags |= k_ZFRAGPROJECTILEASSET_ADDITIVE_BLEND;
            }

            xVec3Init(&proj->path.initVel, 0.0f, 0.0f, 0.0f);

            if (!(passet->flags & k_ZFRAGPROJECTILEASSET_DEFER_PATH_SETUP)) {
                zFrag_ProjectileSetupPath(frag, passet);
            }
            if ((frag->info.projectile.model->Pipe.Flags & eLIGHT_MASK) == ePIPELIGHT_PRELIGHTONLY)
                frag->info.projectile.model->LightKit = NULL;
            else
                frag->info.projectile.model->LightKit = CURPLAYERS[0]->model->LightKit;
            frag->info.projectile.alpha = 1.0f;
            frag->info.projectile.numBounces = 0;
            zShrapnel_CalcBounceCoefficients(frag->info.projectile.bounceC1, frag->info.projectile.bounceC2,
                                             proj->fasset->bounce, 0.0f);

            frag->info.projectile.scale = passet->minScale;

            if (passet->_scaleCurve != NULL) {
            }
        }

        if (passet->flags & k_ZFRAGPROJECTILEASSET_HAS_LIGHT) {
            frag->info.projectile.light = zFrag_InitLight(passet->lightInfo, frag->lifetime);
            if (frag->info.projectile.light)
                xLightSetPos(frag->info.projectile.light, (xVec3&)frag->info.projectile.model->Mat->pos);
        } else {
            frag->info.projectile.light = NULL;
        }

        zFrag_CheckDuplicateModel(frag);
        break;
    }
    case eFragLightning:
    {
        xASSERT_L(1374, frag->type == eFragLightning);

        zFragLightningAsset* lasset = (zFragLightningAsset*)fasset;

        frag->info.lightning.fasset = lasset;
        frag->update = zFrag_DefaultLightningUpdate;

        if (frag->parent[0] && frag->parent[1]) {
            zFragLoc_Setup(&lasset->start, frag->parent[0]);
            zFragLoc_Setup(&lasset->end, frag->parent[1]);
        }
        break;
    }
    case eFragParticle:
    {
        xASSERT_L(1397, frag->type == eFragParticle);

        zFragParticleAsset* prasset = (zFragParticleAsset*)fasset;

        frag->info.particle.fasset = prasset;
        frag->info.particle.emit_remaining = 0.0f;
        frag->info.particle.no_last_position = true;
        frag->update = zFrag_DefaultParticleUpdate;

        if (frag->parent[0]) {
            zFragLoc_Setup(&prasset->source, frag->parent[0]);
            zFragLoc_Setup(&prasset->vel, frag->parent[0]);
        }
        break;
    }
    case eFragSound:
    {
        xASSERT_L(1418, frag->type == eFragSound);

        zFragSoundAsset* sasset = (zFragSoundAsset*)fasset;

        frag->info.sound.fasset = sasset;
        frag->update = zFrag_DefaultSoundUpdate;

        if (frag->parent[0]) {
            zFragLoc_Setup(&sasset->source, frag->parent[0]);
        }
        break;
    }
    case eFragExplosion:
    {
        zFragExplosionAsset* easset = (zFragExplosionAsset*)fasset;
        frag->info.explosion.fasset = easset;

        if (!(easset->flags & 0x1)) {
            zFragLoc_Setup(&easset->loc, frag->parent[0]);
            zFragLoc_InitVec(&easset->loc, &frag->info.explosion.initPos, frag->parent[0]);
        }

        frag->update = zFrag_DefaultExplosionUpdate;
        break;
    }
    case eFragDistortion:
        frag->info.distortion.fasset = (zFragDistortionAsset*)fasset;
        frag->update = zFrag_DefaultDistortionUpdate;
        break;
    case eFragFire:
        frag->info.fire.fasset = (zFragFireAsset*)fasset;
        frag->update = zFrag_DefaultFireUpdate;
        break;
    case eFragLight:
    {
        zFragLightAsset* lasset = (zFragLightAsset*)fasset;

        frag->info.light.fasset = lasset;
        frag->update = zFrag_DefaultLightUpdate;

        zFragLoc_Setup(&lasset->loc, frag->parent[0]);

        frag->info.light.light = zFrag_InitLight(lasset->lightInfo, frag->lifetime);
        if (!frag->info.light.light) {
            xFAIL_MSG_L(1468, "Out of Temporary Lights for Frags!!");
            zFrag_Free(frag);
            return false;
        }
        break;
    }
    case eFragSmoke:
    {
        xASSERT_L(1477, frag->type == eFragSmoke);

        zFragSmoke& smokeFrag = frag->info.smoke;
        zFragSmokeAsset* prasset = (zFragSmokeAsset*)fasset;

        if (!prasset->parEmitter) {
            zFrag_Free(frag);
            return false;
        }

        smokeFrag.fasset = prasset;

        smokeFrag.emit_remaining = 0.0f;
        frag->update = zFrag_DefaultSmokeUpdate;

        prasset->parEmitter->prepare_volume(smokeFrag.volume);
        smokeFrag.volume.radius = prasset->radius;

        if (frag->parent[0]) {
            zFragLoc_Setup(&prasset->loc, frag->parent[0]);
        }
        break;
    }
    case eFragGoo:
    {
        zFragGooAsset* gasset = (zFragGooAsset*)fasset;
        zFragGoo* goo = &frag->info.goo;

        goo->fasset = gasset;
        frag->update = zFrag_DefaultGooUpdate;

        RpAtomic* m1 = gasset->dropModelFile;
        xASSERT_MSG_L(1513, m1, "Failed to locate frag goo model");
        if (m1) {
            goo->dropModel = xModelInstanceAlloc(m1, NULL, 0);
            xModelInstanceSetIDSafe_L(1517, goo->dropModel, goo->fasset->dropModelInfoID);
        } else {
            goo->dropModel = NULL;
        }

        if (!goo->dropModel) {
            zFrag_Free(frag);
            return false;
        }

        RpAtomic* m2 = gasset->splatModelFile;
        xASSERT_MSG_L(1530, m2, "Failed to locate frag goo model");
        if (m2) {
            goo->splatModel = xModelInstanceAlloc(m2, NULL, 0);
            xModelInstanceSetIDSafe_L(1534, goo->splatModel, goo->fasset->splatModelInfoID);
        } else {
            goo->splatModel = NULL;
        }

        if (!goo->splatModel) {
            zFrag_Free(frag);
            return false;
        }

        zEnv* zen = globals.sceneCur->zen;
        xEnvAsset* easset = zen->easset;
        xASSERT_L(1548, easset->objectLightKit);
        xModelSetLightKit(goo->dropModel, (xLightKit*)xSTFindAsset(easset->objectLightKit, NULL), 0.0f);
        xModelSetLightKit(goo->splatModel, (xLightKit*)xSTFindAsset(easset->objectLightKit, NULL), 0.0f);

        xEntDriveSimpleInit(&goo->drivenData, (xMat4x3*)goo->splatModel->Mat);

        memset(&goo->decalContext, 0, sizeof(goo->decalContext));

        goo->decalContext.flags = xDecal::emit_context::FLAG_ANIM_COLOR | xDecal::emit_context::FLAG_ANIM_UV;
        goo->decalContext.blend_mode = 0;
        goo->decalContext.curve = NULL;
        goo->decalContext.uv[0].assign(0.0f, 0.0f);
        goo->decalContext.uv[1].assign(1.0f, 1.0f);
        goo->decalContext.texture = (RwTexture*)xSTFindAsset(xStrHash("fx_grub_smear_reg"), NULL);
        goo->decalContext.life = GOO_FADE_TIME;
        goo->decalContext.max_dist = 3.0f;
        goo->decalContext.size.assign(1.0f, 1.0f);

        zFragLoc_InitVec(&gasset->loc, &goo->currentPosition, frag->parent[0]);
        zFragLoc_InitDir(&gasset->vel, &goo->velocity, frag->parent[0]);
        goo->state = ezGooState_Fly;
        goo->t = 0.0f;
        goo->decal_t = 0.0f;
        goo->scale = xrand_RandomFloatRange(gasset->minScale, gasset->maxScale);
        goo->N.assign(0.0f);
        goo->dropModel->Scale.x = goo->scale;
        goo->dropModel->Scale.y = goo->scale;
        goo->dropModel->Scale.z = goo->scale;
        goo->splatModel->Scale.x = 1.0f;
        goo->splatModel->Scale.y = 1.0f;
        goo->splatModel->Scale.z = 1.0f;
        goo->slide = false;
        break;
    }
    case eFragShrapnel:
        frag->info.shrapnel.fasset = (zFragShrapnelAsset*)fasset;
        frag->update = zFrag_DefaultShrapnelUpdate;
        break;
    default:
        xFAIL_MSG_L(1591, "Unknown frag type");
        break;
    }

    zFrag_CheckDuplicateModel(frag);
    return true;
}

void zFrag_DefaultParticleUpdate(zFrag* frag, F32)
{
    zFragParticleAsset* passet = frag->info.particle.fasset;

    zFragLoc_InitVec(&passet->source, &passet->emit.pos, frag->parent[0]);
    zFragLoc_InitDir(&passet->vel, &passet->emit.vel, frag->parent[0]);

    if (frag->prev)
        frag->prev->next = frag->next;
    if (frag->next) {
        frag->next->prev = frag->prev;
    }

    frag->next = sParticleList.next;
    frag->prev = &sParticleList;

    if (frag->prev)
        frag->prev->next = frag;
    if (frag->next)
        frag->next->prev = frag;
}

void zFrag_ParticleManager(F32 dt)
{
    zFrag* frag = sParticleList.next;

    while (frag) {
        zFragParticle* part = &frag->info.particle;
        zFrag* next = frag->next;
        zFragParticleAsset* passet = part->fasset;

        frag->lifetime -= dt;
        frag->alivetime += dt;
        if (frag->lifetime < 0.0f) {
            zFrag_Free(frag);
        } else {
            if (passet->source.type & 1) {
                zFragLoc_InitVec(&passet->source, &passet->emit.pos, frag->parent[0]);
            }

            if (passet->vel.type & 1) {
                zFragLoc_InitDir(&passet->vel, &passet->emit.vel, frag->parent[0]);
            }

            if (passet->parEmitter) {
                xParEmitterEmitCustom(passet->parEmitter, dt, &passet->emit);
            }
        }

        frag = next;
    }
}

void zFrag_ProjectileCollData(zFrag* frag)
{
    xASSERT_L(1705, frag);
    xASSERT_L(1706, frag->type == eFragProjectile);

    frag->info.projectile.tColl = HUGE;

    zFragProjectile* proj = &frag->info.projectile;

    xASSERT_MSG_L(1712, proj->model, "Projectile frag has no model ...");

    F32 radius = proj->model->Data->boundingSphere.radius * proj->scale;
    proj->path.initPos.y -= radius;

    xCollis colls;
    xParabolaHitsEnv(&proj->path, globals.sceneCur->env, &colls);
    if (colls.flags & k_HIT_IT) {
        proj->tColl = colls.dist;
        xVec3Copy(&proj->N, &colls.norm);
    } else {
        proj->tColl = HUGE;
    }

    proj->path.initPos.y += radius;
}

inline void zFrag_ProjectileSetupPath(zFrag* frag, zFragProjectileAsset* passet)
{
    zFragProjectile* proj = &frag->info.projectile;

    zFragLoc_Setup(&passet->launch, frag->parent[0]);

    zFragLoc_InitMat(&passet->launch, (xMat4x3*)proj->model->Mat, frag->parent[0], passet->flags);

    xVec3Copy(&proj->path.initPos, (xVec3*)&proj->model->Mat->pos);

    proj->t = 0.0f;

    if (passet->flags & k_ZFRAGPROJECTILEASSET_INITIAL_ROTATION) {
        xMat3x3 rotMat;
        xVec3 rotVals;
        rotVals.x = DEG2RAD(passet->initRot.info.bone.offset.x);
        rotVals.y = DEG2RAD(passet->initRot.info.bone.offset.y);
        rotVals.z = DEG2RAD(passet->initRot.info.bone.offset.z);
        xMat3x3Euler(&rotMat, &rotVals);
        xMat3x3Mul((xMat3x3*)proj->model->Mat, &rotMat, (xMat3x3*)proj->model->Mat);
    }

    xVec3 baseVel;

    if (passet->flags & k_ZFRAGPROJECTILEASSET_HAS_VELOCITY) {
        zFragLoc_Setup(&passet->vel, frag->parent[0]);

        if (proj->fasset->flags & k_ZFRAGPROJECTILEASSET_WORLD_OFFSETS)
            baseVel = passet->vel.info.bone.offset;
        else
            zFragLoc_InitDir(&passet->vel, &baseVel, frag->parent[0]);

        if (proj->fasset->flags & k_ZFRAGPROJECTILEASSET_RANDOM_VELOCITY) {
            zFragLocation randLoc = passet->velPlusMinus;

            xASSERT_L(1774, (randLoc.type != eFragLocTag) && (randLoc.type != eFragLocTagUpdated));
            randLoc.info.bone.offset.x *= 2.0f * xurand() - 1.0f;
            randLoc.info.bone.offset.y *= 2.0f * xurand() - 1.0f;
            randLoc.info.bone.offset.z *= 2.0f * xurand() - 1.0f;
            zFragLoc_Setup(&randLoc, frag->parent[0]);

            xVec3 randVel;
            if (proj->fasset->flags & k_ZFRAGPROJECTILEASSET_WORLD_OFFSETS)
                randVel = randLoc.info.bone.offset;
            else
                zFragLoc_InitDir(&randLoc, &randVel, frag->parent[0]);
            xVec3AddTo(&baseVel, &randVel);
        }
    } else {
        xVec3Sub(&baseVel, (xVec3*)&proj->model->Mat->pos, (xVec3*)&frag->parent[0]->Mat->pos);

        xVec3SMulBy(&baseVel, 0.25f);
        if (baseVel.y < 0.0f)
            baseVel.y = 0.0f;
        baseVel.y += 3.0f * xurand() + 4.0f;
        baseVel.x += 6.0f * xurand() - 3.0f;
        baseVel.z += 6.0f * xurand() - 3.0f;
    }

    xVec3AddTo(&proj->path.initVel, &baseVel);

    if (proj->fasset->flags & k_ZFRAGPROJECTILEASSET_ORIENT_TO_PATH) {
        xVec3Copy(&proj->axis, &baseVel);
        F32 len2 = xVec3Length2(&proj->axis);
        if (len2 > EPSILON) {
            xVec3SMulBy(&proj->axis, 1.0f / xsqrt(len2));
        } else {
            if (proj->path.gravity < 0.0f)
                xVec3Init(&proj->axis, 0.0f, 1.0f, 0.0f);
            else
                xVec3Init(&proj->axis, 0.0f, -1.0f, 0.0f);
        }

        xVec3 back;
        xVec3Inv(&back, &proj->axis);
        xMat3x3LookVec((xMat3x3*)proj->model->Mat, &back);
    } else if (proj->fasset->flags & k_ZFRAGPROJECTILEASSET_ROTATE_FROM_ASSET) {
        zFragLoc_Setup(&passet->rot, frag->parent[0]);

        zFragLoc_InitDir(&passet->rot, &proj->axis, frag->parent[0]);

        zFragLoc_Setup(&passet->rot, frag->parent[0]);

        zFragLoc_InitDir(&passet->rot, &proj->axis, frag->parent[0]);

        if (proj->fasset->flags & k_ZFRAGPROJECTILEASSET_RANDOM_ROTATION) {
            zFragLocation randLoc = passet->rotPlusMinus;

            xASSERT_L(1834, (randLoc.type != eFragLocTag) && (randLoc.type != eFragLocTagUpdated));
            randLoc.info.bone.offset.x *= 2.0f * xurand() - 1.0f;
            randLoc.info.bone.offset.y *= 2.0f * xurand() - 1.0f;
            randLoc.info.bone.offset.z *= 2.0f * xurand() - 1.0f;
            zFragLoc_Setup(&randLoc, frag->parent[0]);

            xVec3 randAxis;
            zFragLoc_InitDir(&randLoc, &randAxis, frag->parent[0]);

            xVec3AddTo(&proj->axis, &randAxis);
        }

        proj->angVel = xVec3Length(&proj->axis);
        if (proj->angVel > EPSILON) {
            xVec3SMulBy(&proj->axis, 1.0f / proj->angVel);
        } else {
            xVec3Init(&proj->axis, 0.0f, 1.0f, 0.0f);
        }

        proj->angVel = DEG2RAD(proj->angVel);
    } else {
        if (baseVel.x < 0.01f && baseVel.x > -0.01f && baseVel.z < 0.01f && baseVel.z > -0.01f) {
            xVec3Init(&proj->axis, 1.0f, 0.0f, 0.0f);

            proj->angVel = 5.0f;
        } else {
            xVec3Init(&proj->axis, baseVel.z, 0.0f, -baseVel.x);

            proj->angVel = 3.0f * xVec3Normalize(&proj->axis, &proj->axis) + 4.0f;
        }

        proj->angVel *= 0.5f + xurand();
    }

    proj->path.gravity = passet->gravity;
}

void zFrag_DefaultProjectileUpdate(zFrag* frag, F32)
{
    CheckModelsInFreeList();
    zFragProjectileAsset* passet = frag->info.projectile.fasset;

    if (passet->flags & k_ZFRAGPROJECTILEASSET_DEFER_PATH_SETUP) {
        zFrag_ProjectileSetupPath(frag, passet);
    }

    if (passet->flags & k_ZFRAGPROJECTILEASSET_ENV_COLLISION) {
        frag->info.projectile.path.minTime = 0.0f;
        frag->info.projectile.path.maxTime = 1.0f;

        zFrag_ProjectileCollData(frag);
        frag->info.projectile.t = 0.0f;
    }

    if (frag->prev) frag->prev->next = frag->next;
    if (frag->next) frag->next->prev = frag->prev;

    frag->next = sProjectileList.next;
    frag->prev = &sProjectileList;

    if (frag->prev) frag->prev->next = frag;
    if (frag->next) frag->next->prev = frag;
    CheckModelsInFreeList();
}

void zFrag_DeleteProjectile(zFrag* frag)
{
    CheckModelsInFreeList();
    zShrapnelAsset* child = frag->info.projectile.fasset->child;
    if (child && child->initCB) {
        xVec3 finalVel;

        xParabolaEvalVel(&frag->info.projectile.path, &finalVel, frag->info.projectile.t);

        child->initCB(child, frag->info.projectile.model, NULL, &finalVel, NULL);
    }
    if (frag->info.projectile.model) {
        zFrag_CheckDuplicateModel(frag);
        xModelInstanceFree_L(frag->info.projectile.model, true, 1931);
        frag->info.projectile.model = NULL;
    }
    if (frag->info.projectile.light) {
        zFrag_FreeLight(frag->info.projectile.light);
    }
    zFrag_Free(frag);
    CheckModelsInFreeList();
}

void zFrag_ProjectileManager(F32 dt)
{
    CheckModelsInFreeList();
    zFrag* frag = sProjectileList.next;

    while (frag) {
        zFrag_CheckDuplicateModel(frag);

        zFragProjectile* proj;
        zFrag* next = frag->next;

        frag->lifetime -= dt;
        frag->alivetime += dt;

        proj = &frag->info.projectile;
        if (frag->lifetime < 0.0f) {
            zFrag_DeleteProjectile(frag);
        } else if (!(proj->fasset->flags & k_ZFRAGPROJECTILEASSET_FROZEN)) {
            proj->t += dt;

            S32 killed = FALSE;

            if (proj->fasset->flags & k_ZFRAGPROJECTILEASSET_ENV_COLLISION) {
                if (proj->t > proj->tColl) {
                    proj->numBounces++;
                    if (proj->fasset->maxBounces >= 0 && proj->numBounces > proj->fasset->maxBounces) {
                        xVec3Init(&proj->path.initVel, 0.0f, 0.0f, 0.0f);
                        zFrag_DeleteProjectile(frag);
                        killed = TRUE;
                    } else {
                        xParabolaRecenter(&proj->path, proj->tColl);

                        F32 normComp = xVec3Dot(&proj->N, &proj->path.initVel);

                        proj->path.initVel.AddScale(proj->N, proj->bounceC1 * normComp);
                        xVec3SMulBy(&proj->path.initVel, proj->bounceC2);

                        proj->path.initPos.AddScale(proj->path.initVel, proj->t - proj->tColl);
                        proj->path.minTime = 0.0f;
                        proj->path.maxTime = frag->lifetime;

                        if (!(proj->fasset->flags & k_ZFRAGPROJECTILEASSET_ORIENT_TO_PATH)) {
                            xVec3 tanVel;

                            xVec3Cross(&proj->axis, &proj->N, &proj->path.initVel);
                            xVec3Normalize(&proj->axis, &proj->axis);
                            xVec3Copy(&tanVel, &proj->path.initVel);
                            tanVel.AddScale(proj->N, normComp * proj->fasset->bounce);
                            proj->angVel = xVec3Length(&tanVel) / (proj->model->Data->boundingSphere.radius * proj->scale);
                        }

                        zFrag_ProjectileCollData(frag);

                        proj->t = 0.0f;
                    }
                } else if (proj->t > proj->path.maxTime) {
                    proj->path.minTime = proj->path.maxTime;
                    proj->path.maxTime += 1.0f;
                    zFrag_ProjectileCollData(frag);
                }
            }

            if (!killed) {
                if (proj->fasset->minScale != proj->fasset->maxScale || proj->fasset->_scaleCurve) {
                    F32 totalTime = frag->lifetime + frag->alivetime;
                    F32 percent = frag->alivetime / totalTime;

                    F32 minScale = proj->fasset->minScale;
                    F32 maxScale = proj->fasset->maxScale;

                    F32 newScale = percent * (maxScale - minScale) + minScale;
                    if (proj->fasset->_scaleCurve) {
                        (void)proj->fasset->_scaleCurve;
                    }

                    proj->scale = newScale;
                }

                xVec3 oldpos;
                xVec3Copy(&oldpos, (xVec3*)&proj->model->Mat->pos);
                xVec3Copy((xVec3*)&proj->model->Mat->pos, &proj->path.initPos);

                ((xVec3&)proj->model->Mat->pos).AddScale(proj->path.initVel, proj->t);
                proj->model->Mat->pos.y -= 0.5f * proj->path.gravity * proj->t * proj->t;

                if (proj->fasset->flags & k_ZFRAGPROJECTILEASSET_ORIENT_TO_PATH) {
                    xVec3 newAxis;
                    xVec3Sub(&newAxis, (xVec3*)&proj->model->Mat->pos, &oldpos);
                    F32 len2 = xVec3Length2(&newAxis);
                    if (len2 > EPSILON) {
                        xVec3SMul(&proj->axis, &newAxis, 1.0f / xsqrt(len2));
                    }

                    xVec3 back;
                    xVec3Inv(&back, &proj->axis);
                    xMat3x3LookVec((xMat3x3*)proj->model->Mat, &back);
                } else {
                    xMat3x3 spin;
                    xMat3x3Rot(&spin, &proj->axis, dt * proj->angVel);
                    xMat3x3Mul((xMat3x3*)proj->model->Mat, (xMat3x3*)proj->model->Mat, &spin);
                }

                if (proj->light) {
                    xLightSetPos(proj->light, (xVec3&)proj->model->Mat->pos);
                }
            }

            zFrag_CheckDuplicateModel(frag);
        }

        if (proj->light) {
            zFrag_UpdateLightIntensity(proj->light, proj->fasset->lightInfo, frag->lifetime);
        }

        frag = next;
    }
    CheckModelsInFreeList();
}

void zFrag_DefaultLightningUpdate(zFrag* frag, F32)
{
    zFragLightningAsset* lasset = frag->info.lightning.fasset;
    xVec3 start, end;

    sLightningAddInfo.start = &start;
    sLightningAddInfo.end = &end;
    sLightningAddInfo.segmentsPerMeter = 3.0f;
    zFragLoc_InitVec(&lasset->start, sLightningAddInfo.start, frag->parent[0]);

    zFragLoc_InitVec(&lasset->end, sLightningAddInfo.end, frag->parent[1]);

    sLightningAddInfo.mainTexture = HASH_lightning;
    sLightningAddInfo.branchTexture = HASH_lightning;

    frag->info.lightning.lightning = zLightningAdd(&sLightningAddInfo);

    xASSERT_L(2123, frag->info.lightning.lightning != 0);

    if (frag->prev) frag->prev->next = frag->next;
    if (frag->next) frag->next->prev = frag->prev;

    frag->next = sLightningList.next;
    frag->prev = &sLightningList;

    if (frag->prev) frag->prev->next = frag;
    if (frag->next) frag->next->prev = frag;
}

void zFrag_LightningManager(F32 dt)
{
    zFrag* frag = sLightningList.next;

    while (frag) {
        zFragLightning* ligh = &frag->info.lightning;
        zFragLightningAsset* lasset;
        zLightning* inst;
        zFrag* next = frag->next;

        inst = ligh->lightning;
        lasset = ligh->fasset;

        frag->lifetime -= dt;
        frag->alivetime += dt;
        if (frag->lifetime < 0.0f || !inst) {
            if (inst)
                zLightningKill(inst);
            zFrag_Free(frag);
        } else {
            if ((lasset->start.type & 1) || (lasset->end.type & 1)) {
                xVec3 start, end;

                if (lasset->start.type & 1) {
                    zFragLoc_InitVec(&lasset->start, &start, frag->parent[0]);
                } else {
                    xVec3Copy(&start, &inst->func.endPoint[0]);
                }

                if (lasset->end.type & 1) {
                    zFragLoc_InitVec(&lasset->end, &end, frag->parent[1]);
                } else {
                    xVec3Copy(&end, &inst->func.endPoint[1]);
                }

                zLightningModifyEndpoints(inst, &start, &end);
            }
        }

        frag = next;
    }
}

void zFrag_DefaultSoundUpdate(zFrag* frag, F32)
{
    zFragSound* sound = &frag->info.sound;
    zFragSoundAsset* sasset = sound->fasset;
    xVec3 source;

    zFragLoc_InitVec(&sasset->source, &source, frag->parent[0]);

    sound->soundID = xSndMgrPlay(xSndMgrGetSoundGroup(sasset->assetID), xSnd_STATICPOS, &source);

    if (frag->prev) frag->prev->next = frag->next;
    if (frag->next) frag->next->prev = frag->prev;

    frag->next = sSoundList.next;
    frag->prev = &sSoundList;

    if (frag->prev) frag->prev->next = frag;
    if (frag->next) frag->next->prev = frag;
}

void zFrag_SoundManager(F32 dt)
{
    zFrag* frag = sSoundList.next;

    while (frag) {
        zFragSound* sound = &frag->info.sound;
        zFragSoundAsset* sasset = sound->fasset;
        zFrag* next = frag->next;

        frag->lifetime -= dt;
        frag->alivetime += dt;
        if (frag->lifetime < 0.0f) {
            if (sound->soundID != XSNDMGR_INVALID_SND_HANDLE) {
                if (xSndMgrIsLooping(sound->soundID)) {
                    xSndMgrStop(sound->soundID);
                }
            }

            zFrag_Free(frag);
        }

        frag = next;
    }
}

static void zFrag_DefaultExplosionUpdate(zFrag* frag, F32)
{
    zFragExplosion* f = &frag->info.explosion;
    zFragExplosionAsset* a = f->fasset;
    xVec3 loc;
    if ((a->flags & 0x1) || (a->loc.type & 1)) {
        zFragLoc_Setup(&a->loc, frag->parent[0]);
        zFragLoc_InitVec(&a->loc, &loc, frag->parent[0]);
    } else {
        xVec3Copy(&loc, &f->initPos);
    }

    S32 type = zExplosion::find_type(a->type);
    if (a->loc.type & 1) {
        f->trail.start(type, loc);

        if (frag->prev) frag->prev->next = frag->next;
        if (frag->next) frag->next->prev = frag->prev;
        frag->next = sExplosionList.next;
        frag->prev = &sExplosionList;
        if (frag->prev) frag->prev->next = frag;
        if (frag->next) frag->next->prev = frag;
    } else {
        zExplosion::emit(type, loc);
        zFrag_Free(frag);
    }
}

static void zFrag_ExplosionManager(F32 dt)
{
    zFrag* frag = sExplosionList.next;

    while (frag) {
        zFrag* next = frag->next;
        zFragExplosion* f = &frag->info.explosion;
        zFragExplosionAsset* a = f->fasset;
        xVec3 loc;

        frag->lifetime -= dt;
        frag->alivetime += dt;
        if (frag->lifetime < 0.0f) {
            f->trail.stop();
            zFrag_Free(frag);
            frag = next;
            continue;
        }

        zFragLoc_InitVec(&a->loc, &loc, frag->parent[0]);
        f->trail.update(loc, dt, 1.0f);

        frag = next;
    }
}

static void zFrag_DefaultDistortionUpdate(zFrag* frag, F32)
{
    zFragDistortion* f = &frag->info.distortion;
    zFragDistortionAsset* a = f->fasset;

    f->type = xScreenWarp::find_type(a->type);
    if (f->type == xScreenWarp::TYPE_INVALID) {
        zFrag_Free(frag);
        return;
    }

    f->repeat_time = 0.0f;

    zFragLoc_Setup(&a->loc, frag->parent[0]);
    zFragLoc_InitVec(&a->loc, &f->loc, frag->parent[0]);

    S32 flags = 0;
    if ((a->loc.type & 1) && (a->flags & 0x1)) {
        flags |= xScreenWarp::FLAG_1;
        a->repeat_delay = 0.0f;
    }

    xScreenWarp::emit(f->loc, a->radius, a->duration, (xScreenWarp::type_enum)f->type, a->intensity, a->freq, flags);

    if (frag->prev) frag->prev->next = frag->next;
    if (frag->next) frag->next->prev = frag->prev;

    frag->next = sDistortionList.next;
    frag->prev = &sDistortionList;

    if (frag->prev) frag->prev->next = frag;
    if (frag->next) frag->next->prev = frag;
}

static void zFrag_DefaultFireUpdate(zFrag* frag, F32)
{
    zFragFire* f = &frag->info.fire;
    zFragFireAsset* a = frag->info.fire.fasset;
    zFire::spawn_data spawn;

    spawn.flags = 0;
    spawn.radius = a->scale;
    spawn.fuel = a->fuel;
    spawn.heat = a->heat;
    spawn.heat_absorb = 0.0f;
    spawn.props = &a->props;
    if (a->flags & 0x1) spawn.flags |= 0x1;
    spawn.up.assign(0.0f, 1.0f, 0.0f);
    zFragLoc_Setup(&a->loc, frag->parent[0]);
    zFragLoc_InitVec(&a->loc, &spawn.loc, frag->parent[0]);

    zFire::emit_sphere(spawn, spawn.loc, a->radius);

    zFrag_Free(frag);
}

static xLight* zFrag_InitLight(zFragLightInfo& lightInfo, F32 lifetime)
{
    if (!lightInfo.duration || lightInfo.duration > lifetime) {
        lightInfo.duration = lifetime;
    }

    xLight* tempLight = xLightCreateTemp_L(false, 2405);

    if (!tempLight) {
        return NULL;
    }

    xLightSetColor(tempLight, lightInfo.lightColor, 0.0f);
    xLightSetRadius(tempLight, lightInfo.radius);
    xLightOn(tempLight, true, 0.0f);

    return tempLight;
}

static void zFrag_FreeLight(xLight* light)
{
    xLightDestroyTemp_L(light, 2420);
}

static void zFrag_UpdateLightIntensity(xLight* light, const zFragLightInfo& info, F32 lifetime)
{
    xFColor col = info.lightColor;
    if (lifetime < info.fadeDownTime) {
        F32 percentage = lifetime / info.fadeDownTime;
        col.r *= percentage;
        col.g *= percentage;
        col.b *= percentage;
    }
    else if (info.duration - lifetime < info.fadeUpTime) {
        F32 percentage = (info.duration - lifetime) / info.fadeUpTime;
        col.r *= percentage;
        col.g *= percentage;
        col.b *= percentage;
    }

    xLightSetColor(light, col, 0.0f);
}

static void zFrag_DefaultLightUpdate(zFrag* frag, F32 dt)
{
    zFragLight* lf = &frag->info.light;
    zFragLightAsset* a = frag->info.light.fasset;

    if (frag->lifetime < 0.0f) {
        zFrag_FreeLight(lf->light);
        lf->light = NULL;
        zFrag_Free(frag);
        return;
    }

    xVec3 loc;
    zFragLoc_InitVec(&a->loc, &loc, frag->parent[0]);
    xLightSetPos(lf->light, loc);

    zFrag_UpdateLightIntensity(lf->light, a->lightInfo, frag->lifetime);

    frag->lifetime -= dt;
}

static void zFrag_DistortionManager(F32 dt)
{
    zFrag* frag = sDistortionList.next;

    while (frag) {
        zFrag* next = frag->next;

        frag->lifetime -= dt;
        frag->alivetime += dt;
        if (frag->lifetime < 0.0f) {
            zFrag_Free(frag);
        }

        zFragDistortion* f = &frag->info.distortion;
        zFragDistortionAsset* a = f->fasset;

        if (a->loc.type & 1) {
            zFragLoc_InitVec(&a->loc, &f->loc, frag->parent[0]);
        }

        if (a->repeat_delay > 0.0f) {
            f->repeat_time += dt;
            if (f->repeat_time >= a->repeat_delay) {
                xScreenWarp::emit(f->loc, a->radius, a->duration, (xScreenWarp::type_enum)f->type, a->intensity,
                                  a->freq, 0);
                f->repeat_time -= a->repeat_delay;
            }
        }

        frag = next;
    }
}

void zFrag_DefaultSmokeUpdate(zFrag* frag, F32 dt)
{
    zFragSmoke& smokeFrag = frag->info.smoke;
    zFragSmokeAsset* passet = smokeFrag.fasset;

    frag->lifetime -= dt;
    frag->alivetime += dt;
    if (frag->lifetime < 0.0f) {
        zFrag_Free(frag);
        return;
    }

    zFragLoc_InitVec(&passet->loc, &smokeFrag.volume.center, frag->parent[0]);

    smokeFrag.emit_remaining += passet->rate * dt;
    S32 emitAmount = (S32)smokeFrag.emit_remaining;
    smokeFrag.emit_remaining -= emitAmount;

    if (emitAmount)
        zSmokeEmitSphere(passet->parEmitter->system_id, smokeFrag.volume, emitAmount);
}

static void zFrag_DefaultGooUpdate(zFrag* frag, F32)
{
    if (frag->prev)
        frag->prev->next = frag->next;
    if (frag->next) {
        frag->next->prev = frag->prev;
    }

    frag->next = sGooList.next;
    frag->prev = &sGooList;

    if (frag->prev)
        frag->prev->next = frag;
    if (frag->next)
        frag->next->prev = frag;
}

static void zFrag_GooManager(F32 dt)
{
    zFrag* frag = sGooList.next;

    while (frag) {
        zFrag* next = frag->next;

        frag->lifetime -= dt;
        frag->alivetime += dt;

        zFragGoo* goo = &frag->info.goo;
        xModelInstance* model;

        if (frag->lifetime <= 0.0f) {
            xModelInstanceFree_L(goo->dropModel, true, 2558);
            goo->dropModel = NULL;
            xModelInstanceFree_L(goo->splatModel, true, 2560);
            goo->splatModel = NULL;
            zFrag_Free(frag);
        }
        else if (goo->state == ezGooState_Fly) {
            model = goo->dropModel;

            goo->t += dt;
            goo->velocity.y -= GOO_FLY_GRAVITY * dt;

            xVec3 start, end;
            xVec3Copy(&start, &goo->currentPosition);
            goo->currentPosition.AddScale(goo->velocity, dt);
            xVec3Copy((xVec3*)&model->Mat->pos, &goo->currentPosition);
            xVec3Copy(&end, &goo->currentPosition);

            xSweptSphere sws;
            memset(&sws, 0, sizeof(sws));

            U32 previousFlags = xClumpColl_SetFilterFlags(0, 8, 8);
            xSweptSpherePrepare(&sws, &start, &end, model->Data->boundingSphere.radius * goo->scale, 0);

            S32 result = xSweptSphereToEnv(&sws, xglobals->sceneCur->env);
            if (!result)
                result = xSweptSphereToStatDyn(&sws, xglobals->sceneCur, NULL, k_XENT_COLLTYPE_PC, 0);
            if (result) {
                xSweptSphereGetResults(&sws);
                model = goo->splatModel;
                xVec3Copy(&goo->N, &sws.worldNormal);

                goo->t = GOO_STICK_TIME;
                goo->velocity.assign(0.0f);
                xVec3Copy(&goo->currentPosition, &sws.worldContact);
                goo->currentPosition.AddScale(sws.worldNormal, 0.1f);

                xVec3 ourAt = sws.worldNormal;
                ourAt.Negate();

                xMat3x3LookVec((xMat3x3*)model->Mat, &ourAt);
                xVec3Copy((xVec3*)&model->Mat->pos, &goo->currentPosition);

                if (sws.optr && (((xEnt*)sws.optr)->baseType == eBaseTypePlatform ||
                                 ((xEnt*)sws.optr)->baseType == eBaseTypeDynamic)) {
                    xEntDriveSimpleMount(&goo->drivenData, (xEnt*)sws.optr);
                }

                zShrapnelAsset* splatSnd = goo->fasset->splatSnd;
                if (splatSnd && splatSnd->initCB) {
                    xVec3 vel0 = { 0.0f, 0.0f, 0.0f };
                    splatSnd->initCB(splatSnd, model, NULL, &vel0, NULL);
                }

                goo->state = ezGooState_Stick;
            }

            xClumpColl_RestoreFilterFlags(previousFlags);

            if (!result) {
                xVec3 at;
                xVec3Copy(&at, &goo->velocity);
                at.safe_normalize(g_NZ3);
                xVec3Inv(&at, &at);
                xMat3x3LookVec((xMat3x3*)model->Mat, &at);
            }
        }
        else if (goo->state == ezGooState_Stick) {
            model = goo->splatModel;
            goo->t -= dt;
            if (goo->drivenData.driver) {
                xEntDriveSimpleUpdate(&goo->drivenData, dt);
                goo->currentPosition.Add(goo->drivenData.dpos);
                xVec3Copy((xVec3*)&model->Mat->pos, &goo->currentPosition);
                xEntDriveSimplePostUpdate(&goo->drivenData);
            }

            if (goo->t <= 0.0f) {
                goo->t = GOO_FADE_TIME;
                model->Flags |= ModelInstance_Unk0x4000;
                goo->state = ezGooState_Fade;
            }
        }
        else if (goo->state == ezGooState_StickChr) {
            model = goo->dropModel;
            goo->t -= dt;
            if (goo->t <= 0.0f) {
                xModelInstanceFree_L(goo->dropModel, true, 2706);
                goo->dropModel = NULL;
                xModelInstanceFree_L(goo->splatModel, true, 2708);
                goo->splatModel = NULL;
                zFrag_Free(frag);
            } else {
                F32 actualFadeTime = GOO_FADE_TIME - GOO_FADE_DELAY;
                if (goo->t <= actualFadeTime) {
                    model->Alpha = goo->t / actualFadeTime;
                }

                if (!xModelIsPreinstanced(frag->parent[0])) {
                    iModelVertEval(frag->parent[0]->Data, goo->refVertIndex, 1, frag->parent[0]->Mat, NULL,
                                   &goo->currentPosition);
                    xVec3Copy((xVec3*)&model->Mat->pos, &goo->currentPosition);
                }
            }
        }
        else if (goo->state == ezGooState_Fade) {
            model = goo->splatModel;
            goo->t -= dt;
            goo->decal_t -= dt;
            if (goo->t <= 0.0f) {
                xModelInstanceFree_L(goo->dropModel, true, 2734);
                goo->dropModel = NULL;
                xModelInstanceFree_L(goo->splatModel, true, 2736);
                goo->splatModel = NULL;
                zFrag_Free(frag);
            } else {
                F32 actualFadeTime = GOO_FADE_TIME - GOO_FADE_DELAY;
                if (goo->drivenData.driver) {
                    xEntDriveSimpleUpdate(&goo->drivenData, dt);
                    goo->currentPosition.Add(goo->drivenData.dpos);
                    xVec3Copy((xVec3*)&model->Mat->pos, &goo->currentPosition);
                }

                if (goo->slide) {
                    xSphere collSphere;
                    xVec3Copy(&collSphere.center, &goo->currentPosition);
                    collSphere.r = model->Data->boundingSphere.radius * goo->scale;

                    xCollis collision;
                    collision.flags = k_HIT_CALC_NORM | k_HIT_CALC_TOHIT;
                    collision.dist = HUGE;

                    U32 previousFlags = xClumpColl_SetFilterFlags(0, 8, 8);
                    if (xSphereHitsEnv(&collSphere, xglobals->sceneCur->env, &collision)) {
                        if (std::fabsf(collision.norm.y) <= GOO_SLIDE_Y_THRESHOLD) {
                            xVec3Copy(&goo->N, &collision.norm);
                            xMat3x3LookVec((xMat3x3*)model->Mat, &collision.norm);
                        } else {
                            goo->slide = false;
                        }
                    } else {
                        goo->slide = false;
                    }

                    xClumpColl_RestoreFilterFlags(previousFlags);

                    if (goo->slide) {
                        goo->velocity.y += -GOO_SLIDE_ACCEL * dt;
                        if (goo->velocity.y < -GOO_MAX_SLIDE_SPEED)
                            goo->velocity.y = -GOO_MAX_SLIDE_SPEED;
                        F32 perpDot = goo->velocity.dot(goo->N);
                        xVec3 slideVec, perpComp;
                        xVec3ScaleC(perpComp, goo->N, perpDot);
                        xVec3Sub(slideVec, goo->velocity, perpComp);
                        goo->currentPosition.AddScale(slideVec, dt);
                        xVec3Copy((xVec3*)&model->Mat->pos, &goo->currentPosition);

                        if (goo->decal_t <= 0.0f) {
                            F32 decalSize = GOO_DECAL_SCALE * (model->Data->boundingSphere.radius * goo->scale);
                            goo->decalContext.size.assign(decalSize, decalSize);
                            goo->decalContext.life = goo->t;

                            xMat4x3 mat;
                            xVec3Copy(&mat.pos, &goo->currentPosition);
                            xVec3 at;
                            xVec3Copy(&at, &goo->N);
                            at.y = 0.0f;
                            xMat3x3LookVec(&mat, &at);
                            xDecal::emit(goo->decalContext, mat, k_XENT_COLLTYPE_STAT | k_XENT_COLLTYPE_ENV);
                            goo->decal_t = GOO_DECAL_EMIT_TIME;
                        }
                    }
                }

                if (goo->drivenData.driver) {
                    xEntDriveSimplePostUpdate(&goo->drivenData);
                }

                if (goo->t <= actualFadeTime) {
                    model->Scale.x = model->Scale.y = model->Scale.z = goo->t / actualFadeTime;
                }
            }
        }

        frag = next;
    }
}

void zFrag_DefaultShrapnelUpdate(zFrag* frag, F32)
{
    zShrapnelAsset* sasset = frag->info.shrapnel.fasset->shrapAsset;

    if (sasset && sasset->initCB) {
        sasset->initCB(sasset, frag->parent[0], NULL, NULL, NULL);
    }

    zFrag_Free(frag);
}

void zFrag_ProjectileRenderer()
{
    zFrag* frag = sProjectileList.next;

    while (frag) {
        S32 reset = 0;
        zFragProjectile* proj = &frag->info.projectile;

        if (proj->model && !(proj->fasset->flags & k_ZFRAGPROJECTILEASSET_HIDDEN)) {
            if (!(proj->fasset->flags & k_ZFRAGPROJECTILEASSET_MATRIX_SCALE)) {
                proj->model->Scale.x = proj->model->Scale.y = proj->model->Scale.z = proj->scale;
            }

            proj->model->Alpha = proj->alpha;
            if (frag->lifetime < 1.0f && !proj->fasset->child) {
                if (proj->fasset->flags & k_ZFRAGPROJECTILEASSET_ADDITIVE_BLEND) {
                    xMat4x3& model_mat = *(xMat4x3*)proj->model->Mat;
                    F32 mag2 = model_mat.right.length2();
                    if (mag2 > xsqr(0.0001f)) {
                        F32 scale = frag->lifetime * xinvsqrt(mag2);
                        if (proj->fasset->flags & k_ZFRAGPROJECTILEASSET_MATRIX_SCALE)
                            scale *= proj->scale;
                        model_mat.right *= scale;
                        model_mat.up *= scale;
                        model_mat.at *= scale;
                    }

                    xModelBucket_Add(proj->model, false);
                } else {
                    xModelBucket_AddAlphaFade(proj->model, frag->lifetime, false);
                }
            } else {
                xModelBucket_Add(proj->model, false);
            }
        }

        frag = frag->next;
    }
}

void zFrag_GooRenderer()
{
    zFrag* frag = sGooList.next;

    while (frag) {
        S32 reset = 0;
        zFragGoo* goo = &frag->info.goo;
        xModelInstance* currModel;

        if (goo->state == ezGooState_Fly || goo->state == ezGooState_StickChr)
            currModel = goo->dropModel;
        else
            currModel = goo->splatModel;

        xModelRender(currModel);

#if DEBUG || RELEASE
        if (GOO_DRAW_BOUNDING_SPHERE) {
            xMat4x3* frame = (xMat4x3*)currModel->Mat;
            xDrawSetColor(g_RED);
            xDrawArrow(&frame->pos, &frame->at, true, 3.0f);
            xDrawSetColor(g_GREEN);
            xDrawArrow(&frame->pos, &frame->up, true, 3.0f);
            xDrawSetColor(g_BLUE);
            xDrawArrow(&frame->pos, &frame->right, true, 3.0f);
        }
#endif

        frag = frag->next;
    }
}

static void exampleFragCB(zFrag*, zFragAsset*); // UNUSED
