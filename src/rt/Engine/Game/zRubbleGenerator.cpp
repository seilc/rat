#include "xCommon.h"
#include "zRubbleGenerator.h"

#include "xBound.h"
#include "xCollideSweptSphere.h"
#include "xDebugTweak.h"
#include "xDraw.h"
#include "xEntMotion.h"
#include "xEvent.h"
#include "xFont.h"
#include "xGrid.h"
#include "xGroup.h"
#include "xHud.h"
#include "xMath.h"
#include "xMemMgr.h"
#include "xMemory.h"
#include "xModel.h"
#include "xModelBucket.h"
#include "xNavigationMeshAsset.h"
#include "xQuickCull.h"
#include "xRand.h"
#include "xRumbleEmitter.h"
#include "xSndMgr.h"
#include "xString.h"
#include "xstransvc.h"
#include "zBase.h"
#include "zBomb.h"
#include "zEnv.h"
#include "zEvent.h"
#include "zFXLightDust.h"
#include "zGlobals.h"
#include "zGrid.h"
#include "zHashes.h"
#include "zMeshCircle.h"
#include "zNavigationMesh.h"
#include "zOtherAsset.h"
#include "zParEmitter.h"
#include "zPlayer.h"
#include "zScene.h"
#include "zThrowableSystem.h"

#include <stdio.h>

#define zRubble_MAX_RUBBLES 64

#if DEBUG || RELEASE
bool displayBounds;
bool displayToPoints;
#endif
S32 numActiveGenerators;

U32 DestroyCB(xEnt* object, void*, bool)
{
    zEntEvent(object, eEventDestroy);
    return 1;
}

xTWEAKABLE S32 THROWN_DAMAGE = 10;
xTWEAKABLE F32 THROWN_DAMAGE_RADIUS = 1.0f;
xTWEAKABLE F32 MELTING_TIME = 3.0f;

static U32 CollideCB(F32& blastRadius, xEnt*, xEnt*, const xVec3* point, const xVec3*, F32 damageMultiplier,
                     F32 radiusMultiplier, void*)
{
    blastRadius = THROWN_DAMAGE_RADIUS * radiusMultiplier;
    sphere_damage(CURPLAYERS[0], *point, blastRadius, THROWN_DAMAGE * damageMultiplier, 0.0f, 0.0f, zHS_EXPLOSION,
                  zHT_GENERAL);
    return 1;
}

namespace
{
    struct zFakeRubbleAsset : xEntAsset
    {
        xSimpleObjAsset simp;
    };

    S32 numActiveRubble;
    zFakeRubbleAsset fakeAsset;
    zFX::light_dust::config landDustConfig;
    zRubble* rubblePool;
    U32 rubblePoolCount;
} // namespace

bool zRubble::CalculateSimulationParameters(const xVec3* source, const xVec3* target, F32 launchAngle, F32 gravity,
                                            F32 rotations, F32 totalBouncesDistRatio, bool isSpherical)
{
    xVec3Copy(&this->source, source);
    this->source += modelCenterOffset;
    xVec3Copy(&this->target, target);
    this->target += modelCenterOffset;

    xVec3Copy(&mPos, &this->source);

    xVec3Sub(&initVelXZ, target, source);
    initVelXZ.y = 0.0f;
    xVec3Normalize(&initVelXZ, &initVelXZ);

    F32 simHeight = source->y - target->y;
    F32 dx = target->x - source->x;
    F32 dz = target->z - source->z;
    F32 totalSimDistance = xsqrt(dx * dx + dz * dz);

    if (totalSimDistance == 0.0f && simHeight == 0.0f) {
        initVelY = 0.0f;
        initVelXZ *= 0.0f;
        inFlightTime = 0.0f;
        bounceCoef = 0.0f;
        totalBounceTime = 0.0f;
        oneBounceTimeCoef = 0.0f;
        inAirEndVelY = 0.0f;
        rotationAxis = xVec3::m_UnitAxisX;
        mInitialAngle = 0.0f;
        mCurAngle = 0.0f;
        rotationalVelocity = 0.0f;
        landEffectType = ezRubbleLandType_None;
        time = 0.0f;
        currentBounceNum = 0;
        return true;
    }

    F32 simDistance1 = totalSimDistance * (totalBouncesDistRatio / (1.0f + totalBouncesDistRatio));
    F32 simDistance0 = totalSimDistance - simDistance1;

    F32 launchAngleRad = DEG2RAD(launchAngle);
    F32 sinLaunchAngle = isin(launchAngleRad);
    F32 cosLaunchAngle = icos(launchAngleRad);
    F32 tanLaunchAngle = itan(launchAngleRad);

    F32 launchAngleCheck = tanLaunchAngle * simDistance0 + simHeight;

    xASSERT_FMT_L(239, (cosLaunchAngle * cosLaunchAngle)>EPSILON, "Rubble Generator: Cos of Launch angle is too close to 0");
    if (cosLaunchAngle * cosLaunchAngle <= EPSILON) {
        return false;
    }

    xASSERT_FMT_L(243, gravity>EPSILON, "Rubble Generator: gravity is too small");
    if (gravity <= EPSILON) {
        return false;
    }

    xASSERT_FMT_L(247, launchAngleCheck>EPSILON, "Rubble Generator: There is no sollution for this launch angle. tan of launch angle needs to be at least %f. Please increase the launch angle.", -simHeight / simDistance0);
    if (launchAngleCheck <= EPSILON) {
        return false;
    }

    F32 initVelocity =
        xsqrt(gravity * simDistance0 * simDistance0 / (launchAngleCheck * (2.0f * cosLaunchAngle * cosLaunchAngle)));
    initVelY = initVelocity * sinLaunchAngle;
    initVelXZ *= initVelocity * cosLaunchAngle;

    F32 hMax = simHeight + initVelY * initVelY / (2.0f * gravity);
    xASSERT_FMT_L(272, hMax>=0, "Rubble Generator: Calculated initial velocity for the rubble is not enough to go to the destination. This should never happen");
    if (hMax < 0.0f) {
        return false;
    }

    inFlightTime = initVelY / gravity + xsqrt(2.0f * hMax / gravity);

    F32 V0x = initVelocity * cosLaunchAngle;
    F32 energyLeftForBounces = initVelY * initVelY + 2.0f * gravity * simHeight;

    F32 V0Endy = xsqrt(energyLeftForBounces);

    if (V0x < EPSILON) {
        xASSERT_FMT_L(291, energyLeftForBounces>EPSILON, "Rubble Generator: With this angle there is no energy left for bounces, please increase the Launch Angle. Another solution is increasing the height of Source");
        if (energyLeftForBounces <= EPSILON) {
            return false;
        }
        bounceCoef = 0.2f;
    }
    else if (simDistance1 < EPSILON) {
        bounceCoef = 0.0f;
    } else {
        xASSERT_FMT_L(307, energyLeftForBounces>EPSILON, "Rubble Generator: With this angle there is no energy left for bounces, please increase the Launch Angle. Another solution is increasing the height of Source");
        if (energyLeftForBounces <= EPSILON) {
            return false;
        }

        F32 c = gravity * simDistance1 / (2.0f * V0Endy * V0x);
        xASSERT_FMT_L(318, c>=0, "Rubble Generator: Somehow c<0 in bounce calculations. This should never happen!");
        if (c < 0.0f) {
            return false;
        }

        bounceCoef = c / (1.0f + c);
        xASSERT_FMT_L(323, this->bounceCoef<0.8f, "Calculated bounce coefficient is too big. Please make Bounces distance ratio smaller");
        if (bounceCoef >= 0.8f) {
            return false;
        }
    }

    totalBounceTime = 2.0f * V0Endy / gravity * (bounceCoef / (1.0f - bounceCoef));
    oneBounceTimeCoef = 2.0f * V0Endy / gravity;
    inAirEndVelY = V0Endy;

    if (V0x < EPSILON) {
        F32 ang = (2.0f * M_PI / 4294967296.0f) * xrand_RandomInt32();
        rotationAxis.x = icos(ang);
        rotationAxis.y = 0.0f;
        rotationAxis.z = isin(ang);
    } else {
        xVec3Cross(rotationAxis, xVec3::m_UnitAxisY, initVelXZ);
    }
    rotationAxis.normalize();

    rotationalVelocity = 2.0f * M_PI * rotations / inFlightTime;
    sphericalRubbleRotation = isSpherical;

    if (sphericalRubbleRotation) {
        if (totalBounceTime < EPSILON)
            sphericalRubbleRotation = false;
        else
            rotationalAcceleration = -1.0f * (rotationalVelocity / totalBounceTime);
    }

    F32 totalRotations = 2.0f * M_PI * rotations;
    if (sphericalRubbleRotation) {
        totalRotations += 0.5f * (rotationalVelocity * totalBounceTime);
    }

    mInitialAngle = -totalRotations;
    mCurAngle = mInitialAngle;

    if (V0Endy == 0.0f)
        landEffectType = ezRubbleLandType_None;
    else
        dustSize = bound.sph.r * (V0Endy * V0Endy / 100.0f);
    dustVelocity = xsqrt(xsqrt(bound.sph.r));

    time = 0.0f;
    currentBounceNum = 0;
    return true;
}

bool zRubble::TestSimulationParameters(const xVec3* source, const xVec3* target, F32 minLaunchAngle,
                                       F32 maxLaunchAngle, F32 gravity, F32 rotations, F32 minTotalBouncesDistRatio,
                                       F32 maxTotalBouncesDistRatio)
{
    bound.sph.r = 1.0f;

    bool valid =
        CalculateSimulationParameters(source, target, minLaunchAngle, gravity, rotations, minTotalBouncesDistRatio);
    if (!valid) {
        xFAIL_FMT_L(414, "Incorrect Rubble Generator! From:(%.4f, %.4f, %.4f), To:(%.4f, %.4f, %.4f), Angle:%.4f, BouncesRatio:%.4f",
                    source->x, source->y, source->z, target->x, target->y, target->z, minLaunchAngle,
                    minTotalBouncesDistRatio);
        return false;
    }

    valid = CalculateSimulationParameters(source, target, minLaunchAngle, gravity, rotations, maxTotalBouncesDistRatio);
    if (!valid) {
        xFAIL_FMT_L(423, "Incorrect Rubble Generator! From:(%.4f, %.4f, %.4f), To:(%.4f, %.4f, %.4f), Angle:%.4f, BouncesRatio:%.4f",
                    source->x, source->y, source->z, target->x, target->y, target->z, minLaunchAngle,
                    maxTotalBouncesDistRatio);
        return false;
    }

    valid = CalculateSimulationParameters(source, target, maxLaunchAngle, gravity, rotations, minTotalBouncesDistRatio);
    if (!valid) {
        xFAIL_FMT_L(432, "Incorrect Rubble Generator! From:(%.4f, %.4f, %.4f), To:(%.4f, %.4f, %.4f), Angle:%.4f, BouncesRatio:%.4f",
                    source->x, source->y, source->z, target->x, target->y, target->z, maxLaunchAngle,
                    minTotalBouncesDistRatio);
        return false;
    }

    valid = CalculateSimulationParameters(source, target, maxLaunchAngle, gravity, rotations, maxTotalBouncesDistRatio);
    if (!valid) {
        xFAIL_FMT_L(441, "Incorrect Rubble Generator! From:(%.4f, %.4f, %.4f), To:(%.4f, %.4f, %.4f), Angle:%.4f, BouncesRatio:%.4f",
                    source->x, source->y, source->z, target->x, target->y, target->z, maxLaunchAngle,
                    maxTotalBouncesDistRatio);
        return false;
    }

    return true;
}

void EventHandler(xBase* from, xBase* to, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32 toParamWidgetID)
{
    zRubble* rubble = (zRubble*)to;
    switch (toEvent) {
    case eEventPickup:
        if (rubble->GetParent() && rubble->GetParent()->IsFrozenObjectFountain()) {
            rubble->GetParent()->SignalDeactivated(rubble);
        }
        rubble->SetTimeToDestroy(7.0f);
        rubble->SetPickedup(true);
        rubble->ReleaseCircle();
        break;
    case eEventThrown:
        rubble->SetPickedup(false);
        break;
    }

    zEntSimpleObjEventCB(from, to, toEvent, toParam, toParamWidget, toParamWidgetID);
}

void zRubble::StaticBoundsUpdate(xEnt* ent, xVec3* pos)
{
    ((zRubble*)ent)->BoundsUpdate(*pos);
}

void zRubble::BoundsUpdate(const xVec3& pos)
{
    bound.sph.center = pos;
    bound.sph.center += modelCenterOffset;
}

void zRubble::Init(U32 index, U32 randomModelID)
{
    active = false;
    motionState = MS_INFLIGHT;
    sflags |= 0x800;

    xMemorySetV32A32(&fakeAsset, 0, sizeof(fakeAsset));

    char indexStr[32];
    sprintf(indexStr, "%d", index);
    fakeAsset.id = xStrHashCat(xStrHash("RUBBLE"), indexStr);

    fakeAsset.baseType = eBaseTypeRubbleChunk;
    fakeAsset.baseFlags = k_XBASE_IS_ENABLED | k_XBASE_IS_VISIBLE_IN_CUTSCENES;
    fakeAsset.flags = k_XENT_NO_SHADOW;
    fakeAsset.moreFlags = k_MORE_FLAGS_MODEL_COLL;
    fakeAsset.redMult = 1.0f;
    fakeAsset.greenMult = 1.0f;
    fakeAsset.blueMult = 1.0f;
    fakeAsset.scale.assign(1.0f);
    fakeAsset.seeThru = 1.0f;
    fakeAsset.modelInfoID = randomModelID;
    fakeAsset.simp.collType = k_XENT_COLLTYPE_DYN;

    zEntSimpleObj_Init(this, &fakeAsset, false, false);
    zEntSimpleObj_Setup(this);

    if (!xModelInstStaticAlloc) {
        xFAIL_ONCE_L(514, "%s", "Rubble don't every free the model they allocate, so this will potentially leak model instances");
    }

    allocModel = model;

    bound.type = k_XBOUNDTYPE_SPHERE;
    bupdate = StaticBoundsUpdate;
    chkby = k_XENT_COLLTYPE_NONE;
    penby = k_XENT_COLLTYPE_NONE;

    if (!zThrowableSystemModelAddedBeforeSort(randomModelID)) {
        zThrowableSystemRegister(randomModelID, HASH_Small, 50.0f, 100.0f, 3.0f, 0.5f, 8.0f * M_PI, CollideCB, NULL,
                                 DestroyCB, NULL, NULL, NULL, 0, NULL, NULL);
    }

    pickedup = false;
    eventFunc = EventHandler;

    NPCCollision = false;
    circle = NULL;
    meltingTime = -1.0f;
    melting = false;
}

void zRubble::DeallocateDestructible()
{
    xASSERT_L(546, destructible);

    for (S32 i = 0; i < (S32)destructible->nstates; i++) {
        xModelInstance* model = destructible->dstates[i].model;
        if (model) {
            xModelInstanceFree_L(model, true, 553);
        }
    }
    destructible = NULL;
}

bool zRubble::DestructibleInit(xDestructibleAsset* d_asset)
{
    if (destructible) {
        DeallocateDestructible();
    }

#if DEBUG || RELEASE
    add_tweaks_destructible("Destructible");
#endif

    destructible = &destructData.destructible;
    destructible->asset = d_asset;
    xASSERT_L(570, d_asset);
    xDestructibleAssetState* d_states = (xDestructibleAssetState*)&d_asset->states;
    xASSERT_L(572, d_states);
    xASSERT_FMT_L(573, d_asset->nstates <= zRubble_MAX_DESTRUCT_STATES, "Sorry, but %i is more than the limit of %i for destruct states for rubble. Either change the destructspec or beg a programmer to up the limit", d_asset->nstates, zRubble_MAX_DESTRUCT_STATES);

    destructible->dstates = destructData.states;

    bool modelAllocFailed = false;
    U32 i = 0;
    for (i = 0; i < d_asset->nstates; i++) {
        xASSERT_MSG_L(581, d_states->fx_flags == 0, "Destructibles are not allowed to specify particle effects, especially not with rubble");

        xDestructibleAssetAttachedAnimList* ds_state_anim_list =
            (xDestructibleAssetAttachedAnimList*)&d_states->animlist;
        xASSERT_FMT_L(584, !ds_state_anim_list || !ds_state_anim_list->nanimations, "Sorry animations aren't supported for rubble destructibles.");
        destructible->dstates[i].animList = NULL;

        U32 modelID = d_states->modelID;
        RpAtomic* imodel = (RpAtomic*)xSTFindAsset(modelID);
        if (!imodel) {
            modelID = xStrHashCat(modelID, ".dff");
            imodel = (RpAtomic*)xSTFindAsset(modelID);
        }

        destructible->dstates[i].model = xEntLoadModel(NULL, imodel);
        if (!destructible->dstates[i].model) {
            modelAllocFailed = true;
        } else {
            destructible->dstates[i].model->modelID = modelID;
        }

        xDestructibleAssetNextState(d_states, ds_state_anim_list);
    }

    xASSERT_FMT_L(608, !modelAllocFailed || xModelPoolStressTesting(), "Failed to allocate a Rubble model instance. Will fail gracefully... You Wascily Wabbit!");
    if (modelAllocFailed) {
        DeallocateDestructible();
        return false;
    }

    zDestructibleAsset_Reset(destructible, this);
    return true;
}

bool zRubble::HitPlayer()
{
    if (motionState != MS_SETTLED) {
        zEntEvent(this, eEventHit, 100000.0f);
        return true;
    }

    return false;
}

void zRubble::Destroy()
{
    zEntEvent(this, eEventHit, 100000.0f);
}

bool zRubble::Activate(const xVec3& source, const xVec3& target, F32 launchAngle, F32 rotations,
                       F32 totalBouncesDistRatio, const zRubbleGenerator::ModelData& data, U32 modelID,
                       zRubbleGenerator* par, zRubbleLandType landEffect, xSndGroupHandle theLandSoundGroup,
                       bool isSpherical)
{
    xASSERT_FMT_L(643, modelID, "You need to activate it with a valid model ID. Otherwise it'll crash later or not render correctly");
    landSoundGroup = theLandSoundGroup;
    xASSERT_L(645, !active);
    moreFlags &= (U16)~k_MORE_FLAGS_THROWABLE;
    active = true;
    motionState = MS_INFLIGHT;
    parent = par;
    parent->SignalActivated(this);
    landEffectType = landEffect;
    switch (landEffectType) {
    case ezRubbleLandType_None:
        break;
    case ezRubbleLandType_Dust:
        dustEffect.emitRemaining = 0.0f;
        break;
    default:
        xFAIL_MSG_L(660, "Unknown Land effect type for rubble. Possibly your engine isn't as up to date as your editor?");
    }

    xBoundFromSphere(bound, *(xSphere*)&data.file->boundingSphere);

    xVec3Copy(&modelCenterOffset, &bound.sph.center);

    model = collModel = allocModel;
    model->Data = data.file;
    model->modelID = modelID;
    asset->modelInfoID = modelID;
    model->Bucket = data.bucket;

    if (!CalculateSimulationParameters(&source, &target, launchAngle, 25.0f, rotations, totalBouncesDistRatio,
                                       isSpherical)) {
        active = false;
        return false;
    }

    UpdateRubbleModel();

    if (!DestructibleInit(data.destructibleAsset)) {
        active = false;
        return false;
    }

    xEntEnable(this);
    destructible->base_model = model;
    destructible->base_collision = collModel;

    zEnv* zen = globals.sceneCur->zen;
    xEnvAsset* easset = zen->easset;
    xLightKit* objLightKit = NULL;
    if (easset->objectLightKit) {
        objLightKit = (xLightKit*)xSTFindAsset(easset->objectLightKit);
        xModelSetLightKit(model, objLightKit, 0.0f);
    }

    xGridAdd(&colls_grid, this);
    xEntShow(this);

    chkby = k_XENT_COLLTYPE_NPC | k_XENT_COLLTYPE_PC;

    penby = k_XENT_COLLTYPE_NPC | k_XENT_COLLTYPE_PC;
    timeToDestroy = 7.0f;
    numActiveRubble++;

    return true;
}

void zRubble::HandleGroundHit(F32 dt, U32 hitNum, bool lastHit)
{
    xASSERT_FMT_L(724, hitNum<3 && hitNum>=0, "HandleGroundHit should be called only for first 3 ground hits. This Assert should never fire");

    F32 dustSizeMultiplier, soundVolume;
    if (lastHit) {
        dustSizeMultiplier = 0.7f;
        soundVolume = 0.5f;
    } else {
        F32 mult = 0.5f + (3.0f - hitNum) / 6.0f;
        dustSizeMultiplier = mult;
        soundVolume = mult;
    }

    xSndHandle playingSound = xSndMgrPlay(landSoundGroup, 0, NULL);
    xSndMgrSetVolume(playingSound, soundVolume, true);

    switch (landEffectType) {
    case ezRubbleLandType_None:
        break;
    case ezRubbleLandType_Dust:
        xVec3 hitPos;
        hitPos = *(xVec3*)&model->Mat->pos;
        hitPos.y = target.y - modelCenterOffset.y;
        zFX::light_dust::emit(hitPos, xVec3::m_UnitAxisY, dustEffect.emitRemaining, xVec3::m_Null, dt,
                              &landDustConfig, dustVelocity, dustSize * dustSizeMultiplier);
        break;
    default:
        xFAIL_MSG_L(755, "Unknown Land effect type for rubble. Possibly your engine isn't as up to date as your editor?");
    }
}

void zRubble::UpdateRubbleModel()
{
    xMat4x3* modelMat = (xMat4x3*)model->Mat;
    xMat3x3* modelRotMat = (xMat3x3*)model->Mat;

    xMat3x3Rot(modelRotMat, &rotationAxis, mCurAngle);

    bound.sph.center = mPos;

    xVec3 worldModelCenterOffset;
    xMat3x3RMulVec(&worldModelCenterOffset, modelRotMat, &modelCenterOffset);

    modelMat->pos = mPos;
    modelMat->pos -= worldModelCenterOffset;
}

void zRubble::SetupMeshCircle()
{
    circle = xNavigationMeshAsset::GetFreeCircle();
    if (!circle) {
        return;
    }

    xSphere sphere;
    xBoundGetSphere(sphere, bound);
    if (sphere.r < 0.5f) {
        xNavigationMeshAsset::ReleaseCircle(circle);
        circle = NULL;
        return;
    }

    S32 submeshIdx, triIdx;
    zNavigationMesh* mesh = zNavigationMesh::FindMeshForPosition(mPos, submeshIdx, triIdx);
    if (mesh) {
        xCylinder cylinder;
        xBoundGetCylinder(cylinder, bound);
        circle->radius = cylinder.r;
        circle->radius *= 1.25f;
        circle->radius2 = circle->radius * circle->radius;
        circle->ownerEntity = this;

        xVec3 myPos = mPos;
        myPos.y = mesh->GetNavMeshAsset()->getHeight(submeshIdx, triIdx, myPos);

        circle->SetPosition(myPos);

        mesh->GetNavMeshAsset()->AddCircle(circle);

        circle->npcActiveFlags = 0xFFFF;
    } else {
        xNavigationMeshAsset::ReleaseCircle(circle);
        circle = NULL;
    }
}

void zRubble::SetSmashMePlease(bool smashMe)
{
    if (smashMe) {
        miscflags |= 0x80;
    } else {
        miscflags &= (U8)~0x80;
    }
}

void zRubble::ReleaseCircle()
{
    if (!circle) {
        return;
    }

    if (circle->mesh) {
        circle->mesh->RemoveCircle(circle);
    }
    xNavigationMeshAsset::ReleaseCircle(circle);
    circle = NULL;
}

void zRubble::Update(F32 dt)
{
    xASSERT_L(864, active);

    if (parent->IsFrozenObjectFountain() && !pickedup) {
        timeToDestroy -= dt;
        if (timeToDestroy <= 0.0f) {
            if (!melting) {
                ReleaseCircle();
                xGridRemove(&gridb);
                melting = true;
                meltingTime = MELTING_TIME;
                return;
            }

            if (meltingTime >= 0.0f) {
                meltingTime -= dt;
                F32 scale = 1.0f - (MELTING_TIME - meltingTime) / MELTING_TIME;
                if (model) {
                    scale = CLAMP(scale, 0.0001f, 1.0f);
                    model->Scale.assign(scale);
                    model->Alpha = scale;
                    model->Mat->pos.y -= bound.sph.r * dt / MELTING_TIME;
                }
                return;
            }

            xEntHide(this);
            active = false;
            parent->SignalDeactivated(this);
            numActiveRubble--;
            melting = false;
            meltingTime = -1.0f;
            model->Scale.assign(1.0f);
            model->Alpha = 1.0f;

            return;
        }
    }

    if (!xEntIsVisible(this)) {
        ReleaseCircle();
        xGridRemove(&gridb);
        active = false;
        parent->SignalDeactivated(this);
        numActiveRubble--;
        return;
    }

    time += dt;

    switch (motionState) {
    case MS_INFLIGHT:
    case MS_BOUNCING:
        if (motionState == MS_INFLIGHT) {
            if (time < inFlightTime) {
                mCurAngle = rotationalVelocity * time + mInitialAngle;

                mPos.AddScale(source, initVelXZ, time);

                mPos.y += initVelY * time - 12.5f * time * time;
            } else {
                HandleGroundHit(dt, 0, false);
                motionState = MS_BOUNCING;
            }
        }

        if (motionState == MS_BOUNCING) {
            if (time < inFlightTime + totalBounceTime) {
                if (!sphericalRubbleRotation) {
                    mCurAngle = 0.0f;
                } else {
                    F32 remainingTime = time - (inFlightTime + totalBounceTime);
                    F32 curVelocity = rotationalAcceleration * remainingTime;
                    mCurAngle = 0.5f * (curVelocity * remainingTime);
                }

                mPos.AddScale(source, initVelXZ, time);
                mPos.y = target.y;

                F32 currentBounceVelY0 = inAirEndVelY;
                F32 currentBounceTime = oneBounceTimeCoef;
                F32 checkTime = inFlightTime;
                U32 i;
                for (i = 0; i < 5; i++) {
                    currentBounceTime *= bounceCoef; currentBounceVelY0 *= bounceCoef;
                    checkTime += currentBounceTime;
                    if (time < checkTime) {
                        F32 inBounceTime = time - (checkTime - currentBounceTime);
                        mPos.y += currentBounceVelY0 * inBounceTime - 12.5f * inBounceTime * inBounceTime;
                        break;
                    }
                }
                if (i < 3) {
                    if (currentBounceNum != i) {
                        currentBounceNum = i;
                        HandleGroundHit(dt, i, false);
                    }
                }
            } else {
                mCurAngle = 0.0f;
                mPos = target;
                time = 0.0f;
                motionState = MS_SETTLING;
            }
        }
        UpdateRubbleModel();
        break;
    case MS_SETTLING:
        motionState = MS_SETTLED;
        moreFlags |= k_MORE_FLAGS_THROWABLE;
        HandleGroundHit(dt, 0, true);
        if (NPCCollision) {
            SetupMeshCircle();
        }
        break;
    case MS_SETTLED:
        break;
    }

    xQuickCullForBound(&bound.qcd, &bound);
#if DEBUG
    xQuickCullDebugRegister(&bound.qcd);
#endif

    zGridUpdateEnt(this);
}

void zRubble::Reset()
{
    xEntReset(this);
    xEntHide(this);
    xGridRemove(&gridb);
    active = false;
    pickedup = false;
    if (parent) {
        parent->SignalDeactivated(this);
    }
    ReleaseCircle();
    NPCCollision = false;
    meltingTime = -1.0f;
    melting = false;
    if (model) {
        model->Scale.assign(1.0f);
        model->Alpha = 1.0f;
    }
}

void RubbleEventWrapper(xBase* from, xBase* to, U32 toEvent, const F32* toParam, xBase* toParamWidget,
                        U32 toParamWidgetID)
{
    ((zRubbleGenerator*)to)->HandleEvent(from, toEvent, toParam, toParamWidget, toParamWidgetID);
}

void zRubbleGeneratorSceneSetup(zScene* scene)
{
    numActiveGenerators = 0;
    rubblePoolCount = 0;

    if (scene->baseCount[eBaseTypeRubbleGenerator] == 0) {
        return;
    }

    U32 randomModelID = 0;
    zRubbleGenerator* current = (zRubbleGenerator*)scene->baseList[eBaseTypeRubbleGenerator];
    zRubbleGenerator* last = current + scene->baseCount[eBaseTypeRubbleGenerator];
    while (current < last) {
        if (current->IsOn())
            numActiveGenerators++;
        if (randomModelID == 0)
            randomModelID = current->GetFirstModel();
        rubblePoolCount += current->GetSpawnLimit() + 1;
        current++;
    }
    xASSERT_FMT_L(1130, randomModelID != 0, "No models in rubble generator");

    if (rubblePoolCount > zRubble_MAX_RUBBLES) {
        rubblePoolCount = zRubble_MAX_RUBBLES;
    }

    rubblePool = new (eMemStaticType_0, eMemMgrTag_Rubble) zRubble[rubblePoolCount];
    for (U32 i = 0; i < rubblePoolCount; i++) {
        rubblePool[i].Init(i, randomModelID);
    }
    numActiveRubble = 0;

    landDustConfig = zFX::light_dust::default_config;

    landDustConfig.emit_rate = 300.0f;
    landDustConfig.min_life = 0.5f;
    landDustConfig.size_delta = 0.5f;
    landDustConfig.slow = 70.0f;
    landDustConfig.velocity_min = 10.0f;
    landDustConfig.velocity_max = 15.0f;
    landDustConfig.size_delta = 2.0f;
    landDustConfig.glow = 0.03f;
    landDustConfig.velocity_dir_scale.assign(1.0f, 0.1f, 1.0f);

#if DEBUG || RELEASE
    xTWEAK_BOOL("FX|Rubble Generator|Display Bounds", &displayBounds, NULL, NULL, 0);
    xTWEAK_BOOL("FX|Rubble Generator|Display To Points", &displayToPoints, NULL, NULL, 0);
    zFX::light_dust::add_tweaks("FX|Rubble Generator|", &landDustConfig);
#endif
}

void zRubbleGeneratorUpdate(zScene* scene, F32 dt)
{
    if (numActiveGenerators > 0) {
        zRubbleGenerator* current = (zRubbleGenerator*)scene->baseList[eBaseTypeRubbleGenerator];
        zRubbleGenerator* last = current + scene->baseCount[eBaseTypeRubbleGenerator];
        while (current < last) {
            if (current->IsOn())
                current->Update(dt);
            current++;
        }
    }

    if (numActiveRubble > 0) {
        for (U32 i = 0; i < rubblePoolCount; i++) {
            if (rubblePool[i].IsActive())
                rubblePool[i].Update(dt);
        }
    }
}

void zRubbleGeneratorRender()
{
    if (numActiveRubble > 0) {
        for (U32 i = 0; i < rubblePoolCount; i++) {
            if (rubblePool[i].IsActive()) {
                xEntRender(&rubblePool[i]);
#if DEBUG || RELEASE
                if (displayBounds) {
                    xDrawSetColor(g_RED);
                    xBoundDraw(&rubblePool[i].bound);
                }
#endif
            }
        }
    }

#if DEBUG || RELEASE
    if (numActiveGenerators > 0) {
        zRubbleGenerator* current = (zRubbleGenerator*)xglobals->sceneCur->baseList[eBaseTypeRubbleGenerator];
        zRubbleGenerator* last = current + xglobals->sceneCur->baseCount[eBaseTypeRubbleGenerator];
        while (current < last) {
            if (current->IsOn()) {
                current->DebugRender();
            }
            current++;
        }
    }
#endif
}

void zRubbleGeneratorReset(zScene* scene)
{
    numActiveRubble = 0;
    for (U32 i = 0; i < rubblePoolCount; i++) {
        rubblePool[i].Reset();
    }

    numActiveGenerators = 0;
    zRubbleGenerator* current = (zRubbleGenerator*)scene->baseList[eBaseTypeRubbleGenerator];
    zRubbleGenerator* last = current + scene->baseCount[eBaseTypeRubbleGenerator];
    while (current < last) {
        current->Reset();
        current++;
    }
}

void zRubbleGenerator::DestroyAllRubbles()
{
    numActiveRubble = 0;
    for (U32 i = 0; i < rubblePoolCount; i++) {
        rubblePool[i].Destroy();
    }
}

void zRubbleGenerator::InitDynamic(xBase& data, xDynAsset& asset, size_t asset_size)
{
    xDynAssetValidateMin_L(1263, asset, asset_size, zRubbleGeneratorAsset, "game_object:RubbleGenerator");
    new (&data) zRubbleGenerator((zRubbleGeneratorAsset*)&asset, asset_size);
}

zRubbleGenerator::zRubbleGenerator(zRubbleGeneratorAsset* asset, U32) : asset(asset)
{
    xBaseInit(this, asset);

    models = new (eMemStaticType_0, eMemMgrTag_Model) ModelData[asset->modelCount];
    U32* modelIDs = (U32*)xMEMADVANCE(asset, asset->modelOffset + (U32)sizeof(xDynAsset));
    for (U32 i = 0; i < asset->modelCount; i++) {
        models[i].file = xModelFindAtomic(modelIDs[i], &modelIDs[i]);
        xASSERT_FMT_L(1278, models[ i ].file != NULL, "Model ID %08X not found for rubble generator", modelIDs[i]);
        models[i].bucket = xModelBucket_GetBuckets(models[i].file);
        xASSERT_FMT_L(1280, models[ i ].bucket != NULL, "Model Bucket ID %08X not found for rubble generator", modelIDs[i]);
        models[i].destructibleAsset = (xDestructibleAsset*)xSTFindAsset(xStrHashCat(modelIDs[i], "_destruct"));
    }

    SetupMarkers(asset->spawnFrom, spawnFrom, spawnFromCount);
    SetupMarkers(asset->spawnTo, spawnTo, spawnToCount);
    spawnToOccupied = new (eMemStaticType_0, eMemMgrTag_Rubble) void*[spawnToCount];
    for (U32 i = 0; i < spawnToCount; i++) {
        spawnToOccupied[i] = NULL;
    }

    zRubble TestRubble;
    bool valid = true;
    for (U32 i = 0; i < spawnFromCount && valid; i++) {
        for (U32 j = 0; j < spawnToCount && valid; j++) {
            valid = TestRubble.TestSimulationParameters(&spawnFrom[i].pos, &spawnTo[j].pos, asset->minLaunchAngle,
                                                        asset->maxLaunchAngle, 25.0f, asset->minRotations,
                                                        asset->minBouncesDistRatio, asset->maxBouncesDistRatio);
        }
    }

    eventFunc = RubbleEventWrapper;

    link = (xLinkAsset*)xMEMADVANCE(modelIDs, asset->modelCount * (U32)sizeof(U32));

    asset->launchSoundGroup = xSndMgrGetSoundGroup(asset->launchSoundGroupId);
    asset->landSoundGroup = xSndMgrGetSoundGroup(asset->landSoundGroupId);

    Reset();
}

void zRubbleGenerator::Update(F32 dt)
{
    if (frozenObjectFountain) {
        if (hitByFreezeRay) {
            timeToFreeze -= dt;
            if (timeToFreeze <= 0.0f) {
                Spawn();
                timeToFreeze = 1.5f;
            }
        } else {
            timeToFreeze = 1.5f;
        }
        hitByFreezeRay = false;
        return;
    }

    if (!initialGeneration) {
        if (asset->flags & k_ZRUBBLEGENERATORASSET_INITIAL_GENERATION) {
            for (S32 i = 0; i < (S32)GetSpawnLimit(); i++) {
                Spawn();
            }
        }
        initialGeneration = true;
    }

    if (asset->spawnRate > 0.0f) {
        if (asset->spawnLimit == 0 || spawnCount < (S32)asset->spawnLimit) {
            nextSpawnTime -= dt;
            while (nextSpawnTime < 0.0f && (asset->spawnLimit == 0 || spawnCount < (S32)asset->spawnLimit)) {
                Spawn();
                nextSpawnTime += asset->spawnRate;
            }
        } else {
            nextSpawnTime = asset->spawnRate;
        }
    }
}

void zRubbleGenerator::HandleEvent(xBase*, U32 toEvent, const F32*, xBase*, U32)
{
    switch (toEvent) {
    case eEventReset:
    case eEventDebugReset:
        Reset();
        break;
    case eEventOn:
        if (!on) {
            on = true;
            numActiveGenerators++;
        }
        break;
    case eEventOff:
        if (on) {
            on = false;
            numActiveGenerators--;
            xASSERT_L(1403, numActiveGenerators >= 0);
        }
        break;
    case eEventSpawn:
        if (on)
            Spawn();
        break;
    case eEventDestroyAllRubbles:
        DestroyAllRubbles();
    }
}

void zRubbleGenerator::Reset()
{
    on = asset->flags & k_ZRUBBLEGENERATORASSET_START_ON;
    frozenObjectFountain = asset->flags & k_ZRUBBLEGENERATORASSET_FROZEN_OBJECT_FOUNTAIN;
    if (frozenObjectFountain) {
        on = true;
    }
    if (on)
        numActiveGenerators++;
    nextSpawnTime = asset->spawnRate;
    spawnCount = 0;
    modelUsedSetBits = 0;
    modelUsedMask = 0;
    hitByFreezeRay = false;
    timeToFreeze = 1.5f;
}

void zRubbleGenerator::Spawn()
{
    if (spawnFromCount)
        Spawn(spawnFrom[xrand_RandomInt32() % spawnFromCount]);
}

void zRubbleGenerator::Spawn(const zRubbleMarker& from)
{
    if (spawnToCount == 0 || (frozenObjectFountain && !hitByFreezeRay)) {
        return;
    }

    U32 spawnStatus[32], spawnStatusCount = 0;
    for (U32 i = 0; i < spawnToCount; i++) {
        if (!spawnToOccupied[i]) {
            spawnStatus[spawnStatusCount++] = i;
            // BUG: > instead of >=, writes spawnStatus[32]
            if (spawnStatusCount > 32)
                break;
        }
    }

    if (spawnStatusCount == 0) {
        return;
    }

    U32 modelIndex =
        xrand_RandomChoice(modelUsedMask, modelUsedSetBits, asset->modelCount, (xRandomChoiceRule)asset->repeatType);
    xASSERT_FMT_L(1481, modelIndex < asset->modelCount, "Random choice is screwed up. This is really bad");

    const ModelData& data = models[modelIndex];

    U32 spawnToIndex;
    while (true) {
        if (spawnStatusCount == 0) {
            xFAIL_MSG_L(1492, "Rubble Generator spawn failed. All destinations are occupied!");
            return;
        }

        spawnToIndex = xrand_RandomInt32() % spawnStatusCount;
        if (CheckSpawnStatus(data.file, spawnStatus[spawnToIndex])) {
            spawnToIndex = spawnStatus[spawnToIndex];
            break;
        }

        for (U32 i = spawnToIndex; i < spawnStatusCount - 1; i++) {
            spawnStatus[i] = spawnStatus[i + 1];
        }
        spawnStatusCount--;
    }

    const zRubbleMarker& to = spawnTo[spawnToIndex];

    for (S32 i = 0; i < (S32)rubblePoolCount; i++) {
        if (!rubblePool[i].IsActive()) {
            const U32* modelIDs = (const U32*)xMEMADVANCE(asset, asset->modelOffset + (U32)sizeof(xDynAsset));
            F32 launchAngle = xrand_RandomFloatRange(asset->minLaunchAngle, asset->maxLaunchAngle);
            F32 rotations = xrand_RandomFloatRange(asset->minRotations, asset->maxRotations);
            F32 totalBouncesDistRatio = xrand_RandomFloatRange(asset->minBouncesDistRatio, asset->maxBouncesDistRatio);
            bool isSphericalRubble = asset->flags & k_ZRUBBLEGENERATORASSET_SPHERICAL_RUBBLE;
            if (rubblePool[i].Activate(from.pos, to.pos, launchAngle, rotations, totalBouncesDistRatio, data,
                                       modelIDs[modelIndex], this, asset->landEffectType, asset->landSoundGroup,
                                       isSphericalRubble)) {
                spawnToOccupied[spawnToIndex] = &rubblePool[i];
                zEntEvent(this, this, eEventSpawned);
                xSndMgrPlay(asset->launchSoundGroup, 0, NULL);
                if (asset->flags & k_ZRUBBLEGENERATORASSET_NPC_COLLISION)
                    rubblePool[i].SetNPCCollision(true);
                else
                    rubblePool[i].SetNPCCollision(false);
                if (asset->flags & k_ZRUBBLEGENERATORASSET_SMASH_ME_PLEASE)
                    rubblePool[i].SetSmashMePlease(true);
                else
                    rubblePool[i].SetSmashMePlease(false);
            }
            break;
        }
    }
}

void zRubbleGenerator::SignalDeactivated(const void* object)
{
    for (U32 i = 0; i < spawnToCount; i++)
        if (spawnToOccupied[i] == object) {
            spawnToOccupied[i] = NULL;
            break;
        }
}

U32 zRubbleGenerator::GetFirstModel() const
{
    if (asset->modelCount == 0)
        return 0;
    const U32* modelIDs = (const U32*)xMEMADVANCE(asset, asset->modelOffset + (U32)sizeof(xDynAsset));
    return modelIDs[0];
}

void zRubbleGenerator::SetupMarkers(U32 baseID, zRubbleMarker*& marker, U32& count)
{
    xBase* b = zSceneFindObject(baseID);
    if (b && b->baseType == eBaseTypeGroup) {
        xGroup* group = (xGroup*)b;
        count = xGroupGetCount(group);
        marker = new (eMemStaticType_0, eMemMgrTag_Rubble) zRubbleMarker[count];
        for (U32 i = 0; i < count; i++) {
            U32 size;
            void* asset = xSTFindAsset(xGroupGetItem(group, i), &size);
            if (asset && size == sizeof(xVec3)) {
                marker[i].pos = *(xVec3*)asset;
            }
            else if (asset && size == sizeof(pointer_asset)) {
                marker[i].pos = ((pointer_asset*)asset)->loc;
            } else {
                xFAIL_MSG_L(1587, "Unsupported type");
            }
        }
    } else {
        U32 size;
        void* asset = xSTFindAsset(baseID, &size);
        if (asset && size == sizeof(xVec3)) {
            count = 1;
            marker = new (eMemStaticType_0, eMemMgrTag_Rubble) zRubbleMarker[1];
            marker->pos = *(xVec3*)asset;
        }
        else if (asset && size == sizeof(pointer_asset)) {
            count = 1;
            marker = new (eMemStaticType_0, eMemMgrTag_Rubble) zRubbleMarker[1];
            marker->pos = ((pointer_asset*)asset)->loc;
        } else {
            xFAIL_MSG_L(1609, "Unsupported type");
        }
    }
}

bool zRubbleGenerator::CheckSpawnStatus(RpAtomic* file, U32 which) const
{
    if (!file) {
        return false;
    }

    xSphere sphere;
    sphere.center = spawnTo[which].pos;
    sphere.center.y += file->boundingSphere.radius;
    sphere.r = file->boundingSphere.radius;

    xBound bound;
    xBoundFromSphere(bound, sphere);

    bool hit = false;
    zRubbleHitCallback cb(&sphere, &hit);
    xGridCheckBound(colls_grid, bound, bound.qcd, cb);
    if (hit) {
        return false;
    }

    xGridCheckBound(colls_oso_grid, bound, bound.qcd, cb);
    if (hit) {
        return false;
    }

    xGridCheckBound(npcs_grid, bound, bound.qcd, cb);
    if (hit) {
        return false;
    }

    return true;
}

#if DEBUG || RELEASE
void zRubbleGenerator::DebugRender()
{
    if (displayToPoints) {
        for (U32 i = 0; i < spawnToCount; i++) {
            xDrawMarker(&spawnTo[i].pos, 0.5f, 0);
        }
    }
}
#endif
