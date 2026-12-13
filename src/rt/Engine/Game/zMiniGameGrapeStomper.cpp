#include "xCommon.h"
#include "zMiniGameGrapeStomper.h"

#include "xAnim.h"
#include "xDecal.h"
#include "xGroup.h"
#include "xMath.h"
#include "xRand.h"
#include "xSndMgr.h"
#include "xString.h"
#include "xstransvc.h"
#include "zEvent.h"
#include "zGlobals.h"
#include "zMiniGameGrapeStomperPlayer.h"
#include "zMiniGameManager.h"
#include "zScene.h"
#include "zShrapnel.h"
#include "zTextBox.h"
#include "zUIImage.h"

#include <stdio.h>

#define NUM_DECAL_TEXTURES 3 // GUESSED NAME

namespace
{
    const U32 P1_STATS_BOX_ID = xStrHash("P1 STATS");
    const U32 P2_STATS_BOX_ID = xStrHash("P2 STATS");
    const U32 TIMER_BOX_ID = xStrHash("TIMER TEXT");
    const U32 RESULT_IMG_ID = xStrHash("RESULT IMAGE");
    const U32 WIN_TEX_ID = xStrHash("HUD_win");
    const U32 P1_WIN_TEX_ID = xStrHash("HUD_win_02");
    const U32 P2_WIN_TEX_ID = xStrHash("HUD_win_01");
    const U32 LOSE_TEX_ID = xStrHash("HUD_lose");
    const U32 TIE_TEX_ID = xStrHash("HUD_tie");
    const U32 DECAL_OWNER_ID = xStrHash("zMiniGameGrapeStomper");
    const U32 RSCREEN_DECAL_TEX_IDS[MAX_PLAYERS_PER_SCENE][NUM_DECAL_TEXTURES] = {
        { xStrHash("dirt_splat_mg"), xStrHash("dirt_splat_B_mg"), xStrHash("dirt_splat_C_mg") },
        { xStrHash("soap_splat_mg"), xStrHash("soap_splat_B_mg"), xStrHash("soap_splat_C_mg") }
    };

    const xDecal::curve_node decalCurve[3] = {
        { 0.0f, { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f } },
        { 0.5f, { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f } },
        { 1.0f, { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f } },
    };

    const U32 READY_TEX_IDS[NUM_PREP_STAGES] = {
        xStrHash("HUD_ready_mg"),
        xStrHash("HUD_steady_mg"),
        xStrHash("HUD_go_mg")
    };

    const U32 READY_SFX_ID = xStrHash("READY_SGRP");
    const U32 STEADY_SFX_ID = xStrHash("STEADY_SGRP");
    const U32 GO_SFX_ID = xStrHash("GO_SGRP");
    const U32 SUCCESS_SFX_ID = xStrHash("SUCCESS_SGRP");
    const U32 SQUISH_SFX_ID = xStrHash("SQUISH_SGRP");
}

class ResultScreen
{
protected:
    S32 playerCount;
    F32 increment[MAX_PLAYERS_PER_SCENE];
    S32 scores[MAX_PLAYERS_PER_SCENE];
    S32 dispScores[MAX_PLAYERS_PER_SCENE];
    ztextbox* scoresText[MAX_PLAYERS_PER_SCENE];
    S32 spitterCount;
    xEnt** spitters;
    xDecal::emit_context decalContext[MAX_PLAYERS_PER_SCENE][NUM_DECAL_TEXTURES];
    xResponseCurve decalResponseCurve;
    xSndGroupHandle splatSound;
    F32 endTimer;
    bool done;

public:
    void Init(zMiniGameAssetGrapeStomper* a);
    void Prepare();
    void SceneSetup();
    void Update(F32 dt);
    void Render(); // UNUSED

    void SetPlayerCount(S32 count)
    {
        xASSERT_FMT_L(80, count >= 0 && count < MAX_PLAYERS_PER_SCENE, "Invalid player count");
        playerCount = count;
    }

    void SetScore(S32 index, S32 score)
    {
        xASSERT_FMT_L(86, index >= 0 && index < MAX_PLAYERS_PER_SCENE, "Invalid index");
        scores[index] = score;
        dispScores[index] = 0;
    }

    bool IsDone() { return done; }
};

void ResultScreen::Init(zMiniGameAssetGrapeStomper* a)
{
    xGroup* g = (xGroup*)zSceneFindObject(a->spitterGroupID);
    xASSERT_FMT_L(102, g, "Unable to find group.");
    spitterCount = xGroupGetCount(g);
    spitters = (xEnt**)xMEMALLOC_L(spitterCount * sizeof(xEnt*), 0, eMemMgrTag_MiniGame, 0, 104);
    for (S32 i = 0; i < spitterCount; i++)
        spitters[i] = (xEnt*)xGroupGetItemPtr(g, i);
    splatSound = xSndMgrGetSoundGroup(SQUISH_SFX_ID);
}

void ResultScreen::Prepare()
{
    for (S32 i = 0; i < playerCount; i++) {
        if (scoresText[i]) {
            zEntEvent(scoresText[i], eEventVisible, 0.0f);
        }
        increment[i] = 0.0f;
    }
    endTimer = 0.0f;
    done = false;
}

void ResultScreen::SceneSetup()
{
    scoresText[0] = (ztextbox*)zSceneFindObject(P1_STATS_BOX_ID);
    scoresText[1] = (ztextbox*)zSceneFindObject(P2_STATS_BOX_ID);
    scoresText[2] = NULL;
    scoresText[3] = NULL;

    decalResponseCurve.reset(6, decalCurve, ARRAY_LENGTH(decalCurve));
    for (S32 i = 0; i < playerCount; i++) {
        for (S32 j = 0; j < NUM_DECAL_TEXTURES; j++) {
            decalContext[i][j].owner = DECAL_OWNER_ID;
            decalContext[i][j].flags = xDecal::emit_context::FLAG_ANIM_COLOR | xDecal::emit_context::FLAG_ANIM_UV;
            decalContext[i][j].blend_mode = xDecal::BLEND_MODE_AVERAGE;
            decalContext[i][j].curve = &decalResponseCurve;
            decalContext[i][j].uv[0].assign(0.0f, 0.0f);
            decalContext[i][j].uv[1].assign(1.0f, 1.0f);
            decalContext[i][j].texture = (RwTexture*)xSTFindAsset(RSCREEN_DECAL_TEX_IDS[i][j]);
            decalContext[i][j].life = 100.0f;
            decalContext[i][j].max_dist = 20.0f;
            F32 randomSize = xrand_RandomFloatRange(0.5f, 1.0f);
            decalContext[i][j].size.assign(randomSize, randomSize);
        }
    }
}

void ResultScreen::Update(F32 dt)
{
    if (endTimer > 0.0f) {
        endTimer -= dt;
        if (endTimer <= 0.0f) {
            done = true;
            xDecal::remove(DECAL_OWNER_ID);
        }
        return;
    }

    for (S32 j = 0; j < playerCount; j++) {
        F32 half = 0.5f * scores[j];
        F32 rate;
        if (dispScores[j] < half)
            rate = xsqr(dispScores[j]);
        else
            rate = xsqr(scores[j] - dispScores[j]);
        rate *= 0.1f;

        if (rate < 1.0f)
            rate = 1.0f;
        else
            // BUG: CLAMP result discarded
            CLAMP(rate, 1.0f, 10.0f);

        increment[j] += rate * dt;
        S32 change = increment[j];
        increment[j] -= change;
        if (change > 0) {
            if (change > scores[j] - dispScores[j])
                change = scores[j] - dispScores[j];
            dispScores[j] += change;

            while (change > 0) {
                S32 idx = xrand_RandomRange(0, spitterCount - 1);
                xMat4x3 mat;
                xVec3Copy(&mat.pos, &spitters[idx]->frame->mat.pos);
                xVec3 at;
                xVec3Copy(&at, &spitters[idx]->frame->mat.at);
                xVec3Inv(&at, &at);
                xMat3x3LookVec(&mat, &at);

                S32 k = xrand_RandomRange(0, NUM_DECAL_TEXTURES - 1);
                xDecal::emit(decalContext[j][k], mat, k_XENT_COLLTYPE_STAT | k_XENT_COLLTYPE_ENV);
                xSndMgrPlay(splatSound, 0, NULL);
                change--;
            }
        }

        static char scoresBuf[MAX_PLAYERS_PER_SCENE][128];
        sprintf(scoresBuf[j], "Player %d\nScore: %d", j + 1, dispScores[j]);
        scoresText[j]->set_text(scoresBuf[j]);
    }

    S32 doneCount = 0;
    for (S32 i = 0; i < playerCount; i++) {
        if (dispScores[i] >= scores[i]) {
            doneCount++;
        }
    }

    if (doneCount == playerCount)
        endTimer = 2.0f;
}

zMiniGameGrapeStomper::zMiniGameGrapeStomper(zMiniGameAsset* a) : zMiniGameBase(a)
{
    gameType = MG_GAMETYPE_GRAPESTOMPER;
}

void zMiniGameGrapeStomper::CreatePlayers(xDynAsset*)
{
}

void zMiniGameGrapeStomper::Init(xBase& data, xDynAsset& asset, size_t asset_size)
{
    if (globals.mgManager->IsMiniGameRunning()) {
        xASSERT_FMT_L(262, 0, "Currently we only support 1 mini game per scene");
        return;
    }

    xDynAssetValidate_L(266, asset, asset_size, zMiniGameAssetGrapeStomper, ZMINIGAME_TYPE_PREFIX ":GrapeStomperConfig");
    zMiniGameGrapeStomper* instance = new (&data) zMiniGameGrapeStomper((zMiniGameAsset*)&asset);
    if (instance)
        globals.mgManager->RegisterMiniGame(instance);
    else
        xASSERT_FMT_L(271, 0, "Failed to create mini game instance");

    instance->rScreen = (ResultScreen*)xMEMALLOC_L(sizeof(ResultScreen), 0, eMemMgrTag_MiniGame, 0, 273);
    instance->rScreen->Init((zMiniGameAssetGrapeStomper*)&asset);
    instance->instructPauseTimer = 5.2f;
}

void zMiniGameGrapeStomper::SceneSetup()
{
    zMiniGameBase::SceneSetup();
    rScreen->SetPlayerCount(playerCount);

    U32 dispID = GetAsset()->dispatcherID;
    dispatcher = zSceneFindObject(dispID);

    prepScreenSounds[0] = xSndMgrGetSoundGroup(READY_SFX_ID);
    prepScreenSounds[1] = xSndMgrGetSoundGroup(STEADY_SFX_ID);
    prepScreenSounds[2] = xSndMgrGetSoundGroup(GO_SFX_ID);
    resultSound = xSndMgrGetSoundGroup(SUCCESS_SFX_ID);

    statsText[0] = (ztextbox*)zSceneFindObject(P1_STATS_BOX_ID);
    statsText[1] = (ztextbox*)zSceneFindObject(P2_STATS_BOX_ID);
    statsText[2] = NULL;
    statsText[3] = NULL;

    timerText = (ztextbox*)zSceneFindObject(TIMER_BOX_ID);

    for (S32 i = 0; i < playerCount; i++) {
    }

    resultImage = (zUIImage*)zSceneFindObject(RESULT_IMG_ID);
    resultImage->SetTexture(LOSE_TEX_ID);

    rScreen->SceneSetup();

    Reset();
}

void zMiniGameGrapeStomper::CheckWinLoseConditions()
{
    if (playerCount == 1) {
        if (((zMiniGameGrapeStomperPlayer*)CURPLAYERS[0])->GetScore() >= highscore)
            winner = 0;
    } else {
        winner = 0;
        for (S32 i = 1; i < playerCount; i++) {
            if (((zMiniGameGrapeStomperPlayer*)CURPLAYERS[i])->GetScore() > ((zMiniGameGrapeStomperPlayer*)CURPLAYERS[winner])->GetScore())
                winner = i;
            else if (((zMiniGameGrapeStomperPlayer*)CURPLAYERS[i])->GetScore() == ((zMiniGameGrapeStomperPlayer*)CURPLAYERS[winner])->GetScore()) {
                winner = -1;
                break;
            }
        }
    }
}

void zMiniGameGrapeStomper::SetWinLoseDisplay()
{
    for (S32 i = 0; i < playerCount; i++) {
        if (statsText[i]) {
            zEntEvent(statsText[i], eEventInvisible, 0.0f);
        }
    }
    zEntEvent(timerText, eEventInvisible, 0.0f);

    U32 texID;
    if (winner != -1) {
        if (playerCount == 1)
            texID = WIN_TEX_ID;
        else if (winner == 0)
            texID = P1_WIN_TEX_ID;
        else if (winner == 1)
            texID = P2_WIN_TEX_ID;
    } else {
        if (playerCount == 1)
            texID = LOSE_TEX_ID;
        else
            texID = TIE_TEX_ID;
    }

    resultImage->SetTexture(texID);
    zEntEvent(resultImage, eEventVisible, 0.0f);

    if (winner != -1) {
        for (S32 j = 0; j < playerCount; j++) {
            if (winner == j)
                xAnimPlaySetState(CURPLAYERS[j]->model->Anim->Single, xAnimTableGetState(CURPLAYERS[j]->model->Anim->Table, "Win01"));
            else
                xAnimPlaySetState(CURPLAYERS[j]->model->Anim->Single, xAnimTableGetState(CURPLAYERS[j]->model->Anim->Table, "Lose01"));
        }
    }
}

void zMiniGameGrapeStomper::GameStartUpdate(F32 dt)
{
    if (instructPauseTimer > 0.0f) {
        instructPauseTimer -= dt;
        return;
    }

    prepStageTimer = 1.5f;
    prepStageTexIdx = 0;
    resultImage->SetTexture(READY_TEX_IDS[prepStageTexIdx]);
    zEntEvent(resultImage, eEventVisible, 0.0f);
    xSndMgrPlay(prepScreenSounds[prepStageTexIdx], 0, NULL);
    SwitchGameState(GAMESTATE_STAGE_START);
}

void zMiniGameGrapeStomper::StageStartUpdate(F32 dt)
{
    prepStageTimer -= dt;
    if (prepStageTimer <= 0.0f) {
        prepStageTexIdx++;
        resultImage->SetTexture(READY_TEX_IDS[prepStageTexIdx]);
        xSndMgrPlay(prepScreenSounds[prepStageTexIdx], 0, NULL);
        prepStageTimer = 1.5f;
    }

    if (prepStageTexIdx == NUM_PREP_STAGES - 1)
        SwitchGameState(GAMESTATE_GAME_PLAY);
}

void zMiniGameGrapeStomper::SetTimerText()
{
    static char timerBuf[32];
    if (playerCount == 1)
        sprintf(timerBuf, "Goal: %d\nTime left %.1f", highscore, timer);
    else
        sprintf(timerBuf, "Time left %.1f", timer);
    timerText->set_text(timerBuf);
}

void zMiniGameGrapeStomper::GamePlayUpdate(F32 dt)
{
    if (prepStageTimer > 0.0f) {
        prepStageTimer -= dt;
        if (prepStageTimer <= 0.0f) {
            zEntEvent(resultImage, eEventInvisible, 0.0f);
        }
    }

    if (resultScreenDelayTimer > 0.0f) {
        resultScreenDelayTimer -= dt;
        if (resultScreenDelayTimer <= 0.0f) {
            zEntEvent(dispatcher, eEventMiniGameStageFinish, 0.0f);
            zEntEvent(timerText, eEventInvisible, 0.0f);
            SwitchGameState(GAMESTATE_STAGE_END);
            for (S32 i = 0; i < playerCount; i++)
                rScreen->SetScore(i, ((zMiniGameGrapeStomperPlayer*)CURPLAYERS[i])->GetScore());
            rScreen->Prepare();
        }
        return;
    }

    timer -= dt;
    if (timer <= 0.0f) {
        resultScreenDelayTimer = 2.0f;
        return;
    }

    static char statsBuf[MAX_PLAYERS_PER_SCENE][128];
    for (S32 j = 0; j < playerCount; j++) {
        sprintf(statsBuf[j], "Player %d\nScore: %d", j + 1, ((zMiniGameGrapeStomperPlayer*)CURPLAYERS[j])->GetScore());
        statsText[j]->set_text(statsBuf[j]);
    }

    SetTimerText();
}

void zMiniGameGrapeStomper::StageEndUpdate(F32 dt)
{
    rScreen->Update(dt);
    if (rScreen->IsDone()) {
        zEntEvent(dispatcher, eEventMiniGameWin, 0.0f);
        SwitchGameState(GAMESTATE_GAME_END);
        gameDone = true;
        CheckWinLoseConditions();
        SetWinLoseDisplay();
        if (winner == 0)
            zEntEvent(dispatcher, eEventMiniGameWinnerP1, 0.0f);
        else if (winner == 1)
            zEntEvent(dispatcher, eEventMiniGameWinnerP2, 0.0f);
        xSndMgrPlay(resultSound, 0, NULL);
        gameEndTimer = 3.0f;
    }
}

void zMiniGameGrapeStomper::GameEndUpdate(F32 dt)
{
    if (gameEndTimer > 0.0f) {
        gameEndTimer -= dt;
        if (gameEndTimer <= 0.0f) {
            zEntEvent(resultImage, eEventInvisible, 0.0f);
            zEntEvent(dispatcher, eEventMiniGameEnd, 0.0f);
        }
    }
}

void zMiniGameGrapeStomper::Render()
{
}

void zMiniGameGrapeStomper::Reset()
{
    zMiniGameBase::Reset();

    timer = GetAsset()->timeLimit;
    winner = -1;
    prepStageTimer = 0.0f;
    prepStageTexIdx = 0;
    gameEndTimer = 0.0f;
    resultScreenDelayTimer = 0.0f;
    highscore = (S32)timer * 5;

    zEntEvent(timerText, eEventVisible, 0.0f);
    for (S32 j = 0; j < playerCount; j++) {
        CURPLAYERS[j]->Reset();
    }

    SetTimerText();
}

#if DEBUG || RELEASE
void zMiniGameGrapeStomper::AddTweaks(const char*)
{
}
#endif
