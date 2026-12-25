#include "xCommon.h"
#include "zCommonPlayer.h"

#include "zAnimCache.h"
#include "zCam.h"
#include "zCarryableObject.h"
#include "zCheat.h"
#include "zCombatSystem.h"
#include "zConversation.h"
#include "zEconomics.h"
#include "zEGenerator.h"
#include "zEntButton.h"
#include "zEvent.h"
#include "zFXLightDust.h"
#include "zGoo.h"
#include "zINPC.h"
#include "zNPCCommon.h"
#include "zNPCGate.h"
#include "zOneLinerSystem.h"
#include "zPickup.h"
#include "zRemyPlayerActions.h"
#include "zCommonPlayerContextActions.h"
#include "zRocket.h"
#include "zRubbleGenerator.h"
#include "zScene.h"
#include "zSurface.h"
#include "zSpringboard.h"
#include "iAnim.h"
#include "xCM.h"
#include "xCollideSweptSphere.h"
#include "xDecal.h"
#include "xDraw.h"
#include "xEntBoulder.h"
#include "xFile.h"
#include "xLight.h"
#include "xMovePoint.h"
#include "xRumbleManager.h"
#include "xSerializer.h"
#include "xSpline.h"
#include "xSurface.h"

#include "decomp.h"

struct zCommonPlayer::StepFX::zDecalEmitterWithID
{
    U32 textureID;
    xDecal::emit_context ec;

    void Set(const zFootstepsData& foot);
};

class zCommonPlayer::StepFX::zDecalEmitterList
{
    static const U32 NUM_FOOTSTEP_EMITTERS = 3;

    zDecalEmitterWithID decal_emitters[NUM_FOOTSTEP_EMITTERS];
    U32 currentIndex;
    xResponseCurve curve;

public:
    zDecalEmitterWithID* Get(const zFootstepsData& foot);
    void Init();
};

#if DEBUG || RELEASE
bool DRAW_ATTACK_AIM;
bool DRAW_CLIMAX_POS;
#endif
static xTWEAKABLE bool DRAW_ANIM_PHYSICS = false;
F32 CENTER_OF_MASS_HEIGHT = 1.0f;

namespace {
const char* INPUT_NAMES[] = { "NONE", "T1", "T2", "T3", "T4", "R1", "R2", "R3", "R4", "END" }; // UNUSED (reconstruction)

xTWEAKABLE S16 INSTANT_KILL_DAMAGE = 10000;
xTWEAKABLE bool NO_HIT_POINT_DAMAGE = true;
xTWEAKABLE F32 SPEED_INCREASE_MULTIPLIER = 1.5f;
xTWEAKABLE F32 Y_SPEED_NPC_KNOCK_BACK = 5.0f;
xTWEAKABLE F32 BOULDER_FORCE_MAX = 5.0f;
xTWEAKABLE F32 LEAN_MIN_ANGLE = M_PI * 5.0f / 180.0f;
xTWEAKABLE F32 LEAN_MAX_ANGLE = M_PI * 40.0f / 180.0f;
xTWEAKABLE F32 LEAN_SMOOTH_CONSTANT = 20.0f;
xTWEAKABLE F32 LEAN_SMOOTH_MINRATE = 1.0f;
xTWEAKABLE F32 LEAN_MOVE_MAXDEFLECT = 0.5f;
xTWEAKABLE F32 THROW_TURN_SPEED = 15.0f;
xTWEAKABLE F32 sAutoMoveMaxParam = 4.0f;
xTWEAKABLE F32 DEFAULT_BLEND_TIME = 0.05f;
xTWEAKABLE F32 MIN_MOVEMENT_ANGLE = M_PI * 60.0f / 180.0f;
xTWEAKABLE F32 MIN_ANIMATE_MOVEMENT_ANGLE = M_PI * 5.0f / 180.0f;
xTWEAKABLE F32 MAX_TURN_INPLACE_TIME = 0.3f;
xTWEAKABLE F32 KNOCKBACK_HORIZ = 10.0f;
xTWEAKABLE F32 KNOCKBACK_VERT = 7.0f;
xTWEAKABLE S32 MAX_JUGGLE_COUNT = 2;
xTWEAKABLE F32 RESPAWN_INVINCIBILITY_TIME = 1.5f;
xTWEAKABLE S32 LOW_HEALTH_THRESHOLD = 15;
xTWEAKABLE F32 SLIDE_AIR_FADE_TIME = 2.15f;
xTWEAKABLE F32 SLIDE_GROUND_FADE_TIME = 0.4f;
xTWEAKABLE F32 MAX_VEL_DOT_NORM = 0.965926f; // 0.965926f = cos(15 degrees)
xTWEAKABLE S32 sAimNumRows = 30;
xTWEAKABLE S32 sAimHalfNumCols = 30;
xTWEAKABLE F32 sAimAtDist = 3.0f;
xTWEAKABLE F32 sAimRightDist = 1.5f;
xTWEAKABLE F32 sAimMinDot = 0.75f;
xTWEAKABLE F32 sAimExtraVel = 5.0f;
#if DEBUG || RELEASE
bool drawLedgeTests;
bool drawLedgeGroundRays;
bool drawLedgeLand;
#endif
xTWEAKABLE F32 LEDGE_TURN_SPEED = 10.0f;
xTWEAKABLE F32 LEDGE_GRAB_OFFSET_UP = 1.589f;
xTWEAKABLE F32 LEDGE_GRAB_OFFSET_AT = 0.22f;
xTWEAKABLE F32 LEDGE_MOVE_SPEED = 10.0f;
xTWEAKABLE F32 LEDGE_BOXWIDTH = 0.7f;
xTWEAKABLE F32 LEDGE_BOXHEIGHT = 0.5f;
xTWEAKABLE F32 LEDGE_MIN_COSANGLE = 0.86f;
xTWEAKABLE F32 LEDGE_GRAB_HEIGHT = 0.5f;
xTWEAKABLE F32 LEDGE_GROUNDRAY_AT = -0.5f;
xTWEAKABLE F32 LEDGE_GROUNDRAY_LENGTH = 3.0f;
xTWEAKABLE F32 LEDGE_HAND_BOX_AT = -0.02f;
xTWEAKABLE F32 LEDGE_HAND_BOX_RIGHT = 0.56f;
xTWEAKABLE F32 LEDGE_HAND_BOX_UP = 0.02f;
xTWEAKABLE F32 LEDGE_HAND_BOX_WIDTH = 0.3f;
xTWEAKABLE F32 NPC_PERCENTAGE_DPOS = 0.5f;
xTWEAKABLE F32 FADE_IN_TIME = 1.0f;
xTWEAKABLE F32 DAMAGE_BOUNCE_SPEED_XZ = 10.0f;
xTWEAKABLE F32 JAW_TRANSLATION_FAR = 0.2f;
xTWEAKABLE F32 JAW_TRANSLATION_NEAR = 0.05f;
xTWEAKABLE F32 JAW_CAMERA_DIST_NEAR = 4.0f;
xTWEAKABLE F32 JAW_CAMERA_DIST_FAR = 10.0f;
xTWEAKABLE F32 JAW_ROTATION_MAX = M_PI * 90.0f / 180.0f;
xTWEAKABLE S16 HIT_POINT_LEVEL[5] = { 100, 150, 200, 0, 0 };
xTWEAKABLE F32 CARRY_SPHERE_CORRECTION = 0.3f;
xTWEAKABLE bool drawPickup = false;
zFX::light_dust::config grab_dust_config;

bool StillCarried(xEnt* ent)
{
    switch (ent->baseType) {
    case eBaseTypeNPC:
        return ((zNPC::zNPCCommon*)ent)->carried();
    }
    return true;
}

// UNUSED (reconstruction)
void SetUpGrabDust()
{
    grab_dust_config = zFX::light_dust::default_config;
    grab_dust_config.b = 105;
    grab_dust_config.g = 105;
    grab_dust_config.glow = 0.4f;
    grab_dust_config.gravity = 7.0f;
    grab_dust_config.max_rot = 2.0f;
    grab_dust_config.max_size = 0.35f;
    grab_dust_config.min_life = 0.6f;
    grab_dust_config.min_rot = -2.0f;
    grab_dust_config.r = 105;
    grab_dust_config.size_delta = 0.4f;
    grab_dust_config.slow = 15.0f;
    grab_dust_config.velocity_min = 6.0f;
    grab_dust_config.velocity_max = 6.0f;
    grab_dust_config.emit_rate = 100.0f;
}

struct MoveParamSingleSpeed
{
    F32 stickMagMin;
    F32 stickMagMax;
    F32 moveSpeedMax;

#if DEBUG || RELEASE
    void AddTweaks(const char* name)
    {
        char prefix[256];
        sprintf(prefix, "Player|Move Speeds|%s|", name);
        xAUTOTWEAK_VAR(prefix, stickMagMin, 0.0f, 1.0f, NULL, NULL, 0, true);
        xAUTOTWEAK_VAR(prefix, stickMagMax, 0.0f, 1.0f, NULL, NULL, 0, true);
        xAUTOTWEAK_VAR(prefix, moveSpeedMax, 0.0f, 100.0f, NULL, NULL, 0, true);
    }
#endif
};

xTWEAKABLE MoveParamSingleSpeed CARRY_RUN_MOVE_PARAMS = { 0.1f, 1.0f, 1.0f };
xTWEAKABLE F32 FAST_RUN_TURN_FACTOR = 1.0f;
xTWEAKABLE F32 MIN_WALK_ANALOGMAG = 0.76f;
bool WALK_USE_MINSPEED;
xTWEAKABLE F32 GLIDE_DAMP_FACTOR = 0.45f;
#if DEBUG || RELEASE
S32 DM_COMBO = -1;
S32 DM_PLAYERANIM = -1;
S32 DM_DAMAGE = -1;

void zCommonPlayerDamageDebug()
{
    xprintf("\npress X to cause damage.\n");
    xprintf("press Y to kill player.\n");

    if (zPad::GetDebugPad()->Pressed(k_XPAD_D)) {
        for (S32 i = 0; i < CURPLAYERS.size(); i++)
            CURPLAYERS[i]->Damage(zCombatDamageInfo(NULL, 10, zHS_GENERAL, zHT_GENERAL, xVec3::m_Null, xVec3::m_Null, xVec3::m_Null));
    }

    if (zPad::GetDebugPad()->Pressed(k_XPAD_C)) {
        for (S32 i = 0; i < CURPLAYERS.size(); i++)
            CURPLAYERS[i]->Damage(zCombatDamageInfo(NULL, 100000, zHS_GENERAL, zHT_GENERAL, xVec3::m_Null, xVec3::m_Null, xVec3::m_Null));
    }
}

bool drawPlayerBounds;
#endif

// UNUSED (reconstruction)
void ApplyRotation(xEntFrame* frame)
{
    xMat3x3 rot, temp;

    xMat3x3Rot(&rot, &frame->drot.axis, frame->drot.angle);
    xMat3x3Mul(&temp, &frame->mat, &rot);
    xMat3x3Copy(&frame->mat, &temp);
}

xTWEAKABLE F32 LEVITATE_RATE = 1.56f;
xTWEAKABLE F32 SOME_MOVE_CONSTANT = 7.0f;

struct zDamageResponse
{
    F32 impulse_power;
    xVec3 impulse_dir;
};

zDamageResponse damageResponseMelee = { 20.0f, { 0.0f, 1.0f, 0.0f } };
zDamageResponse damageResponseEnergy = { 10.0f, { 0.0f, 1.0f, 0.0f } };
zDamageResponse damageResponseFire = { 20.0f, { 0.0f, 1.0f, 0.0f } };

S32 envCollisionCB(xEnt* ent, xSweptSphere* sphere, xEnv* env)
{
    zCommonPlayer* player = (zCommonPlayer*)ent;
    return player->EnvCollision(sphere, env);
}

void angleRadToDeg(const tweak_info&, void* value)
{
    F32* v = (F32*)value;
    *v *= 180.0f / M_PI;
}

void angleDegToRad(const tweak_info&, void* value)
{
    F32* v = (F32*)value;
    *v /= 180.0f / M_PI;
}

inline S32 GetSurfaceDamage(xSurface* surface, zHitSource& source)
{
    if (surface && surface->moprops) {
        zSurfAssetIN* surface_asset = ((zSurfaceProps*)surface->moprops)->asset;
        if (surface_asset && surface_asset->damage_amount > 0) {
            source = surface_asset->damage_type;
            return surface_asset->damage_amount;
        }
    }
    return 0;
}

inline bool SurfDamageCheckSurface(zCommonPlayer* player, xSurface* surface, S32& max_damage, zHitSource& max_damage_type)
{
    zHitSource source;
    S32 damage = GetSurfaceDamage(surface, source);

    if (damage > max_damage) {
        max_damage = damage;
        max_damage_type = source;
        return true;
    }

    if (player->IsSwimming() == true && zSurfaceOutOfBounds(*surface) == true) {
        max_damage = INSTANT_KILL_DAMAGE;
        max_damage_type = zHS_GENERAL;
        return true;
    }

    return false;
}

bool IsLedgeGrabbable(xNearFloorPoly& nfpoly)
{
    if (!nfpoly.mptr)
        return true;

    const xSurface* surface = nfpoly.mptr->Surf;
    return surface && (((zSurfaceProps*)surface->moprops)->asset->phys_flags & k_ZSURF_GRABBABLE);
}

void BeforeAnimMatricesWrapper(xAnimPlay* play, xQuat* quat, xVec3* tran, S32 boneCount)
{
    zCommonPlayer* player = (zCommonPlayer*)play->Object;
    player->BeforeAnimMatrices(play, quat, tran, boneCount);
}

xRumble::compositeEffect rumbleEffects[ezCommonPlayerRumbleType_Count];
} // namespace

void zCommonPlayer::SetupRumbles()
{
    rumbleEffects[0].asset.time = 0.2f;
    rumbleEffects[0].asset.intensity = 0.3f;
    rumbleEffects[0].asset.id = IDTAG('P','L','Y','R');
    rumbleEffects[0].asset.type = k_XRUMBLE_EFFECT_FADE_OUT;
    rumbleEffects[0].asset.param1 = 0.1f;

    rumbleEffects[1].asset.time = 0.2f;
    rumbleEffects[1].asset.intensity = 0.5f;
    rumbleEffects[1].asset.id = IDTAG('P','L','Y','R');
    rumbleEffects[1].asset.type = k_XRUMBLE_EFFECT_FADE_OUT;
    rumbleEffects[1].asset.param1 = 0.1f;

    rumbleEffects[2].asset.time = 0.2f;
    rumbleEffects[2].asset.intensity = 0.7f;
    rumbleEffects[2].asset.id = IDTAG('P','L','Y','R');
    rumbleEffects[2].asset.type = k_XRUMBLE_EFFECT_FADE_OUT;
    rumbleEffects[2].asset.param1 = 0.1f;
}

void zCommonPlayer::Rumble(U32 rumbleType)
{
    if (!Get_humanPlayer())
        return;

    xASSERT_L(538, rumbleType < ezCommonPlayerRumbleType_Count);
    xRumble::Manager::Get().Add(pad->GetXPad(), &rumbleEffects[rumbleType]);
}

F32 zCommonPlayer::GetCarrySphereCorrection()
{
    return CARRY_SPHERE_CORRECTION;
}

zCommonPlayer* zCommonPlayer::GetOtherPlayer() const
{
    return (zCommonPlayer*)CURPLAYERS[index == 0];
}

void zCommonPlayer::GetBonePos(xVec3* result, S32 index, const xVec3* offset, xMat4x3* matArray)
{
    if (index == 0) {
        xMat3x3RMulVec(result, matArray, offset);
        xVec3AddTo(result, &matArray->pos);
    } else {
        xMat4x3 tmpMat;
        xMat4x3Mul(&tmpMat, &matArray[index], matArray);
        xMat3x3RMulVec(result, &tmpMat, offset);
        xVec3AddTo(result, &tmpMat.pos);
    }
}

static zFX::light_dust::config dust_config;
static zFX::light_dust::config sFootstepDustConfig;
static z::smoke_trail::smoke_config smoke_settings;

zCommonPlayer::zCommonPlayer() : oneLinerData(this)
{
}

void zCommonPlayer::Init(xEntAsset* asset)
{
    zFX::light_dust::setup();
    actionManager.Setup();
    zPlayer::Init(asset);
    smoke_settings = z::smoke_trail::default_config;
    smoke_settings.SMOKE_ALPHA_DELTA = -0.2f;
    smoke_settings.SMOKE_EMIT_RATE = 20.0f;
    smoke_settings.SMOKE_SIZE_DELTA = 0.0f;
    smoke_settings.SMOKE_START_SIZE = 1.3f;
    smoke_settings.SMOKE_VELOCITY.y = 1.0f;
    smoke_settings.START_ALPHA = 0.2f;
    smoke_settings.VELOCITY_RANDOM = 2.0f;
    z::smoke_trail::setup();

    dust_config = zFX::light_dust::default_config;
    dust_config.emit_rate = 300.0f;
    dust_config.fade_start = 0.2f;
    dust_config.glow = 0.06f;
    dust_config.max_life = 0.4f;
    dust_config.min_life = 0.4f;
    dust_config.max_size = 0.25f;
    dust_config.min_size = 0.25f;
    dust_config.size_delta = 1.5f;
    dust_config.slow = 40.0f;
    dust_config.velocity_min = 7.0f;
    dust_config.velocity_max = 9.0f;

    sFootstepDustConfig = zFX::light_dust::default_config;
    sFootstepDustConfig.emit_rate = 150.0f;
    sFootstepDustConfig.fade_start = 0.2f;
    sFootstepDustConfig.glow = 0.06f;
    sFootstepDustConfig.max_life = 0.4f;
    sFootstepDustConfig.min_life = 0.4f;
    sFootstepDustConfig.max_size = 0.25f;
    sFootstepDustConfig.min_size = 0.25f;
    sFootstepDustConfig.size_delta = 1.5f;
    sFootstepDustConfig.slow = 40.0f;
    sFootstepDustConfig.velocity_min = 3.5f;
    sFootstepDustConfig.velocity_max = 4.5f;

    uCommonPlayerFlags = 0;

#if DEBUG || RELEASE
    if (DM_COMBO == -1)
        DM_COMBO = xDebugModeAdd("DM_COMBO", NULL);
    if (DM_PLAYERANIM == -1)
        DM_PLAYERANIM = xDebugModeAdd("DM_PLAYERANIM", NULL);
    if (DM_DAMAGE == -1)
        DM_DAMAGE = xDebugModeAdd("DM_DAMAGE", zCommonPlayerDamageDebug);
#endif

    stepfx.Init_StepFX();

    Init_Ledge();

    collisionMasterRadius = 0.55f;
    pushedPlayerLastFrame = false;

    model->Anim->BeforeAnimMatrices = BeforeAnimMatricesWrapper;

    SetExperiencePointsToUpgrade(100);
    ClearExperiencePoints();
    globals.XPMultiplier = 1.0f;

    SetupRumbles();
}

void zCommonPlayer::LoadSetupUpgrades()
{
    memset(powerUpTbl, 0, sizeof(powerUpTbl));
    LoadUpgrades();
    ClearNukes();
}

#if DEBUG || RELEASE
void zCommonPlayer::LoadINIUpgrades(U32* upgrades)
{
    memcpy(powerUpTbl, upgrades, sizeof(powerUpTbl));
    LoadUpgrades();

    S32 boughtUpgrades = 0;
    for (S32 i = 0; i < ARRAY_LENGTH(powerUpTbl); i++) {
        boughtUpgrades += GetUpgradeLevel((zCommonPlayerUpgradeType)i);
    }

    U32 totalPoints = globals.economics->GetTotalPoints2UpgradeLevel(boughtUpgrades);

    ClearExperiencePoints();
    GiveExperiencePoints(totalPoints);
}
#endif

void zCommonPlayer::Reset()
{
    actionManager.Reset();
    contextManager.Reset();

    oneLinerData.Reset();

    ResetFade();

    carry.Reset();

    ledge.flags.hasGrabbedLedge = false;
    ledge.state = LedgeState_None;
    ledge.delay = 0.0f;
    ledge.flags.inLedgeAnim = false;

    dust_emit_time = 0.1f;
    dust_time = 0.0f;
    dust_emit_remaining = 0.0f;
    smoke_emit_timer = 0.0f;
    smoke_emit_remaining = 0.0f;
    max_smoke_emit_time = 2.0f;
    smoke_emit_increment = 0.5f;
    smoke_offset = 1.6f;

    zPlayer::Reset();

    zCombat* combat = GetCombat();
    combat->currentHitPoints = combat->maximumHitPoints;

    currentHitType = eHitType_None;
    hitTimer = 0.0f;
    hitJuggleCount = 0;

    speed = k_ZPLAYER_SPEED_IDLE;
    Set_nearEnemy(false);
    extraIdleTimer = 0.0f;
    walkLerp = 0.0f;
    runTimer = 0.0f;
    turnInPlaceTimer = 0.0f;
    lastMag = 0.0f;
    lastAngle = 0.0f;
    Clear_stopping();

    numExtraSpheres = 0;

    xMat4x3Copy(&playerAbsMat, &globals.cam->mat);

    surfSlickRatio = 0.0f;
    surfSlickTimer = 0.0f;
    surfPeakRatio = 1.25f;
    maxVelmag = 10.0f;
    leanLerp = 0.0f;
    autoMoveSpeed = 0.0f;
    autoMoveMode = eAutoMoveOff;

    shouldTurnToFace = false;
    allowTurnToFaceAbort = false;

#if DEBUG || RELEASE
    for (S32 i = 0; i < MAX_STATES; i++)
        stateStack[i] = NULL;
    lastState = NULL;
#endif

    Clear_gravityDisabled();

    move_supress.num_segments = 0;

    stickMagnitude = 0.0f;
    stickAngle = 0.0f;
    facingAngleValid = false;

    BoundUpdate(&frame->mat.pos);

    Set_upCloseAndPersonal();

    Clear_stopAiming();

    currAction = NULL;

    springboard = NULL;

    interactingNPC = NULL;

    has_picked_up_incredimeter = false;
    has_picked_up_health = false;
    has_grabbed_zipline = false;
    finishingMove = 0;
    lastHitNPC = NULL;

    Set_UseMidSphere();
}

void zCommonPlayer::AttackHit(bool)
{
}

void zCommonPlayer::Save(xSerial* serial)
{
    serial->Write(expPoints);
    serial->Write(expPointsToUpgrade);
    serial->Write(nukes);

    for (S32 i = 0; i < ezCommonPlayerUpgradeType_Count; i++)
        serial->Write(powerUpTbl[i]);
}

void zCommonPlayer::Load(xSerial* serial)
{
    serial->Read(&expPoints);
    serial->Read(&expPointsToUpgrade);
    serial->Read(&nukes);

    for (S32 i = 0; i < ezCommonPlayerUpgradeType_Count; i++)
        serial->Read(&powerUpTbl[i]);

    LoadUpgrades();
}

void zCommonPlayer::DefaultUpdate(F32 dt)
{
    if ((GetControlOff() & ~CONTROL_OWNER_INTERACTION) || globals.cmgr)
        controlOffTimer = 1.0f;

    dust_time -= dt;
    if (dust_time > 0.0f)
        zFX::light_dust::emit(frame->mat.pos, frame->mat.up, dust_emit_remaining, g_O3, dt, &dust_config);

    smoke_emit_timer -= dt;
    if (smoke_emit_timer > 0.0f) {
        xVec3 emitPos;
        emitPos.AddScale(frame->mat.pos, frame->mat.up, smoke_offset);
        z::smoke_trail::emit(smoke_emit_remaining, emitPos, g_O3, dt, &smoke_settings);
    } else {
        smoke_emit_remaining = 0.0f;
    }

    last_dt = dt;
    Update_CommonTimers(dt);

    zPickup::TryBeGrabbedAll(this);

    Update_MoveSupression(dt);

    zPlayer::DefaultUpdate(dt);

#if DEBUG || RELEASE
    if (!xDebugIDontWantYourXprintsOnMyScreen())
        xprintf("%s %.4f\n", model->Anim->Single->State->Name, model->Anim->Single->Time);

    if (model->Anim->Single->State != lastState) {
        for (S32 i = MAX_STATES - 1; i >= 1; i--)
            stateStack[i] = stateStack[i - 1];
        stateStack[0] = model->Anim->Single->State;
        lastState = model->Anim->Single->State;
    }

    if (xDebugModeGet() == DM_PLAYERANIM) {
        for (S32 i = 0; i < MAX_STATES; i++) {
            if (!stateStack[i])
                break;
            xprintf("%2d: %s\n", i, stateStack[i]->Name);
        }
    }
    else if (xDebugModeGet()) {
    }
#endif

    if (hitTimer > 0.0f) {
        hitTimer -= dt;
        if (hitTimer < 0.0f) {
            hitTimer = 0.0f;
            hitJuggleCount = 0;
        }
    }

    if (!IsBadlyHurt())
        extraIdleTimer += dt;
    bool running = (MoveInfo() & k_MOVEINFO_RUN) != 0;
    static F32 run_timer = 0.0f;
    if (model->Anim->Single->State->ID == xStrHash("Idle05") || model->Anim->Single->State->ID == xStrHash("Idle06")) {
    }

    if (running)
        run_timer += xglobals->update_dt;
    else
        run_timer = 0.0f;

    oneLinerData.Update(dt);

    if (surfSlickRatio)
        lastFloorNorm = floorNorm;
    EGenUpdate(dt);

    CollideTrigger(sc);

    if (IsFloorColliding()) {
        xEnt* test = GetFloorEntity();
        if (test && test->baseType == eBaseTypeButton)
            zEntButton_Hold((zEntButton*)test, 0x400);
    }

#if DEBUG || RELEASE
    if (drawPlayerBounds)
        DrawBounds();
#endif

    Update_Camera(dt);

    Update_Ledge(dt);

    UpdateFade(dt);

    Update_Control();
}

void zCommonPlayer::SetModelAlpha(F32 alpha)
{
    for (xModelInstance* modelItr = model; modelItr; modelItr = modelItr->Next) {
        modelItr->Alpha = alpha;
    }
}

void zCommonPlayer::SetExternalColorControl(bool set)
{
    for (xModelInstance* modelItr = model; modelItr; modelItr = modelItr->Next) {
        if (set) {
            modelItr->Flags |= ModelInstance_ExternalColor;
        } else {
            modelItr->Flags &= (U16)~ModelInstance_ExternalColor;
        }
    }
}

void zCommonPlayer::ResetFade()
{
    SetModelAlpha(1.0f);
    SetExternalColorControl(false);
    Clear_FadeIn();
}

void zCommonPlayer::StartFadeIn()
{
    SetModelAlpha(0.0f);
    SetExternalColorControl(true);
    Set_FadeIn();
}

void zCommonPlayer::UpdateFade(F32 dt)
{
    if (Get_FadeIn()) {
        F32 newAlpha = model->Alpha + dt / FADE_IN_TIME;
        if (newAlpha < 1.0f) {
            SetModelAlpha(newAlpha);
        } else {
            ResetFade();
        }
    }
}

void zCommonPlayer::DefaultEndUpdate(F32 dt)
{
    Update_Velocity(dt);
    zCombatSystemUpdateEntity(this, dt);

    zPlayer::DefaultEndUpdate(dt);

    if (carry.grabbed)
        UpdateGrabObject(dt);
}

void zCommonPlayer::UpdateGrabObject(F32 dt)
{
    if (!StillCarried(carry.grabbed)) {
        RemoveCarriedObject();
        return;
    }
    carry.grab_dust_time -= dt;
    if (carry.grab_dust_time > 0.0f && carry.grab_dust_time < 0.3f) {
        zFX::light_dust::emit(xEntGetFrame(carry.grabbed)->pos, g_Y3, carry.grab_emit_remaining,
                              g_O3, dt, &grab_dust_config);
    }

    char tmpStateName[256];
    xAnimSingle* playerAnim = model->Anim->Single;
    bool finishedAnimation;
    carry.grabbed->penby &= (U8)~k_XENT_COLLTYPE_PC;
    carry.grabbed->chkby &= (U8)~k_XENT_COLLTYPE_PC;

    strcpy(tmpStateName, playerAnim->State->Name);
    strcat(tmpStateName, "X");
    xAnimState* itemAnim = xAnimTableGetState(model->Anim->Table, tmpStateName);
    DECOMP_FORCEREGISTER(finishedAnimation);
    DECOMP_FORCEREGISTER(itemAnim);
    DECOMP_FORCEREGISTER(itemAnim);

    if (carry.grabbed->baseType == eBaseTypeBoulder) {
        xEntBoulder* boul = (xEntBoulder*)carry.grabbed;
        xVec3Init(&boul->vel, 0.0f, 0.0f, 0.0f);
        boul->angVel = 0.0f;
    }

    if (itemAnim) {
        if (itemAnim->BeforeEnter)
            itemAnim->BeforeEnter(model->Anim, itemAnim, this);
        xVec3 tmptran;
        xQuat tmpquat;
        F32 time = 0.03336667f + model->Anim->Single->Time;
        DECOMP_FORCEVREGS(time);
        xAnimFileEval(itemAnim->Data, time, model->Anim->Single->BilinearLerp, 1, &tmptran, &tmpquat);
        xAnimSingle* single = model->Anim->Single;
        if (single->Blend && single->Blend->State) {
            strcpy(tmpStateName, single->Blend->State->Name);
            strcat(tmpStateName, "X");
            xAnimState* blendState = xAnimTableGetState(model->Anim->Table, tmpStateName);

            if (blendState) {
                if (blendState->BeforeEnter)
                    blendState->BeforeEnter(model->Anim, blendState, this);
                xQuat blendquat;
                xVec3 blendtran;
                xAnimFileEval(blendState->Data, 0.03336667f + single->Blend->Time,
                              single->Blend->BilinearLerp, 1, &blendtran, &blendquat);

                iAnimBlend(single->BlendFactor, single->Tran->BlendRecip, single->Tran->BlendOffset, NULL, 1, &blendtran, &blendquat, &tmptran, &tmpquat, &tmptran, &tmpquat);
            }
        }

        xMat4x3 objMat;
        tmpquat.s = -tmpquat.s;

        xQuatToMat(&tmpquat, &objMat);
        objMat.pos = tmptran;
        DECOMP_FORCEVREGS(carry.grabbed->model != NULL);

        xVec3 rotatedLC;
        xEntBoulder* boul = NULL;
        F32 restHeight;
        if (carry.grabbed->baseType == eBaseTypeBoulder) {
            boul = (xEntBoulder*)carry.grabbed;
            xMat3x3RMulVec(&rotatedLC, (xMat4x3*)boul->model->Mat, &boul->localCenter);

            F32 rsqr = xsqr(boul->bound.sph.r);
            restHeight = rsqr - CARRY_SPHERE_CORRECTION;
            if (restHeight > 0.0f) {
                restHeight = xsqrt(restHeight);
            } else {
                restHeight = 0.0f;
            }
        }

        if (carry.grabTarget) {
            xMat4x3 targetMat;
            xMat3x3Rot(&targetMat, &g_Y3, carry.targetRot);
            targetMat.pos = frame->mat.pos;
            xMat4x3Mul(&objMat, &objMat, &targetMat);

            if (carry.grabLerpLast < 0.2f) {
                F32 lerp = carry.grabLerpLast / 0.2f;

                if (lerp <= 0.0f) {
                    objMat.pos.x -= carry.grabOffset.x;
                    objMat.pos.z -= carry.grabOffset.z;
                } else {
                    objMat.pos.x -= carry.grabOffset.x * (1.0f - lerp);
                    objMat.pos.z -= carry.grabOffset.z * (1.0f - lerp);
                }
            }
        } else {
            xMat4x3Mul(&objMat, &objMat, &frame->mat);
        }
        if (model->Anim->Single->State->Data->FileFlags & (AnimFile_PhysicsX | AnimFile_PhysicsY | AnimFile_PhysicsZ | AnimFile_PhysicsYaw))
            carry.physicsTranslation.AddSub(frame->mat.pos, frame->oldmat.pos);
        objMat.pos -= carry.physicsTranslation;

        if (drawPickup) {
            xDrawSetColor(g_RED);
            xDrawSphere(&objMat.pos, 0.3f);
        }
        if (carry.orientToPlayer) {
            F32 lerp = carry.grabLerpLast / 0.2f;
            lerp = MIN(1.0f, lerp);
            lerp = MAX(0.0f, lerp);

            xQuat orient;
            xQuatSlerp(&orient, &carry.startQuat, &carry.endQuat, lerp);
            xQuatToMat(&orient, &carry.spin);
            xMat3x3MulScale(&carry.spin, &carry.spin, &carry.objScale);
        }

        xMat4x3Mul(&objMat, &carry.spin, &objMat);

        if (carry.grabTarget) {
            if (!carry.grabYclear) {
                if (!carry.grabbed->model) {
                    RemoveCarriedObject();
                    return;
                }

                F32 bottom;
                if (carry.grabbed->baseType == eBaseTypeBoulder) {
                    bottom = boul->model->Mat->pos.y + rotatedLC.y - restHeight;
                } else {
                    bottom = carry.grabbed->model->Mat->pos.y;
                }

                if (bottom > objMat.pos.y) {
                    objMat.pos.y = bottom;
                } else {
                    carry.grabYclear = 1;
                }
            }
        }

        if (carry.grabbed->baseType == eBaseTypeBoulder) {
            objMat.pos.y += restHeight;
            xVec3Copy(&boul->bound.sph.center, &objMat.pos);
            xMat3x3RMulVec(&rotatedLC, &objMat, &boul->localCenter);
            xVec3SubFrom(&objMat.pos, &rotatedLC);
        }

        if (carry.grabbed->model) {
            xVec3 old_center;
            xBoundGetCenter(&carry.grabbed->bound, &old_center);
            xMat4x3& model_mat = *(xMat4x3*)carry.grabbed->model->Mat;
            model_mat = objMat;

            if (carry.grabbed->frame)
                carry.grabbed->frame->mat = model_mat;
            xASSERT_L(1510, carry.grabbed->bupdate != 0);
            carry.grabbed->bupdate(carry.grabbed, &objMat.pos);

            xModelEval(carry.grabbed->model);
            RwMatrixUpdate(carry.grabbed->model->Mat);
            if (carry.grabbed->baseType == eBaseTypeStatic)
                zEntSimpleObj_MoveUpdate(carry.grabbed);
        } else {
            RemoveCarriedObject();
        }
    } else {
        RemoveCarriedObject();
    }
}

void zCommonPlayer::RemoveCarriedObject()
{
    if (carry.grabbed) {
        if (carry.grabbed->baseType != eBaseTypeNPC)
            xBaseEnable(carry.grabbed);
        carry.grabbed->chkby |= k_XENT_COLLTYPE_PC;
        carry.grabbed->penby |= k_XENT_COLLTYPE_PC;
        carry.grabbed->Dropped();
        carry.grabbed = NULL;
    }
}

void zCommonPlayer::Render()
{
    zPlayer::Render();

    zCombat* combat = GetCombat();
    if (combat)
        combat->RenderEffectModel(this);
}

void zCommonPlayer::RenderCustomUI()
{
}

void zCommonPlayer::PostRenderCleanup()
{
}

namespace {
inline bool PushOffEnt(xEnt* ent_standing_on)
{
    return ent_standing_on && ((zINPC::IsNPCEntity(ent_standing_on) && zINPC::PushOffPlayer(ent_standing_on)) || ent_standing_on->baseType == eBaseTypePlayer);
}

inline void AddDposOffStandingOn(F32 dt, const xVec3& enemy_pos, const xVec3& player_pos, const xVec3& player_facing, xVec3& dpos)
{
    xVec3 separation;
    xVec3Sub(separation, player_pos, enemy_pos);
    separation.y = 0.0f;

    if (0.0f == xVec3NormalizeSafe(separation))
        separation = player_facing;

    dpos.AddScale(separation, 5.0f * dt);
}
} // namespace

bool zCommonPlayer::DefaultCollisionResponse(const xVec3& currentDir, const SphereCollisionResults& sceneCollide, xVec3& responseDpos)
{
    if (sceneCollide.optr) {
        xBase* base = (xBase*)sceneCollide.optr;
        xEnt* ent = (xEnt*)sceneCollide.optr;

        if (base->baseType == eBaseTypeBoulder || base->baseType == eBaseTypeFrozenProjectile) {
            xEntBoulder* boulder = (xEntBoulder*)base;
            if (!(boulder->basset->flags & k_XENTBOULDERASSET_DAMAGE_PLAYER)) {
                xVec3 force;
                xVec3 normResponse = responseDpos;
                normResponse.safe_normalize(xVec3::m_Null);
                force.Scale(sceneCollide.normal, -BOULDER_FORCE_MAX);
                xEntBoulder_AddInstantForce(boulder, &force);
            }
        }
        else if (base->baseType == eBaseTypeSpringboard) {
            zSpringboard* collidedBoard = (zSpringboard*)base;
            if (collidedBoard->GetType() != zSpringboardAsset::Chargeboard && collidedBoard->Mount(sceneCollide))
                springboard = collidedBoard;
        }
        else if (zINPC::IsInteractingNPC(ent)) {
            zICompLogic* npcLogic = zINPC::GetNPCLogic(ent);
            if (npcLogic && npcLogic->InteractionCheck(sceneCollide))
                interactingNPC = zINPC::GetNPCBase(ent);
        }
    }

    if (sceneCollide.collisionFlags & zPLAYER_COLLISION_FARWALL) {
        zPlayerConstrainer::FarWallCollisionResponse(currentDir, sceneCollide, responseDpos);
    } else {
        responseDpos.AddScale(sceneCollide.normal, -responseDpos.dot(sceneCollide.normal));
    }

    return true;
}

void zCommonPlayer::HandleControl(F32 dt)
{
    if (!IsDead() && !OnLedge() && !(xEntGetAnimFlags(this) & PLAYERANIM_LEDGE)) {
        AbsControl(playerInput.stick1.x, playerInput.stick1.y, dt);
    } else {
        speed = k_ZPLAYER_SPEED_IDLE;
    }
}

void zCommonPlayer::HandleMovement(xScene*, F32 dt, xEntFrame* frame)
{
    xFIX_NAN_VEC3_L(1694, frame->dpos);

    if (!(flags & k_XENT_IS_VISIBLE))
        return;

    if (cheatMode && pad) {
        if (pad->On(k_XPAD_C)) {
            frame->setDpos().y += LEVITATE_RATE * SOME_MOVE_CONSTANT * dt;
            frame->mode |= k_XENT_SET_DPOS;
        }
        else if (pad->On(k_XPAD_D)) {
            frame->setDpos().y -= LEVITATE_RATE * SOME_MOVE_CONSTANT * dt;
            frame->mode |= k_XENT_SET_DPOS;
        }
    }

    if (shouldTurnToFace) {
        F32 curAngle = xClampAngle0_2PI(xatan2(frame->mat.at.z, frame->mat.at.x));
        F32 diffAngle = xClampAnglePI_PI(turnToFaceAngle - curAngle);

        if (diffAngle < -0.0001f) {
            F32 max = -turnToFaceSpeed * dt;
            frame->drot.angle = -(diffAngle < max ? max : diffAngle);
            frame->mode |= k_XENT_SET_DROT;
        }
        else if (diffAngle > 0.0001f) {
            F32 max = turnToFaceSpeed * dt;
            frame->drot.angle = -(diffAngle > max ? max : diffAngle);
            frame->mode |= k_XENT_SET_DROT;
        }
        else shouldTurnToFace = false;
    }

    if (!cheatMode && !Get_gravityDisabled() && (!Get_floor_collision() || floor_normal.y < 0.85f) &&
        !(model->Anim->Single->State->Data->FileFlags & AnimFile_PhysicsKillVelY)) {
        frame->mode |= k_XENT_SET_VEL;
        frame->vel.y += globals.sceneCur->gravity * dt;
    }

    if (!(model->Anim->Single->State->UserFlags & COMBATANIM_ATTACK) || !IsNearLedge())
        ApplyAnimPhysics(dt);
    xEntApplyPhysics(this, sc, dt);

    bool shouldPushThisFrame = Get_floor_collision() == true && PushOffEnt(GetFloorEntity());

    if (shouldPushThisFrame == true)
        pushedPlayerEnemyPos = *xEntGetPos(GetFloorEntity());

    if (shouldPushThisFrame == true || pushedPlayerLastFrame == true)
        AddDposOffStandingOn(dt, pushedPlayerEnemyPos, *xEntGetPos(this), *xEntGetFacingDirection(this), frame->setDpos());

    pushedPlayerLastFrame = shouldPushThisFrame;
    contextManager.Update(this, dt);
    contextManager.UpdateProximityFX(this, dt);
}

void zCommonPlayer::HandleCustomWidgetCollisions(xScene*, F32)
{
    zNPCGateMgr::HandlePlayerCollisions();
}

void zCommonPlayer::DoCollision(F32 dt)
{
    surfaceDamage = 0;

    HandleCustomWidgetCollisions(sc, dt);

    HandleCollision(sc, dt, 10.0f);
    if (!Get_defeated()) {
        zHitSource source = zHS_SURFACE;
        if ((GetFloorEntity() && zGooIs(GetFloorEntity())) || GetSurfaceDamage(GetFloorSurface(), source) > 0) {
            Damage(zCombatDamageInfo(NULL, GetMaximumHitPoints(), source, zHT_GENERAL,
                                     xVec3::m_Null, xVec3::m_Null, xVec3::m_Null, k_ZCOMBATDAMAGEINFO_FORCE_DAMAGE | k_ZCOMBATDAMAGEINFO_NO_RUMBLE | k_ZCOMBATDAMAGEINFO_NO_HIT_REACTION));

            currentHitType = eHitType_FallInGoo;
        } else if (surfaceDamage > 0) {
            Damage(zCombatDamageInfo(NULL, surfaceDamage, surfaceSource, zHT_GENERAL,
                                     surfaceKnockback, xVec3::m_Null, xVec3::m_Null));
        }
    }

    bool bLedgeMoving = false;
    if (OnLedge())
        bLedgeMoving = LedgeMove(dt);
}

void zCommonPlayer::DefaultMove(xScene* s, F32 dt, xEntFrame* frame)
{
    HandleControl(dt);
    HandleMovement(s, dt, frame);
    DoCollision(dt);
}

bool zCommonPlayer::GotoInteraction(zInteraction* action, pointer_asset* pointer)
{
    if (!AllowInteraction(action))
        return false;

    TurnControlOff(CONTROL_OWNER_INTERACTION);

    currAction = action;

    F32 toParam[4] = { 2.0f, 0.5f, 0.0f, 0.0f };
    zEntEvent(NULL, 0, this, eEventMoveToTarget, toParam, (xBase*)pointer);

    walkToActionTimer = 3.0f;

    return true;
}

void zCommonPlayer::StopInteraction(zInteraction* action)
{
    if (action == currAction) {
        autoMoveSpeed = 0.0f;
        autoMoveMode = eAutoMoveOff;
        TurnControlOn(CONTROL_OWNER_INTERACTION);
        currAction = NULL;
    }
}

void zCommonPlayer::SavedFriend()
{
}

void zCommonPlayer::HandleEvent(xBase* from, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32 toParamWidgetID)
{
    switch (toEvent) {
    case eEventControlOff:
    case eEventControlOn:
    case eEventControlOffNoLetterbox:
        autoMoveSpeed = 0.0f;
        autoMoveMode = eAutoMoveOff;
        break;

    case eEventMoveToTarget:
        if (GetControlOff() && toParamWidget) {
            autoMoveSpeed = 1.0f + toParam[0];
            autoMoveDist = toParam[1];
            autoMovePointer = (pointer_asset*)toParamWidget;
            autoMoveSender = from;

            if (autoMoveSpeed > 3.0f)
                autoMoveSpeed = 3.0f;
            if (autoMoveSpeed < 1.0f)
                autoMoveSpeed = 1.0f;
            autoMoveMode = eAutoMoveMoving;

            walkToActionTimer = -1.0f;
        }
        return;

    case eEventFallToDeath:
        if (!IsDead())
            Damage(zCombatDamageInfo(from, GetMaximumHitPoints(), zHS_INFINITE_FALL, zHT_GENERAL, xVec3::m_Null, xVec3::m_Null, xVec3::m_Null, k_ZCOMBATDAMAGEINFO_FORCE_DAMAGE | k_ZCOMBATDAMAGEINFO_NO_RUMBLE | k_ZCOMBATDAMAGEINFO_NO_HIT_REACTION));

        currentHitType = eHitType_InfiniteFall;
        break;

    case eEventNPCPatrolOff:
        autoMoveSpeed = 0.0f;
        autoMoveMode = eAutoMoveOff;
        return;

    case eEventTriggerAnim:
    {
        zPlayerTriggered* triggered = (zPlayerTriggered*)actionManager.GetAction(ezCommonPlayerActions_Triggered);
        xASSERT_FMT_L(2020, triggered, "No triggered action, but we are triggering an animation");
        triggered->TriggerAnim(toParam[0], from);
        break;
    }

    case eEventFirstIncredimeterPickup:
        has_picked_up_incredimeter = true;
        return;

    case eEventFirstHealthPickup:
        has_picked_up_health = true;
        return;

    case eEventFirstZipLine:
        has_grabbed_zipline = true;
        return;

    case eEventFirstLedgeGrab:
        ledge.flags.hasGrabbedLedge = true;
        return;
    }

    zPlayer::HandleEvent(from, toEvent, toParam, toParamWidget, toParamWidgetID);
}

S32 zCommonPlayer::EnvCollision(xSweptSphere* sphere, xEnv*)
{
    if (IsEnemyNear())
        return FALSE;
    xSweptSphereGetResults(sphere);

    static xTWEAKABLE F32 up_thresh = 0.707f;

    if (xabs(sphere->worldNormal.y) > up_thresh)
        return FALSE;
    if (floor_oid)
        return sphere->oid != floor_oid;
    if (GetFloorEntity())
        return sphere->optr != GetFloorEntity();

    return TRUE;
}

void zCommonPlayer::DamagedFX(zHitSource source, const xVec3& hitLocation)
{
    if (source == zHS_SURFACE || source == zHS_DEATHPLANE || source == zHS_INFINITE_FALL || source == zHS_WATER ||
        source == zHS_EVENT || source == zHS_FIRE) {
        return;
    }

    smoke_emit_timer = MIN(MAX(smoke_emit_increment, smoke_emit_timer + smoke_emit_increment), max_smoke_emit_time);

    if (!xfeq0(hitLocation.x) || !xfeq0(hitLocation.y) || !xfeq0(hitLocation.z)) {
        xVec3 dir;
        dir.Sub(hitLocation, frame->mat.pos);
        dir.y = 0.0f;
        dir.safe_normalize(xVec3::m_Null);
    }
}

void zCommonPlayer::EnemyKilled(zNPC::zNPCCommon* npc)
{
    zPlayer::EnemyKilled(npc);
    oneLinerData.AddKillCount();
    GetOtherPlayer()->oneLinerData.ResetKillCount();
}

bool zCommonPlayer::Damage(const zCombatDamageInfo& damageInfo)
{
    if (IsDead() || cheatMode || !globals.settings.TakeDamage || Get_Invincibility() || Get_turretTime())
        return false;

    if (damageInfo.from && damageInfo.from->baseType == eBaseTypePlayer) {
        if (!(damageInfo.flags & k_ZCOMBATDAMAGEINFO_NO_RUMBLE) &&
            (currentHitType == eHitType_FrontPlayerHit || currentHitType == eHitType_BackPlayerHit || currentHitType == eHitType_None)) {
            if (damageInfo.source == zHS_NUKE_FRO) {
                Rumble(ezCommonPlayerRumbleType_Medium);
            } else {
                Rumble(ezCommonPlayerRumbleType_Small);
            }
        }

        if (currentHitType == eHitType_None) {
            xVec3 damageVec;
            if (damageInfo.flags & k_ZCOMBATDAMAGEINFO_USE_HIT_LOCATION) {
                xVec3Sub(&damageVec, (xVec3*)&model->Mat->pos, &damageInfo.hitLocation);
            } else {
                xVec3Sub(&damageVec, (xVec3*)&model->Mat->pos, (xVec3*)&((xEnt*)damageInfo.from)->model->Mat->pos);
            }

            if (xVec3Dot(&damageVec, (xVec3*)&model->Mat->at) < 0.0f) {
                currentHitType = eHitType_FrontPlayerHit;
            } else {
                currentHitType = eHitType_BackPlayerHit;
            }
        }
        return false;
    }

    if (controlOffTimer > 0.0f && !(damageInfo.flags & k_ZCOMBATDAMAGEINFO_FORCE_DAMAGE))
        return false;

    zHitSource hitSource = damageInfo.source;
    bool force_knockback = (damageInfo.flags & k_ZCOMBATDAMAGEINFO_FORCE_KNOCKBACK) || hitSource == zHS_KNOCKBACK;
    bool noJuggleDamage = true;
    if (hitSource == zHS_LASERBEAM) {
        hitJuggleCount = 0;
        if (currentHitType == eHitType_None)
            noJuggleDamage = false;
    }

    HitType oldHitType = currentHitType;
    S32 damage = damageInfo.damage;
    if (!(damageInfo.flags & k_ZCOMBATDAMAGEINFO_NO_RUMBLE)) {
        if (damageInfo.damage >= 20) {
            Rumble(ezCommonPlayerRumbleType_Large);
        }
        else if (damageInfo.damage >= 10) {
            Rumble(ezCommonPlayerRumbleType_Medium);
        }
        else if (damageInfo.damage >= 5) {
            Rumble(ezCommonPlayerRumbleType_Small);
        }
    }

    if (xCMisRunning()) {
        damage = 0;
    }
    else if (damageInfo.flags & k_ZCOMBATDAMAGEINFO_FORCE_DAMAGE) {
        hitTimer = -1.0f;
    }
    else if (gCheats.halfDamage) {
        damage = 0.5f * damage;
    }
    else if (NO_HIT_POINT_DAMAGE) {
        damage = 0;
    }

    if (hitTimer > 0.0f) {
        if (hitJuggleCount >= MAX_JUGGLE_COUNT)
            return false;
        if (noJuggleDamage)
            damage = 0;
        hitJuggleCount++;
    } else {
        hitJuggleCount = 0;
        ResetInvincibilityTimer();
    }

    zCombat* combat = GetCombat();
    combat->lastHitDamage = damage;
    combat->lastHitSource = damageInfo.source;
    combat->lastHitTarget = damageInfo.target;

    S16 newHitPoints = combat->currentHitPoints - (S16)damage;
    if (newHitPoints > 0 && !oneLinerData.Damage(damage)) {
        if (combat->currentHitPoints > LOW_HEALTH_THRESHOLD && newHitPoints <= LOW_HEALTH_THRESHOLD) {
            zOneLinerSystemPlay(this, (zOneLinerTypes)0x12);
        } else {
            zOneLinerSystemPlay(this, (zOneLinerTypes)0x3);
        }
    }

    combat->currentHitPoints = newHitPoints;
    if (combat->currentHitPoints < 0)
        combat->currentHitPoints = 0;

    bool isLightHit = false;
    xVec3 knockback = damageInfo.knockback;

    const U32* hitSoundsMap = GetHitSoundsMap();
    if (hitSoundsMap[damageInfo.source])
        xSndMgrPlay(xSndMgrGetSoundGroup(hitSoundsMap[damageInfo.source]), 0, NULL);

    DamagedFX(hitSource, damageInfo.hitLocation);

    switch (hitSource) {
    case zHS_LASER:
    case zHS_ENEMY_DAMAGE:
        break;

    case zHS_PROJECTILE:
        isLightHit = false;
        break;

    case zHS_EXPLOSION:
        isLightHit = false;
        break;

    case zHS_ENEMY_FLYBACK:
        isLightHit = false;
        break;
    case zHS_MELEE_HIGH:
    case zHS_MELEE_MID:
    case zHS_MELEE_LOW:
        if (xabs(knockback.x) > 0.0f) {} // FAKEMATCH: invented condition
    case zHS_FIRE:
    case zHS_LASERBEAM:
    case zHS_LEDGE_UP:
    case zHS_MELEE_UP:
        if (xabs(knockback.x) > 0.0f) {} // FAKEMATCH: invented condition
        break;
    }
    if (force_knockback || (xEntGetAnimFlags(this) & PLAYERANIM_LEDGE))
        isLightHit = false;

    if (controlOffTimer <= 0.0f) {
        if (!(damageInfo.flags & k_ZCOMBATDAMAGEINFO_NO_HIT_REACTION)) {
            if (!force_knockback && damageInfo.from && xBaseIsEntity(damageInfo.from)) {
                xEnt* ent = (xEnt*)damageInfo.from;
                xVec3* entPos = ent->frame ? &ent->frame->mat.pos : (xVec3*)&ent->model->Mat->pos;
                xVec3Sub(&damageVec, (xVec3*)&model->Mat->pos, entPos);
            } else {
                xVec3Copy(&damageVec, &knockback);
            }
            if (isLightHit) {
                if (xVec3Dot(&damageVec, (xVec3*)&model->Mat->at) < 0.0f) {
                    currentHitType = eHitType_FrontGround;
                } else {
                    currentHitType = eHitType_BackGround;
                }
            } else {
                if (xVec3Dot(&damageVec, (xVec3*)&model->Mat->at) < 0.0f) {
                    currentHitType = eHitType_FrontAir;
                } else {
                    currentHitType = eHitType_BackAir;
                }
                xVec3Copy(&frame->vel, &damageVec);
                if (!force_knockback) {
                    frame->vel.y = 0.0f;
                    F32 horiz = xVec3Length(&frame->vel);
                    if (horiz > EPSILON) {
                        xVec3SMulBy(&frame->vel, KNOCKBACK_HORIZ / horiz);
                    } else {
                        xVec3SMul(&frame->vel, (xVec3*)&model->Mat->at, -KNOCKBACK_HORIZ);
                    }
                    frame->vel.y = KNOCKBACK_VERT;
                }
            }
        }
    }

    extraIdleTimer = 0.0f;
    return zPlayer::Damage(damageInfo);
}

bool zCommonPlayer::IsDead() const
{
    xASSERT_L(2451, GetCombat());
    return GetCurrentHitPoints() <= 0 || actionManager.GetCurrentActionID() == ezCommonPlayerActions_Defeated;
}

F32 zCommonPlayer::GetHealthPercentage()
{
    if (IsDead())
        return 0.0f;
    zCombat* combat = GetCombat();
    F32 perc = (F32)combat->currentHitPoints / (F32)combat->maximumHitPoints;
    return perc;
}

void zCommonPlayer::GiveHealth(S32 hitPoints, bool from_pickup)
{
    if (IsDead())
        return;

    zCombat* combat = GetCombat();
    if (combat->currentHitPoints + hitPoints < combat->maximumHitPoints) {
        combat->currentHitPoints = combat->currentHitPoints + (S16)hitPoints;
    }
    else if (combat->currentHitPoints < combat->maximumHitPoints) {
        combat->currentHitPoints = combat->maximumHitPoints;
    }

    if (from_pickup == true && !has_picked_up_health && hitPoints > 0)
        zEntEvent(this, eEventFirstHealthPickup);
}

void zCommonPlayer::ResetHealth()
{
    zCombat* combat = GetCombat();
    combat->currentHitPoints = combat->maximumHitPoints;
}

bool zCommonPlayer::IsFloorColliding() const
{
    return zPlayer::IsFloorColliding() || actionManager.GetCurrentActionID() == ezCommonPlayerActions_Tightrope;
}

const xVec3* zCommonPlayer::GetFloorPosition() const
{
    if (actionManager.GetCurrentActionID() == ezCommonPlayerActions_Tightrope)
        return &frame->mat.pos;

    return zPlayer::GetFloorPosition();
}

F32 zCommonPlayer::PredictY(F32 time) const
{
    if (IsJumping())
        return ((zPlayerJump*)actionManager.GetAction(ezCommonPlayerActions_Jump))->PredictY(time);

    return zPlayer::PredictY(time);
}

bool zCommonPlayer::IsJumping() const
{
    return actionManager.GetCurrentActionID() == ezCommonPlayerActions_Jump;
}

bool zCommonPlayer::NeedsHealth() const
{
    const zCombat* combat = GetCombat();
    return combat->currentHitPoints < combat->maximumHitPoints;
}

void zCommonPlayer::ParseIni()
{
    zPlayer::ParseIni();

    GetParameter("SurfAccelWalk", &surfAccelWalk, 4.0f);
    GetParameter("SurfAccelRun", &surfAccelRun, 8.0f);
    GetParameter("SurfDecelIdle", &surfDecelIdle, 2.0f);
    GetParameter("SurfDecelSkid", &surfDecelSkid, 8.0f);

    GetParameter("NormalTurnFactor", &normalTurnFactor, 6.0f);
    GetParameter("StoppedTurnSpeedUp", &stoppedTurnSpeedUp, 1.0f);
    GetParameter("AttackTurnFactor", &attackTurnFactor, 2.0f);
    GetParameter("AirTurnFactor", &airTurnFactor, 5.0f);

    F32 DEFAULT_SPEED[6] = { 0.6f, 3.0f, 7.0f, 0.1f, 0.5f, 1.0f };
    GetParameterList("MoveSpeedNormal", moveSpeedNormal, ARRAY_LENGTH(DEFAULT_SPEED), DEFAULT_SPEED);
    GetParameterList("MoveSpeedJump", moveSpeedJump, ARRAY_LENGTH(DEFAULT_SPEED), DEFAULT_SPEED);

    F32 DEFAULT_ANIM[3] = { 3.0f, 0.5f, 2.5f };
    GetParameterList("AnimWalk", animWalk, ARRAY_LENGTH(DEFAULT_ANIM), DEFAULT_ANIM);
    GetParameterList("AnimRun", animRun, ARRAY_LENGTH(DEFAULT_ANIM), DEFAULT_ANIM);

    GetParameter("MoveAcceleration", &moveAcceleration, 10000.0f);
    GetParameter("MoveDeceleration", &moveDeceleration, 10000.0f);

    GetParameter("SkidStopDeceleration", &skidStopDeceleration, 10000.0f);
    GetParameter("SkidStopDecelTime", &skidStopDecelTime, 0.0f);
    GetParameter("SkidStopLerpTime", &skidStopLerpTime, 0.0f);

    GetParameter("MinimumRunTime", &minimumRunTime, -1.0f);

    GetParameter("UseMinimumWalkSpeed", &WALK_USE_MINSPEED, false);
}

bool zCommonPlayer::IsSneaking() const
{
    xAnimState* astate = model->Anim->Single->State;
    if ((astate->UserFlags & PLAYERANIM_IDLE) || (astate->UserFlags & PLAYERANIM_MOVE_MASK) == PLAYERANIM_MOVE_SNEAK || (astate->UserFlags & PLAYERANIM_MOVE_MASK) == PLAYERANIM_MOVE_WALK)
        return true;
    return false;
}

U32 zCommonPlayer::MoveInfo() const
{
    U32 animflags, infoflags = 0;
    const char* nam_ast;
    animflags = model->Anim->Single->State->UserFlags, nam_ast = model->Anim->Single->State->Name;

    if (!(animflags & PLAYERANIM_MOVE_MASK) || (animflags & PLAYERANIM_IDLE))
        infoflags |= k_MOVEINFO_IDLE;
    if ((animflags & PLAYERANIM_MOVE_MASK) == PLAYERANIM_MOVE_WALK || (animflags & PLAYERANIM_MOVE_MASK) == PLAYERANIM_MOVE_LAND_WALK)
        infoflags |= k_MOVEINFO_WALK;
    if ((animflags & PLAYERANIM_MOVE_MASK) == PLAYERANIM_MOVE_RUN || (animflags & PLAYERANIM_MOVE_MASK) == PLAYERANIM_MOVE_CARRY || (animflags & PLAYERANIM_MOVE_MASK) == PLAYERANIM_MOVE_LAND_RUN)
        infoflags |= k_MOVEINFO_RUN;

    if ((animflags & PLAYERANIM_MOVE_MASK) == PLAYERANIM_MOVE_SNEAK || (infoflags & k_MOVEINFO_WALK))
        infoflags |= k_MOVEINFO_SNEAK;

    return infoflags;
}

#if DEBUG || RELEASE
namespace {
void _AddMoveSpeedTweak(const char* base, const char* name, F32* values)
{
    char prefix[128], buffer[128];
    sprintf(prefix, "%s%s", base, name);

    sprintf(buffer, "%s|Walk Speed", prefix);
    xTWEAK(buffer, &values[1], 0.0f, 1000.0f, NULL, NULL, DTF_BUFFER);

    sprintf(buffer, "%s|Run Speed", prefix);
    xTWEAK(buffer, &values[2], 0.0f, 1000.0f, NULL, NULL, DTF_BUFFER);

    sprintf(buffer, "%s|Walk Start", prefix);
    xTWEAK(buffer, &values[3], 0.0f, 1.0f, NULL, NULL, DTF_BUFFER);

    sprintf(buffer, "%s|Run Start", prefix);
    xTWEAK(buffer, &values[4], 0.0f, 1.0f, NULL, NULL, DTF_BUFFER);
}

void _AddAnimTweak(const char* base, const char* name, F32* values)
{
    char prefix[128], buffer[128];
    sprintf(prefix, "%s|%s|", base, name);

    sprintf(buffer, "%s|Scale", prefix);
    xTWEAK(buffer, &values[0], 0.0f, 1000.0f, NULL, NULL, DTF_BUFFER);
    sprintf(buffer, "%s|Min", prefix);
    xTWEAK(buffer, &values[1], 0.0f, 1000.0f, NULL, NULL, DTF_BUFFER);
    sprintf(buffer, "%s|Max", prefix);
    xTWEAK(buffer, &values[2], 0.0f, 1000.0f, NULL, NULL, DTF_BUFFER);
}

S32 sTweakDamagePoints = 1;
xVec3 sTweakDamageKnockback = { 0.0f, 0.0f, -1.0f };

void DoDamageTweakCB(const tweak_info&)
{
    for (S32 i = 0; i < CURPLAYERS.size(); i++) {
        xVec3 knockback;
        xMat3x3RMulVec(&knockback, (xMat3x3*)CURPLAYERS[i]->model->Mat, &sTweakDamageKnockback);

        zCombatDamage(CURPLAYERS[i],
                      zCombatDamageInfo(NULL, sTweakDamagePoints, zHS_GENERAL, zHT_GENERAL, knockback, xVec3::m_Null, xVec3::m_Null));
    }
}

void DebugLightOnCB(const tweak_info& info)
{
    zCommonPlayer* player = (zCommonPlayer*)info.context;
    if (player->lightOn) {
        player->light = xLightCreateTemp_L(true, 2687);
        if (player->light) {
            xLightSetColor(player->light, 1.0f, 1.0f, 1.0f, 0.0f);
            xLightSetRadius(player->light, 5.0f);
            player->light->attachedTo = player;
            player->light->attachedOffset.assign(0.0f, 3.0f, 0.0f);
            xLightOn(player->light, true, 0.0f);
        } else {
            player->lightOn = false;
        }
    } else {
        xASSERT_L(2703, player->light);
        xLightDestroyTemp_L(player->light, 2704);
    }
}
} // namespace

void zCommonPlayer::ReloadUpgradesCB(const tweak_info& info)
{
    zCommonPlayer* player = (zCommonPlayer*)info.context;
    player->LoadUpgrades();
}

void zCommonPlayer::SetupTweaks()
{
    zPlayer::SetupTweaks();

    char prefix[128];
    sprintf(prefix, "Player|");

    constrainer.SetupTweaks("Player|");

    xAUTOTWEAK(prefix, "Carry|Sphere correction", &CARRY_SPHERE_CORRECTION, 0.01f, 1000.0f, NULL, NULL, 0, false);
    zFX::light_dust::add_tweaks(prefix, &grab_dust_config);

    xAUTOTWEAK(prefix, "Jaw|Camera Dist Far", &JAW_CAMERA_DIST_FAR, 0.0f, 1000.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "Jaw|Camera Dist Near", &JAW_CAMERA_DIST_NEAR, 0.0f, 1000.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "Jaw|Translation Far", &JAW_TRANSLATION_FAR, 0.0f, 1000.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "Jaw|Translation Near", &JAW_TRANSLATION_NEAR, 0.0f, 1000.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "Jaw|Rotation Max", &JAW_ROTATION_MAX, 0.0f, 1000.0f, NULL, NULL, 0, false);

    xAUTOTWEAK(prefix, "Collision|NPC percentage dpos", &NPC_PERCENTAGE_DPOS, 0.0f, 1.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "Collision|Boulder Force Max", &BOULDER_FORCE_MAX, 0.0f, 10000.0f, NULL, NULL, 0, false);

    z::smoke_trail::add_tweaks(prefix, &smoke_settings);

    xAUTOTWEAK(prefix, "smoke|smoke_emit_inc", &smoke_emit_increment, 0.0f, 1000.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "smoke|smoke_offset", &smoke_offset, 0.0f, 1000.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "smoke|max_smoke_emit_time", &max_smoke_emit_time, 0.0f, 1000.0f, NULL, NULL, 0, false);

    zFX::light_dust::add_tweaks(prefix, &dust_config);
    xAUTOTWEAK(prefix, "dust|dust_emit_time", &dust_emit_time, 0.0f, 1000.0f, NULL, NULL, 0, false);

    xAUTOTWEAK_BOOL(prefix, "Draw Ledge Tests", &drawLedgeTests, NULL, NULL, 0, false);
    xAUTOTWEAK_BOOL(prefix, "Draw Ledge Ground Rays", &drawLedgeGroundRays, NULL, NULL, 0, false);
    xAUTOTWEAK_BOOL(prefix, "Draw Ledge Landing", &drawLedgeLand, NULL, NULL, 0, false);

    xAUTOTWEAK(prefix, "Combat|Take Damage", &globals.settings.TakeDamage, 0.0f, 10.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "Combat|Take No Hit Points", &NO_HIT_POINT_DAMAGE, 0, 1, NULL, NULL, 0, false);

    xAUTOTWEAK(prefix, "ledge grab|\001Grab Offset Up", &LEDGE_GRAB_OFFSET_UP, -1000000000.0f, 1000000000.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "ledge grab|\001Grab Offset At", &LEDGE_GRAB_OFFSET_AT, -1000000000.0f, 1000000000.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "ledge grab|BOXHEIGHT", &LEDGE_BOXHEIGHT, 0.0f, 1000.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "ledge grab|BOXWIDTH", &LEDGE_BOXWIDTH, 0.0f, 1000.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "ledge grab|GRAB_HEIGHT", &LEDGE_GRAB_HEIGHT, 0.0f, 1000.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "ledge grab|GROUNDRAY_AT", &LEDGE_GROUNDRAY_AT, 0.0f, 1000.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "ledge grab|GROUNDRAY_LENGTH", &LEDGE_GROUNDRAY_LENGTH, 0.0f, 1000.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "ledge grab|HAND_BOX_AT", &LEDGE_HAND_BOX_AT, 0.0f, 1000.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "ledge grab|HAND_BOX_RIGHT", &LEDGE_HAND_BOX_RIGHT, 0.0f, 1000.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "ledge grab|HAND_BOX_UP", &LEDGE_HAND_BOX_UP, 0.0f, 1000.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "ledge grab|HAND_BOX_WIDTH", &LEDGE_HAND_BOX_WIDTH, 0.0f, 1000.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "ledge grab|MIN_COSANGLE", &LEDGE_MIN_COSANGLE, 0.0f, 1000.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "ledge grab|MOVE_SPEED", &LEDGE_MOVE_SPEED, 0.0f, 1000.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "ledge grab|TURN_SPEED", &LEDGE_TURN_SPEED, 0.0f, 1000.0f, NULL, NULL, 0, false);

    static tweak_callback angleCallback = tweak_callback::create_converter(angleRadToDeg, angleDegToRad);
    xAUTOTWEAK(prefix, "Turn Rates|THROW_TURN_SPEED", &THROW_TURN_SPEED, 0.0f, 1000.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "Turn Rates|LEAN_MIN_ANGLE", &LEAN_MIN_ANGLE, 0.0f, 360.0f, &angleCallback, NULL, 0, false);
    xAUTOTWEAK(prefix, "Turn Rates|LEAN_MAX_ANGLE", &LEAN_MAX_ANGLE, 0.0f, 360.0f, &angleCallback, NULL, 0, false);
    xAUTOTWEAK(prefix, "Turn Rates|LEAN_SMOOTH_CONSTANT", &LEAN_SMOOTH_CONSTANT, 0.0f, 1000.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "Turn Rates|LEAN_MOVE_MAXDEFLECT", &LEAN_MOVE_MAXDEFLECT, 0.0f, 1.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "Turn Rates|MIN_MOVEMENT_ANGLE", &MIN_MOVEMENT_ANGLE, 0.0f, 360.0f, &angleCallback, NULL, 0, false);
    xAUTOTWEAK(prefix, "Turn Rates|MIN_ANIMATE_MOVEMENT_ANGLE", &MIN_ANIMATE_MOVEMENT_ANGLE, 0.0f, 360.0f, &angleCallback, NULL, 0, false);

    xAUTOTWEAK(prefix, "Player|Turn Rates|LEAN_MIN_ANGLE", &LEAN_MIN_ANGLE, 0.0f, 360.0f, &angleCallback, NULL, 0, false);
    xAUTOTWEAK(prefix, "Player|Turn Rates|LEAN_MAX_ANGLE", &LEAN_MAX_ANGLE, 0.0f, 360.0f, &angleCallback, NULL, 0, false);
    xAUTOTWEAK(prefix, "Player|Turn Rates|LEAN_SMOOTH_CONSTANT", &LEAN_SMOOTH_CONSTANT, 0.0f, 1000.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "Player|Turn Rates|LEAN_SMOOTH_MINRATE", &LEAN_SMOOTH_MINRATE, 0.0f, 1000.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "Player|Turn Rates|LEAN_MOVE_MAXDEFLECT", &LEAN_MOVE_MAXDEFLECT, 0.0f, 1.0f, NULL, NULL, 0, false);

    xAUTOTWEAK(prefix, "Damage Response|Energy|Impulse power", &damageResponseEnergy.impulse_power, 0.0f, 45.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "Damage Response|Energy|Impulse direction", &damageResponseEnergy.impulse_dir, 0, 0, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "Damage Response|Melee|Impulse power", &damageResponseMelee.impulse_power, 0.0f, 45.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "Damage Response|Melee|Impulse direction", &damageResponseMelee.impulse_dir, 0, 0, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "Damage Response|Fire|Impulse power", &damageResponseFire.impulse_power, 0.0f, 45.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "Damage Response|Fire|Impulse direction", &damageResponseFire.impulse_dir, 0, 0, NULL, NULL, 0, false);

    xAUTOTWEAK(prefix, "Move Speeds|MAX_TURN_INPLACE_TIME", &MAX_TURN_INPLACE_TIME, 0.0f, 10000.0f, NULL, NULL, 0, false);

    xAUTOTWEAK(prefix, "AutoMove|maxParam", &sAutoMoveMaxParam, 1.0f, 1000.0f, NULL, NULL, 0, false);

    static const tweak_callback doDamageTweakCB = { DoDamageTweakCB };
    xAUTOTWEAK_MESSAGE(prefix, "Go!", "Damage|Do Damage", &doDamageTweakCB, NULL, 0, false);
    xAUTOTWEAK(prefix, "Damage|Damage Points", &sTweakDamagePoints, 0, 100, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "Damage|Knockback", &sTweakDamageKnockback, 0, 0, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "Damage|Respawn invincibility time", &RESPAWN_INVINCIBILITY_TIME, 0.0f, 1000.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "Damage|Low Health Threshold", &LOW_HEALTH_THRESHOLD, 1, 100, NULL, NULL, 0, false);

    xAUTOTWEAK(prefix, "Combat|DEFAULT_BLEND_TIME", &DEFAULT_BLEND_TIME, 0.0f, 100.0f, NULL, NULL, 0, false);

    xAUTOTWEAK(prefix, "Aim|Num Rows", &sAimNumRows, 0, 100, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "Aim|Num Cols", &sAimHalfNumCols, 0, 100, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "Aim|At Dist", &sAimAtDist, 0.0f, 100.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "Aim|Right Dist", &sAimRightDist, 0.0f, 100.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "Aim|Min Dot", &sAimMinDot, -1.0f, 1.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "Aim|Extra Vel", &sAimExtraVel, 0.0f, 1000000000.0f, NULL, NULL, 0, false);

    xAUTOTWEAK(prefix, "Combat|DEFAULT_BLEND_TIME", &DEFAULT_BLEND_TIME, 0.0f, 100.0f, NULL, NULL, 0, false);

    xAUTOTWEAK(prefix, "Hit|NPC Knockback Speed Multiplier", &SPEED_INCREASE_MULTIPLIER, 0.0f, 100.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "Hit|NPC Knockback Y Speed", &Y_SPEED_NPC_KNOCK_BACK, 0.0f, 100.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "Hit|Air|Horizontal", &KNOCKBACK_HORIZ, 0.0f, 1000000000.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "Hit|Air|Vertical", &KNOCKBACK_VERT, 0.0f, 1000000000.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "Hit|Max Juggle Count", &MAX_JUGGLE_COUNT, 0, 10, NULL, NULL, 0, false);

    xAUTOTWEAK_VAR(prefix, CENTER_OF_MASS_HEIGHT, -1000000000.0f, 1000000000.0f, NULL, NULL, 0, false);

    xAUTOTWEAK_BOOL(prefix, "Draw Player Bounds", &drawPlayerBounds, NULL, NULL, 0, false);
    xAUTOTWEAK_BOOL(prefix, "Draw Attack Aim", &DRAW_ATTACK_AIM, NULL, NULL, 0, false);
    xAUTOTWEAK_BOOL(prefix, "Draw Climax Pos", &DRAW_CLIMAX_POS, NULL, NULL, 0, false);
    xAUTOTWEAK_BOOL(prefix, "Draw Anim Physics", &DRAW_ANIM_PHYSICS, NULL, NULL, 0, false);

    xAUTOTWEAK(prefix, "Fade|Fade in time", &FADE_IN_TIME, 0.0f, 100000.0f, NULL, NULL, 0, false);

    xAUTOTWEAK(prefix, "Bounce|Damage bounce speed xz", &DAMAGE_BOUNCE_SPEED_XZ, 0.0f, 100000.0f, NULL, NULL, 0, false);

    CARRY_RUN_MOVE_PARAMS.AddTweaks("Carry Run");

    xAUTOTWEAK(prefix, "Run|Min Walk Magnitude", &MIN_WALK_ANALOGMAG, 0.0f, 1.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "Run|Use Minimum Magnitude", &WALK_USE_MINSPEED, 0, 1, NULL, NULL, 0, false);

    xAUTOTWEAK(prefix, "Glide|Damp Factor", &GLIDE_DAMP_FACTOR, 0, 1, NULL, NULL, 0, false);

    sprintf(prefix, "Player|%s|", xSceneID2Name(xglobals->sceneCur, id));

    oneLinerData.AddTweaks(prefix);

    _AddMoveSpeedTweak(prefix, "Move Speeds|Normal", moveSpeedNormal);
    _AddMoveSpeedTweak(prefix, "Move Speeds|Normal Jump", moveSpeedJump);

    xAUTOTWEAK(prefix, "Move Speeds|Normal|MinimumRunTime", &minimumRunTime, -1.0f, 1000.0f, NULL, NULL, 0, false);

    _AddAnimTweak(prefix, "Animation Speeds|Walk", animWalk);
    _AddAnimTweak(prefix, "Animation Speeds|Run", animRun);

    xAUTOTWEAK(prefix, "Turn Rates|NormalTurnFactor", &normalTurnFactor, 0.0f, 1000.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "Turn Rates|StoppedTurnSpeedUp", &stoppedTurnSpeedUp, 0.0f, 1000.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "Turn Rates|AttackTurnFactor", &attackTurnFactor, 0.0f, 1000.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "Turn Rates|AirTurnFactor", &airTurnFactor, 0.0f, 1000.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "Turn Rates|FastRunTurnFactor", &FAST_RUN_TURN_FACTOR, 0.0f, 1000.0f, NULL, NULL, 0, false);

    xAUTOTWEAK(prefix, "Slippery|Walk Acceleration", &surfAccelWalk, 0.0f, 10000.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "Slippery|Run Acceleration", &surfAccelRun, 0.0f, 10000.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "Slippery|Idle Deceleration", &surfDecelIdle, 0.0f, 10000.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "Slippery|Skid Deceleration", &surfDecelSkid, 0.0f, 10000.0f, NULL, NULL, 0, false);

    xAUTOTWEAK(prefix, "Move Speeds|Move Acceleration", &moveAcceleration, 0.0f, 10000.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "Move Speeds|Move Deceleration", &moveDeceleration, 0.0f, 10000.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "Move Speeds|Skid stop decel", &skidStopDeceleration, 0.0f, 10000.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "Move Speeds|Skid stop time", &skidStopDecelTime, 0.0f, 10000.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "Move Speeds|Skid stop lerp time", &skidStopLerpTime, 0.0f, 10000.0f, NULL, NULL, 0, false);

    static const tweak_callback debugLightOn = { DebugLightOnCB };
    xAUTOTWEAK_BOOL(prefix, "DebugLight", &lightOn, &debugLightOn, this, 0, false);

    sprintf(prefix, "Player|%s|Combat", xSceneID2Name(xglobals->sceneCur, id));
    GetCombat()->SetupTweaks(prefix, this, GetBoneNames(), model->BoneCount);

    sprintf(prefix, "Player|%s|Upgrades|", xSceneID2Name(xglobals->sceneCur, id));
    static const tweak_callback reloadUpgrades = { ReloadUpgradesCB };
    xAUTOTWEAK(prefix, "Punches", &powerUpTbl[0], (zCommonPlayerUpgradeLevel)0, (zCommonPlayerUpgradeLevel)2, &reloadUpgrades, this, 0, false);
    xAUTOTWEAK(prefix, "Slam/Ice Glide", &powerUpTbl[1], (zCommonPlayerUpgradeLevel)0, (zCommonPlayerUpgradeLevel)2, &reloadUpgrades, this, 0, false);
    xAUTOTWEAK(prefix, "Throw/Freeze Ray", &powerUpTbl[2], (zCommonPlayerUpgradeLevel)0, (zCommonPlayerUpgradeLevel)2, &reloadUpgrades, this, 0, false);

    xAUTOTWEAK(prefix, "Health", &powerUpTbl[3], (zCommonPlayerUpgradeLevel)0, (zCommonPlayerUpgradeLevel)2, &reloadUpgrades, this, 0, false);
    xAUTOTWEAK(prefix, "Nuke Capacity", &powerUpTbl[4], (zCommonPlayerUpgradeLevel)0, (zCommonPlayerUpgradeLevel)2, &reloadUpgrades, this, 0, false);

    sprintf(prefix, "Player|%s|Inventory|", xSceneID2Name(xglobals->sceneCur, id));
    xAUTOTWEAK(prefix, "Experience Points", &expPoints, 0, 10000, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "Nukes", &nukes, 0, 100, NULL, NULL, 0, false);
}
#endif

void zCommonPlayer::Update_Motion(F32 dt)
{
    xEntMove(this, sc, dt);

    xEntBoulder_ApplyForces(this, collis);
}

void zCommonPlayer::BoundUpdateBottomSphere(F32 radius)
{
    xVec3Copy(&bound.sph.center, &frame->mat.pos);

    bound.sph.r = radius;

    bound.sph.center.AddScale(*(xVec3*)&model->Mat->up, bound.sph.r);
}

xVec3 zCommonPlayer::GetBoundOffset()
{
    xVec3 offset;
    xVec3Sub(offset, frame->mat.pos, get_bone_world_position(0));
    return offset;
}

void zCommonPlayer::BoundUpdateMidSphere(U32 chestBone, F32 radius)
{
    if (Get_UseMidSphere()) {
        xSphere* midSphere = &extraSpheres[numExtraSpheres];

        numExtraSpheres++;

        midSphere->center = get_bone_world_position(chestBone);
        midSphere->center += GetBoundOffset();
        midSphere->r = radius;

        if (midSphere->center.y - midSphere->r < bound.sph.center.y - bound.sph.r)
            midSphere->center.y = midSphere->r + (bound.sph.center.y - bound.sph.r);
    }
}

void zCommonPlayer::BoundUpdate(xVec3*)
{
    xBoundUpdate(&bound);
    QuickCullMergeExtraSpheres();
}

void zCommonPlayer::Update_CommonTimers(F32)
{
}

void zCommonPlayer::EGenUpdate(F32)
{
    zScene* sc = globals.sceneCur;
    for (S32 i = 0; i < sc->baseCount[eBaseTypeEGenerator]; i++) {
        zEGenerator* eg = &((zEGenerator*)sc->baseList[eBaseTypeEGenerator])[i];
        if (eg->flags & 0x1) {
            xIsect isx;
            xLine3VecDist2(&eg->src_pos, &eg->dst_pos, &bound.sph.center, &isx);
            F32 ra = bound.sph.r;
            if (isx.dist < xsqr(ra) + 2.0f * ra * 0.1f + xsqr(0.1f))
                Damage(zCombatDamageInfo(eg, 1, zHS_EXPLOSION, zHT_GENERAL, xVec3::m_Null, xVec3::m_Null, xVec3::m_Null));
        }
    }
}

void zCommonPlayer::BeginUpdate(F32 dt)
{
    contextManager.BeginUpdate(this, dt);
    zPlayer::BeginUpdate(dt);
}

void zCommonPlayer::DefaultBeginUpdate(F32 dt)
{
    Update_FlyCheatMode(dt);
    zPlayer::DefaultBeginUpdate(dt);

    xEntDriveUpdate(GetDrive(), sc, dt);

    BoundUpdate((xVec3*)&model->Mat->pos);

    Update_Motion(dt);

    xVec3Sub(&update_motion, &frame->mat.pos, &frame->oldmat.pos);
    UpdatePlayerDrive(dt);

    xASSERT_FMT_L(3019, collis->idx <= k_XENT_MAX_COLL, "The collision index is off, which could potentially cause a bad array access. Please fix this immediately!");
}

void zCommonPlayer::Update_Camera(F32)
{
}

xVec3 zCommonPlayer::get_target()
{
    if (numExtraSpheres > 0) {
        xVec3 target = extraSpheres[0].center;
        return target;
    }

    return *xEntGetCenter(this);
}

void zCommonPlayer::ApplyAnimPhysics(F32)
{
    if (model->Anim->Single->State->Data->FileFlags & AnimFile_PhysicsKillVelY)
        frame->vel.y = 0.0f;

    if (model->Anim->Single->SingleFlags & AnimSingle_PhysDisp) {
        F32 yawDisp = model->Anim->Single->YawDisp;
        if (yawDisp != 0.0f) {
            frame->drot.angle = yawDisp;
            frame->mode |= k_XENT_SET_DROT;
        }

        xVec3 disp;
        xMat3x3RMulVec(&disp, &frame->mat, &model->Anim->Single->PhysDisp);
        xVec3AddTo(frame->setDpos(), disp);

        xVec3Init(&model->Anim->Single->PhysDisp, 0.0f, 0.0f, 0.0f);
        model->Anim->Single->YawDisp = 0.0f;
        model->Anim->Single->SingleFlags &= ~AnimSingle_PhysDisp;

        if (DRAW_ANIM_PHYSICS) {
            xAnimSingle* single = model->Anim->Single;
            xAnimState* state = single->State;
            F32 time = 0.0f;
            xVec3 initPos, currPos, lastPos;
            F32 yaw;
            xMat3x3 rot;

            if (state->Data->PhysicsData) {
                xAnimPhysicsEval(state->Data->PhysicsData, single->Time, &initPos, &yaw);

                if (yaw != 0.0f) {
                    xMat3x3RotY(&rot, -yaw);
                    xMat3x3Mul(&rot, &rot, &frame->mat);
                } else {
                    xMat3x3Copy(&rot, &frame->mat);
                }

                xMat3x3RMulVec(&initPos, &rot, &initPos);
                xVec3Inv(&initPos, &initPos);
                xVec3AddTo(initPos, frame->mat.pos);
                xVec3AddTo(initPos, frame->getDpos());
                lastPos = initPos;

                xDrawSetColor(g_RED);
                while (time < state->Data->Duration) {
                    time += 0.008f;
                    xAnimPhysicsEval(state->Data->PhysicsData, time, &currPos, &yaw);
                    xMat3x3RMulVec(&currPos, &rot, &currPos);
                    xVec3AddTo(&currPos, &initPos);
                    xDrawLine(&lastPos, &currPos);
                    xVec3Copy(&lastPos, &currPos);
                }

                xVec3* table = state->Data->PhysicsData->tranTable;
                S32 count = state->Data->PhysicsData->tranCount;
                xVec3* finalPos = &table[count - 1];
                xprintf("AnimPhysics -> (%4.2f, %4.2f, %4.2f)\n", finalPos->x, finalPos->y, finalPos->z);
            }
        }
    }
}

void zCommonPlayer::InitCombat(zCombatAttack* attackTableStates, U16 attackTableStateCount)
{
    if (attackTableStates)
        zAnimCacheCreateData(attackTableStates, attackTableStateCount, model->Anim);

    user_data = xMEMALLOC_L(sizeof(zCombat), 0, eMemMgrTag_Player, 0, 3225);
    zCombat* combat = GetCombat();

    combat->Setup(GetHierarchyBoundInitData(), 0);
    combat->Init(GetHierarchyBoundInitData(), GetHierarchyMasterRadius(), attackTableStates,
                 attackTableStateCount, HIT_POINT_LEVEL[powerUpTbl[3]], 1.0f, "Player", GetBoneNames(), -1);

    combat->envCollisionCB = envCollisionCB;
}

#if DEBUG || RELEASE
void zCommonPlayer::DrawBounds() const
{
    if (Get_collisionOn())
        xDrawSetColor(0, 0, 255);
    else
        xDrawSetColor(0, 255, 0);

    if (Get_useBaseSphere())
        xDrawSphere(&bound.sph);

    xDrawSetColor(g_MAGENTA);
    for (S32 i = 0; i < numExtraSpheres; i++)
        xDrawSphere(&extraSpheres[i]);
}
#endif

void zCommonPlayer::Update_Velocity(F32 dt)
{
    xVec3* v = &frame->vel;
    if (cheatMode == 1) {
        xVec3Init(v, 0.0f, 0.0f, 0.0f);
        return;
    }

    bool knocked = currentHitType == eHitType_FrontAir || currentHitType == eHitType_BackAir;

    if (!(slideTimer > 0.0f || surfSlickRatio || slipFadeTimer > 0.0f)) {
        if (!knocked && Get_floor_collision()) {
            v->x = 0.0f;
            v->y = 0.0f;
            v->z = 0.0f;
        }
        return;
    }

    if (slide == 0 && slideTimer > 0.0f) {
        F32 mft = MAX(SLIDE_AIR_FADE_TIME, SLIDE_GROUND_FADE_TIME);
        F32 rft = mft - slideTimer;

        xASSERT_L(3331, rft > 0);

        if (!IsJumping()) {
            v->y = 0.0f;

            if (rft < SLIDE_GROUND_FADE_TIME) {
                F32 gft = SLIDE_GROUND_FADE_TIME - rft;
                F32 s = gft / (gft + dt);
                v->x *= s;
                v->z *= s;
            } else {
                v->x = 0.0f;
                v->z = 0.0f;
                return;
            }
        } else {
            if (rft < SLIDE_AIR_FADE_TIME) {
                F32 aft = SLIDE_AIR_FADE_TIME - rft;
                F32 s = aft / (aft + dt);
                v->x *= s;
                v->z *= s;
            } else {
                v->x = 0.0f;
                v->z = 0.0f;
                return;
            }
        }
    }
    F32 velen2 = xVec3Length2(v);
    if (xabs(velen2) < 0.0001f) {
        v->x = 0.0f;
        v->y = 0.0f;
        v->z = 0.0f;
        return;
    }
    xCollis* colls = collis->colls;
    xCollis* coll = colls;
    S32 i = 0;

    if (surfSlickRatio) {
        if (colls->optr) {
            F32 dh = frame->mat.pos.y - frame->oldmat.pos.y;
            if (dh > 0.0f) {
                v->x *= 0.97f;
                v->z *= 0.97f;
            }
        } else {
            v->y = 0.0f;
        }

        coll = &colls[2];
        i = 2;
    }
    else if (!(slideTimer > 0.0f)) {
        F32 sft = slipFadeTimer;
        if (sft > 0.0f) {
            F32 s = sft / (sft + dt);
            v->x *= s;
            v->z *= s;
        } else {
            v->x = 0.0f;
            v->z = 0.0f;
            return;
        }
    }

    for (; i < 6; i++, coll++) {
        if ((coll->flags & k_HIT_IT) && coll->dist < bound.sph.r) {
            if (coll->optr && ((xBase*)coll->optr)->baseType == eBaseTypeVillain)
                continue;

            F32 h_dot_v = xVec3Dot(v, &coll->hdng);
            if (h_dot_v < 0.0f)
                continue;

            F32 v_dot_n = xVec3Dot(v, &coll->norm);
            if (v_dot_n > 0.0f) {
                DBprintf(DBML_VDBG, "zPlayer::VelUpdate: unexpected inverted normal ... bailing.\n");
                continue;
            }

            if (-v_dot_n >= MAX_VEL_DOT_NORM * velen2) {
                v->x = 0.0f;
                v->y = 0.0f;
                v->z = 0.0f;
                return;
            }

            F32 s = 0.5f * -v_dot_n;
            xVALIDATE_L(3488, s >= 0);
            xVALIDATE_L(3489, s <= velen2);

            xVec3 boost;
            xVec3SMul(&boost, &coll->norm, s);

            xVec3AddTo(v, &boost);
            velen2 = xVec3Length2(v);
        }
    }
}

bool zCommonPlayer::StayOnGround()
{
    return (!IsJumping() && !(model->Anim->Single->State->Data->FileFlags & AnimFile_PhysicsKillVelY)) &&
           (currentHitType != eHitType_FrontAir && currentHitType != eHitType_BackAir);
}

void zCommonPlayer::RegisterCollision(const SphereCollisionResults& sceneCollide)
{
    xSurface* surface = zSurfaceGetSurface(sceneCollide.oid, sceneCollide.optr, sceneCollide.mptr);
    if (SurfDamageCheckSurface(this, surface, surfaceDamage, surfaceSource)) {
        surfaceKnockback = sceneCollide.normal;
    }
    else if (sceneCollide.optr && ((xBase*)sceneCollide.optr)->baseType == eBaseTypeRubbleChunk) {
        if (((zRubble*)sceneCollide.optr)->HitPlayer())
            Damage(zCombatDamageInfo(this, 1, zHS_GENERAL, zHT_GENERAL, xVec3::m_Null, sceneCollide.contact, xVec3::m_Null, k_ZCOMBATDAMAGEINFO_USE_HIT_LOCATION));
    }
}

void zCommonPlayer::Update_FlyCheatMode(F32)
{
    if (!pad)
        return;

    if (!globals.bAllowMasterCheats)
        return;

    if ((globals.enableFriendlyFly && pad->Pressed(k_XPAD_L2)) ||
        (!globals.enableFriendlyFly && pad->On(k_XPAD_L1) && pad->On(k_XPAD_R1) && pad->Pressed(k_XPAD_DOWN))) {
        if (cheatMode) {
            collis->chk = k_XENT_COLLTYPE_STAT | k_XENT_COLLTYPE_DYN | k_XENT_COLLTYPE_NPC | k_XENT_COLLTYPE_ENV;
            cheatMode = 0;
        } else {
            hitTimer = 0.0f;
            hitJuggleCount = 0;
            currentHitType = eHitType_None;

            xVec3Copy(&frame->vel, &g_O3);

            collis->chk = k_XENT_COLLTYPE_NONE;
            cheatMode = 1;

            if (currAction) {
                zEntEvent(currAction, eEventStop);
                currAction = NULL;
            }
        }
    }
}

F32 zCommonPlayer::GetAngleCameraSpace(F32 angle)
{
    xMat4x3* m = &playerAbsMat;
    F32 camAngle = xatan2(m->right.z, m->right.x);
    angle -= camAngle;
    return xClampAngle0_2PI(angle);
}

void zCommonPlayer::AbsControl(F32 x, F32 z, F32 dt)
{
    if (Get_ForceDeltaPos()) {
        Clear_ForceDeltaPos();
        return;
    }

    F32 autodist2d = 0.0f, scalemag = 0.0f, dir_dp = 0.0f;
    facingAngleValid = false;

    maxVelmag = 0.0f;

    surfMaxSpeed = 0.0f;

    U32 animUserFlag = model->Anim->Single->State ? model->Anim->Single->State->UserFlags : 0;

    U32 blendUserFlag = (model->Anim->Single->Blend && model->Anim->Single->Blend->State) ?
                            (model->Anim->Single->Blend->State->UserFlags | 0x80000000) : 0;

    F32 turnfactor = normalTurnFactor;

    if ((x < -0.15f || x > 0.15f) && allowTurnToFaceAbort)
        shouldTurnToFace = false;

    bool allowFastTurn = false;
    if ((animUserFlag & PLAYERANIM_MOVE_MASK) == PLAYERANIM_MOVE_AIR_ATTACK) {
        turnfactor = attackTurnFactor;
    }
    else if ((animUserFlag & PLAYERANIM_MOVE_MASK) == PLAYERANIM_MOVE_AIR) {
        turnfactor = airTurnFactor;
    }
    else if ((animUserFlag & PLAYERANIM_MOVE_MASK) == PLAYERANIM_MOVE_RUN_FAST) {
        turnfactor = FAST_RUN_TURN_FACTOR;
    }
    else if ((animUserFlag & PLAYERANIM_MOVE_MASK) == PLAYERANIM_MOVE_ATTACK) {
        turnfactor = 8.0f;
    } else {
        allowFastTurn = true;
    }

    xVec3Init(frame->setDpos(), 0.0f, 0.0f, 0.0f);

    F32 angle, mag, absmag;
    bool move = false;

    if (IsControlOn())
        autoMoveMode = eAutoMoveOff;
    if (autoMoveMode != eAutoMoveOff && currAction && walkToActionTimer > 0.0f) {
        walkToActionTimer -= dt;
        if (walkToActionTimer <= 0.0f) {
            zEntEvent(currAction, eEventStop);
            currAction = NULL;
            walkToActionTimer = -1.0f;
        }
    }
    if (autoMoveMode != eAutoMoveOff) {
        move = AutoDampenControls(&angle, &mag, dt);
    } else {
        angle = xatan2(x, z);
        mag = MAX(xabs(x), xabs(z));
        move = mag > 0.0f;
    }

    if (mag && WALK_USE_MINSPEED)
        mag = MAX(mag, MIN_WALK_ANALOGMAG);

    stickMagnitude = mag;
    stickAngle = angle;
    absmag = mag;
    mag = ProcessMovementSupression(mag);
    xMat4x3Copy(&playerAbsMat, &zCamGetMatrix());

    if (autoMoveMode == eAutoMoveOff)
        angle = GetAngleCameraSpace(angle);

    if ((animUserFlag & PLAYERANIM_MOVE_MASK) == PLAYERANIM_MOVE_SKID && model->Anim->Single->Time < skidStopDecelTime + skidStopLerpTime)
        lastAngle = angle = xatan2(frame->mat.at.x, frame->mat.at.z);

    Clear_stopping();
    if (!cheatMode && autoMoveMode != eAutoMoveInterp) {
        if (lastMag != mag) {
            if (lastMag > mag) {
                F32 maxDecel, decellerp;

                if (mag <= 0.001f) {
                    Set_stopping();
                } else {
                    Clear_stopping();
                }

                if ((animUserFlag & PLAYERANIM_MOVE_MASK) == PLAYERANIM_MOVE_SKID) {
                    F32 animTime = model->Anim->Single->Time;
                    if (animTime < skidStopDecelTime) {
                        decellerp = 0.0f;
                    }
                    else if (animTime < skidStopDecelTime + skidStopLerpTime && skidStopLerpTime > 0.000001f) {
                        decellerp = (animTime - skidStopDecelTime) / skidStopLerpTime;
                    } else {
                        decellerp = 1.0f;
                    }
                    maxDecel = dt * ((1.0f - decellerp) * skidStopDeceleration + decellerp * moveDeceleration);
                } else {
                    maxDecel = moveDeceleration * dt;
                }
                F32 diff = lastMag - mag;
                if (diff > maxDecel && !IsNearLedge()) {
                    mag = lastMag - maxDecel;
                    move = true;
                }

                if (Get_stopping())
                    angle = lastAngle;
            } else {
                F32 MAX_ACCEL = moveAcceleration * dt;
                F32 diff = mag - lastMag;
                if (diff > MAX_ACCEL)
                    mag = lastMag + MAX_ACCEL;
            }
        }
    }

    lastMag = mag;
    lastAngle = angle;

    F32 diffAngle = 0.0f;
    S32 lastSpeed = speed;
    bool largeTurn = false;
    dir_dp = 0.0f;
    speed = k_ZPLAYER_SPEED_IDLE;
    Clear_turning();

    if (absmag < 0.2f) {
        stickFlickMinTimer = 0.0f;
        stickFlickMaxTimer += dt;
    }
    else if (absmag > 0.8f) {
        if (0.0f != stickFlickMaxTimer) {
            stickFlickAngle = angle;
            stickFlickUnit[0] = isin(stickFlickAngle);
            stickFlickUnit[1] = icos(stickFlickAngle);
        }
        stickFlickMinTimer += dt;
        stickFlickMaxTimer = 0.0f;
    } else {
        stickFlickMinTimer += dt;
        stickFlickMaxTimer += dt;
    }

    maxVelmag = moveSpeedNormal[1];
    scalemag = mag * moveSpeedNormal[1] / moveSpeedNormal[4];

    zCombat* combat = GetCombat();
    const zCombatAttack* attack = combat->runningAttack;
    bool disableTurning = (animUserFlag & (PLAYERANIM_LEDGE | PLAYERANIM_NO_TURN)) != 0;

    if ((model->Anim->Single->State->UserFlags & PLAYERANIM_THROW) && useThrowTarget) {
        xVec3 toTarget;
        xVec3Sub(&toTarget, &throwTarget, (xVec3*)&model->Mat->pos);
        F32 yaw = xatan2(model->Mat->at.x, model->Mat->at.z);
        F32 targYaw = xatan2(toTarget.x, toTarget.z);
        yaw = targYaw - yaw;
        if (yaw < -M_PI)
            yaw += 2.0f * M_PI;
        else if (yaw > M_PI)
            yaw -= 2.0f * M_PI;
        if (yaw > 0.0f) {
            frame->drot.angle = THROW_TURN_SPEED * dt;
            if (frame->drot.angle > yaw)
                frame->drot.angle = yaw;
        } else {
            frame->drot.angle = -THROW_TURN_SPEED * dt;
            if (frame->drot.angle < yaw)
                frame->drot.angle = yaw;
        }
        frame->mode |= k_XENT_SET_DROT;
    }

    if (currentHitType == eHitType_BackGround || currentHitType == eHitType_FrontGround ||
        currentHitType == eHitType_BackAir || currentHitType == eHitType_FrontAir) {
        F32 yaw = xatan2(frame->mat.at.x, frame->mat.at.z);
        F32 targYaw;
        if (currentHitType & 0x1) {
            targYaw = xatan2(-damageVec.x, -damageVec.z);
        } else {
            targYaw = xatan2(damageVec.x, damageVec.z);
        }
        yaw = targYaw - yaw;
        if (yaw < -M_PI)
            yaw += 2.0f * M_PI;
        else if (yaw > M_PI)
            yaw -= 2.0f * M_PI;
        frame->drot.angle = yaw;
        frame->mode |= k_XENT_SET_DROT;
    }

    if (move) {
        if (autoMoveMode == eAutoMoveInterp) {
            bool doneMoving = true;
            diffAngle = xClampAnglePI_PI(angle - frame->rot.angle);
            frame->mode |= k_XENT_SET_DROT;
            if (diffAngle > 0.0f) {
                frame->drot.angle = turnfactor * dt;
                if (frame->drot.angle > diffAngle) {
                    frame->drot.angle = diffAngle;
                } else {
                    doneMoving = false;
                }
            } else {
                frame->drot.angle = -turnfactor * dt;
                if (frame->drot.angle < diffAngle) {
                    frame->drot.angle = diffAngle;
                } else {
                    doneMoving = false;
                }
            }

            xVec3 diffPos;
            xVec3Sub(&diffPos, &autoMovePointer->loc, &frame->mat.pos);
            diffPos.y = 0.0f;
            F32 dist = xVec3Length(&diffPos);
            frame->mode |= k_XENT_SET_DPOS;
            if (dist < 5.0f * dt) {
                frame->setDpos() = diffPos;
            } else {
                doneMoving = false;
                xVec3SMulBy(&diffPos, 5.0f * dt / dist);
                frame->setDpos() = diffPos;
            }

            if (doneMoving)
                HandleArrive(autoMoveSender);

            return;
        }
        if (!disableTurning) {
            diffAngle = xClampAnglePI_PI(angle - frame->rot.angle);

            if (diffAngle < -MIN_MOVEMENT_ANGLE || diffAngle > MIN_MOVEMENT_ANGLE) {
                turnInPlaceTimer += dt;
                if (turnInPlaceTimer < MAX_TURN_INPLACE_TIME)
                    largeTurn = true;
            }
            if (diffAngle <= -MIN_ANIMATE_MOVEMENT_ANGLE || diffAngle >= MIN_ANIMATE_MOVEMENT_ANGLE)
                Set_turning();

            dir_dp = icos(diffAngle);

            frame->drot.angle = absmag * (dt * (diffAngle * turnfactor));

            if (lastSpeed == k_ZPLAYER_SPEED_IDLE && largeTurn && allowFastTurn)
                frame->drot.angle *= stoppedTurnSpeedUp;
            frame->mode |= k_XENT_SET_DROT;

            if (Get_turning())
                extraIdleTimer = 0.0f;
        }

        const MoveParamSingleSpeed* singleSpeedParams = NULL;
        F32* moveSpeed = moveSpeedNormal;
        U32 AnimFlags = model->Anim->Single->State->UserFlags;
        switch (AnimFlags & PLAYERANIM_MOVE_MASK) {
        case PLAYERANIM_MOVE_ATTACK:
            break;
        case PLAYERANIM_MOVE_AIR:
        case PLAYERANIM_MOVE_AIR_ATTACK:
            moveSpeed = moveSpeedJump;
            break;
        case PLAYERANIM_MOVE_CARRY:
        {
            zRemyPlayerCarry* carry = (zRemyPlayerCarry*)actionManager.GetAction(ezRemyPlayerActions_Carry);
            xASSERT_FMT_L(4015, carry && actionManager.GetCurrentActionID() == ezRemyPlayerActions_Carry, "In order to use this flag the player should have the carry action and should be carrying something");
            if (carry->GetAnimCode() == HASH_Large)
                singleSpeedParams = &CARRY_RUN_MOVE_PARAMS;
            break;
        }
        }

        if (singleSpeedParams) {
            if (mag > singleSpeedParams->stickMagMin && (!largeTurn || lastSpeed != k_ZPLAYER_SPEED_IDLE)) {
                maxVelmag = singleSpeedParams->moveSpeedMax;
                scalemag = mag * singleSpeedParams->moveSpeedMax / singleSpeedParams->stickMagMax;
                speed = k_ZPLAYER_SPEED_WALK;
            }
        } else if (mag > moveSpeed[3] && (!largeTurn || lastSpeed != k_ZPLAYER_SPEED_IDLE)) {
            F32 desiredWalkLerp;

            if (mag <= moveSpeed[4]) {
                extraIdleTimer = 0.0f;
                speed = k_ZPLAYER_SPEED_WALK;
                xASSERT_L(4054, moveSpeed[4]);
                xASSERT_L(4055, (moveSpeed[ 4 ] - moveSpeed[3]));

                maxVelmag = moveSpeed[1];
                scalemag = mag * moveSpeed[1] / moveSpeed[4];
                desiredWalkLerp = 0.5f * (mag - moveSpeed[3]) / (moveSpeed[4] - moveSpeed[3]);
            } else {
                extraIdleTimer = 0.0f;
                speed = k_ZPLAYER_SPEED_RUN;
                maxVelmag = moveSpeed[2];
                xASSERT_L(4067, (1.0f - moveSpeed[4]));
                xASSERT_L(4068, (moveSpeed[5] - moveSpeed[4]));

                if ((1.0f - moveSpeed[4]) && (moveSpeed[5] - moveSpeed[4])) {
                    scalemag = (mag - moveSpeed[4]) / (moveSpeed[5] - moveSpeed[4]);
                    if (scalemag > 1.0f)
                        scalemag = 1.0f;
                    scalemag = scalemag * (moveSpeed[2] - moveSpeed[1]) + moveSpeed[1];
                    desiredWalkLerp = 0.5f + 0.5f * (mag - moveSpeed[4]) / (1.0f - moveSpeed[4]);
                } else {
                    desiredWalkLerp = 0.5f * (mag - moveSpeed[4]) + 0.5f;
                    scalemag = 1.0f;
                }
            }

            F32 diffWalkLerp = 20.0f * dt * (desiredWalkLerp - walkLerp);
            if (diffWalkLerp < 0.0f) {
                diffWalkLerp = MIN(diffWalkLerp, -0.05f);
                walkLerp += diffWalkLerp;
                if (walkLerp < desiredWalkLerp)
                    walkLerp = desiredWalkLerp;
            } else {
                diffWalkLerp = MAX(diffWalkLerp, 0.05f);
                walkLerp += diffWalkLerp;
                if (walkLerp > desiredWalkLerp)
                    walkLerp = desiredWalkLerp;
            }
        }
    } else {
        walkLerp = 0.0f;
    }

    if (!largeTurn)
        turnInPlaceTimer = 0.0f;

    if (speed >= k_ZPLAYER_SPEED_RUN)
        runTimer += dt;
    else if (!Get_stopping())
        runTimer = 0.0f;
    if ((animUserFlag & PLAYERANIM_MOVE_MASK) == PLAYERANIM_MOVE_DODGE)
        runTimer = 0.0f;
    if (Get_stopping()) {
        speed = k_ZPLAYER_SPEED_IDLE;
        dir_dp = 1.0f;
    }

    frame->mode &= ~k_XENT_SET_DPOS;

    Clear_gravityDisabled();

    if (((animUserFlag & PLAYERANIM_MOVE_MASK) || (blendUserFlag & PLAYERANIM_MOVE_MASK)) && !(animUserFlag & PLAYERANIM_NO_MOVE)) {
        U32 moveFlag = animUserFlag & PLAYERANIM_MOVE_MASK;
        if (!moveFlag)
            moveFlag = blendUserFlag & PLAYERANIM_MOVE_MASK;

        switch (moveFlag) {
        case PLAYERANIM_MOVE_DODGE:
            mag = 0.0f;
            break;
        case PLAYERANIM_MOVE_GLIDE:
            if (dir_dp <= 0.0f) goto lean;
            mag = GLIDE_DAMP_FACTOR * (scalemag * dir_dp);
            break;
        case PLAYERANIM_MOVE_SNEAK:
        case PLAYERANIM_MOVE_WALK:
        case PLAYERANIM_MOVE_ATTACK:
        case PLAYERANIM_MOVE_SKID:
        case PLAYERANIM_MOVE_LAND_WALK:
        case PLAYERANIM_MOVE_GENERIC:
            if (dir_dp <= 0.0f) goto lean;
            mag = scalemag * dir_dp;
            break;
        case PLAYERANIM_MOVE_RUN:
        case PLAYERANIM_MOVE_RUN_FAST:
        case PLAYERANIM_MOVE_LAND_RUN:
        case PLAYERANIM_MOVE_CARRY:
            if (mag) {
                if (xabs(diffAngle) >= DEG2RAD(30.0f)) {
                    if (diffAngle > 0.0f)
                        angle = DEG2RAD(30.0f) + frame->rot.angle;
                    else
                        angle = frame->rot.angle - DEG2RAD(30.0f);
                }
            } else {
                angle = frame->rot.angle;
            }

            if (!mag)
                goto lean;
            mag = scalemag;
            break;
        case PLAYERANIM_MOVE_AIR:
        case PLAYERANIM_MOVE_AIR_ATTACK:
            if (dir_dp <= 0.0f && !cheatMode) goto lean;
            mag = scalemag * dir_dp;
            break;
        }

        switch (animUserFlag & PLAYERANIM_MOVE_MASK) {
        case PLAYERANIM_MOVE_SNEAK:
        case PLAYERANIM_MOVE_WALK:
            CalcAnimSpeed(mag, animWalk);
            break;
        case PLAYERANIM_MOVE_RUN:
        case PLAYERANIM_MOVE_CARRY:
            CalcAnimSpeed(mag, animRun);
            break;
        case PLAYERANIM_MOVE_DODGE:
            break;
        case PLAYERANIM_MOVE_RUN_FAST:
            model->Anim->Single->CurrentSpeed = 1.0f;
            break;
        }

        if (surfSlickRatio && IsControlOn()) {
            if (mag) {
                F32 accelMag;
                F32 peakLerp;
                F32 slickLerp = 1.3333334f * surfSlipTimer;
                slickLerp = (1.0f - slickLerp) * surfSlickRatio + 20.0f * slickLerp * surfSlickRatio;
                if (moveFlag == PLAYERANIM_MOVE_WALK || moveFlag == PLAYERANIM_MOVE_LAND_WALK || moveFlag == PLAYERANIM_MOVE_SNEAK) {
                    accelMag = surfAccelWalk * slickLerp;
                    surfMaxSpeed = maxVelmag * surfPeakRatio;
                } else {
                    accelMag = surfAccelRun * slickLerp;
                    surfMaxSpeed = maxVelmag * surfPeakRatio;
                }
                F32 sinAngle = isin(angle);
                frame->vel.x += dt * (sinAngle * accelMag);
                F32 cosAngle = icos(angle);
                frame->vel.z += dt * (cosAngle * accelMag);

                peakLerp = 2.5f * surfSlipTimer;
                if (peakLerp >= 1.0f) surfMaxSpeed = mag;
                else surfMaxSpeed = (1.0f - peakLerp) * surfMaxSpeed + peakLerp * mag;
            }
        } else {
            mag *= dt;

            if (cheatMode) {
                mag *= 3.0f;
                if (pad && pad->On(k_XPAD_L1 | k_XPAD_L2 | k_XPAD_R1 | k_XPAD_R2))
                    mag *= 4.0f;
            }

            if (!(model->Anim->Single->SingleFlags & AnimSingle_PhysDisp)) {
                F32 sinAngle = isin(angle);
                frame->setDpos().x = sinAngle * mag;
                F32 cosAngle = icos(angle);
                frame->setDpos().z = cosAngle * mag;

                frame->mode |= k_XENT_SET_DPOS;
            }

            if (autoMoveMode == eAutoMoveMoving) {
                F32 tryDist2 = xsqr(frame->getDpos().x) + xsqr(frame->getDpos().z);
                xVec3 actualDisp;
                xVec3Sub(&actualDisp, &autoMovePointer->loc, (xVec3*)&model->Mat->pos);
                actualDisp.y = 0.0f;
                F32 actualDist2 = xVec3Length2(&actualDisp);
                if (actualDist2 < tryDist2) {
                    frame->setDpos().x = actualDisp.x;
                    frame->setDpos().z = actualDisp.z;
                    autoMoveSpeed = 0.0f;
                    autoMoveMode = eAutoMoveInterp;
                }
                else if (actualDist2 < xsqr(autoMoveDist)) {
                    autoMoveSpeed = 0.0f;
                    autoMoveMode = eAutoMoveInterp;
                }
            }
        }
    }

lean:
    LeanUpdate(diffAngle * absmag, dt);

    if (animUserFlag & PLAYERANIM_LEAN) {
        if (model->Anim->Single->State->Data->NumAnims[1] == 2)
            model->Anim->Single->BilinearLerp[1] = walkLerp;
        if (animUserFlag & PLAYERANIM_IDLE)
            model->Anim->Single->BilinearLerp[0] = x < 0.0f ? 0.0f : 2.0f;
        else
            model->Anim->Single->BilinearLerp[0] = leanLerp;
    }

    if (blendUserFlag & PLAYERANIM_LEAN) {
        if (model->Anim->Single->Blend->State->Data->NumAnims[1] == 2)
            model->Anim->Single->Blend->BilinearLerp[1] = walkLerp;
        if (blendUserFlag & PLAYERANIM_IDLE)
            model->Anim->Single->Blend->BilinearLerp[0] = x < 0.0f ? 0.0f : 2.0f;
        else
            model->Anim->Single->Blend->BilinearLerp[0] = leanLerp;
    }
}

void zCommonPlayer::HandleArrive(xBase* sender)
{
    autoMoveSpeed = 0.0f;
    autoMoveMode = eAutoMoveOff;
    if (!currAction)
        zEntEvent(sender, this, eEventArrive);
}

bool zCommonPlayer::AutoDampenControls(F32* angle, F32* mag, F32)
{
    F32 radYaw = DEG2RAD(autoMovePointer->yaw);
    if (autoMoveMode == eAutoMoveInterp) {
        *mag = 0.0f;
        *angle = radYaw;
        return true;
    }

    xVec3 disp;
    xVec3Sub(&disp, &autoMovePointer->loc, (xVec3*)&model->Mat->pos);
    disp.y = 0.0f;
    F32 dist = xVec3Length(&disp);
    if (dist < EPSILON) {
        autoMoveSpeed = 0.0f;
        autoMoveMode = eAutoMoveInterp;
        *mag = 0.0f;
        *angle = radYaw;
        return true;
    }
    F32 maxParam = dist;
    if (maxParam > sAutoMoveMaxParam)
        maxParam = sAutoMoveMaxParam;
    xVec3 finalAim;
    finalAim.x = isin(radYaw);
    finalAim.y = 0.0f;
    finalAim.z = icos(radYaw);

    F32 dot = xVec3Dot(&finalAim, &disp);
    if (dot < EPSILON) {
        disp.AddScale(finalAim, -dot);
        disp.y = 0.0f;
        F32 len = xVec3Length(&disp);
        if (len < EPSILON) {
            if (dot > -EPSILON) {
                autoMoveSpeed = 0.0f;
                autoMoveMode = eAutoMoveInterp;
                *mag = 0.0f;
                *angle = radYaw;
                return true;
            }
            disp.x = -finalAim.z;
            disp.z = finalAim.x;
        } else {
            xVec3SMulBy(&disp, 1.0f / len);
        }
        xVec3Copy(&finalAim, &disp);
    }

    xFuncPiece pathX, pathZ;
    pathX.next = NULL;
    pathZ.next = NULL;
    xFuncPiece_EndPointsAllInitial(&pathX, 0.0f, maxParam, autoMovePointer->loc.x,
                                   model->Mat->pos.x, -finalAim.x, 0.0f);
    xFuncPiece_EndPointsAllInitial(&pathZ, 0.0f, maxParam, autoMovePointer->loc.z,
                                   model->Mat->pos.z, -finalAim.z, 0.0f);

    xFuncPiece_Derivative(&pathX, &pathX);
    xFuncPiece_Derivative(&pathZ, &pathZ);

    F32 x = -xFuncPiece_Eval(&pathX, maxParam);
    F32 z = -xFuncPiece_Eval(&pathZ, maxParam);
    *angle = xatan2(x, z);

    if (autoMoveSpeed < 2.0f) {
        F32 interp = autoMoveSpeed - 1.0f;
        *mag = interp * (moveSpeedNormal[4] - moveSpeedNormal[3]) + moveSpeedNormal[3];
    } else {
        F32 interp = autoMoveSpeed - 2.0f;
        *mag = interp * (moveSpeedNormal[5] - moveSpeedNormal[4]) + moveSpeedNormal[4];
    }

    return true;
}

#if DEBUG || RELEASE
DECOMP_FORCEACTIVE("!(numLerp & 1)", "numLerp should be even", "numLerp >= 4", "numLerp should be at least 4",
                   "num_segments <= 2", "num_segments <= MAX_SUPRESS_CURVE_SEGS")
#endif

void zCommonPlayer::Update_MoveSupression(F32 dt)
{
    if (move_supress.num_segments < 1)
        return;

    move_supress.cur_time += dt;

    U32 seg_first_point = 0;
    while (seg_first_point < move_supress.num_segments &&
           move_supress.cur_time >= move_supress.points[seg_first_point + 1].time) {
        seg_first_point++;
    }

    if (seg_first_point >= move_supress.num_segments) {
        move_supress.num_segments = 0;
        return;
    }

    F32 percent = (move_supress.cur_time - move_supress.points[seg_first_point].time) /
                  (move_supress.points[seg_first_point + 1].time - move_supress.points[seg_first_point].time);
    move_supress.cur_supression =
        move_supress.points[seg_first_point].value +
        percent * (move_supress.points[seg_first_point + 1].value - move_supress.points[seg_first_point].value);
}

F32 zCommonPlayer::ProcessMovementSupression(F32 unsupressed_magnitude)
{
    if (move_supress.num_segments < 1)
        return unsupressed_magnitude;

    if (!move_supress.verified_init) {
        for (U32 i = 0; i <= move_supress.num_segments; i++) {
            if (!move_supress.pointsInitialized[i]) {
                xVALIDATE_FAIL_L(4661);
                return unsupressed_magnitude;
            }
        }

        move_supress.verified_init = true;
    }

    return unsupressed_magnitude * move_supress.cur_supression;
}

void zCommonPlayer::LeanUpdate(F32 diffAngle, F32 dt)
{
    F32 desiredLean, diffLerp, diffAbs = xabs(diffAngle);

    if (diffAbs < LEAN_MIN_ANGLE)
        desiredLean = 0.0f;
    else if (diffAbs > LEAN_MAX_ANGLE)
        desiredLean = 1.0f;
    else
        desiredLean = (diffAbs - LEAN_MIN_ANGLE) * (1.0f / (LEAN_MAX_ANGLE - LEAN_MIN_ANGLE));

    if (diffAngle > 0.0f)
        desiredLean = -desiredLean;

    if ((model->Anim->Single->State->UserFlags & PLAYERANIM_MOVE_MASK) == PLAYERANIM_MOVE_WALK || (model->Anim->Single->State->UserFlags & PLAYERANIM_MOVE_MASK) == PLAYERANIM_MOVE_LAND_WALK ||
        (model->Anim->Single->State->UserFlags & PLAYERANIM_MOVE_MASK) == PLAYERANIM_MOVE_RUN || (model->Anim->Single->State->UserFlags & PLAYERANIM_MOVE_MASK) == PLAYERANIM_MOVE_CARRY ||
        (model->Anim->Single->State->UserFlags & PLAYERANIM_MOVE_MASK) == PLAYERANIM_MOVE_LAND_RUN) {
        desiredLean *= LEAN_MOVE_MAXDEFLECT;
    }

    desiredLean += 1.0f;

    diffLerp = dt * (LEAN_SMOOTH_CONSTANT * (desiredLean - leanLerp));
    if (diffLerp > 0.0f) {
        if (diffLerp < LEAN_SMOOTH_MINRATE * dt)
            diffLerp = LEAN_SMOOTH_MINRATE * dt;
        leanLerp += diffLerp;
        if (leanLerp > desiredLean)
            leanLerp = desiredLean;
    }
    else if (diffLerp < 0.0f) {
        if (diffLerp > -LEAN_SMOOTH_MINRATE * dt)
            diffLerp = -LEAN_SMOOTH_MINRATE * dt;
        leanLerp += diffLerp;
        if (leanLerp < desiredLean)
            leanLerp = desiredLean;
    }
}

#if DEBUG || RELEASE
DECOMP_FORCEACTIVE("SHAGGY8: Unsupported magnet type...\n")
#endif

bool zCommonPlayer::DoCriticalCollisionCheck() const
{
    return true;
}

void zCommonPlayer::Init_Ledge()
{
    xAnimState* flip_up = xAnimTableGetState(model->Anim->Table, "LedgeUp01");
    if (flip_up && flip_up->Data && flip_up->Data->PhysicsData) {
        xAnimPhysicsData* phys = flip_up->Data->PhysicsData;
        xVec3Copy(&ledge.flipUpTrans, &phys->tranTable[phys->tranCount - 1]);
    } else {
        xVec3Copy(&ledge.flipUpTrans, &g_O3);
    }

    ledge.delay = 0.0f;

    ledge.state = LedgeState_None;

    ledge.flags.inLedgeAnim = false;
}

bool zCommonPlayer::LedgeMove(F32 dt)
{
    if (ledge.state == LedgeState_JumpInterp) {
        U32 animFlags = xEntGetAnimFlags(this);
        if ((animFlags & PLAYERANIM_MOVE_MASK) != PLAYERANIM_MOVE_AIR) {
            ledge.state = LedgeState_None;
            return true;
        }
    }

    xEntTurnToFace(this, &ledge.playerToLedge, LEDGE_TURN_SPEED, dt);

    xVec3 dest = ledge.grab_position;
    dest.y -= LEDGE_GRAB_OFFSET_UP;

    xVec3 working;
    working.Scale(ledge.playerToLedge, LEDGE_GRAB_OFFSET_AT);
    dest -= working;
    xVec3 diff;
    diff.Sub(dest, frame->mat.pos);

    if (ledge.state == LedgeState_JumpInterp) {
        if (update_motion.y < 0.0f && frame->mat.pos.y <= dest.y + LEDGE_GRAB_HEIGHT)
            ledge.state = LedgeState_Grab;
    }

    if (ledge.state == LedgeState_JumpInterp) {
        frame->dpos.x = 0.0f;
        frame->dpos.z = 0.0f;
        frame->dvel.x = 0.0f;
        frame->dvel.z = 0.0f;
        frame->vel.x = 0.0f;
        frame->vel.z = 0.0f;
        diff.y = 0.0f;
    } else {
        frame->setDpos().assign(0.0f);
        frame->dvel.assign(0.0f);
        frame->vel.assign(0.0f);
    }

    F32 length2 = diff.length2();
    F32 length = xsqrt(length2);
    F32 maxSpeed = LEDGE_MOVE_SPEED * dt;

    if (length > maxSpeed) {
        diff *= maxSpeed / length;
        frame->mat.pos += diff;
    } else {
        frame->mat.pos.x = dest.x;
        frame->mat.pos.z = dest.z;
        if (ledge.state != LedgeState_JumpInterp)
            frame->mat.pos.y = dest.y;
    }
    frame->mode |= k_XENT_SET_POS;
    return length > EPSILON;
}

void zCommonPlayer::Update_Ledge(F32 dt)
{
    ledge.flags.foundValidLedge = false;

    bool on_ledge_now = (xEntGetAnimFlags(this) & PLAYERANIM_LEDGE) != 0;

    if (ledge.flags.inLedgeAnim != on_ledge_now) {
        if (on_ledge_now) {
            zCamGetDefault()->track_target();
        } else {
            zCamGetDefault()->track_ground();
        }

        ledge.flags.inLedgeAnim = on_ledge_now;
    }

    if (cheatMode) {
        ledge.state = LedgeState_None;
        return;
    }

    if (ledge.state == LedgeState_None) {
        if (ledge.delay > 0.0f) {
            ledge.delay -= dt;
            if (ledge.delay <= 0.0f) {
                ledge.delay = 0.0f;
            } else {
                return;
            }
        }

        U32 animFlags = xEntGetAnimFlags(this);
        if ((animFlags & PLAYERANIM_MOVE_MASK) != PLAYERANIM_MOVE_AIR)
            return;
    }

    if (xEntGetAnimFlags(this) & PLAYERANIM_LEDGE)
        return;

    xVec3 centerPos;
    xVec3Copy(&centerPos, &frame->mat.pos);
    centerPos.AddScale(frame->mat.up, LEDGE_GRAB_OFFSET_UP);

    xVec3 horizontalDirection;
    xNearFloorPoly nfpoly;
    nfpoly.box.upper.x = centerPos.x + LEDGE_BOXWIDTH;
    nfpoly.box.upper.y = centerPos.y + LEDGE_BOXHEIGHT;
    nfpoly.box.upper.z = centerPos.z + LEDGE_BOXWIDTH;
    nfpoly.box.lower.x = centerPos.x - LEDGE_BOXWIDTH;
    nfpoly.box.lower.y = centerPos.y - LEDGE_BOXHEIGHT;
    nfpoly.box.lower.z = centerPos.z - LEDGE_BOXWIDTH;
    nfpoly.floorDot = 0.866f;
    nfpoly.facingDot = -1.0f;
    nfpoly.facingVec = frame->mat.at;
    xVec3Lerp(&nfpoly.center, &nfpoly.box.upper, &nfpoly.box.lower, 0.5f);

#if DEBUG || RELEASE
    if (drawLedgeTests) {
        xDrawSetColor(g_RED);
        xDrawBox(nfpoly.box.lower.x, nfpoly.box.lower.y, nfpoly.box.lower.z, nfpoly.box.upper.x,
                 nfpoly.box.upper.y, nfpoly.box.upper.z);
    }
#endif

    if (xSceneNearestFloorPoly(sc, &nfpoly, k_XENT_COLLTYPE_PC, k_XENT_COLLTYPE_STAT | k_XENT_COLLTYPE_DYN | k_XENT_COLLTYPE_ENV)) {
        if (!Update_LedgeHandleDetect(nfpoly, centerPos, horizontalDirection)) {
            nfpoly.box.upper.x += 0.2f * frame->mat.at.x - 0.2f;
            nfpoly.box.upper.z += 0.2f * frame->mat.at.z - 0.2f;
            nfpoly.box.lower.x += 0.2f * frame->mat.at.x + 0.2f;
            nfpoly.box.lower.z += 0.2f * frame->mat.at.z + 0.2f;
            nfpoly.center.x += 0.2f * frame->mat.at.x;
            nfpoly.center.z += 0.2f * frame->mat.at.z;

#if DEBUG || RELEASE
            if (drawLedgeTests) {
                xDrawSetColor(g_GREEN);
                xDrawBox(nfpoly.box.lower.x, nfpoly.box.lower.y, nfpoly.box.lower.z,
                         nfpoly.box.upper.x, nfpoly.box.upper.y, nfpoly.box.upper.z);
            }
#endif

            if (xSceneNearestFloorPoly(sc, &nfpoly, k_XENT_COLLTYPE_PC, k_XENT_COLLTYPE_STAT | k_XENT_COLLTYPE_DYN | k_XENT_COLLTYPE_ENV))
                Update_LedgeHandleDetect(nfpoly, centerPos, horizontalDirection);
        }
    }

    if (ledge.state == LedgeState_JumpInterp && !ledge.flags.foundValidLedge) {
        ledge.state = LedgeState_None;
        return;
    }

    Clear_gravityDisabled();
}

bool zCommonPlayer::Update_LedgeHandleDetect(xNearFloorPoly& nfpoly, xVec3& centerPos, xVec3&)
{
#if DEBUG || RELEASE
    if (drawLedgeTests) {
        xDrawSetColor(0, 255, 0);
        xDrawTri(&nfpoly.vert[0], &nfpoly.vert[1], &nfpoly.vert[2]);
    }
#endif

    if (!IsLedgeGrabbable(nfpoly))
        return false;

    S32 firstPoint, secondPoint, thirdPoint;
    xVec3 closestEdge;

    if (nfpoly.nearedge >= 0) {
        firstPoint = nfpoly.nearedge % 3;
        secondPoint = (firstPoint + 1) % 3;
        thirdPoint = (secondPoint + 1) % 3;

        xVec3Sub(&closestEdge, &nfpoly.vert[firstPoint], &nfpoly.vert[secondPoint]);
        xVec3Normalize(&closestEdge, &closestEdge);
    } else {
        xASSERT_L(5066, nfpoly.nearvert >= 0);

        xVec3 prevEdge, nextEdge;
        S32 prevVert = abs((nfpoly.nearvert - 1) % 3);
        S32 nextVert = abs((nfpoly.nearvert + 1) % 3);

        xVec3Sub(&prevEdge, &nfpoly.vert[prevVert], &nfpoly.vert[nfpoly.nearvert]);
        xVec3Normalize(&prevEdge, &prevEdge);
        xVec3Sub(&nextEdge, &nfpoly.vert[nfpoly.nearvert], &nfpoly.vert[nextVert]);
        xVec3Normalize(&nextEdge, &nextEdge);

        F32 prevDot = xVec3Dot(&prevEdge, &frame->mat.right);
        F32 nextDot = xVec3Dot(&nextEdge, &frame->mat.right);
        if (prevDot > nextDot) {
            xVec3Copy(&closestEdge, &prevEdge);
            firstPoint = prevVert;
            secondPoint = nfpoly.nearvert;
            thirdPoint = (nfpoly.nearvert + 1) % 3;
        } else {
            xVec3Copy(&closestEdge, &nextEdge);
            firstPoint = nfpoly.nearvert;
            secondPoint = nextVert;
            thirdPoint = (nextVert + 1) % 3;
        }
    }

    xVec3Cross(&ledge.playerToLedge, &closestEdge, &g_Y3);
    ledge.playerToLedge.safe_normalize(frame->mat.at);

    F32 neardx = nfpoly.nearpt.x - centerPos.x;
    F32 neardz = nfpoly.nearpt.z - centerPos.z;
    F32 nearmag = xsqrt(xsqr(neardx) + xsqr(neardz));
    F32 nearDotFacing = neardx * nfpoly.facingVec.x + neardz * nfpoly.facingVec.z;
    if (nearmag < EPSILON || nearDotFacing / nearmag < LEDGE_MIN_COSANGLE)
        return false;

    S32 start = 0, end = 3;

    xVec3 right_offset;
    xVec3Cross(&right_offset, &g_Y3, &ledge.playerToLedge);
    right_offset.safe_normalize(frame->mat.right);

    bool failed = false;
    for (S32 i = start; !failed && i < end; i++) {
        xRay3 groundray;
        xCollis groundcoll;
        xVec3Copy(&groundray.origin, &centerPos);
        groundray.origin.y += 0.05f + LEDGE_BOXHEIGHT;
        groundray.origin.AddScale(ledge.playerToLedge, LEDGE_GRAB_OFFSET_AT + LEDGE_GROUNDRAY_AT);
        groundray.origin.AddScale(right_offset, (i - 1) * bound.sph.r);
        groundray.dir.x = 0.0f;
        groundray.dir.y = -1.0f;
        groundray.dir.z = 0.0f;
        groundray.min_t = 0.0f;
        groundray.max_t = 0.05f + (LEDGE_GROUNDRAY_LENGTH + LEDGE_BOXHEIGHT);
        groundray.flags = XRAY3_USE_MIN | XRAY3_USE_MAX;
        groundcoll.flags = 0;
        groundcoll.dist = HUGE;
        groundcoll.optr = NULL;
        groundcoll.mptr = NULL;

#if DEBUG || RELEASE
        if (drawLedgeGroundRays) {
            xVec3 dest;
            xVec3SMul(&dest, &groundray.dir, groundray.max_t);
            xVec3Add(&dest, &dest, &groundray.origin);
            xDrawSetColor(255, 255, 255);
            xDrawArrowXY(&groundray.origin, &dest, false, 1.0f);
        }
#endif

        xRayHitsSceneFlags(sc, &groundray, &groundcoll, k_XENT_COLLTYPE_PC, k_XENT_COLLTYPE_STAT | k_XENT_COLLTYPE_DYN | k_XENT_COLLTYPE_ENV);

        if (groundcoll.dist < HUGE)
            failed = true;
    }

    if (failed)
        return true;

    xVec3 point = nfpoly.nearpt;
    xVec3 rightDirGuess = g_O3;
    right_offset.Sub(nfpoly.vert[secondPoint], nfpoly.vert[firstPoint]);
    right_offset.safe_normalize(frame->mat.right);
    if (xVec3Dot(&right_offset, &frame->mat.right) < 0.0f)
        xVec3Inv(&right_offset, &right_offset);
    right_offset *= LEDGE_HAND_BOX_RIGHT;
    xVec3 box_width = { LEDGE_HAND_BOX_WIDTH, LEDGE_HAND_BOX_WIDTH, LEDGE_HAND_BOX_WIDTH };
    xVec3 hand_box_fudge;
    xVec3SMul(&hand_box_fudge, &frame->mat.at, LEDGE_HAND_BOX_AT);
    hand_box_fudge.y += LEDGE_HAND_BOX_UP;
    nfpoly.box.upper.AddAddAdd(point, right_offset, hand_box_fudge, box_width);
    nfpoly.box.lower.AddAddSub(point, right_offset, hand_box_fudge, box_width);

    nfpoly.floorDot = 0.866f;
    nfpoly.facingDot = -1.0f;
    nfpoly.facingVec = frame->mat.at;
    xVec3Add(&nfpoly.center, &point, &right_offset);

#if DEBUG || RELEASE
    if (drawLedgeTests) {
        xDrawSetColor(g_BLUE);
        xDrawBox(nfpoly.box.lower.x, nfpoly.box.lower.y, nfpoly.box.lower.z, nfpoly.box.upper.x,
                 nfpoly.box.upper.y, nfpoly.box.upper.z);
    }
#endif

    if (!xSceneNearestFloorPoly(sc, &nfpoly, k_XENT_COLLTYPE_PC, k_XENT_COLLTYPE_STAT | k_XENT_COLLTYPE_DYN | k_XENT_COLLTYPE_ENV))
        return true;

    if (!IsLedgeGrabbable(nfpoly))
        return true;

    xVec3AddTo(&rightDirGuess, &point);
    xVec3SubFrom(&rightDirGuess, &nfpoly.nearpt);

    nfpoly.box.upper.SubAddAdd(point, right_offset, hand_box_fudge, box_width);
    nfpoly.box.lower.SubAddSub(point, right_offset, hand_box_fudge, box_width);

    nfpoly.floorDot = 0.866f;
    nfpoly.facingDot = -1.0f;
    nfpoly.facingVec = frame->mat.at;
    xVec3Sub(&nfpoly.center, &point, &right_offset);

#if DEBUG || RELEASE
    if (drawLedgeTests) {
        xDrawSetColor(g_PIMP_GOLD);
        xDrawBox(nfpoly.box.lower.x, nfpoly.box.lower.y, nfpoly.box.lower.z, nfpoly.box.upper.x,
                 nfpoly.box.upper.y, nfpoly.box.upper.z);
    }
#endif

    if (!xSceneNearestFloorPoly(sc, &nfpoly, k_XENT_COLLTYPE_PC, k_XENT_COLLTYPE_STAT | k_XENT_COLLTYPE_DYN | k_XENT_COLLTYPE_ENV))
        return true;

    if (!IsLedgeGrabbable(nfpoly))
        return true;

    xVec3SubFrom(&rightDirGuess, &point);
    xVec3AddTo(&rightDirGuess, &nfpoly.nearpt);

    ledge.grab_position = point;

    rightDirGuess.y = 0.0f;
    rightDirGuess.safe_normalize(frame->mat.right);
    xVec3Cross(&ledge.playerToLedge, &rightDirGuess, &g_Y3);

    xVec3 toFirst, toSecond, toThird;
    xVec3Sub(&toFirst, &nfpoly.vert[firstPoint], &centerPos);
    xVec3Sub(&toSecond, &nfpoly.vert[secondPoint], &centerPos);
    xVec3Sub(&toThird, &nfpoly.vert[thirdPoint], &centerPos);

    S32 count = (xsignbit(xVec3Dot(&toFirst, &ledge.playerToLedge))) +
                (xsignbit(xVec3Dot(&toSecond, &ledge.playerToLedge))) +
                (xsignbit(xVec3Dot(&toThird, &ledge.playerToLedge)));

    if (count != 0 && count != 3)
        return true;

    if (count > 0)
        xVec3Sub(&ledge.playerToLedge, &g_O3, &ledge.playerToLedge);

    if (ledge.state == LedgeState_None)
        ledge.state = LedgeState_JumpInterp;
    ledge.flags.foundValidLedge = true;

#if DEBUG || RELEASE
    if (drawLedgeTests) {
        xDrawSetColor(0x80, 0, 0x80);
        xDrawLine(nfpoly.vert[0].x, nfpoly.vert[0].y + 0.01f, nfpoly.vert[0].z, nfpoly.vert[1].x,
                  nfpoly.vert[1].y + 0.01f, nfpoly.vert[1].z);
        xDrawLine(nfpoly.vert[1].x, nfpoly.vert[1].y + 0.01f, nfpoly.vert[1].z, nfpoly.vert[2].x,
                  nfpoly.vert[2].y + 0.01f, nfpoly.vert[2].z);
        xDrawLine(nfpoly.vert[2].x, nfpoly.vert[2].y + 0.01f, nfpoly.vert[2].z, nfpoly.vert[0].x,
                  nfpoly.vert[0].y + 0.01f, nfpoly.vert[0].z);

        if (nfpoly.nearedge >= 0)
            xDrawSetColor(0x80, 0, 0);
        else
            xDrawSetColor(0, 0, 0x80);
        xDrawSphere2(nfpoly.nearpt.x, nfpoly.nearpt.y, nfpoly.nearpt.z, 0.15f, 5);
    }
#endif

    return true;
}

void zCommonPlayer::StepFX::Init_StepFX()
{
    decals = new (eMemStaticType_0, eMemMgrTag_Decal) zDecalEmitterList;
    decals->Init();

    currentSurface = NULL;
    lastSurface = NULL;

    dust_emit_time_L = 0.05f;
    dust_time_L = 0.0f;
    dust_emit_remaining_L = 0.0f;

    dust_emit_time_R = 0.05f;
    dust_time_R = 0.0f;
    dust_emit_remaining_R = 0.0f;
}

void zCommonPlayer::StepFX::zDecalEmitterWithID::Set(const zFootstepsData& foot)
{
    textureID = foot.texture;
    ec.texture = (RwTexture*)xSTFindAsset(foot.texture);
    ec.life = foot.duration;
}

zCommonPlayer::StepFX::zDecalEmitterWithID* zCommonPlayer::StepFX::zDecalEmitterList::Get(const zFootstepsData& foot)
{
    if (xfeq0(foot.duration) || foot.texture == 0) {
        return NULL;
    }
    for (U32 i = 0; i < NUM_FOOTSTEP_EMITTERS; i++) {
        if (foot.texture == decal_emitters[i].textureID && foot.duration == decal_emitters[i].ec.life) {
            return &decal_emitters[i];
        }
    }

    decal_emitters[currentIndex].Set(foot);
    zDecalEmitterWithID* emitter = &decal_emitters[currentIndex];
    currentIndex = (currentIndex + 1) % NUM_FOOTSTEP_EMITTERS;
    return emitter;
}

void zCommonPlayer::StepFX::zDecalEmitterList::Init()
{
    currentIndex = 0;

    static const xDecal::curve_node footstep_curve[3] = {
        { 0.0f, { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f } },
        { 0.9f, { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f } },
        { 1.0f, { 1.0f, 1.0f, 1.0f, 0.0f, 1.0f, 1.0f } },
    };

    curve.reset(6, footstep_curve, ARRAY_LENGTH(footstep_curve));

    for (U32 i = 0; i < NUM_FOOTSTEP_EMITTERS; i++) {
        xDecal::emit_context& ec = decal_emitters[i].ec;
        memset(&ec, 0, sizeof(ec));
        ec.owner = IDTAG('F','O','O','T');
        ec.flags = xDecal::emit_context::FLAG_ANIM_COLOR;
        ec.priority = 0;
        ec.life = 10.0f;
        ec.max_dist = 0.2f;
        ec.size.assign(0.3f, 0.3f);
        ec.blend_mode = xDecal::BLEND_MODE_AVERAGE;
        ec.texture = NULL;
        ec.uv[0].assign(0.0f, 0.0f);
        ec.uv[1].assign(1.0f, 1.0f);
        ec.curve = &curve;
    }
}

void zCommonPlayer::StepFX::Update_StepFXLeaveCurrentSurface()
{
    if (!currentSurface)
        return;

    if (lastSurface)
        return;

    if (currentSurface->off_surface_time > 0.0f) {
        lastSurface = currentSurface;
        lastSurfaceTime = currentSurface->off_surface_time;
        currentSurface = NULL;
        return;
    }

    lastSurface = NULL;
    currentSurface = NULL;
}

zSurfAssetIN* zCommonPlayer::StepFX::Update_StepFXGetNewSurface(zCommonPlayer* player)
{
    if (!player->Get_floor_collision())
        return NULL;

    xSurface* floor = player->GetFloorSurface();
    xFAIL_RETURN_VALUE_IF_L(5466, floor == NULL, NULL);

    if (floor->state)
        return NULL;

    zSurfaceProps* prop = (zSurfaceProps*)floor->moprops;
    if (!prop || !prop->asset)
        return NULL;

    return prop->asset;
}

void zCommonPlayer::StepFX::Update_StepFXUpdateLastSurface(F32 dt)
{
    if (!lastSurface)
        return;

    lastSurfaceTime -= dt;

    if (lastSurfaceTime < 0.0f)
        lastSurface = NULL;
}

void zCommonPlayer::StepFX::Update_StepFXSurfaces(F32 dt, zCommonPlayer* player)
{
    zSurfAssetIN* newSurface = Update_StepFXGetNewSurface(player);

    if (!newSurface) {
        Update_StepFXLeaveCurrentSurface();
        Update_StepFXUpdateLastSurface(dt);
        return;
    }

    if (newSurface == currentSurface) {
        Update_StepFXUpdateLastSurface(dt);
        return;
    }

    if (newSurface == lastSurface) {
        currentSurface = newSurface;
        lastSurface = NULL;
        return;
    }

    Update_StepFXLeaveCurrentSurface();
    currentSurface = newSurface;
}

void zCommonPlayer::StepFX::Update_StepFX(F32 dt, U32 leftAnkleIndex, U32 leftToeIndex, U32 rightAnkleIndex, U32 rightToeIndex, zCommonPlayer* player)
{
    xVec3 rightAnklePos, leftAnklePos, rightToePos, leftToePos;
    bool emit_left, emit_right;
    xSndGroupHandle walk_sound_id;
    zDecalEmitterWithID* decal_emitter;
    const char* name;
    xPlane floor_plane;

    Update_StepFXSurfaces(dt, player);

    RwV3dTransformPoints((RwV3d*)&rightAnklePos, &player->model->Mat[rightAnkleIndex].pos, 1, player->model->Mat);
    RwV3dTransformPoints((RwV3d*)&leftAnklePos, &player->model->Mat[leftAnkleIndex].pos, 1, player->model->Mat);
    RwV3dTransformPoints((RwV3d*)&rightToePos, &player->model->Mat[rightToeIndex].pos, 1, player->model->Mat);
    RwV3dTransformPoints((RwV3d*)&leftToePos, &player->model->Mat[leftToeIndex].pos, 1, player->model->Mat);

    emit_left = Update_StepFXDetect(dt, footsteps[0], leftAnklePos, leftToePos, player);
    emit_right = Update_StepFXDetect(dt, footsteps[1], rightAnklePos, rightToePos, player);

    if (!player->Get_floor_collision())
        return;

    if (!emit_left && !emit_right)
        return;

    player->HandleFootstepCustom(currentSurface);

    if (player->model->Anim->Single->State->UserFlags & PLAYERANIM_NO_FOOTSTEPS)
        return;

    if (lastSurface) {
        walk_sound_id = xSndMgrGetSoundGroup(lastSurface->off_surface.sound);
        decal_emitter = decals->Get(lastSurface->off_surface);
    }
    else if (currentSurface) {
        walk_sound_id = xSndMgrGetSoundGroup(currentSurface->on_surface.sound);
        name = xSceneID2Name(xglobals->sceneCur, currentSurface->on_surface.sound);
        decal_emitter = decals->Get(currentSurface->on_surface);
    } else {
        return;
    }

    floor_plane.Init(player->GetFloorNormal(), *player->GetFloorPosition());

    if (emit_left == true)
        dust_time_L = dust_emit_time_L;
    // BUG: sets the left foot's timer
    if (emit_right == true)
        dust_time_L = dust_emit_time_R;
    Update_StepFXDust(dt, leftAnklePos, leftToePos, floor_plane, player, dust_time_L, dust_emit_remaining_L);
    Update_StepFXDust(dt, rightAnklePos, rightToePos, floor_plane, player, dust_time_R, dust_emit_remaining_R);

    if (walk_sound_id == -1 && !decal_emitter)
        return;

    if (emit_left == true)
        Update_StepFXEmit(dt, leftAnklePos, leftToePos, floor_plane, walk_sound_id, NULL, decal_emitter, player);

    if (emit_right == true)
        Update_StepFXEmit(dt, rightAnklePos, rightToePos, floor_plane, walk_sound_id, NULL, decal_emitter, player);
}

bool zCommonPlayer::StepFX::Update_StepFXDetect(F32, zFootstepDetect& footstep, const xVec3& anklePos, const xVec3& toePos, zCommonPlayer* player)
{
    F32 toeDist = toePos.y - player->GetFloorPosition()->y;

    if (toeDist > 0.08f) {
        footstep.was_lifted = true;
        return false;
    }

    if (!footstep.was_lifted)
        return false;

    xVec3 toOldPos;
    xVec3Sub(toOldPos, anklePos, footstep.last_emit_position);

    F32 distToOldPosSqu = toOldPos.length2();

    if (distToOldPosSqu < 1.0f)
        return false;

    footstep.was_lifted = false;
    footstep.last_emit_position = anklePos;

    return true;
}

void zCommonPlayer::StepFX::Update_StepFXDust(F32 dt, const xVec3& unprojAnklePos, const xVec3&, const xPlane& floor_plane, zCommonPlayer* player, F32 dust_time, F32 dust_emit_remaining)
{
    dust_time -= dt;
    if (dust_time > 0.0f) {
        xVec3 anklePos;
        floor_plane.Project(anklePos, unprojAnklePos);
        zFX::light_dust::emit(anklePos, player->GetFloorNormal(), dust_emit_remaining, g_O3, dt, &sFootstepDustConfig);
    }
}

void zCommonPlayer::StepFX::Update_StepFXEmit(F32, const xVec3& unprojAnklePos, const xVec3& unprojToePos, const xPlane& floor_plane, xSndGroupHandle walk_sound_id, zParEmitter*, zDecalEmitterWithID*, zCommonPlayer*)
{
    xVec3 anklePos, toePos;
    floor_plane.Project(anklePos, unprojAnklePos);
    floor_plane.Project(toePos, unprojToePos);

    xSndMgrPlay(walk_sound_id, 0, NULL);
}
void zCommonPlayer::ResetInvincibilityTimer()
{
    hitTimer = globals.settings.DamageInvincibility;
}

void zCommonPlayer::AddStates(xAnimTable* table)
{
    InitActions();

    actionManager.AddStates(table);
}

void zCommonPlayer::AddTransitions(xAnimTable*)
{
}

zCommonPlayerUpgradeLevel zCommonPlayer::GetUpgradeLevel(zCommonPlayerUpgradeType forThisType)
{
    xASSERT_FMT_L(5884, forThisType < ezCommonPlayerUpgradeType_Count, "Unrecognized attack type (zCommonPlayerAttackLevel)");

    return (zCommonPlayerUpgradeLevel)powerUpTbl[forThisType];
}

void zCommonPlayer::LoadUpgrades()
{
    SetUpgrade(ezCommonPlayerUpgradeType_Health, (zCommonPlayerUpgradeLevel)powerUpTbl[ezCommonPlayerUpgradeType_Health]);
}

void zCommonPlayer::SetUpgrade(zCommonPlayerUpgradeType forThisType, zCommonPlayerUpgradeLevel level)
{
    xASSERT_FMT_L(5896, forThisType < ezCommonPlayerUpgradeType_Count, "Unrecognized attack type (zCommonPlayerAttackLevel)");

    zCombat* zcombat = GetCombat();
    if (forThisType == ezCommonPlayerUpgradeType_Health && zcombat) {
        zcombat->maximumHitPoints = HIT_POINT_LEVEL[level];
        if (!Get_defeated())
            zcombat->currentHitPoints = zcombat->maximumHitPoints;
    }
    powerUpTbl[forThisType] = level;
}

void zCommonPlayer::InitAttackFX(AttackFX* list, U32 len)
{
    AttackFX* atk = list;
    for (S32 i = 0; i < (S32)len; i++, atk++) {
        xASSERT_L(5918, atk->bone < model->Anim->BoneCount);

        xAnimState* found = xAnimTableGetStateID(model->Anim->Table, atk->anim);
        if (!found)
            continue;
        AttackFX* prev = list;
        for (S32 j = 0; j < i; j++, prev++) {
            if (prev->anim == atk->anim && prev->start == atk->start && prev->end == atk->end && prev->dt == atk->dt)
                break;
        }
        if (prev != atk) {
            atk->num = prev->num;
            atk->mat = prev->mat;
            iprintf("### attackFX anim cache saved %5d bytes\n", atk->num * sizeof(xMat4x3));
            continue;
        }
        atk->num = (atk->end - atk->start) / atk->dt + 0.5f;
        atk->mat = (xMat4x3*)xMEMALLOC_L(atk->num * sizeof(xMat4x3), 0, eMemMgrTag_Anim, 0, 5941);
        iprintf("### attackFX anim cache anim %08X dt %6.3f:  %5d bytes\n", atk->anim, atk->dt, atk->num * sizeof(xMat4x3));

        xMat4x3 matrices[IANIM_MAX_BONES];
        xVec3* tran = (xVec3*)xMEMPUSHTEMP_L(IANIM_MAX_BONES * (sizeof(xVec3) + sizeof(xQuat)), 0, 5945);
        xQuat* quat = (xQuat*)(tran + IANIM_MAX_BONES);

        F32 time = atk->start;
        for (S32 j = 0; j < (S32)atk->num; j++) {
            iAnimEval(found->Data->RawData[0], time, 0, tran, quat);
            iModelAnimMatrices(model->Data, quat, tran, (RwMatrix*)&matrices[1]);

            xMat4x3Copy(&atk->mat[j], &matrices[atk->bone]);

            time += atk->dt;
        }
        xMEMPOPTEMP(tran);
    }
}

U32 zCommonPlayer::GetExperiencePointsToUpgrade()
{
    return globals.economics->GetPointsToUpgrade(expPoints);
}

void zCommonPlayer::GiveExperiencePoints(U32 points)
{
    points = globals.XPMultiplier * points;

    xASSERT_L(5981, (U32)zEconomics::lastUpgradeValue >= expPoints);
    expPoints += points;

    if (expPoints > (U32)zEconomics::lastUpgradeValue)
        expPoints = zEconomics::lastUpgradeValue;
}

S32 zCommonPlayer::GetAvailableUpgradePoints()
{
    S32 earnedUpgrades = 0;
    U32 i;

    earnedUpgrades = globals.economics->GetUpgradesEarned(expPoints);

    S32 boughtUpgrades = 0;
    for (i = 0; i < ezCommonPlayerUpgradeType_Count; i++) {
        boughtUpgrades += GetUpgradeLevel((zCommonPlayerUpgradeType)i);
    }

    return earnedUpgrades - boughtUpgrades;
}

void zCommonPlayer::MoveJaw(xJawSpeaker speaker, xVec3* jawTranslation, xQuat* jawQuat)
{
    F32 jawValue = zConversationGetJaw(speaker);
    if (xfeq0(jawValue))
        return;
    if (gCheats.bigMouth) {
        xQuat* headQuat = jawQuat - 1;
        xQuat talkQuat;
        xQuatFromAxisAngle(&talkQuat, &xVec3::m_UnitAxisX, jawValue * JAW_ROTATION_MAX);
        xQuatMul(jawQuat, jawQuat, &talkQuat);
        xQuatConj(&talkQuat, &talkQuat);
        xQuatMul(headQuat, headQuat, &talkQuat);
    } else {
        F32 cameraDist = frame->mat.pos.Distance(globals.cam->mat.pos);
        F32 maxTranslation = (CLAMP(cameraDist, JAW_CAMERA_DIST_NEAR, JAW_CAMERA_DIST_FAR) - JAW_CAMERA_DIST_NEAR) / (JAW_CAMERA_DIST_FAR - JAW_CAMERA_DIST_NEAR);
        maxTranslation *= JAW_TRANSLATION_FAR - JAW_TRANSLATION_NEAR;
        maxTranslation += JAW_TRANSLATION_NEAR;
        jawTranslation->AddScale(frame->mat.up, -maxTranslation * jawValue);
    }
}

F32 zCommonPlayer::GetNoiseLevel()
{
    F32 noise = 0.0f;
    if (actionManager.GetCurrentActionID() == ezCommonPlayerActions_Run)
        noise = (model->Anim->Single->CurrentSpeed - 1.0f) / 0.5f;

    return noise;
}
