#include "xCommon.h"
#include "zSparkEmitter.h"

#include "containers.h"
#include "xCam.h"
#include "xDebugTweak.h"
#include "xDraw.h"
#include "xEnt.h"
#include "xEvent.h"
#include "xFont.h"
#include "xGlobals.h"
#include "xLight.h"
#include "xLightEffect.h"
#include "xMath3.h"
#include "xRand.h"
#include "xScene.h"
#include "xSndMgr.h"
#include "xSpacePartitionTree.h"
#include "zBase.h"
#include "zEvent.h"
#include "zHashes.h"
#include "zParticleCustom.h"
#include "zScene.h"

#include <stdio.h>

namespace
{
zSparkEmitterAsset default_spark_asset;
}

void zSparkEmitterAsset::SetDefaults()
{
    *this = default_spark_asset;
}

#if DEBUG || RELEASE
const char* defaultTweakPrefix = "FX|Spark Emitters";

void zSparkEmitterAsset::AddTweaks(const char* prefix)
{
    xAUTOTWEAK(prefix, "update_distance", &update_distance, 0.0f, 100000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK(prefix, "position", &position, 0, 0, NULL, NULL, 0, true);
    xAUTOTWEAK(prefix, "dir_vary", &dir_vary, 0.0f, 360.0f, &cb_tweak_convert_degrees, NULL, 0, true);
    xAUTOTWEAK(prefix, "period", &period, 0.0f, 100000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK(prefix, "period_rand", &period_rand, 0.0f, 100000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK(prefix, "lifetime_min", &lifetime_min, 0.0f, 100000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK(prefix, "lifetime_rand", &lifetime_rand, 0.0f, 100000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK(prefix, "size_min", &size_min, 0.0f, 100000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK(prefix, "size_rand", &size_rand, 0.0f, 100000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK(prefix, "velocity_min", &velocity_min, 0.0f, 100000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK(prefix, "velocity_rand", &velocity_rand, 0.0f, 100000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK(prefix, "gravity", &gravity, 0.0f, 100000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK(prefix, "num_sparks", &num_sparks, 0, 10000, NULL, NULL, 0, true);
    xAUTOTWEAK(prefix, "glint.length_min", &glint.length_min, 0.0f, 100000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK(prefix, "glint.length_rand", &glint.length_rand, 0.0f, 100000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK(prefix, "glint.length_max", &glint.length_max, 0.0f, 100000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK(prefix, "light.lightColor.r", &light.lightColor.r, 0.0f, 1.0f, NULL, NULL, 0, true);
    xAUTOTWEAK(prefix, "light.lightColor.g", &light.lightColor.g, 0.0f, 1.0f, NULL, NULL, 0, true);
    xAUTOTWEAK(prefix, "light.lightColor.b", &light.lightColor.b, 0.0f, 1.0f, NULL, NULL, 0, true);
    xAUTOTWEAK(prefix, "light.radius", &light.radius, 0.0f, 100000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK(prefix, "light.up", &light.up, 0.0f, 10.0f, NULL, NULL, 0, true);
    xAUTOTWEAK(prefix, "light.max", &light.max, 0.0f, 100000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK(prefix, "light.down", &light.down, 0.0f, 10.0f, NULL, NULL, 0, true);
    xAUTOTWEAK(prefix, "soundAsset", &soundAsset, 0, 0, NULL, NULL, 1, true);
}
#endif

void zSparkSceneEnter()
{
    default_spark_asset.update_distance = 0.0f;
    default_spark_asset.texture = 0;
    default_spark_asset.flags = zSparkEmitterAsset::FLAG_INITIALLY_ON;
    default_spark_asset.attach_obj_id = 0;
    default_spark_asset.position.assign(0.0f, 0.0f, 0.0f);
    default_spark_asset.num_sparks = 20;
    default_spark_asset.period = 0.5f;
    default_spark_asset.period_rand = 0.5f;
    default_spark_asset.lifetime_min = 0.5f;
    default_spark_asset.lifetime_rand = 0.5f;
    default_spark_asset.yaw = 0.0f;
    default_spark_asset.pitch = 0.0f;
    default_spark_asset.dir_vary = 90.0f;
    default_spark_asset.gravity = 20.0f;
    default_spark_asset.velocity_min = 5.0f;
    default_spark_asset.velocity_rand = 2.0f;
    default_spark_asset.size_min = 0.1f;
    default_spark_asset.size_rand = 0.05f;

    default_spark_asset.glint.texture = 0;
    default_spark_asset.glint.length_min = 0.3f;
    default_spark_asset.glint.length_rand = 0.15f;
    default_spark_asset.glint.length_max = 0.5f;

    xFColorInit(&default_spark_asset.light.lightColor, 1.0f, 1.0f, 1.0f, 1.0f);
    default_spark_asset.light.radius = 10.0f;
    default_spark_asset.light.up = 0.1f;
    default_spark_asset.light.max = 0.2f;
    default_spark_asset.light.down = 0.5f;

    default_spark_asset.soundAsset = 0;
}

void zSparkSceneExit()
{
}

void zSparkEmitter::Load(xBase& data, xDynAsset& asset, size_t asset_size)
{
    xDynAssetValidate_L(102, asset, asset_size, zSparkEmitterAsset, "Effect:spark_emitter");

    ((zSparkEmitter&)data).Load((zSparkEmitterAsset*)&asset);
}

void zSparkEmitter::Load(zSparkEmitterAsset* asset)
{
    this->asset = asset;

    xBaseInit(this, asset);

    eventFunc = Event;

    if (linkCount)
        link = (xLinkAsset*)(asset + 1);

    asset->yaw *= PI / 180.0f;
    asset->pitch *= PI / 180.0f;
    asset->dir_vary *= PI / 180.0f;

    F32 cpitch = icos(asset->pitch);
    emit_dir.assign(cpitch * isin(asset->yaw), isin(asset->pitch), cpitch * icos(asset->yaw));

    mSparkSystemId = mGlintSystemId = -1;

    Reset();

#if DEBUG || RELEASE
    char buffer[256];
    sprintf(buffer, "%s|%s", defaultTweakPrefix, xSceneID2Name(xglobals->sceneCur, id));
    static tweak_callback tweakCallback = tweak_callback::create_expand(AddTweaks);
    xTWEAK_BRANCH(buffer, &tweakCallback, this, 0x2);
#endif
}

void zSparkEmitter::EmitOnce(const xVec3& pos, const xVec3& dir)
{
    time_until_emit = 0.0f;
    bool successfulEmit = EmitSparks(*asset, pos, dir, last_dt, mSparkSystemId, mGlintSystemId, sparkSound);
    if (successfulEmit)
        zEntEvent(this, eEventEmitted);
}

void zSparkEmitter::EmitOnce(xEnt* ent)
{
    time_until_emit = 0.0f;

    xASSERT_L(160, ent);

    xVec3 cur_pos, cur_dir;
    xMat4x3ToWorld(&cur_pos, (xMat4x3*)ent->model->Mat, &asset->position);
    xMat3x3RMulVec(&cur_dir, (xMat3x3*)ent->model->Mat, &emit_dir);

    bool successfulEmit = EmitSparks(*asset, cur_pos, cur_dir, last_dt, mSparkSystemId, mGlintSystemId, sparkSound);
    if (successfulEmit)
        zEntEvent(this, eEventEmitted);
}

void zSparkEmitter::Update(F32 dt)
{
    last_dt = dt;

    if (mSparkSystemId == -1 && mGlintSystemId == -1) {
        U32 sparkTexID = asset->texture ? asset->texture : HASH_spark_single2;
        U32 glintTexID = asset->glint.texture ? asset->glint.texture : HASH_spark_single2_tail;
        zParticleCustomCreateSparkSystem(mSparkSystemId, sparkTexID, xSceneID2Name(xglobals->sceneCur, asset->id));
        zParticleCustomCreateGlintSystem(mGlintSystemId, glintTexID, xSceneID2Name(xglobals->sceneCur, asset->id));
    }

    if (should_look_for_track == true) {
        track_entity = (xEnt*)zSceneFindObject(asset->attach_obj_id);

        if (track_entity && !track_entity->model)
            track_entity = NULL;

        should_look_for_track = false;
    }

    if (!is_on)
        return;

    time_until_emit -= dt;

    if (time_until_emit < -0.0333f) time_until_emit = -0.0333f;

    if (time_until_emit <= 0.0f) {
        bool successfulEmit;

        if (!track_entity) {
            successfulEmit = EmitSparks(*asset, asset->position, emit_dir, dt, mSparkSystemId, mGlintSystemId, sparkSound);

#if DEBUG || RELEASE
            mLastDir = emit_dir;
#endif
        } else {
            xVec3 cur_pos, cur_dir;

            xMat4x3ToWorld(&cur_pos, (xMat4x3*)track_entity->model->Mat, &asset->position);
            xMat3x3RMulVec(&cur_dir, (xMat3x3*)track_entity->model->Mat, &emit_dir);

            successfulEmit = EmitSparks(*asset, cur_pos, cur_dir, dt, mSparkSystemId, mGlintSystemId, sparkSound);

#if DEBUG || RELEASE
            mLastDir = cur_dir;
#endif
        }

        if (successfulEmit) {
            if (!is_active) {
                is_active = true;
                zEntEvent(this, eEventEffectTurnedOn);
            }
            zEntEvent(this, eEventEmitted);
        }
        else if (!successfulEmit && is_active) {
            is_active = false;
            zEntEvent(this, eEventEffectTurnedOff);
        }

        time_until_emit += asset->period + asset->period_rand * xurand();
    }

#if DEBUG || RELEASE
    if (mRenderLastEmitPoint) {
        xDrawSphere(&mLastPos, 0.1f);
        xDrawArrow(&mLastPos, &mLastDir, false, 1.0f);
    }
#endif
}

// UNUSED: needed to match (code from RotU GC)
bool zSparkEmitter::EmitSparksLine(const zSparkEmitterAsset& emitData, const xVec3& startpos, const xVec3& endpos,
                                   const xVec3& dir, F32 begindt, F32 enddt, S32 sparkSystemId, S32 glintSystemId,
                                   xSndGroupHandle sound)
{
    zSparkEmitterAsset emitOneData = emitData;
    emitOneData.num_sparks = 1;

    bool retValue = true;
    for (S16 i = 0; i < emitData.num_sparks; i++) {
        F32 fraction = (F32)i / (F32)emitData.num_sparks;
        xVec3 emitPos, linevec;
        linevec.Sub(endpos, startpos);
        emitPos.AddScale(startpos, linevec, fraction);
        retValue &= EmitSparks(emitOneData, emitPos, dir, begindt - fraction * (begindt - enddt), sparkSystemId,
                               glintSystemId, sound);
    }
    return retValue;
}

bool zSparkEmitter::EmitSparks(const zSparkEmitterAsset& emitData, const xVec3& pos, const xVec3& dir, F32 dt,
                               S32 sparkSystemId, S32 glintSystemId, xSndGroupHandle sound)
{
    S32 num_particles = zParticleCustomRequestSpark(emitData.num_sparks, sparkSystemId);
    if (num_particles <= 0)
        return false;

    if (emitData.update_distance) {
        xASSERT_L(295, emitData.update_distance >= 0);
        if (xVec3DistFast(&pos, &xglobals->cam->mat.pos) > emitData.update_distance)
            return false;
    }

    xVec3* locList = (xVec3*)xMEMPUSHTEMP_L(num_particles * sizeof(xVec3), 0, 300);
    xVec3* dirList = (xVec3*)xMEMPUSHTEMP_L(num_particles * sizeof(xVec3), 0, 301);
    F32* lenVelList = (F32*)xMEMPUSHTEMP_L(num_particles * sizeof(F32), 0, 302);

    F32 cosangle = icos(emitData.dir_vary);

    xMat3x3 dirMat;
    xMat3x3LookVec(&dirMat, &dir);

    S32 particleCounter;
    xVec3* locPtr = locList;
    xVec3* dirPtr = dirList;
    F32* lenPtr = lenVelList;
    for (particleCounter = num_particles; particleCounter > 0; particleCounter--) {
        *locPtr = pos;
        locPtr++;

        F32 ang = 2.0f * PI * xurand();
        F32 uz = cosangle + (1.0f - cosangle) * xurand();
        F32 r = xsqrt(1.0f - uz * uz);
        dirPtr->assign(r * icos(ang), r * isin(ang), -uz);
        xMat3x3RMulVec(dirPtr, &dirMat, dirPtr);
        dirPtr->Scale(emitData.velocity_min + emitData.velocity_rand * xrand_GenRandFloat());
        dirPtr++;

        F32 length = emitData.glint.length_min + emitData.glint.length_rand * xrand_GenRandFloat();
        *lenPtr = MIN(length, emitData.glint.length_max);
        lenPtr++;
    }

    zParticleCustomEmitSpark(locList, dirList, num_particles, emitData.lifetime_min, emitData.lifetime_rand,
                             emitData.size_min, emitData.size_rand, dt, emitData.gravity, sparkSystemId);

    zParticleCustomEmitGlint(locList, dirList, lenVelList, num_particles, emitData.lifetime_min,
                             emitData.lifetime_rand, emitData.size_min, emitData.size_rand,
                             emitData.glint.length_min, emitData.glint.length_rand, emitData.glint.length_max,
                             emitData.glint.length_rand, dt, emitData.gravity, glintSystemId);

    xMEMPOPTEMP(lenVelList);
    xMEMPOPTEMP(dirList);
    xMEMPOPTEMP(locList);

    const lightInfo& light = emitData.light;
    if (emitData.flags & zSparkEmitterAsset::FLAG_USE_LIGHT)
        xLightFlash(pos, light.lightColor, light.radius, light.up, light.max, light.down);

    if (sound == ISND_INVALID_SND_GROUP_HANDLE && emitData.soundAsset)
        sound = xSndMgrGetSoundGroup(emitData.soundAsset);
    if (sound != ISND_INVALID_SND_GROUP_HANDLE)
        xSndMgrPlay(sound, 0, &pos);
    return true;
}

void zSparkEmitter::Reset()
{
    if (asset->attach_obj_id) {
        should_look_for_track = true;
        track_entity = NULL;
    } else {
        should_look_for_track = false;
    }

    is_on = asset->flags & zSparkEmitterAsset::FLAG_INITIALLY_ON;

    time_until_emit = asset->period + asset->period_rand * xurand();

    if (time_until_emit < 0.01f) time_until_emit = 0.01f; else if (time_until_emit > 1000.0f) time_until_emit = 1000.0f;

    sparkSound = xSndMgrGetSoundGroup(asset->soundAsset);

    zSparkEmitterAsset* a = asset;

    F32 cpitch = icos(a->pitch);
    emit_dir.assign(cpitch * isin(a->yaw), isin(a->pitch), cpitch * icos(a->yaw));
}

void zSparkEmitter::Event(xBase* from, xBase* to, U32 toEvent, const F32* toParam, xBase* toParamWidget,
                          U32 toParamWidgetID)
{
    xASSERT_L(387, to != NULL && to->baseType == eBaseTypeSparkEmitter);

    ((zSparkEmitter*)to)->Event(from, toEvent, toParam, toParamWidget, toParamWidgetID);
}

void zSparkEmitter::Event(xBase*, U32 toEvent, const F32*, xBase*, U32)
{
    switch (toEvent) {
    case eEventOn:
        if (is_on == true)
            break;

        is_on = true;
        is_active = false;

        time_until_emit = asset->period + asset->period_rand * xurand();
        break;

    case eEventOff:
        is_on = false;
        if (is_active)
            zEntEvent(this, eEventEffectTurnedOff);
        break;

    case eEventEmit:
        if (track_entity)
            EmitOnce(track_entity);
        else
            EmitOnce(asset->position, emit_dir);

    case eEventReset:
    case eEventDebugReset:
        Reset();
        break;
    }
}

#if DEBUG || RELEASE
void zSparkEmitter::updateEmitDir(const tweak_info& info)
{
    zSparkEmitter* s = (zSparkEmitter*)info.context;
    zSparkEmitterAsset* a = s->asset;

    F32 cpitch = icos(a->pitch);
    s->emit_dir.assign(cpitch * isin(a->yaw), isin(a->pitch), cpitch * icos(a->yaw));
}

void zSparkEmitter::AddTweaks(const tweak_info& info)
{
    char prefix[128];
    zSparkEmitter* emitter = (zSparkEmitter*)info.context;
    sprintf(prefix, "%s|%s|", defaultTweakPrefix, xSceneID2Name(xglobals->sceneCur, emitter->id));
    emitter->AddTweaks(prefix);
}

void zSparkEmitter::AddTweaks(const char* prefix)
{
    xAUTOTWEAK(prefix, "emit_dir", &emit_dir, 0, 0, NULL, NULL, 0, true);
    xAUTOTWEAK_BOOL(prefix, "is_on", &is_on, NULL, NULL, 0, true);
    xAUTOTWEAK_BOOL(prefix, "mRenderLastEmitPoint", &mRenderLastEmitPoint, NULL, NULL, 0, true);

    static tweak_callback cb_update_dir = { updateEmitDir, NULL, NULL, NULL, NULL, NULL, NULL, NULL, tweak_rtod, tweak_dtor };
    xAUTOTWEAK_FLAG(prefix, "use_light", &asset->flags, zSparkEmitterAsset::FLAG_USE_LIGHT, NULL, NULL, 0);
    xAUTOTWEAK_MEMBER(prefix, asset->, yaw, -360.0f, 360.0f, &cb_update_dir, this, 0, true);
    xAUTOTWEAK_MEMBER(prefix, asset->, pitch, -90.0f, 90.0f, &cb_update_dir, this, 0, true);
    asset->AddTweaks(prefix);
}
#endif
