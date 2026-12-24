#include "xCommon.h"
#include "zRemyPlayer.h"

#include "zRemyPlayerActions.h"
#include "zCommonPlayerContextActions.h"
#include "zPlayerActionWallRun.h"
#include "zPlayerActionWallClimb.h"
#include "zPlayerActionRopeClimb.h"
#include "zCommonPlayerActionPushPull.h"
#include "zHashes.h"
#include "zFXPunchStars.h"
#include "zIncrediSlam.h"
#include "xRumbleManager.h"
#include "xFX.h"
#include "zFXRibbonPool.h"
#include "xModelAsset.h"
#include "zScene.h"
#include "zGrid.h"
#include "xSpacePartitionTree.h"

#define MAX_MULTIATOMICS_COUNT 12
#define NUM_REMY_ATTACK_STATES 14 // GUESSED NAME

struct HitFX
{
    U32 anim;
    F32 start;
    F32 end;
    U32 flags;
    void* data;
};

struct alpha_value
{
    F32 a;
};

struct alpha_curve_node
{
    F32 time;
    alpha_value value;
};

struct HFXSlamInfo
{
    F32 damage_radius;
    U32 damage;
    zIncrediSlam::config* config;
};

namespace {

S32 lastUsedPadMRI = -1;
xTWEAKABLE bool TEST_NPC_COLLIDE = true;
xTWEAKABLE bool sChargeStandScreenWarp = true;
xTWEAKABLE F32 sChargeStandMinLifetime = 0.2f;
xTWEAKABLE F32 sChargeStandMinRadius = 0.8f;
xTWEAKABLE F32 sChargeStandMinSustain = 0.05f;
xTWEAKABLE F32 sChargeStandMaxLifetime = 0.5f;
xTWEAKABLE F32 sChargeStandMaxRadius = 1.55f;
xTWEAKABLE F32 sChargeStandMaxSustain = 0.05f;
xTWEAKABLE U8 sChargeStandRed = 150;
xTWEAKABLE U8 sChargeStandGreen = 150;
xTWEAKABLE U8 sChargeStandBlue = 150;
xTWEAKABLE U8 sChargeStandAlpha = 150;
xTWEAKABLE F32 sChargeStandFadeTime = 0.25f;
xTWEAKABLE F32 sChargeStandIntensity = -15.0f;
xTWEAKABLE F32 sChargeStandRadiusBloat = 0.3f;
xTWEAKABLE F32 sChargeStandStartRadius = 0.6f;
xTWEAKABLE F32 sChargeStandVRange = 0.4f;
xTWEAKABLE F32 sChargeStandVSpeed = -2.0f;
xTWEAKABLE S32 sChargeStandNumSections = 10;
xTWEAKABLE S32 sChargeStandNumSlices = 10;
xTWEAKABLE F32 PLSBOUND_RADIUS = 0.65f;
xTWEAKABLE F32 PLSBOUND_MIDRADIUS = 0.58f;
xTWEAKABLE F32 PLSBOUND_SCOOT_BACK = 0.4f;
xTWEAKABLE U32 BUTTON_THROW1 = k_XPAD_B;
xTWEAKABLE U32 BUTTON_THROW2 = k_XPAD_C;
xTWEAKABLE U32 BUTTON_GRAB = k_XPAD_B;
xTWEAKABLE U32 BUTTON_CYCLE_TARGET = k_XPAD_L1;
xTWEAKABLE U32 EMIT_BONE1 = 30;

zCombatAttack remyAttackStates[NUM_REMY_ATTACK_STATES];
U32 NUM_HIT_STARS = 20;
zFX::punch_stars::config punch_stars_config;
zFX::punch_stars::config hit_stars_config;
zIncrediSlam::config uppercut_slam_config;
zIncrediSlam::config finish_slam_config;
xFXRibbon::config_type punch_streak_cfg;

xFXRibbon::curve_node punch_streak_ribbon_curve[] = {
    { 0.0f, { 0xFF, 0xFF, 0xFF, 0x20 }, 1.0f },
    { 0.6f, { 0xFF, 0xFF, 0xFF, 0x3C }, 0.4f },
    { 1.0f, { 0xFF, 0xFF, 0xFF, 0x00 }, 0.0f },
};

HFXSlamInfo uppercut_slam = { 1.0f, 10, &uppercut_slam_config };
HFXSlamInfo finish_slam = { 3.0f, 30, &finish_slam_config };

zCommonPlayer::AttackFX AttackFXList[] = {
    { HASH_AttackPunch1L01, 0.14f, 0.24f, k_ATTACKFX_LEFT_HAND | k_ATTACKFX_PUNCH_STARS, 0x07, 0x1D, 0.004f, NULL, 0, NULL },
    { HASH_AttackPunch1R01, 0.14f, 0.24f, k_ATTACKFX_RIGHT_HAND | k_ATTACKFX_PUNCH_STARS, 0x07, 0x12, 0.004f, NULL, 0, NULL },
    { HASH_AttackPunch2R01, 0.07f, 0.14f, k_ATTACKFX_RIGHT_HAND | k_ATTACKFX_PUNCH_STARS, 0x07, 0x12, 0.004f, NULL, 0, NULL },
    { HASH_AttackPunch3L01, 0.07f, 0.26f, k_ATTACKFX_LEFT_HAND | k_ATTACKFX_PUNCH_STARS, 0x07, 0x1D, 0.004f, NULL, 0, NULL },
    { HASH_AttackPunch4R01, 0.14f, 0.25f, k_ATTACKFX_RIGHT_HAND | k_ATTACKFX_PUNCH_STARS, 0x07, 0x12, 0.004f, NULL, 0, NULL },
    { HASH_AttackPunch1L01, 0.14f, 0.24f, k_ATTACKFX_LEFT_HAND | k_ATTACKFX_UPGRADE, 0x06, 0x1D, 0.004f, NULL, 0, NULL },
    { HASH_AttackPunch1R01, 0.14f, 0.24f, k_ATTACKFX_RIGHT_HAND | k_ATTACKFX_UPGRADE, 0x06, 0x12, 0.004f, NULL, 0, NULL },
    { HASH_AttackPunch2R01, 0.07f, 0.14f, k_ATTACKFX_RIGHT_HAND | k_ATTACKFX_UPGRADE, 0x06, 0x12, 0.004f, NULL, 0, NULL },
    { HASH_AttackPunch3L01, 0.07f, 0.26f, k_ATTACKFX_LEFT_HAND | k_ATTACKFX_UPGRADE, 0x06, 0x1D, 0.004f, NULL, 0, NULL },
    { HASH_AttackPunch4R01, 0.14f, 0.25f, k_ATTACKFX_RIGHT_HAND | k_ATTACKFX_UPGRADE, 0x06, 0x12, 0.004f, NULL, 0, NULL },
    { HASH_AttackPunch1L01, 0.14f, 0.24f, k_ATTACKFX_LEFT_HAND | k_ATTACKFX_PUNCH_STREAK, 0x07, 0x1D, 0.004f, NULL, 0, NULL },
    { HASH_AttackPunch1R01, 0.14f, 0.24f, k_ATTACKFX_RIGHT_HAND | k_ATTACKFX_PUNCH_STREAK, 0x07, 0x12, 0.004f, NULL, 0, NULL },
    { HASH_AttackPunch2R01, 0.14f, 0.24f, k_ATTACKFX_RIGHT_HAND | k_ATTACKFX_PUNCH_STREAK, 0x07, 0x12, 0.004f, NULL, 0, NULL },
    { HASH_AttackPunch3L01, 0.07f, 0.26f, k_ATTACKFX_LEFT_HAND | k_ATTACKFX_PUNCH_STREAK, 0x07, 0x1D, 0.004f, NULL, 0, NULL },
    { HASH_AttackPunch4R01, 0.14f, 0.25f, k_ATTACKFX_RIGHT_HAND | k_ATTACKFX_PUNCH_STREAK, 0x07, 0x12, 0.004f, NULL, 0, NULL },
};

HitFX HitFXList[] = {
    { HASH_AttackPunch3L01, 0.0f, 0.26f, 1, &uppercut_slam },
    { HASH_AttackPunch4R01, 0.14f, 0.25f, 1, &finish_slam },
};

void reset_punch_streak();

void RemyMeleeHit(xEnt* hitter, const zCombatAttack* runningAttack, xEnt* hittee, const xVec3* hit_loc, const xVec3* hit_norm)
{
    if (!hittee) {
        zRemyPlayer* player = (zRemyPlayer*)CURPLAYERS[0];
        U32 anim = player->model->Anim->Single->State->ID;
        HitFX* hfx = HitFXList;
        HitFX* end = HitFXList + ARRAY_LENGTH(HitFXList);
        while (hfx < end) {
            F32 time = player->model->Anim->Single->Time;
            if (anim == hfx->anim && time >= hfx->start && time <= hfx->end) {
                if (hfx->flags & 1) {
                    xMat4x3 mat = hitter->frame->mat;
                    mat.pos = *hit_loc;
                    HFXSlamInfo* info = (HFXSlamInfo*)hfx->data;
                    zIncrediSlamMgr::StartSlam(mat, info->damage_radius, info->damage, info->config, CURPLAYERS[0], true, zHS_INCREDISLAM_LEVEL1);
                }
            }
            hfx++;
        }
        return;
    }

    switch (runningAttack->hitEffect) {
    case zAHE_PUNCH_NORMAL:
        ((zRemyPlayer*)hitter)->Rumble(ezCommonPlayerRumbleType_Small);
        break;
    case zAHE_PUNCH_HUGE:
        ((zRemyPlayer*)hitter)->Rumble(ezCommonPlayerRumbleType_Medium);
        break;
    }

    xVec3 nrm = *hit_norm;
    xVec3Inv(nrm);
    xVec3 pos = *hit_loc;
    F32 dt = 1.0f / 60.0f;
    for (U32 i = 0; i < NUM_HIT_STARS; i++) {
        xVec3 vel = *hit_norm;
        xVec3Inv(vel);
        vel.x += hit_stars_config.cone_rnd * (xurand() - 0.5f);
        vel.y += hit_stars_config.cone_rnd * (xurand() - 0.5f);
        vel.z += hit_stars_config.cone_rnd * (xurand() - 0.5f);
        vel *= hit_stars_config.cone_vel;
        zFX::punch_stars::emit(pos, nrm, hit_stars_config.emit, vel, dt, &hit_stars_config);
    }
}

xRumble::compositeEffect rumbleEffects[1];

xRumble::compositeEffect& GetRumble(U32 type)
{
    return rumbleEffects[type - 3];
}

} // namespace

void zRemyPlayer::Exit()
{
    if (pad)
        lastUsedPadMRI = pad->GetPadPort();
    else
        lastUsedPadMRI = -1;

    zCommonPlayer::Exit();
}

void zRemyPlayer::SetupRumbles()
{
    zCommonPlayer::SetupRumbles();
}

void zRemyPlayer::Rumble(U32 rumbleType)
{
    if (Get_humanPlayer()) {
        if (rumbleType < 3) {
            zCommonPlayer::Rumble(rumbleType);
            return;
        }

        xRumble::Manager::Get().Add(pad->GetXPad(), &GetRumble(rumbleType));
    }
}

void zRemyPlayer::Init(xEntAsset* asset)
{
    zCommonPlayer::Init(asset);

    if (pad)
        lastUsedPadMRI = pad->GetPadPort();
    Set_refract(true);
    Set_reflect(false);

    InitAtomicRenderOrder();

    new zIncrediSlam;
    new zIncrediSlam;
    new zIncrediSlam;

    prev_at = frame->mat.at;
    prev_bi_normal.x = prev_bi_normal.z = 0.0f;
    prev_bi_normal.y = 1.0f;
    x_lean = y_lean = 1.0f;
    last_sign = 0.0f;

    xVec3Init(&leftFoot.offset, 0.0f, -0.005f, 0.0f);
    leftFoot.bone = 0x3A;
    xVec3Init(&leftFoot.lockPos, 0.0f, 0.0f, 0.0f);

    xVec3Init(&rightFoot.offset, 0.0f, -0.005f, 0.0f);
    rightFoot.bone = 0x3E;
    xVec3Init(&rightFoot.lockPos, 0.0f, 0.0f, 0.0f);

    zRemyPlayerPunch* punch = (zRemyPlayerPunch*)actionManager.GetAction(ezCommonPlayerActions_Punch);
    punch->AddAttacks(remyAttackStates, RemyMeleeHit);

    zPlayerDodge* dodge = (zPlayerDodge*)actionManager.GetAction(ezCommonPlayerActions_Dodge);
    dodge->AddAttacks(remyAttackStates, 0x2A, RemyMeleeHit);

    zPlayerLedge* ledge = (zPlayerLedge*)actionManager.GetAction(ezCommonPlayerActions_Ledge);
    ledge->AddAttacks(remyAttackStates, 0x2A, RemyMeleeHit);

    zRemyPlayerUseSwipe* swipe = (zRemyPlayerUseSwipe*)actionManager.GetAction(ezRemyPlayerActions_UseGeneric); // BUG: should be ezRemyPlayerActions_UseSwipe
    swipe->AddAttacks(remyAttackStates, RemyMeleeHit);

    InitCombat(remyAttackStates, NUM_REMY_ATTACK_STATES);
    LoadSetupUpgrades();

    zFX::punch_stars::setup();
    punch_stars_config = zFX::punch_stars::default_config;
    punch_stars_config.emit_rate = 40.0f;
    punch_stars_config.emit_radius = 0.1f;
    punch_stars_config.fade_start = 0.0f;
    punch_stars_config.min_life = 0.4f;
    punch_stars_config.max_life = 0.4f;
    punch_stars_config.min_size = 0.8f;
    punch_stars_config.max_size = 0.8f;
    punch_stars_config.min_rot = 0.0f;
    punch_stars_config.max_rot = 0.0f;
    punch_stars_config.size_delta = -8.0f;
    punch_stars_config.vel_at = 0.0f;
    punch_stars_config.vel_up = 0.0f;
    punch_stars_config.vel_right = 1.0f;
    punch_stars_config.nrm_at = 0.0f;
    punch_stars_config.nrm_up = 0.0f;
    punch_stars_config.nrm_right = 0.0f;
    punch_stars_config.gravity = 0.0f;
    punch_stars_config.glow = 0.25f;
    punch_stars_config.r = 0xFF;
    punch_stars_config.g = 0x80;
    punch_stars_config.b = 0x40;

    hit_stars_config = zFX::punch_stars::default_config;
    hit_stars_config.emit_rate = 60.0f;
    hit_stars_config.fade_start = 0.1f;
    hit_stars_config.min_life = 0.2f;
    hit_stars_config.max_life = 0.4f;
    hit_stars_config.min_size = 0.25f;
    hit_stars_config.max_size = 0.5f;
    hit_stars_config.min_rot = 15.0f;
    hit_stars_config.max_rot = -15.0f;
    hit_stars_config.size_delta = 0.0f;
    hit_stars_config.cone_rnd = 1.0f;
    hit_stars_config.cone_vel = 10.0f;
    hit_stars_config.gravity = 0.0f;
    hit_stars_config.glow = 0.5f;

    uppercut_slam_config = zIncrediSlam::default_config;
    uppercut_slam_config.use_scroll = false;
    uppercut_slam_config.shake_camera = false;
    uppercut_slam_config.decal_size = 1.0f;
    uppercut_slam_config.num_waves = 1;
    uppercut_slam_config.start_alpha = 1.0f;
    uppercut_slam_config.waveParams.height = 0.8f;
    uppercut_slam_config.waveParams.speed = 40.0f;
    uppercut_slam_config.center.velAdd.y = 4.0f;

    finish_slam_config = zIncrediSlam::default_config;
    finish_slam_config.use_scroll = false;
    finish_slam_config.shake_camera = true;
    finish_slam_config.decal_size = 3.0f;
    finish_slam_config.waveParams.height = 1.2f;
    finish_slam_config.waveParams.speed = 120.0f;

    static const alpha_curve_node alphaCurve[] = {
        { 0.0f, { 0.0f } },
        { 0.4f, { 0.9f } },
        { 0.85f, { 0.5f } },
        { 1.0f, { 0.0f } },
    };

    mShockWaveAlphaCurve.reset(1, alphaCurve, ARRAY_LENGTH(alphaCurve));

    punch_streak_cfg.flags = k_XFXRIBBON_TEXTURE_STRETCH | k_XFXRIBBON_BRIGHT;
    punch_streak_cfg.blend_src = 5;
    punch_streak_cfg.blend_dst = 2;
    punch_streak_cfg.life_time = 0.25f;
    punch_streak_cfg.pivot = 0.5f;
    punch_streak_cfg.curve = punch_streak_ribbon_curve;
    punch_streak_cfg.curve_size = ARRAY_LENGTH(punch_streak_ribbon_curve);
    punch_streak_cfg.raster = xFXRibbon::get_raster("Punch_streak");

    InitAttackFX(AttackFXList, ARRAY_LENGTH(AttackFXList));
}

void zRemyPlayer::InitAtomicRenderOrder()
{
    atomics_count = 0;
    atomics_order = NULL;
    U32 assetID = asset->modelInfoID;
    atomics_order = (U32*)xMEMALLOC_L(MAX_MULTIATOMICS_COUNT * sizeof(U32), 0, eMemMgrTag_Model, 0, 535);

    for (U32 i = 0; i < MAX_MULTIATOMICS_COUNT; i++)
        atomics_order[i] = i;

    U16 size;
    xModelAssetParam* param = zEntGetModelParams(assetID, &size);
    while (param) {
        char buffer[256];
        sprintf(buffer, "Atomic%d", atomics_count);
        if (param->HashID == xStrHash(buffer)) {
            xASSERT_L(549, atomics_count < MAX_MULTIATOMICS_COUNT);
            buffer[0] = '\0';
            sprintf(buffer, "%s", param->String);
            U32 idx = buffer[0] - '0';
            xASSERT_L(553, idx >= 0 && idx < MAX_MULTIATOMICS_COUNT);
            atomics_order[atomics_count++] = idx;
        }
        param = zParamGetNext(param, &size);
    }
}

void zRemyPlayer::SceneSetup()
{
    zCombatEffects::PunchEffect::SetPunchEffectColor(g_RED);
    zPlayer::SceneSetup();

    reset_punch_streak();
}

void zRemyPlayer::Reset()
{
    zCommonPlayer::Reset();

    surfSlickness = 1;
    surfFriction = 1.0f;
    surfDamping = minVelmag;
    lastSlickness = 1;
    surfSticky = 0;
    surfSticky = 0;
}

void zRemyPlayer::DefaultBeginUpdate(F32 dt)
{
    S32 num_bones = model->Anim->BoneCount;
    xModelInstance* m = model;
    while (m) {
        for (S32 i = 0; i < num_bones; i++) {
            m->Mat[i + 1].pos.x -= bone_adjust.x;
            m->Mat[i + 1].pos.y -= bone_adjust.y;
            m->Mat[i + 1].pos.z -= bone_adjust.z;
        }
        m = m->Next;
    }

    zCommonPlayer::DefaultBeginUpdate(dt);
}

void zRemyPlayer::DefaultUpdate(F32 dt)
{
    zCommonPlayer::DefaultUpdate(dt);

    stepfx.Update_StepFX(dt, 0x32, 0x33, 0x2E, 0x2F, this);

    Update_Particles(dt);

    Update_FX(dt);
}

void zRemyPlayer::RenderEffects()
{
    zPlayer::RenderEffects();
}

// UNUSED (code from Incredibles GC)
class BoundHitsObject
{
    const xSphere* sphere;
    bool* done;

public:
    BoundHitsObject(const xSphere* _sphere, bool* _done) : sphere(_sphere), done(_done) {}

    bool operator()(xEnt& ent) const
    {
        if (ent.baseType != eBaseTypePlayer && (ent.chkby & k_XENT_COLLTYPE_PC)) {
            xCollis collis;
            collis.flags = 0;
            xSphereHitsBound(sphere, &ent.bound, &collis);
            if (collis.flags & k_HIT_IT) {
                *done = true;
                return false;
            }
        }

        return true;
    }
};

// UNUSED (code from Incredibles GC)
static bool SphereCollideCheck(const xSphere* sphere)
{
    xCollis collis;
    collis.flags = 0;
    xSphereHitsEnv(sphere, globals.sceneCur->env, &collis);
    if (collis.flags & k_HIT_IT)
        return true;

    xBound tempBound;
    tempBound.type = k_XBOUNDTYPE_SPHERE;
    xQuickCullForSphere(&tempBound.qcd, sphere);
    tempBound.sph = *sphere;

    bool hitIt = false;
    BoundHitsObject callback(sphere, &hitIt);
    xGridCheckBound(npcs_grid, tempBound, tempBound.qcd, callback);
    if (!hitIt)
        xGridCheckBound(colls_grid, tempBound, tempBound.qcd, callback);
    if (!hitIt)
        xGridCheckBound(colls_oso_grid, tempBound, tempBound.qcd, callback);

    return hitIt;
}

void zRemyPlayer::BoundUpdate(xVec3* _pos)
{
    BoundUpdateBottomSphere(PLSBOUND_RADIUS);

    numExtraSpheres = 0;

    U32 animFlags = xEntGetAnimFlags(this);
    U32 playerMove = animFlags & PLAYERANIM_MOVE_MASK;
    if (playerMove != PLAYERANIM_MOVE_DODGE && numExtraSpheres + 1 <= MAX_EXTRA_SPHERES && !OnLedge())
        BoundUpdateMidSphere(6, PLSBOUND_MIDRADIUS);

    zRemyPlayerCarry* carry = (zRemyPlayerCarry*)actionManager.GetAction(ezRemyPlayerActions_Carry);
    if (carry->ExtraCarrySphere() && numExtraSpheres + 1 <= MAX_EXTRA_SPHERES) {
        numExtraSpheres++;
        xSphere* itemSphere = &extraSpheres[numExtraSpheres - 1];
        carry->GetCarryBound(itemSphere);
    }

    if (OnLedge()) {
        bound.sph.center.AddScale(*(xVec3*)&model->Mat->at, -PLSBOUND_SCOOT_BACK);
        xASSERT_FMT_L(851, numExtraSpheres == 0, "We shouldn't have extra spheres in this case");
    }
    zCommonPlayer::BoundUpdate(_pos);
}

#if DEBUG || RELEASE
void zRemyPlayer::SetupTweaks()
{
    char prefix[128];

    sprintf(prefix, "Player|%s|Buttons|", xSceneID2Name(xglobals->sceneCur, id));
    xAUTOTWEAK_SELECT_VAR(prefix, BUTTON_THROW1, BUTTON_NAMES, BUTTON_DEFINITIONS, BUTTON_COUNT, NULL, NULL, 0, true);
    xAUTOTWEAK_SELECT_VAR(prefix, BUTTON_THROW2, BUTTON_NAMES, BUTTON_DEFINITIONS, BUTTON_COUNT, NULL, NULL, 0, true);
    xAUTOTWEAK_SELECT_VAR(prefix, BUTTON_GRAB, BUTTON_NAMES, BUTTON_DEFINITIONS, BUTTON_COUNT, NULL, NULL, 0, true);
    xAUTOTWEAK_SELECT_VAR(prefix, BUTTON_CYCLE_TARGET, BUTTON_NAMES, BUTTON_DEFINITIONS, BUTTON_COUNT, NULL, NULL, 0, true);

    sprintf(prefix, "Player|%s|", xSceneID2Name(xglobals->sceneCur, id));

    xAUTOTWEAK_VAR(prefix, EMIT_BONE1, 0, 70, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, EMIT_BONE1, 0, 70, NULL, NULL, 0, true); // BUG: should be EMIT_BONE2
    xAUTOTWEAK_VAR(prefix, EMIT_BONE1, 0, 70, NULL, NULL, 0, true); // BUG: should be EMIT_BONE3

    sprintf(prefix, "Player|Remy|Bound|");

    xAUTOTWEAK_VAR(prefix, PLSBOUND_RADIUS, 0.0f, 1000000000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, PLSBOUND_MIDRADIUS, 0.0f, 1000000000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, PLSBOUND_SCOOT_BACK, 0.001f, 1000000000.0f, NULL, NULL, 0, true);

    sprintf(prefix, "Player|%s|Charge|", xSceneID2Name(xglobals->sceneCur, id));

    xAUTOTWEAK(prefix, "Stand|\001Min|Lifetime", &sChargeStandMinLifetime, 0.0f, 1000000000.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "Stand|\001Min|Radius", &sChargeStandMinRadius, 0.0f, 1000000000.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "Stand|\001Min|Sustain", &sChargeStandMinSustain, 0.0f, 1000000000.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "Stand|\001Min|Vel", &sChargeStandMinLifetime, 0.0f, 1000000000.0f, NULL, NULL, 0, false); // BUG: should be sChargeStandMinVel
    xAUTOTWEAK(prefix, "Stand|\001Max|Lifetime", &sChargeStandMaxLifetime, 0.0f, 1000000000.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "Stand|\001Max|Radius", &sChargeStandMaxRadius, 0.0f, 1000000000.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "Stand|\001Max|Sustain", &sChargeStandMaxSustain, 0.0f, 1000000000.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "Stand|\001Max|Vel", &sChargeStandMaxLifetime, 0.0f, 1000000000.0f, NULL, NULL, 0, false); // BUG: should be sChargeStandMaxVel
    xAUTOTWEAK(prefix, "Stand|Color|Red", &sChargeStandRed, 0, 255, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "Stand|Color|Green", &sChargeStandGreen, 0, 255, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "Stand|Color|Blue", &sChargeStandBlue, 0, 255, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "Stand|Color|Alpha", &sChargeStandAlpha, 0, 255, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "Stand|Color|Red", &sChargeStandRed, 0, 255, NULL, NULL, 0, false); // BUG: registered twice
    xAUTOTWEAK(prefix, "Stand|FadeTime", &sChargeStandFadeTime, 0.0f, 1000000000.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "Stand|Intensity", &sChargeStandIntensity, -1000000000.0f, 1000000000.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "Stand|Num Sections", &sChargeStandNumSections, 1, 1024, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "Stand|Num Slices", &sChargeStandNumSlices, 3, 1024, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "Stand|RadiusBloat", &sChargeStandRadiusBloat, 0.0f, 1000000000.0f, NULL, NULL, 0, false);
    xAUTOTWEAK_BOOL(prefix, "Stand|ScreenWarp", &sChargeStandScreenWarp, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "Stand|StartRadius", &sChargeStandStartRadius, 0.0f, 1000000000.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "Stand|V Range", &sChargeStandVRange, 0.0f, 1000000000.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "Stand|V Speed", &sChargeStandVSpeed, 0.0f, 1000000000.0f, NULL, NULL, 0, false);

    sprintf(prefix, "FX|Hit stars|Num");
    xAUTOTWEAK_VAR(prefix, NUM_HIT_STARS, 0, 0, NULL, NULL, 0, true);

    zFX::punch_stars::add_tweaks("FX|PunchFX|Punch stars|", &punch_stars_config);
    zFX::punch_stars::add_tweaks("FX|PunchFX|Hit stars|", &hit_stars_config);
    zIncrediSlam::AddTweaks("FX|HitFX|Uppercut slam|", &uppercut_slam_config);
    zIncrediSlam::AddTweaks("FX|HitFX|Finishing slam|", &finish_slam_config);

    xTWEAK_BOOL("Player|Remy|Test NPC Collide", &TEST_NPC_COLLIDE, NULL, NULL, 0);

    zCommonPlayer::SetupTweaks();
}
#endif

void zRemyPlayer::BeforeAnimMatrices(xAnimPlay*, xQuat* quat, xVec3* tran, S32)
{
    MoveJaw(exJawSpeaker_Remy, &tran[14], &quat[14]);
}

void zRemyPlayer::Update_Particles(F32)
{
}

void zRemyPlayer::Update_FX(F32 dt)
{
    UpdateAttackFX(dt);
}

bool zRemyPlayer::AllowInteraction(zInteraction*)
{
    if (currAction)
        return false;
    if (currentHitType != eHitType_None)
        return false;

    zRemyPlayerCarry* carry = (zRemyPlayerCarry*)actionManager.GetAction(ezRemyPlayerActions_Carry);
    if (carry->Carrying())
        return false;

    if (GetCombat()->runningAttack)
        return false;

    U32 id = model->Anim->Single->State->ID;
    if (id == xStrHash("CrouchDodgeFront01") || id == xStrHash("CrouchDodgeBack01") || id == xStrHash("CrouchDodgeLeft01") ||
        id == xStrHash("CrouchDodgeRight01")) {
        return false;
    }

    return true;
}

namespace {

F32 time;
F32 lastTime;
xFXRibbon* up;
F32 distance;
xVec3 averageWidth;
xTWEAKABLE F32 segmentLayDist = 0.2f;
xTWEAKABLE S32 averagePrevNormals = 4;

void fix_punch_streak_ribbon(xFXRibbon* effect, const xVec3* diff)
{
    for (xFXRibbon::joint_iterator it = effect->begin(); it != effect->end(); ++it) {
        xVec3 dir;
        if (effect->size() > 1) {
            if (it + 1 == effect->end()) {
                dir.Sub(it->loc, (it - 1)->loc);
            }
            else if (it == effect->begin()) {
                dir.Sub((it + 1)->loc, it->loc);
            } else {
                dir.Sub((it + 1)->loc, (it - 1)->loc);
            }

            dir.safe_normalize(xVec3::m_Null);
            it->norm.cross(dir, globals.cam->mat.at);
        }
        if (diff)
            it->loc += *diff;
    }
}

void start_punch_streak()
{
    time = 0.0f;
    lastTime = 0.0f;
    if (up && up->visible())
        zFXRibbonPoolDelete(up);
    up = zFXRibbonPoolNew();
    if (up)
        up->set_config(&punch_streak_cfg);
}

void stop_punch_streak()
{
    time = -1.0f;
}

void update_and_add_to_punch_streak(xFXRibbon* effect, xMat4x3* mat, U32 count, xEntFrame* frame)
{
    xASSERT_FMT_L(1158, effect, "the up ribbon for a punch effect must be defined at least. ");
    xVec3 prevElement;
    if (effect->size()) {
        xVec3* cacheElement = &(mat - 1)->pos;
        xMat3x3RMulVec(&prevElement, &frame->mat, cacheElement);
        xVec3Add(&prevElement, &prevElement, &frame->oldmat.pos);
    }

    xQuat oldOrient, newOrient;
    xQuatFromMat(&oldOrient, &frame->oldmat);
    xQuatFromMat(&newOrient, &frame->mat);
    for (U32 i = 0; i < count; i++) {
        xVec3* cacheElement = &mat[i].pos;
        xVec3 center;
        F32 percent = 1.0f;
        if (count > 1)
            percent = (F32)i / (count - 1);
        xVec3 pos;
        pos.Lerp(frame->oldmat.pos, frame->mat.pos, percent);
        xQuat orient;
        xMat3x3 orientMat;
        xQuatSlerp(&orient, &oldOrient, &newOrient, percent);
        xQuatToMat(&orient, &orientMat);
        xMat3x3RMulVec(&center, &orientMat, cacheElement);
        xVec3Add(&center, &center, &pos);
        if (effect->size() == 0) {
            effect->insert(center, xVec3::m_Null, 0.0f, 0.0f, 0);
            distance = 0.0f;
            averageWidth = xVec3::m_Null;
        } else {
            xVec3 dir;
            dir.Sub(center, prevElement);
            distance += center.Distance(prevElement);

            xVec3* prevWidth = &up->begin()->norm;

            if (xfeq0(dir.length2()))
                continue;

            dir.normalize();
            xVec3 widthDir, negWidthDir;
            widthDir.cross(dir, globals.cam->mat.at);
            if (xfeq0(widthDir.length2()))
                continue;
            widthDir.normalize();
            averageWidth += widthDir;
            if (distance >= segmentLayDist) {
                averageWidth.safe_normalize(widthDir);
                negWidthDir.Negate(averageWidth);
                xVec3 norm;
                if (xVec3Dot(prevWidth, &negWidthDir) > xVec3Dot(prevWidth, &averageWidth)) {
                    norm = negWidthDir;
                } else {
                    norm = averageWidth;
                }
                for (S32 ct = 0; ct < (S32)up->size() && ct < averagePrevNormals; ct++) {
                    norm += (up->begin() + ct)->norm;
                }
                xASSERT_L(1223, norm.length() > .0001f);
                norm.normalize();
                up->insert(center, norm, 1.0f, 1.0f, 0);
                averageWidth = xVec3::m_Null;
                distance = 0.0f;
            }
        }
        prevElement = center;
    }
}

void update_punch_streak(xMat4x3* mat, U32 count, xEntFrame* frame, F32 dt)
{
    time += dt;
    if (up && up->visible()) {
        xVec3 diff;
        diff.Sub(frame->mat.pos, frame->oldmat.pos);
        fix_punch_streak_ribbon(up, &diff);
    }

    update_and_add_to_punch_streak(up, mat, count, frame);
}

void reset_punch_streak()
{
    up = NULL;
}

} // namespace
void zRemyPlayer::UpdateAttackFX(F32 dt)
{
    if (xEntGetAnimFlags(this) & COMBATANIM_ATTACK) {
        modelRender = 0;

        zCommonPlayerUpgradeLevel meleeUpgrade = GetUpgradeLevel(ezCommonPlayerUpgradeType_Melee);
        U8 upgrade = 1 << meleeUpgrade;

        AttackFX* atk = AttackFXList;
        AttackFX* end = AttackFXList + ARRAY_LENGTH(AttackFXList);
        while (atk < end) {
            F32 time = model->Anim->Single->Time;
            U32 anim = model->Anim->Single->State->ID;
            bool attackStart = time >= atk->start && time - atk->start < dt;
            bool attackStop = atk->end - time <= dt;
            if (anim == atk->anim && time >= atk->start && time <= atk->end && (atk->upgrade & upgrade)) {
                xASSERT_L(1272, atk->start < atk->end);

                const xModelInstance* playerModel = model;
                xMat4x3 boneMat;
                xVec3 pos, nrm;
                F32 frac = (time - atk->start) / (atk->end - atk->start);

                xModelGetBoneMat(boneMat, *playerModel, atk->bone);
                pos = boneMat.pos;
                xVec3Inv(nrm, boneMat.right);

                if (atk->flags & k_ATTACKFX_PUNCH_STARS) {
                    S32 start = (time - atk->start - dt) / atk->dt;
                    S32 end = (time - atk->start) / atk->dt;
                    if (start < 0)
                        start = 0;
                    if (end >= (S32)atk->num)
                        end = atk->num - 1;
                    xMat4x3* atk_mat = &atk->mat[start];
                    for (S32 i = start; i < end; i++, atk_mat++) {
                        xMat4x3 mat;
                        xMat4x3Mul(&mat, atk_mat, (xMat4x3*)model->Mat);
                        xVec3 vel;
                        xVec3ScaleC(vel, mat.at, punch_stars_config.vel_at);
                        xVec3AddScaled(vel, mat.up, punch_stars_config.vel_up);
                        xVec3AddScaled(vel, mat.right, punch_stars_config.vel_right);
                        xVec3 nrm;
                        xVec3ScaleC(nrm, mat.at, punch_stars_config.nrm_at);
                        xVec3AddScaled(nrm, mat.up, punch_stars_config.nrm_up);
                        xVec3AddScaled(nrm, mat.right, punch_stars_config.nrm_right);
                        xVec3 pos = mat.pos;
                        pos.x += punch_stars_config.emit_radius * (xurand() - 0.5f);
                        pos.y += punch_stars_config.emit_radius * (xurand() - 0.5f);
                        pos.z += punch_stars_config.emit_radius * (xurand() - 0.5f);
                        zFX::punch_stars::emit(pos, nrm, punch_stars_config.emit, vel, dt, &punch_stars_config);
                    }
                }
                if (atk->flags & k_ATTACKFX_PUNCH_STREAK) {
                    if (attackStart)
                        start_punch_streak();

                    S32 start = (time - atk->start - dt) / atk->dt;
                    S32 end = (time - atk->start) / atk->dt;
                    if (start < 0)
                        start = 0;
                    if (end >= (S32)atk->num)
                        end = atk->num - 1;
                    xMat4x3* atk_mat = &atk->mat[start];
                    U32 count = end - start;
                    update_punch_streak(atk_mat, count, frame, dt);

                    if (attackStop)
                        stop_punch_streak();
                }
            }
            atk++;
        }
    }
}

F32 zRemyPlayer::InitialDepenetrationVelocity()
{
    if (((xEntGetAnimFlags(this) & COMBATANIM_ATTACK) != 0) == true)
        return 20.0f;

    return zPlayer::InitialDepenetrationVelocity();
}

void zRemyPlayer::BreakGrab()
{
    zRemyPlayerCarry* carry = (zRemyPlayerCarry*)actionManager.GetAction(ezRemyPlayerActions_Carry);
    carry->BreakGrab();
}
xVec3 zRemyPlayer::get_target()
{
    xVec3 centerPos = zCommonPlayer::get_target();
    zRemyPlayerCarry* carry = (zRemyPlayerCarry*)actionManager.GetAction(ezRemyPlayerActions_Carry);
    if (carry->Carrying())
        centerPos.y -= 0.5f;
    return centerPos;
}

S32* zRemyPlayer::GetHeadBones()
{
    return NULL;
}

void zRemyPlayer::InitActions()
{
    actionManager.Init(ezRemyPlayerActions_Count);

    actionManager.Add(this, new (eMemStaticType_0, eMemMgrTag_Player) zRemyPlayerIdle);
    actionManager.Add(this, new (eMemStaticType_0, eMemMgrTag_Player) zRemyPlayerSkidStop);
    actionManager.Add(this, new (eMemStaticType_0, eMemMgrTag_Player) zRemyPlayerWalk);
    actionManager.Add(this, new (eMemStaticType_0, eMemMgrTag_Player) zRemyPlayerRun);
    actionManager.Add(this, new (eMemStaticType_0, eMemMgrTag_Player) zRemyPlayerSlip);
    actionManager.Add(this, new (eMemStaticType_0, eMemMgrTag_Player) zPlayerJump);
    actionManager.Add(this, new (eMemStaticType_0, eMemMgrTag_Player) zPlayerDoubleJump);
    actionManager.Add(this, new (eMemStaticType_0, eMemMgrTag_Player) zPlayerFall);
    actionManager.Add(this, new (eMemStaticType_0, eMemMgrTag_Player) zPlayerFallToDeath);
    actionManager.Add(this, new (eMemStaticType_0, eMemMgrTag_Player) zPlayerLand);
    actionManager.Add(this, new (eMemStaticType_0, eMemMgrTag_Player) zPlayerTriggered);
    actionManager.Add(this, new (eMemStaticType_0, eMemMgrTag_Player) zPlayerDodge);
    actionManager.Add(this, new (eMemStaticType_0, eMemMgrTag_Player) zPlayerLedge);
    actionManager.Add(this, new (eMemStaticType_0, eMemMgrTag_Player) zPlayerHit);
    actionManager.Add(this, new (eMemStaticType_0, eMemMgrTag_Player) zPlayerLaunch);
    actionManager.Add(this, new (eMemStaticType_0, eMemMgrTag_Player) zPlayerDefeated);
    actionManager.Add(this, new (eMemStaticType_0, eMemMgrTag_Player) zPlayerTightrope);
    actionManager.Add(this, new (eMemStaticType_0, eMemMgrTag_Player) zPlayerPoleSwing);
    actionManager.Add(this, new (eMemStaticType_0, eMemMgrTag_Player) zPlayerTrampoline);
    actionManager.Add(this, new (eMemStaticType_0, eMemMgrTag_Player) zPlayerBoardLaunch);
    actionManager.Add(this, new (eMemStaticType_0, eMemMgrTag_Player) zPlayerChargeboard);
    actionManager.Add(this, new (eMemStaticType_0, eMemMgrTag_Player) zPlayerActionLaunch);
    actionManager.Add(this, new (eMemStaticType_0, eMemMgrTag_Player) zPlayerActionRopeClimb);
    actionManager.Add(this, new (eMemStaticType_0, eMemMgrTag_Player) zPlayerActionRopeJump);
    actionManager.Add(this, new (eMemStaticType_0, eMemMgrTag_Player) zPlayerActionWallRun);
    actionManager.Add(this, new (eMemStaticType_0, eMemMgrTag_Player) zPlayerActionWallRunJump);
    actionManager.Add(this, new (eMemStaticType_0, eMemMgrTag_Player) zPlayerActionWallClimb);
    actionManager.Add(this, new (eMemStaticType_0, eMemMgrTag_Player) zPlayerActionWallClimbJump);
    actionManager.Add(this, new (eMemStaticType_0, eMemMgrTag_Player) zCommonPlayerActionPushPull);
    actionManager.Add(this, new (eMemStaticType_0, eMemMgrTag_Player) zRemyPlayerPunch);
    actionManager.Add(this, new (eMemStaticType_0, eMemMgrTag_Player) zPlayerSwitchLever(16.0f / 60.0f));
    actionManager.Add(this, new (eMemStaticType_0, eMemMgrTag_Player) zRemyPlayerCarry);
    actionManager.Add(this, new (eMemStaticType_0, eMemMgrTag_Player) zRemyPlayerGrabWhif);
    actionManager.Add(this, new (eMemStaticType_0, eMemMgrTag_Player) zRemyPlayerUseGeneric);
    actionManager.Add(this, new (eMemStaticType_0, eMemMgrTag_Player) zPlayerActionUseLookoutPoint);
    actionManager.Add(this, new (eMemStaticType_0, eMemMgrTag_Player) zCommonPlayerDash);
    actionManager.Add(this, new (eMemStaticType_0, eMemMgrTag_Player) zPlayerWalkStart);
    actionManager.Add(this, new (eMemStaticType_0, eMemMgrTag_Player) zRemyPlayerUseAttract);
    actionManager.Add(this, new (eMemStaticType_0, eMemMgrTag_Player) zRemyPlayerUseRepel);
    actionManager.Add(this, new (eMemStaticType_0, eMemMgrTag_Player) zRemyPlayerUseSwipe);
    actionManager.Add(this, new (eMemStaticType_0, eMemMgrTag_Player) zRemyPlayerUseHide);
    actionManager.Add(this, new (eMemStaticType_0, eMemMgrTag_Player) zRemyPlayerUseGlide);
    actionManager.Add(this, new (eMemStaticType_0, eMemMgrTag_Player) zRemyPlayerUseRoll);

    actionManager.Add(this, new (eMemStaticType_0, eMemMgrTag_Player) zPlayerCheat);
}

xHierarchyBoundInitData* zRemyPlayer::GetHierarchyBoundInitData() const
{
    static xHierarchyBoundInitData bounds[] = {
        { 42, 0.425f, 1 },
        { 5, 0.3f, 1 },
        { 4, 0.35f, 1 },
        { 48, 0.2f, 3 },
        { 44, 0.2f, 4 },
        { 49, 0.15f, 3 },
        { 45, 0.15f, 4 },
        { 27, 0.2f, 3 },
        { 16, 0.2f, 4 },
        { 28, 0.15f, 3 },
        { 17, 0.15f, 4 },
        { 26, 0.2f, 3 },
        { 15, 0.2f, 4 },
        { -2, 0.0f, 0 },
    };

    return bounds;
}

F32 zRemyPlayer::GetHierarchyMasterRadius() const
{
    return 1.15f;
}

#if DEBUG || RELEASE
const char** zRemyPlayer::GetBoneNames() const
{
    static const char* remyBoneNames[] = {
        "GROUP",
        "REF__ROOT_REAL",
        "REF__BACK_1_REAL",
        "REF__BACK_2_REAL",
        "REF__CHEST_REAL",
        "REF__NECK_REAL",
        "REF__HEAD_REAL",
        "REF__NOSE_BASE_REAL",
        "REF__NOSE_REAL",
        "REF__NOSE_END_REAL",
        "REF__EAR_L_REAL",
        "REF__EAR_R_REAL",
        "REF__EYE_L_REAL",
        "REF__EYE_R_REAL",
        "REF__JAW_REAL",
        "REF__ARM_R_REAL",
        "REF__ARM_R_FORE_REAL",
        "REF__ARM_R_WRIST_REAL",
        "REF__FINGER_R_LITTLE_1",
        "REF__FINGER_R_LITTLE_2",
        "REF__FINGER_R_MIDDLE_1",
        "REF__FINGER_R_MIDDLE_2",
        "REF__FINGER_R_INDEX_1",
        "REF__FINGER_R_INDEX_2",
        "REF__FINGER_R_THUMB_1",
        "REF__FINGER_R_THUMB_2",
        "REF__ARM_L_REAL",
        "REF__ARM_L_FORE_REAL",
        "REF__ARM_L_WRIST_REAL",
        "REF__FINGER_L_THUMB_1",
        "REF__FINGER_L_THUMB_2",
        "REF__FINGER_L_INDEX_1",
        "REF__FINGER_L_INDEX_2",
        "REF__FINGER_L_MIDDLE_1",
        "REF__FINGER_L_MIDDLE_2",
        "REF__FINGER_L_LITTLE_1",
        "REF__FINGER_L_LITTLE_2",
        "REF__TAIL_1_REAL",
        "REF__TAIL_2_REAL",
        "REF__TAIL_3_REAL",
        "REF__TAIL_4_REAL",
        "REF__TAIL_5_REAL",
        "REF__ROOT_REAL_REF__PELVIS",
        "REF__LEG_R_HIP_REAL",
        "REF__LEG_R_KNEE_REAL",
        "REF__ANKLE_R_REAL",
        "REF__FOOT_R_REAL",
        "REF__LEG_L_HIP_REAL",
        "REF__LEG_L_KNEE_REAL",
        "REF__ANKLE_L_REAL",
        "REF__FOOT_L_REAL",
        NULL
    };

    return remyBoneNames;
}
#endif

void zRemyPlayer::SetUpgrade(zCommonPlayerUpgradeType forThisType, zCommonPlayerUpgradeLevel level)
{
    zRemyPlayerPunch* punch = NULL;
    zRemyPlayerDodge* dodge = NULL;
    zRemyPlayerCarry* carry = NULL;

    switch (forThisType) {
    case ezCommonPlayerUpgradeType_Melee:
        punch = (zRemyPlayerPunch*)actionManager.GetAction(ezCommonPlayerActions_Punch);
        punch->SetUpgradeLevel(remyAttackStates, level);
        break;
    }

    zCommonPlayer::SetUpgrade(forThisType, level);
}

void zRemyPlayer::LoadUpgrades()
{
    zRemyPlayerPunch* punch = (zRemyPlayerPunch*)actionManager.GetAction(ezCommonPlayerActions_Punch);
    punch->SetUpgradeLevel(remyAttackStates, (zCommonPlayerUpgradeLevel)powerUpTbl[ezCommonPlayerUpgradeType_Melee]);

    zCommonPlayer::LoadUpgrades();
}

void zRemyPlayer::LoadSetupUpgrades()
{
    zCommonPlayer::LoadSetupUpgrades();
#if DEBUG || RELEASE
    LoadINIUpgrades(globals.initialRemyPowerUp);
#endif
}
