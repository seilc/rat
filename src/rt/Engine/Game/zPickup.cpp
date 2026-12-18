#include "xCommon.h"
#include "zPickup.h"

#include "zSparkEmitterAsset.h"
#include "zGlobals.h"
#include "zPlayer.h"
#include "zCommonPlayer.h"
#include "zUICustomLevelManager.h"
#include "zContextObject.h"
#include "zGame.h"
#include "zCam.h"
#include "zRenderState.h"
#include "zEvent.h"
#include "zBase.h"
#include "zScene.h"
#include "zHashes.h"
#include "xFX.h"
#include "xModelBucket.h"
#include "xSndMgr.h"
#include "xRand.h"
#include "xDebugTweak.h"
#include "xScene.h"
#include "xEvent.h"
#include "xEntMotion.h"
#include "xMovePoint.h"
#include "xHud.h"
#include "xFile.h"
#include "iModel.h"

#include "decomp.h"

xTWEAKABLE F32 kFlyToInterfaceTime = 0.7f;
xTWEAKABLE F32 kFlyToInterfaceX = 0.53f;
xTWEAKABLE F32 kFlyToInterfaceY = 0.43f;
xTWEAKABLE F32 kFlyToInterfaceZ = 1.0f;
xTWEAKABLE F32 kFlyToInterfaceScale = 0.06f;
xTWEAKABLE F32 SpawnDelayTime = 0.1f;
xTWEAKABLE F32 SPIRAL_DECAY_TIME = 2.0f;
xTWEAKABLE F32 SPIRAL_DECAY_STEP = 0.2f;

static xMat3x3 sPickupOrientation = {
    { 1.0f, 0.0f, 0.0f }, 0,
    { 0.0f, 1.0f, 0.0f }, 0,
    { 0.0f, 0.0f, 1.0f }, 0
};

xTWEAKABLE F32 PICKUP_FADE_DIST = 20.0f;
xTWEAKABLE F32 PICKUP_CULL_DIST = 100.0f;
F32 PICKUP_FADE_DIST_SQR;
F32 PICKUP_CULL_DIST_SQR;

zPickup::Table* zPickup::table;
zPickup* zPickup::extras;
zPickup::InstanceAsset* zPickup::extra_assets;
S32 zPickup::extras_used;
S32 zPickup::extras_max;
zSparkEmitterAsset* zPickup::sparkEmitterAsset;
F32 zPickup::lastdt;
xFXRibbon zPickup::ribbon[4];
F32 zPickup::spiralDecay;

static const xFXRibbon::curve_node ribbon_curve[2] = {
    { 0.0f, { 0xFF, 0x00, 0x00, 0xFF }, 0.05f },
    { 1.0f, { 0x00, 0x00, 0xFF, 0x20 }, 1.0f }
};

inline zPickup* zPickup::PickupsBegin()
{
    return (zPickup*)globals.sceneCur->baseList[eBaseTypeInPickup];
}

inline zPickup* zPickup::PickupsEnd()
{
    return PickupsBegin() + globals.sceneCur->baseCount[eBaseTypeInPickup];
}

void zPickup::SceneSetup()
{
    U32 size;
    table = (Table*)xSTFindAsset(xStrHash("PICKUPTYPES"), &size);
    if (table) {
        xTableAssetValidate_L(129, *table, size, Table, TableEntry, "Pickup Table");

        PICKUP_FADE_DIST_SQR = xsqr(PICKUP_FADE_DIST);
        PICKUP_CULL_DIST_SQR = xsqr(PICKUP_CULL_DIST);

        SetupExtras();

        static zSparkEmitterAsset _sparkEmitterAsset;
        sparkEmitterAsset = &_sparkEmitterAsset;
        sparkEmitterAsset->SetDefaults();

#if DEBUG || RELEASE
        xTWEAK("Widgets|Pickups|kFlyToInterfaceTime", &kFlyToInterfaceTime, -9.99f, 9.99f, NULL, NULL, 0);
        xTWEAK("Widgets|Pickups|FlyToInterfaceX", &kFlyToInterfaceX, -9.99f, 9.99f, NULL, NULL, 0);
        xTWEAK("Widgets|Pickups|FlyToInterfaceY", &kFlyToInterfaceY, -9.99f, 9.99f, NULL, NULL, 0);
        xTWEAK("Widgets|Pickups|FlyToInterfaceZ", &kFlyToInterfaceZ, -9.99f, 9.99f, NULL, NULL, 0);
        xTWEAK("Widgets|Pickups|FlyToInterfaceScale", &kFlyToInterfaceScale, -9.99f, 9.99f, NULL, NULL, 0);
        xTWEAK("Widgets|Pickups|SpawnDelayTime", &SpawnDelayTime, -9.99f, 9.99f, NULL, NULL, 0);
#endif
    }
}

void zPickup::SceneExit()
{
    for (U32 i = 0; i < 4; i++) {
        ribbon[i].clear();
    }
}

void zPickup::ResetAll()
{
    ResetExtras();
}

void zPickup::InitDynamic(xBase& obj, xDynAsset& asset, size_t asset_size)
{
    xDynAssetValidate_L(168, asset, asset_size, InstanceAsset, InstanceAsset::type_name());
    ((zPickup&)obj).Init((InstanceAsset&)asset);
}

bool zPickup::Init(InstanceAsset& asset_)
{
    U32 tmpSize;
    xASSERT_L(175, table!=NULL);

    this->asset = &asset_;
    xBaseInit(this, asset);
    link = linkCount ? (const xLinkAsset*)(asset + 1) : NULL;

    xASSERT_FMT_L(182, state == eOff, "Initializing a Pickup that is not off!");
    xASSERT_FMT_L(183, model == NULL, "Pickup model not NULL, and it should be!");
    xASSERT_FMT_L(184, effect_model == NULL, "Pickup effect_model not NULL, and it should be!");

    state = eOff;
    model = effect_model = NULL;

    tableEntry = FindTableEntry(asset->typeHash);
    xASSERT_FMT_L(191, tableEntry, "Asset \"%s\"(0x%08x) has an invalid type of pickup with hash: 0x%08x", xSceneID2Name(xglobals->sceneCur, asset->id), asset->id, asset->typeHash);
    if (!tableEntry) {
        CheckIntegrity();
        return false;
    }
    if (!tableEntry->bInitialized) {
        tableEntry->flyingSoundGroupHandle = xSndMgrGetSoundGroup(tableEntry->flyingSoundGroupID);
        tableEntry->usedSoundGroupHandle = xSndMgrGetSoundGroup(tableEntry->usedSoundGroupID);
        tableEntry->cantUseSoundGroupHandle = xSndMgrGetSoundGroup(tableEntry->cantUseSoundGroupID);
        tableEntry->bInitialized = 1;
    }

    xASSERT_MSG_L(205, tableEntry, "Unable to find pickup type in pickup table (PICKUPTYPES)");

    eventFunc = zPickupEventCB;

    RpAtomic* modelData = (RpAtomic*)xSTFindAsset(tableEntry->modelID, &tmpSize);

    model = xModelInstanceAlloc(modelData, this, 0);
    CheckIntegrity();

    xModelInstanceSetIDSafeDesign_L(218, model, tableEntry->modelID);
    if (!model) {
        CheckIntegrity();
        return false;
    }
    model->Flags &= (U16)~ModelInstance_Eval;
    model->Flags |= (U16)ModelInstance_ExternalColor;
    model->modelID = tableEntry->modelID;

    if (tableEntry->pulseModelID) {
        modelData = (RpAtomic*)xSTFindAsset(tableEntry->pulseModelID, &tmpSize);

        effect_model = xModelInstanceAlloc(modelData, this, 0);
        xASSERT_DESIGN_L(235, effect_model, "Cannot allocate memory for pickup pulse model instance");
        xModelInstanceSetIDSafe_L(236, effect_model, tableEntry->pulseModelID);
        if (!effect_model) {
            CheckIntegrity();
            return true;
        }
        effect_model->Flags &= (U16)~ModelInstance_Eval;
        effect_model->Flags |= (U16)ModelInstance_ExternalColor;
        effect_model->modelID = tableEntry->modelID;
    } else {
        effect_model = NULL;
    }

    if (asset->typeHash == HASH_Gallery) {
        static xFXRibbon::config_type cfg;
        cfg.flags = 1;
        cfg.blend_src = rwBLENDSRCALPHA;
        cfg.blend_dst = rwBLENDONE;
        cfg.life_time = 1.0f;
        cfg.pivot = 0.5f;
        cfg.curve = ribbon_curve;
        cfg.curve_size = ARRAY_LENGTH(ribbon_curve);
        cfg.raster = xFXRibbon::get_raster("fx_streak1");

        for (U32 i = 0; i < 4; i++) {
            ribbon[i].set_config(&cfg);
        }
    }

    Reset();
    fx = NULL;
    CheckIntegrity();
    return true;
}

void zPickup::Reset()
{
    available = true;
    state = eResting;
    Pos() = asset->pos;
    model->Scale = 0.0f;
    glow_time = tableEntry->pulseTime;

    if (asset->typeHash == HASH_Gallery) {
        if (zUIIncrediblesFindCurrentScene()->flags & SCENEFLAGS_GALLERY) {
            state = eOff;
            available = false;
            spiralDecay = 0.0f;
        }
    }
}

void zPickupEventCB(xBase* from, xBase* to, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32 toParamWidgetID)
{
    xASSERT_L(304, to);
    xASSERT_L(305, to->baseType == eBaseTypeInPickup);
    ((zPickup*)to)->EventCB(from, to, toEvent, toParam, toParamWidget, toParamWidgetID);
}

void zPickup::EventCB(xBase*, xBase* to, U32 toEvent, const F32*, xBase*, U32)
{
    switch (toEvent) {
    case eEventVisible:
    case eEventCollision_Visible_On:
    case eEventFastVisible:
        state = eResting;
        break;
    case eEventInvisible:
    case eEventCollision_Visible_Off:
    case eEventFastInvisible:
        state = eOff;
        break;
    case eEventReset:
    case eEventDebugReset:
        Reset();
        break;
    case eEventPickup:
        if (state == eResting)
            BeUsed();
        break;
    case eEventContextFX:
        zContextObjectManager::AddEntFX((xEnt*)to);
        break;
    }
}

void zPickup::TryBeGrabbedAll(zPlayer* currentPlayer)
{
    zPickup* it = PickupsBegin(), *end = PickupsEnd();
    for (S32 i = 0; i < 2; i++) {
        for (; it != end; it++) {
            if (it->IsNearPlayer(currentPlayer, 2.0f)) {
                if (it->CanGalleryPickupBeUsed(currentPlayer)) {
                    it->BeGrabbedNoFly(currentPlayer);
                    it->player = currentPlayer;
                    zUIIncrediblesFindCurrentScene()->flags |= SCENEFLAGS_GALLERY;
                    zEntEvent(it, eEventPickup);
                }
            }
        }
        it = extras;
        end = it + extras_used;
    }
}

inline bool zPickup::IsNearPlayer(zPlayer* player, F32 range) const
{
    F32 playerDist2 = player->bound.sph.center.Distance2(Pos());
    return playerDist2 <= xsqr(range);
}

bool zPickup::CanGalleryPickupBeUsed(zPlayer* player) const
{
    if (!available) {
        return false;
    }
    if (state != eResting) {
        return false;
    }
    if (player->IsDead()) {
        return false;
    }
    return true;
}

void zPickup::BeUsed()
{
    if (etype == eHealth) {
        player->GiveHealth(tableEntry->healthGain * pointsMultiplier, true);
    } else {
        ((zCommonPlayer*)player)->GiveExperiencePoints(tableEntry->powerGain * pointsMultiplier);
    }

    state = eOff;

    if (tableEntry->usedSoundGroupHandle != ISND_INVALID_SND_GROUP_HANDLE) {
        xSndMgrPlay(tableEntry->usedSoundGroupHandle, 0, NULL);
    }
}

void zPickup::BeGrabbedNoFly(zPlayer*)
{
    grabPos = Pos();
    state = eOff;
    timer = 0.0f;
    if (tableEntry->usedSoundGroupHandle != ISND_INVALID_SND_GROUP_HANDLE) {
        xSndMgrPlay(tableEntry->usedSoundGroupHandle, 0, NULL);
    }

    xVec3 dir = { 0.0f, 1.0f, 0.0f };

    spiralDecay = SPIRAL_DECAY_TIME;
}

void zPickup::Update(F32 dt)
{
    CheckIntegrity();
    lastdt = dt;

    if (!available) {
        return;
    }
    if (zGameIsPaused()) {
        return;
    }
    if (state == eOff) {
        return;
    }

    if (delay >= 0.0f) {
        delay -= dt;
        return;
    }

    switch (state) {
    case eResting:
        UpdateFX(dt);
        break;
    case eFlyingToPlayer:
    {
        timer += dt;
        F32 grabDist = player->bound.sph.r;
        xVec3 playerPos = player->bound.sph.center, toPlayer;
        toPlayer.Sub(playerPos, Pos());
        F32 distToPlayer = toPlayer.normalize();
        if (distToPlayer > grabDist) {
            F32 timeToPlayer = 0.5f - timer;
            F32 speed = timeToPlayer > 0.0f ? distToPlayer / timeToPlayer : 60.0f;
            if (speed < 2.4f) {
                speed = 2.4f;
            }
            Pos().AddScale(toPlayer, speed * dt);
        } else {
            state = eFlyingToInterface;
            timer = 0.0f;
        }
        break;
    }
    }

    CheckIntegrity();
}

void zPickup::UpdateFX(F32)
{
}

void zPickup::RenderAll()
{
    zRenderState(eRenderStateDefault);

    zPickup* it = PickupsBegin(), *end = PickupsEnd();
    for (S32 i = 0; i < 2; i++) {
        for (; it != end; it++) it->Render();
        it = extras;
        end = it + extras_used;
    }
}
void zPickup::RenderPostPickedupFX(F32 dist)
{
    xVec3 pos;
    pos = Pos();
    pos.AddScale(sPickupOrientation.at, dist);
    ribbon[0].insert(pos, sPickupOrientation.up, 1.0f, 1.0f, 0);
    ribbon[1].insert(pos, sPickupOrientation.at, 1.0f, 1.0f, 0);

    pos = Pos();
    xVec3 at;
    at = sPickupOrientation.at;
    at.negate();
    pos.AddScale(at, dist);
    ribbon[2].insert(pos, sPickupOrientation.up, 1.0f, 1.0f, 0);
    ribbon[3].insert(pos, at, 1.0f, 1.0f, 0);
}

void zPickup::Render()
{
    if (!available) {
        return;
    }

    if (state == eOff) {
        if (spiralDecay >= EPSILON) {
            spiralDecay -= SPIRAL_DECAY_STEP;
            if (spiralDecay >= 0.0f) {
                if (asset->typeHash == HASH_Gallery) {
                    RenderPostPickedupFX(spiralDecay);
                }
                model->Scale.assign(spiralDecay / SPIRAL_DECAY_TIME);
                xModelBucket_Add(model, true);
            } else {
                spiralDecay = 0.0f;
            }
        }
        return;
    }

    F32 distanceFadeAlpha;
    if (DistanceCull((xVec3&)model->Mat->pos, distanceFadeAlpha))
        return;
    if (effect_model) {
        xMat4x3Copy((xMat4x3*)effect_model->Mat, (xMat4x3*)model->Mat);
    }

    *(xMat3x3*)model->Mat = sPickupOrientation;
    if (xModelSphereCull(iModelWorldBoundSphere(model->Data, model->Mat))) {
        return;
    }

    model->Alpha = 0.3f * distanceFadeAlpha;
    xModelBucket_Add(model, true);

    if (effect_model) {
        glow_time -= globals.update_dt;
        while (glow_time < 0.0f) {
            glow_time += tableEntry->pulseTime;
        }

        F32 u = 1.0f - glow_time / tableEntry->pulseTime;
        if (model->Scale.y) {
            effect_model->Mat->pos.y -= model->Scale.y * (u * tableEntry->pulseMoveDown);
        } else {
            effect_model->Mat->pos.y -= u * tableEntry->pulseMoveDown;
        }

        F32 old_alpha = model->Alpha;
        xVec3 effect_scale;
        effect_scale.assign(u * tableEntry->pulseAddScale + 1.0f);
        effect_model->Alpha = 1.0f - u;

        xVec3 delta;
        delta.Sub((xVec3&)effect_model->Mat->pos, globals.cam->mat.pos);
        delta.y = 0.0f;
        F32 ds2 = xsqr(delta.x) + xsqr(delta.z);
        if (ds2 < 0.1f)
            return;
        ds2 = 1.0f / xsqrt(ds2);
        delta.x *= ds2;
        delta.z *= ds2;

        xMat4x3* frame = xModelGetFrame(effect_model);
        frame->up = g_Y3;
        frame->at = delta;
        xVec3Cross(&frame->right, &g_Y3, &frame->at);

        if (model->Scale.y) {
            xVec3ScaleC(effect_scale, model->Scale.y);
        }

        xMat3x3 scale_mat;
        xMat3x3Scale(&scale_mat, &effect_scale);
        xMat3x3Mul((xMat3x3*)effect_model->Mat, &scale_mat, (xMat3x3*)effect_model->Mat);

        effect_model->RedMultiplier = tableEntry->red;
        effect_model->BlueMultiplier = tableEntry->blue;
        effect_model->GreenMultiplier = tableEntry->green;
        xModelBucket_Add(effect_model, true);
    }

    if (asset->typeHash == HASH_Gallery) {
        RenderPostPickedupFX(SPIRAL_DECAY_TIME);
    }
}

bool zPickup::DistanceCull(xVec3& pos, F32& distanceFadeAlpha)
{
    xMat4x3 mat = zCamGetMatrix();
    F32 distSqr = xVec3Dist2(&pos, &mat.pos);
    if (distSqr > PICKUP_CULL_DIST_SQR) {
        return true;
    }

    if (distSqr > PICKUP_FADE_DIST_SQR) {
        distanceFadeAlpha = 1.0f - (distSqr - PICKUP_FADE_DIST_SQR) / (PICKUP_CULL_DIST_SQR - PICKUP_FADE_DIST_SQR);
    } else {
        distanceFadeAlpha = 1.0f;
    }
    return false;
}

void zPickup::UpdateFlyToInterfaceAll(F32 dt)
{
    zPickup* it = PickupsBegin(), *end = PickupsEnd();
    for (S32 i = 0; i < 2; i++) {
        for (; it != end; it++) {
            if (it->state == eFlyingToInterface) {
                it->FlyToInterface(dt);
            }
        }
        it = extras;
        end = it + extras_used;
    }
}

void zPickup::FlyToInterface(F32 dt)
{
    if (delay > 0.0f) {
        return;
    }

    timer += dt;
    F32 timeToDest = kFlyToInterfaceTime - timer;
    if (timeToDest <= 0.0f) {
        BeUsed();
        return;
    }

    xVec3 destPos, screenPos;
    if (flyToRight) {
        screenPos.x = -kFlyToInterfaceX + 0.01f * xrand_RandomFloat();
    } else {
        screenPos.x = kFlyToInterfaceX + 0.01f * xrand_RandomFloat();
    }
    screenPos.y = kFlyToInterfaceY + 0.01f * xrand_RandomFloat();
    screenPos.z = kFlyToInterfaceZ + 0.01f * xrand_RandomFloat();

    xMat4x3ToWorld(&destPos, &globals.cam->mat, &screenPos);

    if (Pos().y - destPos.y < -12.0f) {
        Pos().y = -12.0f + destPos.y;
    }
    xVec3 vec;
    vec.Sub(destPos, Pos());
    F32 distToDest = vec.normalize();
    if (distToDest > 17.0f) {
        Pos().AddScale(destPos, vec, -17.0f);
    }

    F32 speed = distToDest / timeToDest;
    Pos().AddScale(vec, dt * speed);

    F32 percent = timer / kFlyToInterfaceTime;
    model->Scale.assign(percent * (kFlyToInterfaceScale - 1.0f) + 1.0f);
}

void zPickup::UpdateAll(F32 dt)
{
    CheckIntegrity();

    xMat3x3RMulRotY(&sPickupOrientation, &sPickupOrientation, M_PI * dt);
    sPickupOrientation.flags = 3;

    zPickup* it = PickupsBegin(), *end = PickupsEnd();
    for (S32 i = 0; i < 2; i++) {
        for (; it != end; it++) it->Update(dt);
        it = extras;
        end = it + extras_used;
    }

    UpdateExtras(dt);
}

zPickup::TableEntry* zPickup::FindTableEntry(U32 typeHash)
{
    for (U32 i = 0; i < table->numRows; i++) {
        TableEntry* entry = &table->entries[i];
        if (entry->typeHash == typeHash) {
            return entry;
        }
    }
    return NULL;
}

// UNUSED (reconstruction)
bool zPickup::GenerateExtra(U32 typeHash, eType etype, const xVec3& loc, U32 points, zPlayer* toPlayer)
{
    CheckIntegrity();

    F32 delay = 0.0f;
    S32 pointsMultiplier = 2;
    U32 oddPoints = points & 1;
    points = (points + 1) / 2;
    U32 lastPoint = points - 1;

    for (U32 i = 0; i < points; i++) {
        if (oddPoints && i == lastPoint) {
            pointsMultiplier = 1;
        }

        zPickup& pickup = extras[extras_used];
        InstanceAsset& asset = extra_assets[extras_used];
        bool noPickupAvailable = false;
        if (extras_used >= extras_max) {
            noPickupAvailable = true;
        } else {
            pickup.pointsMultiplier = pointsMultiplier;
            memset(&asset, 0, sizeof(InstanceAsset));
            asset.baseType = eBaseTypeInPickup;
            asset.baseFlags = k_XBASE_IS_ENABLED | k_XBASE_IS_VALID | k_XBASE_IS_VISIBLE_IN_CUTSCENES | k_XBASE_NO_UPDATE_CULL;
            asset.type = xStrHash(InstanceAsset::type_name());
            asset.version = InstanceAsset::VERSION;
            asset.typeHash = typeHash;
            asset.pos.x = loc.x + 0.5f * xrand_RandomFloat();
            asset.pos.y = loc.y + 0.1f * xrand_RandomFloat();
            asset.pos.z = loc.z + 0.5f * xrand_RandomFloat();
            if (!pickup.Init(asset)) {
                noPickupAvailable = true;
            }
        }

        extras_used++;

        if (noPickupAvailable) {
            extras_used--;
            TableEntry* tableEntry = FindTableEntry(typeHash);
            if (etype == eHealth) {
                toPlayer->GiveHealth(tableEntry->healthGain * pointsMultiplier, true);
            } else {
                ((zCommonPlayer*)toPlayer)->GiveExperiencePoints(
                    tableEntry->powerGain * pointsMultiplier);
            }
            continue;
        }

        if (toPlayer) {
            if (pickup.CanBeUsed(toPlayer)) {
                pickup.BeGrabbed(toPlayer);
                pickup.player = toPlayer;
                pickup.state = eFlyingToInterface;
                pickup.timer = 0.0f;
                pickup.delay = delay;
                pickup.flyToRight = false;
                pickup.etype = etype;
            } else {
                pickup.state = eOff;
                break;
            }
        }

        delay += 0.1f;
    }

    CheckIntegrity();
    return true;
}

#if DEBUG || RELEASE
DECOMP_FORCEACTIVE(
    "(U32)zEconomics::lastUpgradeValue >= currentExp",
    "zPlayerContainer.h",
    "index >= 0 && index < numPlayers")
#endif

void zPickup::DestroyExtra()
{
    xASSERT_L(1186, (this >= extras) && (this < (extras + extras_used)));
    if (model) {
        xModelInstanceFree_L(model, true, 1189);
        model = NULL;
    }
    if (effect_model) {
        xModelInstanceFree_L(effect_model, true, 1194);
        effect_model = NULL;
    }
}

void zPickup::SetupExtras()
{
    extras_max = 100;
    if (extras_max > 0) {
        extras = new (eMemStaticType_0, eMemMgrTag_Throwable) zPickup[extras_max];
        extra_assets = new (eMemStaticType_0, eMemMgrTag_Throwable) InstanceAsset[extras_max];
    }
    extras_used = 0;
}

void zPickup::ResetExtras()
{
    zPickup* it = extras, *end = it + extras_used;
    for (; it != end; it++) {
        it->DestroyExtra();
        it->state = eOff;
    }

    extras_used = 0;
    it = extras;
    end = it + extras_max;
    for (; it != end; it++) {
        it->model = NULL;
        it->effect_model = NULL;
        it->state = eOff;
    }
}

void zPickup::UpdateExtras(F32)
{
    CheckIntegrity();

    for (S32 i = 0; i < extras_used;) {
        if (extras[i].state == eOff) {
            extras[i].DestroyExtra();
            extras_used--;
            if (i != extras_used) {
                extras[i] = extras[extras_used];
                extra_assets[i] = extra_assets[extras_used];
                extras[i].asset = &extra_assets[i];
                extras[extras_used].state = eOff;
                extras[extras_used].model = NULL;
                extras[extras_used].effect_model = NULL;
            }
        } else {
            i++;
        }
    }

    CheckIntegrity();
}
