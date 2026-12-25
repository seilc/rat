#include "xCommon.h"
#include "zMiniGameRatOnBallPlayer.h"

#include "xRumbleManager.h"
#include "zCam.h"
#include "zEvent.h"
#include "zGlobals.h"
#include "zMiniGameRatOnBall.h"
#include "zParticleSystemEarthDust.h"
#include "zScene.h"
#include "zShrapnel.h"
#include "zUIImage.h"

#include "decomp.h"

enum
{
    MAX_STR_LEN = 256
};

namespace
{
    xTWEAKABLE F32 PLAYER_TURN_SPEED = 1.7f * M_PI;
    xTWEAKABLE F32 PLAYER_STICK_VEC = 5.0f;
    xTWEAKABLE F32 PLAYER_TURBO = 10.0f;
    xTWEAKABLE F32 PLAYER_TURBO_DECEL = 3.0f;
    xTWEAKABLE F32 PLAYER_COLLISION = 1.0f;
    xTWEAKABLE F32 PLAYER_COLLISION_DECEL = 1.0f;
    xTWEAKABLE F32 PLAYER_TURBO_TIMER = 1.0f;
    xTWEAKABLE F32 PLAYER_TILT = 8.0f;
    xTWEAKABLE F32 PLAYER_FADE_PERCENT = 0.2f;
#if DEBUG || RELEASE
    bool showVelocity = true;
    bool showStickVec = false;
    bool showTurboVec = false;
    bool showCollisionVec = true;
    bool showArenaTiltVec = false;
#endif
    xRumble::compositeEffect rumbleEffects[3];

    xRumble::compositeEffect& GetRumble(U32 type); // UNUSED
}

void zRatOnBallForces::SetTurbo(xVec3& vec, xVec3& pos)
{
    turboVec = vec;

    xSndGroupHandle handle = xSndMgrGetSoundGroup(xStrHash("SND_TURBO"));
    if (handle)
        xSndMgrPlay(handle, 0, &pos);
}

void zRatOnBallForces::Dead()
{
    Reset(ourPlayer);
}

DECOMP_FORCEFLOAT(2.0f)
DECOMP_FORCEBLOCK((xVec3* v, xEnt* ent) {
    v->safe_normalize(*v);
    xEntGetPos(ent);
})

void zRatOnBallForces::Reset(zMiniGameRatOnBallPlayer* inPlayer)
{
    ourPlayer = inPlayer;
    velocity.assign(0.0f, 0.0f, 0.0f);
    stickVec.assign(0.0f, 0.0f, 0.0f);
    turboVec.assign(0.0f, 0.0f, 0.0f);
    collisionVec.assign(0.0f, 0.0f, 0.0f);
    arenaTiltVec.assign(0.0f, 0.0f, 0.0f);
}

void zRatOnBallForces::SetArenaTiltVec(xVec3 tilt, F32)
{
    tilt *= PLAYER_TILT;
    arenaTiltVec = tilt;
}

void zRatOnBallForces::SetCollisionVec(xVec3 col)
{
    col *= PLAYER_COLLISION;
    F32 len = col.normalize();
    if (len > 10.0f)
        len = 10.0f;
    col *= len;
    collisionVec = col;
}

void zRatOnBallForces::Update(zMiniGameRatOnBallPlayer* player, xMat4x3* directionMat, F32 dt)
{
    F32 accel = PLAYER_STICK_VEC;

    F32 colLen = collisionVec.length();

    F32 colT = colLen / 5.0f;
    if (colT > 1.0f)
        colT = 1.0f;
    accel *= 1.0f - colT;

    if (player->GetActivePickup() == k_ZRATONBALL_PICKUP_ACCELERATE)
        accel *= 2.5f;
    else if (player->GetActivePickup() == k_ZRATONBALL_PICKUP_DECELERATE)
        accel *= 0.33f;

    stickVec.x = directionMat->at.x * accel;
    stickVec.y = directionMat->at.y * accel;
    stickVec.z = directionMat->at.z * accel;

    if (ourPlayer->GetActivePickup() == k_ZRATONBALL_PICKUP_FREEZE_TRAP)
        stickVec.assign(0.0f, 0.0f, 0.0f);

    velocity = stickVec;

    if (ourPlayer->GetActivePickup() == k_ZRATONBALL_PICKUP_FREEZE_TRAP)
        turboVec.assign(0.0f, 0.0f, 0.0f);
    velocity += turboVec;

    F32 decel = PLAYER_TURBO_DECEL * dt;
    turboVec.x += -(decel * turboVec.x);
    turboVec.y += -(decel * turboVec.y);
    turboVec.z += -(decel * turboVec.z);

    velocity += collisionVec;
    decel = PLAYER_COLLISION_DECEL * dt;
    collisionVec.x += -(decel * collisionVec.x);
    collisionVec.y += -(decel * collisionVec.y);
    collisionVec.z += -(decel * collisionVec.z);

    velocity += arenaTiltVec;
}

void zRatOnBallForces::Apply(xMat4x3* applyToMat, F32 dt)
{
    applyToMat->pos.x += velocity.x * dt;
    applyToMat->pos.y += velocity.y * dt;
    applyToMat->pos.z += velocity.z * dt;
}

void zMiniGameRatOnBallPlayer::SetupRumbles()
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

void zMiniGameRatOnBallPlayer::DebugHacks()
{
#if DEBUG
    if (isAI) {
        turboTimer = 9999.0f;
        if (lives > 0)
            lives = 1;
        activePickupType = k_ZRATONBALL_PICKUP_FREEZE_TRAP;
        activePickupTimer = 9999.0f;
    } else {
        turboTimer = 0.0f;
        lives = 4;
        activePickupType = k_ZRATONBALL_PICKUP_TURBO;
        activePickupTimer = 9999.0f;
    }
#endif
}

void zMiniGameRatOnBallPlayer::Rumble(U32 rumbleType)
{
    if (!Get_humanPlayer() || !pad)
        return;
    xRumble::Manager::Get().Add(pad->GetXPad(), &rumbleEffects[rumbleType]);
}

void zMiniGameRatOnBallPlayer::Init(xEntAsset* asset)
{
    zMiniGamePlayer::Init(asset);
    if (pad) {
        S32 lastUsedPad = pad->GetPadPort();

        xPadRumbleEnable(lastUsedPad, globals.option_vibration_p1);
    }
    SetupRumbles();
    ai.Init(this);
    forces.Reset(this);
    lives = 2;
    lifeState = k_ZRATONBALL_LIFE_ACTIVE;
    ballModel = NULL;
    deathPGenTimer = 0.0f;
    deathPGenOn = false;
    deathPGen = NULL;
    turbo_config = zFX::light_dust::default_config;
    turbo_config.emit_rate = 40.0f;
    turbo_config.fade_start = 0.5f;
    turbo_config.glow = 0.4f;
    turbo_config.max_life = 1.7f;
    turbo_config.min_life = 1.5f;
    turbo_config.max_size = 1.0f;
    turbo_config.min_size = 1.0f;
    turbo_config.size_delta = 0.0f;
    turbo_config.slow = 1.0f;
    turbo_config.velocity_min = 1.0f;
    turbo_config.velocity_max = 2.0f;
    turbo_config.start_velocity.x = 0.0f;
    turbo_config.start_velocity.y = 1.5f;
    turbo_config.start_velocity.z = 0.0f;
}

void zMiniGameRatOnBallPlayer::BeginUpdate(F32 dt)
{
    if (!globals.mgManager->GetCurrentGame()->ShouldUpdatePlayer())
        return;
    if (dt < EPSILON)
        return;
    if (!isAI) {
        if (GetControlOff()) {
            playerInput.Clear();
        } else {
            playerInput.Update(dt);
        }
    }

    zEnt* ent = this;
    last_update_dt = update_dt;
    update_dt = dt;
    lastmat = ent->frame->mat;
    xEntBeginUpdate(ent, globals.sceneCur, dt);
}

void zMiniGameRatOnBallPlayer::UpdateOrientation(F32 dt)
{
    xVec3 stickVec, worldStickVec;
    F32 angle, mag;

    GetPlayerInput().GetAnalog1(stickVec.x, stickVec.y, angle, mag);
    if (xabs(stickVec.x) >= 0.1f || xabs(stickVec.y) >= 0.1f) {
        stickVec.z = 0.0f;

        const xMat4x3& camMat = zCamGetMatrix();
        xMat3x3RMulVec(&worldStickVec, &camMat, &stickVec);

        worldStickVec.y = 0.0f;
        worldStickVec.safe_normalize(xVec3::m_Null);
        F32 angleDiff = GetAngleDiff(&frame->mat.at, &worldStickVec);
        ApplyAngleDiff(&frame->mat, angleDiff, dt, PLAYER_TURN_SPEED);
    }
}

void zMiniGameRatOnBallPlayer::UpdateTurbo(F32 dt)
{
    turboTimer -= dt;
    if (!isAI && turboTimer <= 0.0f) {
        zPad* pad = GetPlayerInput().GetPad();
        if (pad && pad->On(k_XPAD_A))
            UseTurbo();
    }

    xVec3 turboVec = forces.GetTurbo();
    F32 len2 = turboVec.length2();
    if (len2 > 0.85f * PLAYER_TURBO)
        zFX::light_dust::emit(frame->mat.pos, *xEntGetUpDirection(this), turbo_emit_remaining, g_O3, dt, &turbo_config);
}

void zMiniGameRatOnBallPlayer::UseTurbo()
{
    if (GetActivePickup() == k_ZRATONBALL_PICKUP_NO_TURBO)
        return;

    if (GetActivePickup() == k_ZRATONBALL_PICKUP_TURBO)
        turboTimer = 0.0f;
    else
        turboTimer = PLAYER_TURBO_TIMER;

    xVec3 turboVec = frame->mat.at;
    turboVec *= PLAYER_TURBO;
    forces.SetTurbo(turboVec, *xEntGetPos(this));
}

void zMiniGameRatOnBallPlayer::UseAITurbo()
{
    if (GetActivePickup() == k_ZRATONBALL_PICKUP_NO_TURBO)
        return;
    if (GetActivePickup() == k_ZRATONBALL_PICKUP_TURBO) {
        turboTimer = 0.0f;

        xVec3 turboVec = frame->mat.at;
        turboVec *= PLAYER_TURBO;
        forces.SetTurbo(turboVec, *xEntGetPos(this));
    }
    else if (turboTimer <= 0.0f) {
        turboTimer = PLAYER_TURBO_TIMER;

        xVec3 turboVec = frame->mat.at;
        turboVec *= PLAYER_TURBO;
        forces.SetTurbo(turboVec, *xEntGetPos(this));
    }
}

void zMiniGameRatOnBallPlayer::UpdateUIMarker(bool onff)
{
    if (onff && !isAI) {
        if (!uiMarker)
            return;
        zEntEvent(uiMarker, eEventVisible);

        xVec3 worldPos = *xEntGetPos(this);
        xVec3 screenPos;
        globals.screen->world_to_screen(screenPos, worldPos);
        screenPos.x *= 620.0f;
        screenPos.y *= FB_YRES;

        uiMarker->current.x = screenPos.x;
        uiMarker->current.y = screenPos.y;
    }
    else if (uiMarker) {
        zEntEvent(uiMarker, eEventInvisible);
    }
}

void zMiniGameRatOnBallPlayer::UpdateUI(F32)
{
    for (S32 i = 0; i < 9; i++) {
        if (uiImage[i])
            zEntEvent(uiImage[i], eEventInvisible);
    }

    for (S32 i = 0; i < 3; i++) {
        if (uiStagesWon[i]) {
            if (GetStagesWon() > i)
                zEntEvent(uiStagesWon[i], eEventVisible);
            else
                zEntEvent(uiStagesWon[i], eEventInvisible);
        }
    }

    if (lives > 0 && uiImage[0]) zEntEvent(uiImage[0], eEventVisible);
    if (lives > 1 && uiImage[1]) zEntEvent(uiImage[1], eEventVisible);
    if (lives > 2 && uiImage[2]) zEntEvent(uiImage[2], eEventVisible);
    if (lives > 3 && uiImage[3]) zEntEvent(uiImage[3], eEventVisible);

    S32 active = GetActivePickup();
    S32 uiImageIdx = -1;
    switch (active) {
    case k_ZRATONBALL_PICKUP_ACCELERATE:
        uiImageIdx = 5;
        break;
    case k_ZRATONBALL_PICKUP_TURBO:
        uiImageIdx = 8;
        break;
    case k_ZRATONBALL_PICKUP_DECELERATE:
        uiImageIdx = 4;
        break;
    case k_ZRATONBALL_PICKUP_FREEZE_TRAP:
        uiImageIdx = 7;
        break;
    case k_ZRATONBALL_PICKUP_NO_TURBO:
        uiImageIdx = 6;
        break;
    }
    if (uiImageIdx >= 0 && uiImage[uiImageIdx])
        zEntEvent(uiImage[uiImageIdx], eEventVisible);
}

void zMiniGameRatOnBallPlayer::UpdateDead(F32)
{
}

void zMiniGameRatOnBallPlayer::StartUIMarker()
{
    markerTimer = 3.0f;
    UpdateUIMarker(true);
}

void zMiniGameRatOnBallPlayer::UpdateRespawningPause(F32 dt)
{
    respawnTimer -= dt;
    if (respawnTimer < 3.0f * PLAYER_FADE_PERCENT && respawnTimer + dt >= 3.0f * PLAYER_FADE_PERCENT)
        zMiniGameBase::GetGame()->SetRespawnPosition(&frame->mat);
    if (respawnTimer <= 0.0f) {
        forces.Reset(this);
        lifeState = k_ZRATONBALL_LIFE_ACTIVE;

        xSndGroupHandle soundGroupHandle = xSndMgrGetSoundGroup(xStrHash("SND_RESPAWN"));
        if (soundGroupHandle)
            xSndMgrPlay(soundGroupHandle, 0, xEntGetPos(this));
        if (!isAI)
            StartUIMarker();
    }
}

void zMiniGameRatOnBallPlayer::UpdateMarkerTimer(F32 dt)
{
    markerTimer -= dt;
    if (markerTimer <= 0.0f) {
        markerTimer = 0.0f;
        UpdateUIMarker(false);
    } else {
        UpdateUIMarker(true);
    }
}

void zMiniGameRatOnBallPlayer::UpdateActive(F32 dt)
{
    if (!isAI) {
        Update_Control();
        UpdateOrientation(dt);
    } else {
        ai.Update(dt);
    }

    UpdateTurbo(dt);

    forces.Update(this, &frame->mat, dt);
    forces.Apply(&frame->mat, dt);

    model->Anim->Single->CurrentSpeed = 2.0f;

    F32 arenaRadius = ((zMiniGameRatOnBall*)zMiniGameBase::GetGame())->GetArenaRadius();
    xVec3 vecToUs = *xEntGetPos(this);
    if (vecToUs.length() > arenaRadius + 1.0f) {
        xSndGroupHandle soundGroupHandle = xSndMgrGetSoundGroup(xStrHash("SND_OFF_EDGE"));
        if (soundGroupHandle)
            xSndMgrPlay(soundGroupHandle, 0, xEntGetPos(this));

        lives--;
        if (deathPGen) {
            deathPGen->asset->location.x = frame->mat.pos.x;
            deathPGen->asset->location.y = frame->mat.pos.y + 2.0f;
            deathPGen->asset->location.z = frame->mat.pos.z;
            deathPGen->activate(NULL);
            deathPGenTimer = 1.0f;
            deathPGenOn = true;
        }
        if (lives <= 0) {
            lifeState = k_ZRATONBALL_LIFE_DEAD;
            forces.Dead();
            UpdateMarkerTimer(10000.0f);
        } else {
            lifeState = k_ZRATONBALL_LIFE_RESPAWNING;
            respawnTimer = 3.0f;
        }
    }
}

void zMiniGameRatOnBallPlayer::Update(F32 dt)
{
    UpdateUI(dt);

    if (!globals.mgManager->GetCurrentGame()->ShouldUpdatePlayer()) {
        if (deathPGenOn && deathPGen) {
            deathPGen->deactivate(NULL);
            iprintf("deathPGen deactivated\n");
            deathPGenOn = false;
        }
        return;
    }

    zMiniGamePlayer::Update(dt);

    deathPGenTimer -= dt;
    if (deathPGenTimer <= 0.0f) {
        if (deathPGenOn && deathPGen) {
            deathPGen->deactivate(NULL);
            iprintf("deathPGen deactivated\n");
            deathPGenOn = false;
        }
    }

    switch (lifeState) {
    case k_ZRATONBALL_LIFE_RESPAWNING:
        UpdateRespawningPause(dt);
        break;
    case k_ZRATONBALL_LIFE_DEAD:
        UpdateDead(dt);
        break;
    case k_ZRATONBALL_LIFE_ACTIVE:
        UpdateMarkerTimer(dt);
        UpdateActive(dt);
        break;
    default:
        xASSERT_L(701, !"Unknown lifeState");
    }
}

void zMiniGameRatOnBallPlayer::EndUpdate(F32 dt)
{
    if (globals.mgManager->GetCurrentGame()->ShouldUpdatePlayer())
        zPlayer::DefaultEndUpdate(dt);
}

void zMiniGameRatOnBallPlayer::Render()
{
    if (!globals.mgManager->GetCurrentGame()->ShouldRenderPlayer()) {
        xEntHide(this);
        return;
    }

    if (lifeState == k_ZRATONBALL_LIFE_ACTIVE) {
        xModelSetScale(model, 1.0f);
        frame->mat.pos.y += 2.0f;
        model->Mat->pos.y += 2.0f;
        xEntShow(this);
        xEntRender(this);
        xShadowSimple_Add(simpShadow, this, 2.1f);

        if (ballModel) {
            xModelSetScale(ballModel, 1.0f);
            xVec3Copy((xVec3*)&ballModel->Mat->pos, &frame->mat.pos);
            ballModel->Mat->pos.y -= 1.0f;
            xModelRender(ballModel);
        }
    }
    else if (lifeState == k_ZRATONBALL_LIFE_RESPAWNING) {
        F32 scale;
        if (respawnTimer < 3.0f * PLAYER_FADE_PERCENT)
            scale = 1.0f - respawnTimer / (3.0f * PLAYER_FADE_PERCENT);
        else
            scale = (respawnTimer - 3.0f * (1.0f - PLAYER_FADE_PERCENT)) / (3.0f * PLAYER_FADE_PERCENT);
        if (scale > 0.0f) {
            xModelSetScale(model, scale);
            frame->mat.pos.y += 2.0f * scale;
            model->Mat->pos.y += 2.0f * scale;
            xEntShow(this);
            xEntRender(this);
            xShadowSimple_Add(simpShadow, this, 2.1f * scale);

            if (ballModel) {
                xModelSetScale(ballModel, scale);
                xVec3Copy((xVec3*)&ballModel->Mat->pos, &frame->mat.pos);
                ballModel->Mat->pos.y -= scale;
                xModelRender(ballModel);
            }
        }
    } else {
        xEntHide(this);
    }
}

void zMiniGameRatOnBallPlayer::SceneSetup()
{
    zPlayer::SceneSetup();
    Reset();
}

zUIImage* zMiniGameRatOnBallPlayer::FindUIObject(const char* prefix, const char* desc)
{
    char txt[MAX_STR_LEN];
    xASSERT_L(802, ( strlen( prefix ) + strlen( desc ) ) < MAX_STR_LEN);
    strcpy(txt, prefix);
    strcat(txt, desc);

    zUIImage* img = (zUIImage*)zSceneFindObject(xStrHash(txt));
    return img;
}

void zMiniGameRatOnBallPlayer::SceneSetupUI(const char* prefix)
{
    uiImage[0] = FindUIObject(prefix, "LIVES1");
    uiImage[1] = FindUIObject(prefix, "LIVES2");
    uiImage[2] = FindUIObject(prefix, "LIVES3");
    uiImage[3] = FindUIObject(prefix, "LIVES4");
    uiImage[4] = FindUIObject(prefix, "NODECELERATION");
    uiImage[5] = FindUIObject(prefix, "ACCELERATION");
    uiImage[6] = FindUIObject(prefix, "NOTURBO");
    uiImage[7] = FindUIObject(prefix, "FROZEN");
    uiImage[8] = FindUIObject(prefix, "TURBO");
    uiMarker = FindUIObject(prefix, "MARKER");

    uiStagesWon[0] = FindUIObject(prefix, "STAGEWON1");
    uiStagesWon[1] = FindUIObject(prefix, "STAGEWON2");
    uiStagesWon[2] = FindUIObject(prefix, "STAGEWON3");

    uiWinner = FindUIObject(prefix, "WINNER");
}

void zMiniGameRatOnBallPlayer::DisplayWinnerIcon(bool visible)
{
    if (uiWinner) {
        if (visible)
            zEntEvent(uiWinner, eEventVisible);
        else
            zEntEvent(uiWinner, eEventInvisible);
    }
}

void zMiniGameRatOnBallPlayer::SceneSetupBall(S32 idx)
{
    char* ballModelName[4] = { "ball_mg", "ball_B_mg", "ball_C_mg", "ball_D_mg" };
    xASSERT_L(845, idx < 4);

    U32 modelID = xStrHash(ballModelName[idx]);
    RpAtomic* imodel = (RpAtomic*)xSTFindAsset(modelID);
    if (imodel) {
        ballModel = xModelInstanceAlloc(imodel, NULL, 0);
        xASSERT_L(852, ballModel);
        xModelInstanceSetIDSafe_L(853, ballModel, modelID);
        xModelSetLightKit(ballModel, zEnvGetGlobalObjectLightKit(), 0.0f);
    }
}

void zMiniGameRatOnBallPlayer::SceneSetupParticles(S32 idx)
{
    char* pGenName[4] = { "P1_DEATH_SMOKE", "P2_DEATH_SMOKE", "P3_DEATH_SMOKE", "P4_DEATH_SMOKE" };
    char* entName[4] = { "PLAYER_01", "PLAYER_02", "PLAYER_03", "PLAYER_04" };
    xASSERT_L(862, idx < 4);

    U32 pGenID = xStrHash(pGenName[idx]);
    xBase* ent = zSceneFindObject(pGenID);
    if (ent)
        xASSERT_L(868, ent->baseType == eBaseTypeParticleGenerator);

    U32 entID = xStrHash(entName[idx]);
    deathPGen = (zParticleGeneratorEarthDust*)ent;
}

void zMiniGameRatOnBallPlayer::Reset()
{
    zMiniGamePlayer::Reset();
    forces.Reset(this);
    turboTimer = 0.0f;
    lives = 2;
    lifeState = k_ZRATONBALL_LIFE_ACTIVE;
    ai.Reset();
    flags |= k_XENT_NO_SHADOW;
    simpShadow->alpha = 127;
    deathPGenTimer = 0.0f;
    if (deathPGenOn)
        deathPGen->deactivate(NULL);
    deathPGenOn = false;
}

void zMiniGameRatOnBallPlayer::Exit()
{
    zPlayer::Exit();
}

void zMiniGameRatOnBallPlayer::Depenetrate(zMiniGameRatOnBallPlayer* awayFrom)
{
    xVec3 betweenVec = *xEntGetPos(awayFrom);
    betweenVec -= *xEntGetPos(this);
    if (betweenVec.dot(betweenVec) < 0.0001f)
        betweenVec.assign(1.0f, 0.0f, 0.0f);
    else
        betweenVec.normalize();

    betweenVec *= 1.0f;

    xVec3 betweenPos = *xEntGetPos(awayFrom);
    betweenPos += *xEntGetPos(this);
    betweenPos *= 0.5f;

    xVec3* pushPos = xEntGetPos(this);
    *pushPos = betweenPos;
    pushPos->Sub(betweenVec);

    pushPos = xEntGetPos(awayFrom);
    *pushPos = betweenPos;
    pushPos->Add(betweenVec);
}

void zMiniGameRatOnBallPlayer::ApplyPickup(S32 applyPickup, F32 activeTime)
{
    if (activePickupType != -1)
        return;

    switch (applyPickup) {
    case k_ZRATONBALL_PICKUP_LIFE:
        xASSERT_L(950, activeTime <= 0.f);
        lives++;
        if (lives > 4)
            lives = 4;
        break;
    case k_ZRATONBALL_PICKUP_TURBO:
        xASSERT_L(958, activeTime > 0.f);
        activePickupType = applyPickup;
        activePickupTimer = activeTime;
        turboTimer = 0.0f;
        break;
    case k_ZRATONBALL_PICKUP_NO_TURBO:
        xASSERT_L(965, activeTime > 0.f);
        activePickupType = applyPickup;
        activePickupTimer = activeTime;
        turboTimer = 0.0f;
        break;
    case k_ZRATONBALL_PICKUP_ACCELERATE:
    case k_ZRATONBALL_PICKUP_DECELERATE:
    case k_ZRATONBALL_PICKUP_FREEZE_TRAP:
        xASSERT_L(974, activeTime > 0.f);
        activePickupType = applyPickup;
        activePickupTimer = activeTime;
        break;
    case k_ZRATONBALL_PICKUP_FREEZE:
        for (S32 i = 0; i < CURPLAYERS.size(); i++) {
            if (CURPLAYERS[i] != this) {
                zMiniGameRatOnBallPlayer* otherPlayer = (zMiniGameRatOnBallPlayer*)CURPLAYERS[i];
                if (otherPlayer->IsActive()) {
                    otherPlayer->activePickupType = k_ZRATONBALL_PICKUP_FREEZE_TRAP;
                    otherPlayer->activePickupTimer = activeTime;
                }
            }
        }
        break;
    default:
        xASSERT_L(999, !"Unknown pickup type");
    }
}

void zMiniGameRatOnBallPlayer::AddStates(xAnimTable* table)
{
    xAnimTableNewState(table, "Idle01", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
}

#if DEBUG || RELEASE
void zMiniGameRatOnBallPlayer::SetupTweaks()
{
    char prefix[128];

    xTWEAK_BOOL("MiniGame|Rob|Show|showVelocity", &showVelocity, NULL, NULL, 0);
    xTWEAK_BOOL("MiniGame|Rob|Show|showStickVec", &showStickVec, NULL, NULL, 0);
    xTWEAK_BOOL("MiniGame|Rob|Show|showTurboVec", &showTurboVec, NULL, NULL, 0);
    xTWEAK_BOOL("MiniGame|Rob|Show|showCollisionVec", &showCollisionVec, NULL, NULL, 0);
    xTWEAK_BOOL("MiniGame|Rob|Show|showArenaTiltVec", &showArenaTiltVec, NULL, NULL, 0);

    sprintf(prefix, "MiniGame|Rob|");
    xAUTOTWEAK_VAR(prefix, PLAYER_FADE_PERCENT, 0.001f, 1.0f, NULL, NULL, 0, true);
}
#endif

void zMiniGameRatOnBallAI::Init(zMiniGameRatOnBallPlayer* inPlayer)
{
    target = NULL;
    reevaluateTargetTimer = 0.0f;
    ourPlayer = inPlayer;
}

void zMiniGameRatOnBallAI::Reset()
{
    target = NULL;
    reevaluateTargetTimer = 0.0f;

    aiTurboDistance = 2.0f * xurand() + 1.0f;

    aiTurboAngle = 1.0f - 0.75f * xurand();
    if (aiTurboAngle > 0.75f)
        aiTurboAngle = 0.75f;
    aiTurboChance = 0.6f * xurand() + 0.2f;
}

void zMiniGameRatOnBallAI::ReevaluateTarget()
{
    zMiniGameRatOnBallPlayer* tlist[4];
    S32 total = 0;

    for (S32 i = 0; i < CURPLAYERS.size(); i++) {
        zMiniGameRatOnBallPlayer* testTarget = (zMiniGameRatOnBallPlayer*)CURPLAYERS[i];
        if (testTarget != ourPlayer) {
            if (testTarget->IsActive())
                tlist[total++] = testTarget;
        }
    }

    if (total <= 0) {
        target = NULL;
        return;
    }

    S32 idx = xrand_RandomInt32() % total;
    target = tlist[idx];

    reevaluateTargetTimer = xrand_RandomFloatRange(0.2f, 2.0f);
}

void zMiniGameRatOnBallAI::Update(F32 dt)
{
    reevaluateTargetTimer -= dt;
    if (reevaluateTargetTimer <= 0.0f || !target || !target->IsActive())
        ReevaluateTarget();

    xVec3 targetPos;
    targetPos.assign(0.0f, 0.0f, 0.0f);
    if (target)
        targetPos = *xEntGetPos(target);

    F32 arenaRadius = ((zMiniGameRatOnBall*)zMiniGameBase::GetGame())->GetArenaRadius();
    F32 arenaBufferRadius = ((zMiniGameRatOnBall*)zMiniGameBase::GetGame())->GetArenaBufferRadius();
    F32 distFromCenter = targetPos.length();
    F32 innerArena = arenaRadius - arenaBufferRadius;
    if (distFromCenter > 0.0f && distFromCenter > innerArena) {
        targetPos.normalize();
        targetPos *= innerArena;
    }

    xVec3 toTargetVec = targetPos;
    toTargetVec.Sub(*xEntGetPos(ourPlayer));
    if (toTargetVec.dot(toTargetVec) < EPSILON)
        toTargetVec.assign(1.0f, 0.0f, 0.0f);
    F32 distToTarget = toTargetVec.normalize();

    F32 angleDiff = GetAngleDiff(&ourPlayer->frame->mat.at, &toTargetVec);
    ApplyAngleDiff(&ourPlayer->frame->mat, angleDiff, dt, PLAYER_TURN_SPEED);

    if (target && distToTarget <= aiTurboDistance) {
        if (toTargetVec.dot(ourPlayer->frame->mat.at) >= aiTurboAngle && xurand() < aiTurboChance)
            ourPlayer->UseAITurbo();
    }
}
