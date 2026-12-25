#include "xCommon.h"
#include "zMiniGameRatOnBall.h"

#include "xEntMotion.h"
#include "xHud.h"
#include "zEvent.h"
#include "zGlobals.h"
#include "zMiniGameRatOnBallPlayer.h"
#include "zOtherAsset.h"
#include "zScene.h"
#include "zShrapnel.h"
#include "zUIController.h"
#include "zUIImage.h"

struct zRoBPlayerCollision
{
    zMiniGameRatOnBallPlayer* ballA;
    zMiniGameRatOnBallPlayer* ballB;
    xVec3 normal;
};

namespace
{
    xTWEAKABLE F32 ZTACCEL = 0.3f;
    xTWEAKABLE F32 ZTDEPTH = 0.4f;
    xTWEAKABLE F32 RING_RADIUS = 1.0f;
    const U32 READY_TEX_IDS[3] = {
        xStrHash("HUD_ready_mg"),
        xStrHash("HUD_steady_mg"),
        xStrHash("HUD_go_mg")
    };
}

zMiniGameRatOnBall::zMiniGameRatOnBall(zMiniGameAsset* a) : zMiniGameBase(a)
{
    gameType = MG_GAMETYPE_RATONBALL;
}

void zMiniGameRatOnBall::CreatePlayers(xDynAsset*)
{
}

void zMiniGameRatOnBall::Init(xBase& data, xDynAsset& asset, size_t asset_size)
{
    if (globals.mgManager->IsMiniGameRunning()) {
        xASSERT_FMT_L(49, 0, "Currently we only support 1 mini game per scene");
        return;
    }

    xDynAssetValidate_L(53, asset, asset_size, zMiniGameAssetRatOnBall, ZMINIGAME_TYPE_PREFIX ":RatOnBallConfig");
    zMiniGameRatOnBall* instance = new (&data) zMiniGameRatOnBall((zMiniGameAsset*)&asset);
    if (instance)
        globals.mgManager->RegisterMiniGame(instance);
    else
        xASSERT_FMT_L(59, 0, "Failed to create mini game instance");
}

void zMiniGameRatOnBall::StageSetup(U32 stageID, bool resetTypes)
{
    currentStage = (zMiniGameAssetRatOnBallStage*)xSTFindAsset(stageID);
    xASSERT_L(66, currentStage);

    xGroup* pickupSpawnGroup = (xGroup*)zSceneFindObject(currentStage->pickupSpawnGroupID);
    xASSERT_L(71, pickupSpawnGroup);
    pickups.Setup(pickupSpawnGroup, 2.0f, 10.0f, resetTypes);

    stageTimer = currentStage->timeLimit;

    if (xrand_RandomInt32() & 1)
        tiltState = k_ZRATONBALL_TILT_NEGATIVE;
    else
        tiltState = k_ZRATONBALL_TILT_POSITIVE;
    tiltTimer = 7.0f;
    zT = 0.0f;
    activeSlices = NUM_ONION_SLICES;
    dropTimer = 2.5f;
    for (S32 i = 0; i < NUM_ONION_SLICES; i++) {
        if (onionSlice[i].ent)
            xEntReset(onionSlice[i].ent);
        onionSlice[i].state = ezMGOS_On;
    }

    pickups.Reset();
    for (S32 i = 0; i < CURPLAYERS.size(); i++) {
        zMiniGameRatOnBallPlayer* player = (zMiniGameRatOnBallPlayer*)CURPLAYERS[i];
        player->Reset();
        player->UpdateUI(0.0f);
    }
}

void zMiniGameRatOnBall::SceneSetup()
{
    displayInstructions = true;
    displayInstructionsTimer = 5.0f;

    zMiniGameBase::SceneSetup();

    gameConfig = (zMiniGameAssetRatOnBall*)asset;
    xASSERT_L(113, gameConfig);

    U32 dispID = gameConfig->dispatcherID;
    dispatcher = zSceneFindObject(dispID);

    msgImage = (zUIImage*)zSceneFindObject(xStrHash("UI_MSG_IMAGE"));
    uiYouLose = (zUIImage*)zSceneFindObject(xStrHash("UI_LOST"));
    StageSetup(gameConfig->firstStageID, true);

    pickups.AddType(k_ZRATONBALL_PICKUP_LIFE, 0.5f, 0.0f, xStrHash("PU_life_mg"), xStrHash("SND_CHEESE"));
    pickups.AddType(k_ZRATONBALL_PICKUP_ACCELERATE, 0.5f, 5.0f, xStrHash("PU_accelerate_mg"), xStrHash("SND_CHILI"));
    pickups.AddType(k_ZRATONBALL_PICKUP_FREEZE, 0.5f, 5.0f, xStrHash("PU_freeze_mg"), xStrHash("SND_ICE"));
    pickups.AddType(k_ZRATONBALL_PICKUP_TURBO, 0.5f, 5.0f, xStrHash("PU_turbo_mg"), xStrHash("SND_TURBO"));
    pickups.AddType(k_ZRATONBALL_PICKUP_DECELERATE, 0.5f, 5.0f, xStrHash("PU_decelerate_mg"), xStrHash("SND_BANANA"));
    pickups.AddType(k_ZRATONBALL_PICKUP_FREEZE_TRAP, 0.5f, 5.0f, xStrHash("PU_freeze_trap_mg"), xStrHash("SND_TRAP"));
    pickups.AddType(k_ZRATONBALL_PICKUP_NO_TURBO, 0.5f, 5.0f, xStrHash("PU_noturbo_mg"), xStrHash("SND_ROCKET"));

    xASSERT_L(132, CURPLAYERS.size() == 4);
    ((zMiniGameRatOnBallPlayer*)CURPLAYERS[0])->SceneSetupUI("UI_P1_");
    ((zMiniGameRatOnBallPlayer*)CURPLAYERS[1])->SceneSetupUI("UI_P2_");
    ((zMiniGameRatOnBallPlayer*)CURPLAYERS[2])->SceneSetupUI("UI_P3_");
    ((zMiniGameRatOnBallPlayer*)CURPLAYERS[3])->SceneSetupUI("UI_P4_");

    for (S32 i = 0; i < CURPLAYERS.size(); i++) {
        ((zMiniGameRatOnBallPlayer*)CURPLAYERS[i])->SceneSetupBall(i);
        ((zMiniGameRatOnBallPlayer*)CURPLAYERS[i])->SceneSetupParticles(i);
    }

    for (S32 i = 0; i < NUM_ONION_SLICES; i++) {
        char onionName[64];
        sprintf(onionName, "ONION_OBJ_%d", i);
        onionSlice[i].ent = (xEnt*)zSceneFindObject(xStrHash(onionName));
        onionSlice[i].state = ezMGOS_On;
    }

    StageSetup(gameConfig->firstStageID, false);

    stageWinner = gameWinner = NULL;
    gameWinnerIdx = stageWinnerIdx = -1;
}

void zMiniGameRatOnBall::PlayerCollisions(F32)
{
    zRoBPlayerCollision col[16];
    S32 totalCol = 0;
    bool skipTest[MAX_PLAYERS_PER_SCENE][MAX_PLAYERS_PER_SCENE];

    for (S32 i = 0; i < MAX_PLAYERS_PER_SCENE; i++)
        for (S32 j = 0; j < MAX_PLAYERS_PER_SCENE; j++)
            skipTest[i][j] = false;

    for (S32 a = 0; a < CURPLAYERS.size(); a++) {
        for (S32 b = 0; b < CURPLAYERS.size(); b++) {
            if (a == b) continue;
            if (skipTest[a][b]) continue;
            if (skipTest[b][a]) continue;

            zMiniGameRatOnBallPlayer* ballA = (zMiniGameRatOnBallPlayer*)CURPLAYERS[a];
            zMiniGameRatOnBallPlayer* ballB = (zMiniGameRatOnBallPlayer*)CURPLAYERS[b];

            if (!ballA->IsActive()) continue;
            if (!ballB->IsActive()) continue;

            xVec3 ballPosA = *xEntGetPos(CURPLAYERS[a]);
            xVec3 ballPosB = *xEntGetPos(CURPLAYERS[b]);

            xVec3 distVec = ballPosA;
            distVec -= ballPosB;

            F32 dist = distVec.length() - 2.0f;

            if (dist < EPSILON) {
                if (distVec.dot(distVec) < EPSILON)
                    distVec.assign(1.0f, 0.0f, 0.0f);
                else
                    distVec.normalize();

                F32 relativeVelocity = distVec.dot(ballA->GetForces()->GetVelocity());

                if (relativeVelocity < 0.0f) {
                    col[totalCol].ballA = ballA;
                    col[totalCol].ballB = ballB;
                    col[totalCol].normal = distVec;
                    totalCol++;

                    skipTest[a][b] = true;
                    skipTest[b][a] = true;
                }
            }
        }
    }

    zRoBPlayerCollision* contact = col;
    for (S32 i = 0; i < totalCol; i++, contact++) {
        zMiniGameRatOnBallPlayer* ball = contact->ballA;

        F32 VdotN = contact->normal.dot(ball->GetForces()->GetVelocity());
        xVec3 Vn = contact->normal;
        Vn *= VdotN;

        xVec3 Vt = ball->GetForces()->GetVelocity();
        Vt -= Vn;

        xVec3 Vn1 = Vn;
        Vn1 *= 0.2f;

        xVec3 btravel = Vt;
        btravel -= Vn1;
        ball->GetForces()->SetCollisionVec(btravel);

        zMiniGameRatOnBallPlayer* ball2 = contact->ballB;

        Vn1 = Vn;
        Vn1 *= 0.8f;

        xVec3 btravel2 = ball2->GetForces()->GetVelocity();
        btravel2 += Vn1;
        ball2->GetForces()->SetCollisionVec(btravel2);

        ball->Depenetrate(ball2);

        xSndGroupHandle soundGroupHandle = xSndMgrGetSoundGroup(xStrHash("SND_COLLISION"));
        if (soundGroupHandle)
            xSndMgrPlay(soundGroupHandle, 0, xEntGetPos(ball));
        ball->Rumble(1);
        ball2->Rumble(1);
    }
}

void zMiniGameRatOnBall::GetOnionY(xVec3* inPos)
{
    xMat3x3 mat;
    xMat3x3Copy(&mat, (xMat3x3*)onionSlice[0].ent->model->Mat);

    xVec3 v1, v2, v3, v4;
    v1 = mat.right;
    v2 = mat.right;
    v2 += mat.at;
    v3 = mat.right;
    v3.negate();
    v3 += mat.at;
    v4 = mat.right;
    v4.negate();

    F32 A = v1.y * (v2.z - v3.z) + v2.y * (v3.z - v1.z) + v3.y * (v1.z - v2.z);
    F32 B = v1.z * (v2.x - v3.x) + v2.z * (v3.x - v1.x) + v3.z * (v1.x - v2.x);
    F32 C = v1.x * (v2.y - v3.y) + v2.x * (v3.y - v1.y) + v3.x * (v1.y - v2.y);
    F32 D = -v1.x * (v2.y * v3.z - v3.y * v2.z) - v2.x * (v3.y * v1.z - v1.y * v3.z) - v3.x * (v1.y * v2.z - v2.y * v1.z);

    F32 xd = 0.0f, yd = -1.0f, zd = 0.0f;

    F32 x0 = inPos->x, y0 = 10.0f + inPos->y, z0 = inPos->z;

    F32 top = A * x0;
    top += B * y0;
    top += C * z0;
    top += D;
    top = -top;

    F32 bot = A * xd;
    bot += B * yd;
    bot += C * zd;

    F32 t = top / bot;
    if (t > 0.0f)
        inPos->y -= t - 10.0f;
}

void zMiniGameRatOnBall::OnionCollisions(F32)
{
    for (S32 i = 0; i < CURPLAYERS.size(); i++) {
        xMat3x3 mat;
        xMat3x3Copy(&mat, (xMat3x3*)onionSlice[0].ent->model->Mat);

        xVec3 v1, v2, v3, v4;
        v1 = mat.right;
        v2 = mat.right;
        v2 += mat.at;
        v3 = mat.right;
        v3.negate();
        v3 += mat.at;
        v4 = mat.right;
        v4.negate();

        F32 A = v1.y * (v2.z - v3.z) + v2.y * (v3.z - v1.z) + v3.y * (v1.z - v2.z);
        F32 B = v1.z * (v2.x - v3.x) + v2.z * (v3.x - v1.x) + v3.z * (v1.x - v2.x);
        F32 C = v1.x * (v2.y - v3.y) + v2.x * (v3.y - v1.y) + v3.x * (v1.y - v2.y);
        F32 D = -v1.x * (v2.y * v3.z - v3.y * v2.z) - v2.x * (v3.y * v1.z - v1.y * v3.z) - v3.x * (v1.y * v2.z - v2.y * v1.z);

        F32 xd = 0.0f, yd = -1.0f, zd = 0.0f;

        xVec3* ourPos = (xVec3*)xEntGetPos(CURPLAYERS[i]);
        F32 x0 = ourPos->x, y0 = 10.0f + ourPos->y, z0 = ourPos->z;

        F32 top = A * x0;
        top += B * y0;
        top += C * z0;
        top += D;
        top = -top;

        F32 bot = A * xd;
        bot += B * yd;
        bot += C * zd;

        F32 t = top / bot;
        if (t > 0.0f) {
            ourPos->y -= t - 10.0f;
            CURPLAYERS[i]->frame->mat.pos.y = ourPos->y;
            CURPLAYERS[i]->model->Mat->pos.y = ourPos->y;
        }
    }
}

void zMiniGameRatOnBall::TiltStageUpdate(F32 dt)
{
    tiltTimer -= dt;
    if (tiltTimer <= 0.0f) {
        tiltTimer = 7.0f;
        tiltState = xrand_RandomInt32() % 3;
    }

    F32 accel = dt * ZTACCEL;
    switch (tiltState) {
    case k_ZRATONBALL_TILT_NEGATIVE:
        zT -= accel;
        if (zT < -1.0f)
            zT = -1.0f;
        break;

    case k_ZRATONBALL_TILT_LEVEL:
        zT += -(accel * zT);
        break;

    case k_ZRATONBALL_TILT_POSITIVE:
        zT += accel;
        if (zT > 1.0f)
            zT = 1.0f;
        break;

    default:
        xASSERT_L(433, !"Unknown tilt state");
    }
}

void zMiniGameRatOnBall::DropStageUpdate(F32 dt)
{
    dropTimer -= dt;
    if (dropTimer <= 0.0f) {
        dropTimer = 2.5f;
        if (activeSlices > 1) {
            activeSlices--;
            onionSlice[activeSlices].state = ezMGOS_Shaking;
            onionSlice[activeSlices].stateTimer = 1.5f;

            xSndGroupHandle soundGroupHandle = xSndMgrGetSoundGroup(xStrHash("SND_RINGWARN"));
            if (soundGroupHandle)
                xSndMgrPlay(soundGroupHandle, 0, xEntGetPos(onionSlice[activeSlices].ent));
        }
    }

    for (S32 i = 0; i < NUM_ONION_SLICES; i++) {
        switch (onionSlice[i].state) {
        case ezMGOS_On:
            xEntShow(onionSlice[i].ent);
            break;

        case ezMGOS_Shaking:
        {
            xVec3* pos = (xVec3*)xEntGetPos(onionSlice[i].ent);
            pos->y += 0.075f * xurand() + -0.05f;

            onionSlice[i].stateTimer -= dt;
            if (onionSlice[i].stateTimer <= 0.0f) {
                onionSlice[i].stateTimer = 10.0f;
                onionSlice[i].state = ezMGOS_Dropping;

                xSndGroupHandle soundGroupHandle = xSndMgrGetSoundGroup(xStrHash("SND_RINGFALL"));
                if (soundGroupHandle)
                    xSndMgrPlay(soundGroupHandle, 0, xEntGetPos(onionSlice[i].ent));
            }
            break;
        }

        case ezMGOS_Dropping:
        {
            xVec3* pos = (xVec3*)xEntGetPos(onionSlice[i].ent);
            pos->y -= 35.0f * dt;

            onionSlice[i].stateTimer -= dt;
            if (onionSlice[i].stateTimer <= 0.0f)
                onionSlice[i].state = ezMGOS_Off;
            break;
        }
        case ezMGOS_Off:
            xEntHide(onionSlice[i].ent);
            break;

        default:
            xASSERT_L(506, !"Unknown onion slice state");
        }
    }
}

void zMiniGameRatOnBall::ShowRatsAndHUD()
{
    for (S32 i = 0; i < CURPLAYERS.size(); i++) {
        zMiniGameRatOnBallPlayer* player = (zMiniGameRatOnBallPlayer*)CURPLAYERS[i];
        player->StartUIMarker();
        player->UpdateUI(0.0f);
        player->UpdateMarkerTimer(0.0f);
    }
}

void zMiniGameRatOnBall::GameStartEnter()
{
    ShowRatsAndHUD();

    for (S32 i = 0; i < CURPLAYERS.size(); i++) {
        zMiniGameRatOnBallPlayer* pplayer = (zMiniGameRatOnBallPlayer*)CURPLAYERS[i];
        pplayer->GameStartReset();
    }

    if (displayInstructions) {
        zUIController* uic = (zUIController*)zSceneFindObject(xStrHash("MG_INST_TEXTBOX"));
        if (uic)
            zEntEvent(uic, eEventVisible);
    }
}

void zMiniGameRatOnBall::GameStartUpdate(F32 dt)
{
    if (displayInstructions) {
        displayInstructionsTimer -= dt;
        if (displayInstructionsTimer <= 0.0f) {
            displayInstructions = false;
            SwitchGameState(GAMESTATE_STAGE_START);

            zUIController* uic = (zUIController*)zSceneFindObject(xStrHash("MG_INST_TEXTBOX"));
            if (uic)
                zEntEvent(uic, eEventInvisible);
        }
    } else {
        SwitchGameState(GAMESTATE_STAGE_START);
    }

    OnionCollisions(1.0f / 60.0f);
}

void zMiniGameRatOnBall::ReadySteadyGo()
{
    prepScreenTimer = 1.5f;
    prepScreenTexIdx = 0;
    msgImage->SetTexture(READY_TEX_IDS[prepScreenTexIdx]);
    zEntEvent(msgImage, eEventVisible, 0.0f);

    xSndGroupHandle soundGroupHandle = xSndMgrGetSoundGroup(xStrHash("SND_READY"));
    if (soundGroupHandle)
        xSndMgrPlay(soundGroupHandle, 0, NULL);
}

void zMiniGameRatOnBall::StageStartEnter()
{
    ReadySteadyGo();

    OnionCollisions(1.0f / 60.0f);
}

void zMiniGameRatOnBall::StageStartUpdate(F32 dt)
{
    prepScreenTimer -= dt;
    if (prepScreenTimer <= 0.0f) {
        prepScreenTexIdx++;
        if (prepScreenTexIdx == (S32)ARRAY_LENGTH(READY_TEX_IDS)) {
            zEntEvent(msgImage, eEventInvisible, 0.0f);
            SwitchGameState(GAMESTATE_GAME_PLAY);
        } else {
            if (prepScreenTexIdx == 1) {
                xSndGroupHandle soundGroupHandle = xSndMgrGetSoundGroup(xStrHash("SND_STEADY"));
                if (soundGroupHandle)
                    xSndMgrPlay(soundGroupHandle, 0, NULL);
            } else {
                xSndGroupHandle soundGroupHandle = xSndMgrGetSoundGroup(xStrHash("SND_GO"));
                if (soundGroupHandle)
                    xSndMgrPlay(soundGroupHandle, 0, NULL);
            }
            msgImage->SetTexture(READY_TEX_IDS[prepScreenTexIdx]);
            prepScreenTimer = 1.5f;
        }
    }

    OnionCollisions(1.0f / 60.0f);
}

bool zMiniGameRatOnBall::TestStageWinConditions(F32)
{
    S32 totalAlive = 0;
    bool humanAlive = false;
    for (S32 i = 0; i < CURPLAYERS.size(); i++) {
        zMiniGameRatOnBallPlayer* player = (zMiniGameRatOnBallPlayer*)CURPLAYERS[i];
        if (player->IsStageDead()) continue;

        totalAlive++;
        if (player->IsAI()) continue;

        humanAlive = true;
        stageWinner = player;
        stageWinnerIdx = i;
    }

    if (humanAlive) {
        if (totalAlive == 1)
            return true;
    }
    stageWinner = NULL;
    stageWinnerIdx = -1;
    return false;
}

bool zMiniGameRatOnBall::TestGameWinConditions(F32)
{
    for (S32 i = 0; i < CURPLAYERS.size(); i++) {
        zMiniGameRatOnBallPlayer* player = (zMiniGameRatOnBallPlayer*)CURPLAYERS[i];
        if (player->IsAI()) continue;
        if (player->GetStagesWon() > 3) {
            gameWinner = player;
            gameWinnerIdx = i;
            return true;
        }
    }

    gameWinner = NULL;
    gameWinnerIdx = -1;
    return false;
}

bool zMiniGameRatOnBall::TestStageLoseConditions(F32)
{
    bool humanAlive = false;
    for (S32 i = 0; i < CURPLAYERS.size(); i++) {
        zMiniGameRatOnBallPlayer* player = (zMiniGameRatOnBallPlayer*)CURPLAYERS[i];
        if (!player->IsAI() && !player->IsStageDead())
            return false;
    }

    return true;
}

void zMiniGameRatOnBall::GamePlayEnter()
{
    for (S32 i = 0; i < CURPLAYERS.size(); i++) {
        zMiniGameRatOnBallPlayer* player = (zMiniGameRatOnBallPlayer*)CURPLAYERS[i];
        player->StartUIMarker();
    }
}

void zMiniGameRatOnBall::GamePlayUpdate(F32 dt)
{
#if DEBUG
    zPad* pad = CURPLAYERS[0]->GetPad();
    if (pad && pad->On(k_XPAD_C)) {
        for (S32 i = 0; i < CURPLAYERS.size(); i++) {
            zMiniGameRatOnBallPlayer* player = (zMiniGameRatOnBallPlayer*)CURPLAYERS[i];
            player->DebugHacks();
        }
    }
#endif

    switch (currentStage->stageType) {
    case k_ZRATONBALL_STAGE_PLAIN:
        break;

    case k_ZRATONBALL_STAGE_TILT:
        TiltStageUpdate(dt);
        break;
    case k_ZRATONBALL_STAGE_DROP:
        DropStageUpdate(dt);
        break;
    case k_ZRATONBALL_STAGE_TILT_DROP:
        TiltStageUpdate(dt);
        DropStageUpdate(dt);
        break;
    default:
        xASSERT_L(751, !"Unknown stage type");
    }

    F32 zAngle = ZTDEPTH * isin(zT);
    xMat3x3 rotMat;
    xMat3x3Euler(&rotMat, 0.0f, 0.0f, zAngle);
    for (S32 i = 0; i < NUM_ONION_SLICES; i++) {
        xMat3x3Copy((xMat3x3*)onionSlice[i].ent->model->Mat, &rotMat);
    }
    xVec3 tilt = rotMat.up;
    tilt.y = 0.0f;
    for (S32 i = 0; i < CURPLAYERS.size(); i++) {
        ((zMiniGameRatOnBallPlayer*)CURPLAYERS[i])->GetForces()->SetArenaTiltVec(tilt, dt);
    }

    PlayerCollisions(dt);
    OnionCollisions(dt);

    pickups.Update(dt);

    xVec3* pickupPos = pickups.GetAvailablePos();
    F32 dist2 = pickupPos->dot(*pickupPos);
    F32 arenaRadius = GetArenaRadius();
    if (dist2 > xsqr(arenaRadius)) {
        pickupPos->normalize();
        arenaRadius *= 0.5f;
        pickupPos->x *= arenaRadius;
        pickupPos->y *= arenaRadius;
        pickupPos->z *= arenaRadius;
    }

    GetOnionY(pickups.GetAvailablePos());

    for (S32 i = 0; i < CURPLAYERS.size(); i++) {
        S32 grabbedPickup;
        if (pickups.Test((xVec3*)xEntGetPos(CURPLAYERS[i]), 3.0f, &grabbedPickup))
            ((zMiniGamePlayer*)CURPLAYERS[i])->ApplyPickup(grabbedPickup, pickups.GetActiveTime(grabbedPickup));
    }

    stageEndSetupStage = 0;
    if (TestStageWinConditions(dt)) {
        xASSERT_L(814, stageWinner);
        stageWinner->StageWon();
        if (TestGameWinConditions(dt)) {
            stageEndState = k_ZRATONBALL_END_GAME_WON;
            SwitchGameState(GAMESTATE_STAGE_END);
        } else {
            if (currentStage->nextStageID)
                stageEndSetupStage = currentStage->nextStageID;
            else
                stageEndSetupStage = currentStage->id;

            stageEndState = k_ZRATONBALL_END_STAGE_WON;
            SwitchGameState(GAMESTATE_STAGE_END);
        }
    }
    else if (TestStageLoseConditions(dt)) {
        stageEndSetupStage = gameConfig->firstStageID;
        stageEndState = k_ZRATONBALL_END_STAGE_LOST;
        SwitchGameState(GAMESTATE_STAGE_END);

        for (S32 i = 0; i < CURPLAYERS.size(); i++) {
            ((zMiniGameRatOnBallPlayer*)CURPLAYERS[i])->GameStartReset();
        }
    }
}

void zMiniGameRatOnBall::StageEndEnter()
{
    stageEndTimer = 5.0f;

    switch (stageEndState) {
    case k_ZRATONBALL_END_STAGE_WON:
        stageWinner->DisplayWinnerIcon(true);
        break;

    case k_ZRATONBALL_END_GAME_WON:
        stageWinner->DisplayWinnerIcon(true);
        break;

    case k_ZRATONBALL_END_STAGE_LOST:
        xASSERT_L(866, uiYouLose);
        zEntEvent(uiYouLose, eEventVisible);
        break;

    default:
        xASSERT_L(871, !"Unknown state");
    }
}

void zMiniGameRatOnBall::StageEndExit()
{
    for (S32 i = 0; i < CURPLAYERS.size(); i++) {
        ((zMiniGameRatOnBallPlayer*)CURPLAYERS[i])->DisplayWinnerIcon(false);
    }
    xASSERT_L(882, uiYouLose);
    zEntEvent(uiYouLose, eEventInvisible);

    if (stageEndSetupStage) {
        StageSetup(stageEndSetupStage, false);
        stageEndSetupStage = 0;
    }

    tiltTimer = 7.0f;
    zT = 0.0f;
    activeSlices = NUM_ONION_SLICES;
}

void zMiniGameRatOnBall::StageEndUpdate(F32 dt)
{
    OnionCollisions(1.0f / 60.0f);

    stageEndTimer -= dt;
    if (stageEndTimer <= 0.0f) {
        switch (stageEndState) {
        case k_ZRATONBALL_END_STAGE_WON:
            SwitchGameState(GAMESTATE_STAGE_START);
            break;

        case k_ZRATONBALL_END_GAME_WON:
            SwitchGameState(GAMESTATE_GAME_END);
            break;

        case k_ZRATONBALL_END_STAGE_LOST:
            SwitchGameState(GAMESTATE_GAME_END);
            break;

        default:
            xASSERT_L(920, !"Unknown state");
        }
    }
}

void zMiniGameRatOnBall::GameEndEnter()
{
    zEntEvent(dispatcher, eEventMiniGameEnd, 0.0f);
}

void zMiniGameRatOnBall::GameEndUpdate(F32)
{
    OnionCollisions(1.0f / 60.0f);
}

void zMiniGameRatOnBall::Render()
{
    pickups.Render();
}

void zMiniGameRatOnBall::Reset()
{
    SwitchGameState(GAMESTATE_GAME_START);
}

void zMiniGameRatOnBall::SetRespawnPosition(xMat4x3* mat)
{
    xGroup* grp = (xGroup*)zSceneFindObject(gameConfig->playerSpawnGroupID);
    xASSERT_L(950, grp);

    pointer_asset* pointer = (pointer_asset*)xGroupGetAnyRandomPtr(grp);
    xASSERT_L(953, pointer);
    xMat3x3Euler(mat, pointer->yaw, pointer->pitch, pointer->roll);
    mat->pos = pointer->loc;
}

F32 zMiniGameRatOnBall::GetArenaRadius()
{
    F32 arenaRadius[NUM_ONION_SLICES] = {
        4.7f,
        6.8f,
        8.15f,
        9.5f,
        11.0f,
        12.2f,
        13.6f
    };

    F32 radius = arenaRadius[activeSlices - 1];
    return radius;
}

F32 zMiniGameRatOnBall::GetArenaBufferRadius()
{
    return 2.0f;
}

#if DEBUG || RELEASE
void zMiniGameRatOnBall::AddTweaks(const char* prefix)
{
    xAUTOTWEAK(prefix, "|RoB|ZTACCEL", &ZTACCEL, -1000.0f, 1000.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "|RoB|ZTDEPTH", &ZTDEPTH, -1000.0f, 1000.0f, NULL, NULL, 0, false);

    xAUTOTWEAK(prefix, "|RoB|Radius", &RING_RADIUS, -1000.0f, 1000.0f, NULL, NULL, 0, false);
}
#endif
