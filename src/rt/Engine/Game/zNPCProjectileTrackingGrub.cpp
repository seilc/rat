#include "xCommon.h"
#include "zNPCProjectileTrackingGrub.h"

#include "xClumpColl.h"
#include "xCollideSweptSphere.h"
#include "xEntMotion.h"
#include "xGlobals.h"
#include "xHud.h"
#include "xModel.h"
#include "xScene.h"
#include "xSndMgr.h"
#include "xSpacePartitionTree.h"
#include "xstransvc.h"
#include "xString.h"
#include "xSurface.h"
#include "zBase.h"
#include "zBomb.h"
#include "zEnv.h"
#include "zGlobals.h"
#include "zNPCCommon.h"
#include "zNPCProjectileFrozen.h"
#include "zNPCProjectileGrub.h"
#include "zNPCProjectileGrubFX.h"
#include "zPlayer.h"
#include "zScene.h"
#include "zShrapnel.h"

#include <string.h>

namespace
{
    xTWEAKABLE F32 TGRUB_TURN_SPEED = 12.0f;
    xTWEAKABLE F32 TGRUB_SPEED = 5.5f;
    xTWEAKABLE F32 TGRUB_EXPLOSION_RADIUS = 0.5f;
    xTWEAKABLE F32 TGRUB_AWAY_KNOCKBACK = 10.0f;
    xTWEAKABLE F32 TGRUB_UP_KNOCKBACK = 5.0f;
    xTWEAKABLE F32 TGRUB_TRAIL_OFFSET = -0.3f;
    xTWEAKABLE F32 TGRUB_SHADOW_OFFSET = 0.3f;
    xTWEAKABLE F32 TGRUB_DECAL_SIZE = 2.0f;
    xTWEAKABLE F32 TGRUB_LIFETIME = 10.0f;
    xTWEAKABLE F32 TGRUB_RADIUS = 0.24f;

    const xDecal::curve_node decalCurve[5] = {
        { 0.0f, { 1.0f, 1.0f, 1.0f, 0.0f, 0.0f, 0.0f } },
        { 0.025f, { 1.0f, 1.0f, 1.0f, 0.8f, 1.0f, 1.0f } },
        { 0.4f, { 1.0f, 1.0f, 1.0f, 0.8f, 1.0f, 1.0f } },
        { 0.8f, { 1.0f, 1.0f, 1.0f, 0.27f, 1.0f, 1.0f } },
        { 1.0f, { 1.0f, 1.0f, 1.0f, 0.0f, 0.7f, 0.7f } },
    };

    xTWEAKABLE U32 FLY_SOUND_ID = xStrHash("GRUBFLY");
    xTWEAKABLE U32 LAUNCH_SOUND_ID = xStrHash("GRUBLAUNCH");
    xTWEAKABLE U32 SPLAT_SOUND_ID = xStrHash("GRUBHIT");
    const U32 TGRUB_BUG_MODEL_ID = xStrHash("proj_grub_seek_bug");
    const U32 TGRUB_WING_MODEL_ID = xStrHash("proj_grub_seek_wings");
    const U32 TGRUB_BUG_SURFACE_ID = xStrHash("FX_GRUB");
    const U32 TGRUB_WING_SURFACE_ID = xStrHash("FX_GRUB_WING");

    zNPCProjectileTGrubTrail::TrailConfig PuffConfig = {
        -HUGE, -0.2f, 0.2f, 0.8f, { 0.0f, 0.0f, 0.0f }, 20.0f, -2.0f, 2.0f, 0.5f, 1.0f, 0.6f, false
    };

    zNPCProjectileTGrubTrail::TrailConfig ShortTrailConfig = {
        -HUGE, -0.15f, 0.1f, 0.6f, { 0.0f, 0.0f, 0.0f }, 40.0f, -2.0f, 2.0f, 0.7f, 0.25f, 0.5f, true
    };
}

struct TGrubConfig
{
    xEnt* owner;
    xEnt* target;
    xVec3 startPos;
    xVec3 startDir;
    S32 damage;
};

xSndGroupHandle zNPCProjectileTrackingGrub::launchSoundGroup = ISND_INVALID_SND_GROUP_HANDLE;
xSndGroupHandle zNPCProjectileTrackingGrub::flyingSoundGroup = ISND_INVALID_SND_GROUP_HANDLE;
xSndGroupHandle zNPCProjectileTrackingGrub::splatSoundGroup = ISND_INVALID_SND_GROUP_HANDLE;

xSurface* tgrubScrollingSurf;
xSurface* tgrubWingScrollingSurf;

void zNPCProjectileTrackingGrub::Reset()
{
    Destroy();
}

F32 zNPCProjectileTrackingGrub::GetRadius() { return TGRUB_RADIUS; }

void zNPCProjectileTrackingGrub::Freeze()
{
    if (bugModel) {
        xVec3 velocity;
        velocity.Scale(dir, TGRUB_SPEED);
        xASSERT_FMT_L(109, position.Distance( (xVec3&)bugModel->Mat->pos ) < 0.0001f, "The model's position is off from where the grub is.");
        zNPCProjectileFreeze(*(xMat4x3*)bugModel->Mat, velocity, ezNPCProjectileFrozenType_TrackingGrub);
    }

    Destroy();
}

void zNPCProjectileTrackingGrub::StaticSetup()
{
    flyingSoundGroup = xSndMgrGetSoundGroup(FLY_SOUND_ID);
    launchSoundGroup = xSndMgrGetSoundGroup(LAUNCH_SOUND_ID);
    splatSoundGroup = xSndMgrGetSoundGroup(SPLAT_SOUND_ID);

    tgrubScrollingSurf = (xSurface*)xSceneResolvID(globals.sceneCur, TGRUB_BUG_SURFACE_ID);
    xASSERT_FMT_L(123, tgrubScrollingSurf, "Missing surface.  Get boot and repack.");
    tgrubScrollingSurf->type = 2;

    tgrubWingScrollingSurf = (xSurface*)xSceneResolvID(globals.sceneCur, TGRUB_WING_SURFACE_ID);
    xASSERT_FMT_L(127, tgrubWingScrollingSurf, "Missing surface.  Get boot and repack.");
    tgrubWingScrollingSurf->type = 2;

    zNPCProjectileTGrubTrail::SceneSetup();
}

void zNPCProjectileTrackingGrub::Update(F32 dt)
{
    lifetime -= dt;
    if (lifetime <= 0.0f) {
        Destroy();
        return;
    }

    xVec3 velocity;
    velocity.Scale(dir, TGRUB_SPEED);
    turnSpeed = TGRUB_TURN_SPEED;
    if (!xfeq0(turnSpeed)) {
        xVec3 targetPos, toHit;
        xVec3Copy(&targetPos, &((xMat4x3*)target->frame)->pos);
        targetPos.y += target->model->Data->boundingSphere.radius;
        toHit.Sub(targetPos, position);
        toHit.safe_normalize(g_NZ3);

        if (velocity.dot(toHit) > 0.0f) {
            xVec3 perp;
            perp.AddScale(velocity, toHit, -velocity.dot(toHit));
            F32 perp_length = perp.length();

            if (perp_length > 0.01f) {
                perp /= perp_length;
                velocity.AddScale(perp, -MIN(perp_length, turnSpeed * dt));
            }
        }

        dir = velocity;
        dir.safe_normalize(g_NZ3);
    }

    xVec3 dpos; dpos.Scale(velocity, dt);
    Collide(dpos, dt);
    if (!IsActive()) {
        return;
    }

    position += dpos;

    if (bugModel && wingModel) {
        xMat4x3* frame = (xMat4x3*)bugModel->Mat;

        xVec3 up = { 0.0f, 1.0f, 0.0f };
        xVec3Copy(&frame->pos, &position);
        xVec3Copy(&frame->at, &dir);
        frame->right.cross(up, dir);
        frame->up.cross(dir, frame->right);

        xMat4x3* frame2 = (xMat4x3*)wingModel->Mat;
        xMat4x3Copy(frame2, frame);
    }

    xVec3 trail_pos;
    xVec3Copy(&trail_pos, &position);
    trail_pos.AddScale(((xMat4x3*)bugModel->Mat)->at, TGRUB_TRAIL_OFFSET);

    if (lifetime > TGRUB_LIFETIME - 0.5f) {
        xVec3 vel0 = { 0.0f, 0.0f, 0.0f };
        zNPCProjectileTGrubTrail::Emit(emit_remaining, startPos, vel0, dt, -1.0f, &PuffConfig);
    }

    zNPCProjectileTGrubTrail::Emit(emit_remaining, trail_pos, velocity, dt, 0.4f, &ShortTrailConfig);

    zNPCProjectileGrubSparks::Emit(spark_emit_remaining, trail_pos, velocity, dt, NULL);

    if (flyingSound == XSNDMGR_INVALID_SND_HANDLE && flyingSoundGroup != ISND_INVALID_SND_GROUP_HANDLE) {
        flyingSound = xSndMgrPlay(flyingSoundGroup, xSnd_FOLLOW, &position, &velocity, NULL, NULL, NULL);
    }

    if (bugModel) {
        xMat4x3 shadowMat;
        xMat4x3Copy(&shadowMat, (xMat4x3*)bugModel->Mat);
        shadowMat.pos.AddScale(((xMat4x3*)bugModel->Mat)->at, TGRUB_SHADOW_OFFSET);
        xShadowSimple_Add(&simpShadow, &shadowMat, 0.5f, 1.0f);
    }
}

void zNPCProjectileTrackingGrub::Render()
{
    if (bugModel)
        xModelRender(bugModel);
    if (wingModel)
        xModelRender(wingModel);
}

void zNPCProjectileTrackingGrub::Destroy()
{
    active = false;
    if (bugModel) {
        xModelInstanceFree_L(bugModel, true, 232);
        bugModel = NULL;
    }

    if (wingModel) {
        xModelInstanceFree_L(wingModel, true, 237);
        wingModel = NULL;
    }

    if (flyingSound != XSNDMGR_INVALID_SND_HANDLE && xSndMgrIsLooping(flyingSound))
        xSndMgrStop(flyingSound);
}

bool zNPCProjectileTrackingGrub::Setup(void* configData)
{
    xASSERT_L(246, configData);
    TGrubConfig* config = (TGrubConfig*)configData;

    owner = config->owner;
    target = config->target;
    lifetime = 0.0f;

    if (!bugModel) {
        RpAtomic* data = xModelFindAtomic(TGRUB_BUG_MODEL_ID, NULL);
        xASSERT_FMT_L(257, data, "Can't find model for tracking grub.");
        if (!data) {
            return false;
        }

        bugModel = xModelInstanceAlloc(data, NULL, 0, 0, NULL);
        xModelInstanceSetIDSafe_L(262, bugModel, TGRUB_BUG_MODEL_ID);
        xASSERT_FMT_L(263, bugModel || xModelPoolStressTesting(), "Can't allocate model for tracking grub. Will fail gracefully.");
        if (!bugModel) {
            return false;
        }

        zEnv* zen = globals.sceneCur->zen;
        xEnvAsset* easset = zen->easset;

        xASSERT_L(270, easset->objectLightKit);
        xModelSetLightKit(bugModel, (xLightKit*)xSTFindAsset(easset->objectLightKit, NULL), 0.0f);
    }

    if (!wingModel) {
        RpAtomic* data = xModelFindAtomic(TGRUB_WING_MODEL_ID, NULL);
        xASSERT_FMT_L(277, data, "Missing wing model.  Please add proj_grub_seek_wings.dff");
        if (!data) {
            return false;
        }

        wingModel = xModelInstanceAlloc(data, NULL, 0, 0, NULL);
        xModelInstanceSetIDSafe_L(282, wingModel, TGRUB_WING_MODEL_ID);
        xASSERT_FMT_L(283, wingModel || xModelPoolStressTesting(), "Can't allocate model for tracking grub. Will fail gracefully Wilma!");
        if (!wingModel) {
            return false;
        }

        zEnv* zen = globals.sceneCur->zen;
        xEnvAsset* easset = zen->easset;

        xASSERT_L(290, easset->objectLightKit);
        xModelSetLightKit(wingModel, (xLightKit*)xSTFindAsset(easset->objectLightKit, NULL), 0.0f);
    }

    position = config->startPos;
    startPos = config->startPos;
    dir = config->startDir;
    dir.safe_normalize(g_NZ3);
    turnSpeed = TGRUB_TURN_SPEED;
    damage = config->damage;

    lifetime = TGRUB_LIFETIME;

    if (bugModel && wingModel) {
        xMat4x3* frame = (xMat4x3*)bugModel->Mat;

        xVec3 up = { 0.0f, 1.0f, 0.0f };
        xVec3Copy(&frame->pos, &position);
        xVec3Copy(&frame->at, &dir);
        frame->right.cross(up, dir);
        frame->up.cross(dir, frame->right);
        bugModel->Surf = tgrubScrollingSurf;

        xMat4x3* frame2 = (xMat4x3*)wingModel->Mat;
        xMat4x3Copy(frame2, frame);
        wingModel->Surf = tgrubWingScrollingSurf;
    }

    memset(&decalContext, 0, sizeof(decalContext));
    decalResponseCurve.reset(6, decalCurve, ARRAY_LENGTH(decalCurve));

    decalContext.flags = xDecal::emit_context::FLAG_ANIM_COLOR | xDecal::emit_context::FLAG_ANIM_UV;
    decalContext.blend_mode = xDecal::BLEND_MODE_AVERAGE;
    decalContext.curve = &decalResponseCurve;
    decalContext.uv[0].assign(0.0f, 0.0f);
    decalContext.uv[1].assign(1.0f, 1.0f);
    decalContext.texture = (RwTexture*)xSTFindAsset(xStrHash("fx_grub_splat_seek"), NULL);

    decalContext.life = 5.0f;
    decalContext.max_dist = 3.0f;
    decalContext.size.assign(TGRUB_DECAL_SIZE, TGRUB_DECAL_SIZE);

    xShadowSimple_CacheInit(&simpShadow, 0x50);

    emit_remaining = 0.0f;
    launchGoo = (zShrapnelAsset*)xSTFindAsset(xStrHash("grub_seek_launch_goo"), NULL);
    hitGoo = (zShrapnelAsset*)xSTFindAsset(xStrHash("grub_seek_hit_goo"), NULL);

    xVec3 vel = { 0.0f, 0.0f, 0.0f };
    if (launchGoo && false && bugModel)
        launchGoo->initCB(launchGoo, bugModel, NULL, &vel, NULL);

    flyingSound = XSNDMGR_INVALID_SND_HANDLE;
    xSndMgrPlay(launchSoundGroup, 0, NULL, NULL, NULL, NULL, NULL);

    active = true;
    return true;
}

void zNPCProjectileTrackingGrub::Collide(const xVec3& dpos, F32)
{
    xVec3 velocity; velocity.Scale(dir, TGRUB_SPEED);
    if (xfeq0(velocity.length2())) {
        return;
    }

    xSweptSphere sws;
    memset(&sws, 0, sizeof(sws));

    xVec3 start = position, end;
    end.Add(position, dpos);

    U32 old_filter_flags = xClumpColl_SetFilterFlags(0, 12, 12);

    xSweptSpherePrepare(&sws, &start, &end, GetRadius(), 1);

    S32 result = xSweptSphereToStatDyn(&sws, xglobals->sceneCur, owner, k_XENT_COLLTYPE_PC, 0) ||
                 xSweptSphereToEnv(&sws, xglobals->sceneCur->env);

    xClumpColl_RestoreFilterFlags(old_filter_flags);

    if (result) {
        xSweptSphereGetResults(&sws);

        Explode(true, NULL);

        xMat4x3 mat;
        xVec3Copy(&mat.pos, &sws.worldContact);
        mat.pos.AddScale(sws.worldNormal, 0.5f * decalContext.max_dist);

        xVec3 at;
        xVec3Copy(&at, &sws.worldNormal);
        xMat3x3LookVec(&mat, &at);
        xDecal::emit(decalContext, mat, k_XENT_COLLTYPE_STAT | k_XENT_COLLTYPE_ENV);

        return;
    }

    if (xSweptSphereToNPC(&sws, xglobals->sceneCur, owner, k_XENT_COLLTYPE_PC, 0)) {
        xSweptSphereGetResults(&sws);

        Explode(false, (xEnt*)sws.optr);
        return;
    }

    for (S32 i = 0; i < CURPLAYERS.size(); i++) {
        const xSphere* extra_spheres[zPlayer::MAX_EXTRA_SPHERES];
        S32 num_spheres = CURPLAYERS[i]->GetCollisionSpheres(extra_spheres);
        for (S32 j = 0; j < num_spheres; j++) {
            if (xSweptSphereToSphere(&sws, extra_spheres[j])) {
                Explode(true, CURPLAYERS[i]);
                return;
            }
        }
    }
}

void zNPCProjectileTrackingGrub::Explode(bool doDamage, const xEnt* ent)
{
    if (doDamage) {
        sphere_damage(owner, position, TGRUB_EXPLOSION_RADIUS, damage, damage, damage, TGRUB_AWAY_KNOCKBACK,
                      TGRUB_UP_KNOCKBACK, zHS_ENEMY_DAMAGE, zHT_GENERAL);
    }

    if (ent && ent->baseType == eBaseTypePlayer)
        zNPCProjectileGrubArc::Emit(arc_emit_remaining, &zNPCProjectileGrubArcPlayerConfig, ent->model, NULL, -1.0f, -1);
    else if (ent && ent->baseType == eBaseTypeNPC) {
        if (!xModelIsPreinstanced(ent->model)) {
            zNPCProjectileGrubArc::Emit(arc_emit_remaining, &zNPCProjectileGrubArcNPCConfig, ent->model, NULL, -1.0f, -1);
        }
    }

    xVec3 vel = { 0.0f, 0.0f, 0.0f };
    xMat4x3* frame;
    xMat4x3 dummyMat;
    xMat4x3Identity(&dummyMat);

    if (bugModel) {
        frame = (xMat4x3*)bugModel->Mat;
    }
    else if (ent) {
        frame = (xMat4x3*)ent->model->Mat;
    } else {
        xMat3x3LookVec3(dummyMat, dir);
        frame = &dummyMat;
        frame->pos = GetPosition();
    }

    xMat4x3 fxFrame;
    xMat4x3Copy(&fxFrame, frame);
    fxFrame.pos.AddScale(fxFrame.at, 0.5f);
    zNPCProjectileGrubHitExplosionEmit(fxFrame);
    zNPCProjectileGrubSparks::Emit(spark_emit_remaining, fxFrame.pos, vel, 1.0f, &burstSparkConfig);

    if (hitGoo)
        hitGoo->initCB(hitGoo, bugModel, NULL, &vel, NULL);
    if (flyingSound != XSNDMGR_INVALID_SND_HANDLE && xSndMgrIsLooping(flyingSound))
        xSndMgrStop(flyingSound);
    xSndMgrPlay(splatSoundGroup, 0, NULL, NULL, NULL, NULL, NULL);
    active = false;
}

bool zNPCProjectileTrackingGrub::LaunchFromEnt(xEnt* ent, const xVec3* localOffset, F32 target, xEnt* refObj)
{
    TGrubConfig config;
    memset(&config, 0, sizeof(config));

    config.owner = ent;
    config.damage = 10;

    xMat4x3* mat;
    if (refObj)
        mat = (xMat4x3*)refObj->frame;
    else
        mat = (xMat4x3*)ent->frame;

    xVec3 offset;
    xMat3x3RMulVec(&offset, mat, localOffset);
    xVec3Add(&config.startPos, &mat->pos, &offset);
    xVec3Copy(&config.startDir, &mat->at);

    S32 closestTarget = 0;
    F32 closestDist2 = HUGE;
    S32 tgt = target;
    for (S32 i = 0; i < CURPLAYERS.size(); i++) {
        if (tgt == 0 && CURPLAYERS[i]->brain_id == eBrainType_Player_Remy) {
            config.target = CURPLAYERS[i];
            break;
        }

        F32 dist2 = config.startPos.Distance2(((xMat4x3*)CURPLAYERS[i]->frame)->pos);
        if (dist2 < closestDist2 && !CURPLAYERS[i]->Get_defeated()) {
            closestDist2 = dist2;
            closestTarget = i;
        }
    }

    if (!config.target) {
        config.target = CURPLAYERS[closestTarget];
    }

    return Setup(&config);
}

#if DEBUG || RELEASE
void zNPCProjectileTrackingGrub::AddStaticTweaks()
{
}
#endif
