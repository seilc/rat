#include "xCommon.h"
#include "zMiniGamePufferoids.h"

#include "xCollideSweptSphere.h"
#include "xEnvAsset.h"
#include "xEvent.h"
#include "xGroup.h"
#include "xModel.h"
#include "xRand.h"
#include "xString.h"
#include "xstransvc.h"
#include "zEnv.h"
#include "zEvent.h"
#include "zGlobals.h"
#include "zMiniGameManager.h"
#include "zMiniGamePufferoidsPlayer.h"
#include "zOtherAsset.h"
#include "zScene.h"
#include "zTextBox.h"
#include "zUIImage.h"

#include <stdio.h>

#define MAX_PUFFS 50

namespace
{
    const U32 P1_STATS_BOX_ID = xStrHash("P1 STATS");
    const U32 P2_STATS_BOX_ID = xStrHash("P2 STATS");
    const U32 RESULT_IMG_ID = xStrHash("RESULT IMAGE");
    const U32 WIN_TEX_ID = xStrHash("HUD_win");
    const U32 P1_WIN_TEX_ID = xStrHash("HUD_win_02");
    const U32 P2_WIN_TEX_ID = xStrHash("HUD_win_01");
    const U32 LOSE_TEX_ID = xStrHash("HUD_lose");
    const U32 PUFF_MODEL_IDS[MAX_PLAYERS_PER_SCENE + 1] = {
        xStrHash("pufferoids_orange"),
        xStrHash("pufferoids_blue"),
        xStrHash("pufferoids_red"),
        xStrHash("pufferoids_green"),
        xStrHash("pufferoids_orange")
    };
}

void zMiniGamePufferoidsPuff::Init(PuffInitData* data)
{
    PuffInitData* initData = data;
    pointer_asset* pointer = initData->pointer;
    xMat4x3Identity(&mat);
    mat.pos = pointer->loc;
    xMat3x3Euler(&mat, pointer->yaw, pointer->pitch, pointer->roll);

    zEnv* zen = globals.sceneCur->zen;
    xEnvAsset* easset = zen->easset;
    xASSERT_L(51, easset->objectLightKit);
    xLightKit* lightKit = (xLightKit*)xSTFindAsset(easset->objectLightKit, NULL);

    for (S32 i = 0; i < MAX_PLAYERS_PER_SCENE + 1; i++) {
        RpAtomic* data = xModelFindAtomic(PUFF_MODEL_IDS[i], NULL);
        xASSERT_FMT_L(57, data, "Can't find model for puffs!  Will crash later!");
        if (!data) {
            return;
        }

        models[i] = xModelInstanceAlloc(data, NULL, 0, 0, NULL);
        xModelInstanceSetIDSafe_L(62, models[i], PUFF_MODEL_IDS[i]);
    }

    ownerIndex = -1;
    currentSize = 0.0f;
    speed = initData->speed;
    state = 0;
}

void zMiniGamePufferoidsPuff::Update(F32 dt)
{
    if (!IsActive()) {
        return;
    }

    xVec3 moveVec;
    switch (state) {
    case 0:
    {
        F32 moveMag = speed * dt;
        moveVec.Scale(mat.at, moveMag);

        xSweptSphere sws;
        xVec3 start = mat.pos;

        xVec3 end = start;
        end.AddScale(mat.at, moveMag);
        xSweptSpherePrepare(&sws, &start, &end, GetRadius(), 1);

        F32 r = GetRadius();
        for (S32 i = 0; i < CURPLAYERS.size(); i++) {
            if (mat.pos.Distance2(CURPLAYERS[i]->frame->mat.pos) <= r * r)
                ((zMiniGamePufferoidsPlayer*)CURPLAYERS[i])->HitByPuff();
        }

        S32 result = xSweptSphereToEnv(&sws, xglobals->sceneCur->env);
        if (result) {
            xSweptSphereGetResults(&sws);

            xVec3 reflectDir;
            reflectDir.Scale(sws.worldNormal, -2.0f * moveVec.dot(sws.worldNormal));
            reflectDir.Add(moveVec);
            reflectDir.safe_normalize(xVec3::m_Null);

            xVec3 alreadyMoved;
            alreadyMoved.Sub(sws.worldPos, mat.pos);
            F32 mag = moveMag - alreadyMoved.dot(mat.at);

            F32 angleDiff = GetAngleDiff(&mat.at, &reflectDir);
            ApplyAngleDiff(&mat, angleDiff, 0.0f, 0.0f);

            mat.pos.AddScale(sws.worldPos, reflectDir, mag);
        } else {
            mat.pos.Add(moveVec);
        }

        if (currentSize > 0.0f) {
            currentSize -= 0.5f * dt;
            if (currentSize < 0.0f)
                currentSize = 0.0f;
            if (currentSize == 0.0f)
                ownerIndex = -1;
        }
        break;
    }
    case 1:
    {
        F32 moveMag = speed * dt;
        moveVec.Scale(mat.at, moveMag);

        xSweptSphere sws;
        xVec3 start = mat.pos;

        xVec3 end = start;
        end.AddScale(mat.at, moveMag);
        xSweptSpherePrepare(&sws, &start, &end, GetRadius(), 1);

        S32 result = xSweptSphereToEnv(&sws, xglobals->sceneCur->env);
        if (result) {
            bounceTime = 0.0f;
            ((zMiniGamePufferoidsPlayer*)CURPLAYERS[ownerIndex])->AddScore();
            state = 2;
            break;
        }

        mat.pos.Add(moveVec);
        break;
    }
    case 2:
    {
        F32 moveMag = 2.0f * speed * dt;
        moveVec.Scale(mat.at, moveMag);

        bounceTime += dt;
        if (bounceTime > 3.0f) {
            Kill();
            break;
        }

        mat.pos.Add(moveVec);
        F32 a = -10.0f;
        F32 vY = 0.5f * a * bounceTime * bounceTime + 25.0f * bounceTime;
        mat.pos.y += vY * dt;
        break;
    }
    case 3:
    default:
        break;
    }
}

void zMiniGamePufferoidsPuff::Render()
{
    if (!IsActive()) {
        return;
    }

    xModelInstance* model = models[ownerIndex + 1];
    xMat4x3Copy((xMat4x3*)model->Mat, &mat);
    model->Scale.assign(0.1f * currentSize + 1.0f);
    xModelRender(model);
}

F32 zMiniGamePufferoidsPuff::GetRadius()
{
    xModelInstance* model = models[ownerIndex + 1];
    return model->Scale.x * xModelGetLocalSBound(model)->r;
}

void zMiniGamePufferoidsPuff::ProjectileHit(S32 owner, S32 value)
{
    if (ownerIndex == -1) {
        ownerIndex = owner;
        currentSize += value;
    }
    else if (ownerIndex == owner)
        currentSize += value;
    else {
        currentSize -= value;
        if (currentSize <= 0.0f) {
            ownerIndex = -1;
            currentSize = xabs(currentSize);
        }
    }

    if (currentSize > 30.0f) {
        currentSize = 30.0f;
    }

    if (currentSize == 30.0f)
        state = 1;
}

void zMiniGamePufferoidsPuff::Kill()
{
    state = 3;
}

zMiniGamePufferoids::zMiniGamePufferoids(zMiniGameAsset* a) : zMiniGameBase(a)
{
    gameType = MG_GAMETYPE_PUFFEROIDS;
}

void zMiniGamePufferoids::Init(xBase& data, xDynAsset& asset, size_t asset_size)
{
    if (globals.mgManager->IsMiniGameRunning()) {
        xASSERT_FMT_L(255, 0, "Currently we only support 1 mini game per scene");
        return;
    }

    xDynAssetValidate_L(259, asset, asset_size, zMiniGameAssetPufferoids, ZMINIGAME_TYPE_PREFIX ":PufferoidsConfig");
    zMiniGamePufferoids* instance = new (&data) zMiniGamePufferoids((zMiniGameAsset*)&asset);
    if (instance)
        globals.mgManager->RegisterMiniGame(instance);
    else
        xASSERT_FMT_L(264, 0, "Failed to create mini game instance");

    instance->freePuffs = (zMiniGamePufferoidsPuff*)xMEMALLOC_L(MAX_PUFFS * sizeof(zMiniGamePufferoidsPuff), 0, eMemMgrTag_MiniGame, 0, 266);
    for (S32 i = 0; i < MAX_PUFFS - 1; i++) {
        instance->freePuffs[i].next = &instance->freePuffs[i + 1];
    }
}

void zMiniGamePufferoids::SpawnPuffs(S32 num)
{
    for (S32 i = 0; i < num; i++) {
        zMiniGamePufferoidsPuff* puff = freePuffs;
        xASSERT_FMT_L(279, puff, "Increase pool size");
        freePuffs = puff->next;

        zMiniGamePufferoidsPuff::PuffInitData data;
        data.pointer = (pointer_asset*)xGroupGetAnyRandomPtr(puffSpawnGroup);
        data.speed = currStage->puffSpeed;
        puff->Init(&data);

        puff->next = activePuffs;
        activePuffs = puff;

        puffSpawned++;
        if (puffSpawned >= currStage->totalPuffs)
            break;
    }
}

void zMiniGamePufferoids::SetupStage(U32 id, bool resetPickup)
{
    currStage = (zMiniGameAssetPufferoidsStage*)xSTFindAsset(id, NULL);
    puffSpawned = 0;
    puffSpawnGroup = (xGroup*)zSceneFindObject(currStage->puffSpawnGroupID);
    SpawnPuffs(currStage->initialPuffs);

    xGroup* pickupSpawnGroup = (xGroup*)zSceneFindObject(currStage->pickupSpawnGroupID);
    xASSERT_L(309, pickupSpawnGroup);
    pickups.Setup(pickupSpawnGroup, 2.0f, 10.0f, resetPickup);
}

void zMiniGamePufferoids::SceneSetup()
{
    zMiniGameBase::SceneSetup();

    statsText[0] = (ztextbox*)zSceneFindObject(P1_STATS_BOX_ID);
    statsText[1] = (ztextbox*)zSceneFindObject(P2_STATS_BOX_ID);
    statsText[2] = NULL;
    statsText[3] = NULL;
    resultImage = (zUIImage*)zSceneFindObject(RESULT_IMG_ID);

    Reset();
    SetupStage(GetAsset()->firstStageID, true);

    U32 goodPickup = 0;
    pickups.AddType(0, 0.2f, 0.0f, xStrHash("cube_1x1x1.dff"), goodPickup);
    pickups.AddType(1, 1.0f, 10.0f, xStrHash("cube_1x1x1.dff"), goodPickup);
    pickups.AddType(2, 0.7f, 10.0f, xStrHash("cube_1x1x1.dff"), goodPickup);
    pickups.AddType(3, 0.7f, 10.0f, xStrHash("cube_1x1x1.dff"), goodPickup);
    pickups.AddType(4, 0.4f, 10.0f, xStrHash("cube_1x1x1.dff"), goodPickup);
}

void zMiniGamePufferoids::CheckWinLoseConditions()
{
    if (playerCount == 1) {
        if (((zMiniGamePufferoidsPlayer*)CURPLAYERS[0])->GetLives() > 0)
            winner = 0;
    } else {
        winner = 0;
        for (S32 i = 1; i < playerCount; i++) {
            if (((zMiniGamePufferoidsPlayer*)CURPLAYERS[i])->GetScore() > ((zMiniGamePufferoidsPlayer*)CURPLAYERS[winner])->GetScore())
                winner = i;
        }
    }
}

void zMiniGamePufferoids::SetWinLoseDisplay()
{
    for (S32 i = 0; i < playerCount; i++) {
        if (statsText[i]) {
            zEntEvent(statsText[i], eEventInvisible, 0.0f, 0.0f, 0.0f, 0.0f);
        }
    }

    U32 texID = 0;
    if (playerCount == 1) {
        if (winner == 0)
            texID = WIN_TEX_ID;
        else
            texID = LOSE_TEX_ID;
    } else {
        switch (winner) {
        case 0:
            texID = P1_WIN_TEX_ID;
            break;
        case 1:
            texID = P2_WIN_TEX_ID;
            break;
        }
    }

    resultImage->SetTexture(texID, false);
    zEntEvent(resultImage, eEventVisible, 0.0f, 0.0f, 0.0f, 0.0f);
}

void zMiniGamePufferoids::Update(F32 dt)
{
    if (gameDone) {
        resetTimer -= dt;
        if (resetTimer <= 0.0f) {
            Reset();
            SetupStage(GetAsset()->firstStageID, false);
        }
        return;
    }

    pickups.Update(dt);
    for (S32 i = 0; i < CURPLAYERS.size(); i++) {
        S32 grabbedPickup;
        if (pickups.Test(xEntGetPos(CURPLAYERS[i]), 3.0f, &grabbedPickup)) {
            ((zMiniGamePlayer*)CURPLAYERS[i])->ApplyPickup(grabbedPickup, pickups.GetActiveTime(grabbedPickup));
        }
    }

    zMiniGamePufferoidsPuff* curr = activePuffs;
    zMiniGamePufferoidsPuff* prev = NULL;
    while (curr) {
        zMiniGamePufferoidsPuff* next = curr->next;
        if (curr->IsActive())
            curr->Update(dt);
        else {
            if (curr == activePuffs) {
                activePuffs = next;
            }
            else if (prev) {
                prev->next = next;
            }

            curr->next = freePuffs;
            freePuffs = curr;

            if (puffSpawned < currStage->totalPuffs) {
                S32 num = xrand_RandomRange(currStage->spawnMin, currStage->spawnMax);
                if (num + puffSpawned > currStage->totalPuffs)
                    num = currStage->totalPuffs - puffSpawned;
                if (num > 0)
                    SpawnPuffs(num);
            }
        }

        prev = curr;
        curr = next;
    }

    if (!activePuffs) {
        if (currStage->nextStageID)
            SetupStage(currStage->nextStageID, false);
        else
            gameDone = true;
    }

    S32 deadCount = 0;
    for (S32 k = 0; k < playerCount; k++) {
        if (((zMiniGamePufferoidsPlayer*)CURPLAYERS[k])->GetLives() <= 0)
            deadCount++;
    }

    if (deadCount >= playerCount) {
        gameDone = true;
    }

    if (gameDone) {
        CheckWinLoseConditions();
        SetWinLoseDisplay();
        resetTimer = 3.0f;
    }

    static char statsBuf[4][128];
    for (S32 j = 0; j < playerCount; j++) {
        sprintf(statsBuf[j], "Player %d\nLives: %d\nScore: %d", j + 1, ((zMiniGamePufferoidsPlayer*)CURPLAYERS[j])->GetLives(), ((zMiniGamePufferoidsPlayer*)CURPLAYERS[j])->GetScore());
        statsText[j]->set_text(statsBuf[j]);
    }
}

void zMiniGamePufferoids::Render()
{
    if (gameDone) {
        return;
    }

    zMiniGamePufferoidsPuff* puff = activePuffs;
    while (puff) {
        puff->Render();
        puff = puff->next;
    }

    pickups.Render();
}

void zMiniGamePufferoids::Reset()
{
    zMiniGameBase::Reset();

    while (activePuffs) {
        zMiniGamePufferoidsPuff* puff = activePuffs;
        activePuffs = puff->next;
        puff->Kill();
        puff->next = freePuffs;
        freePuffs = puff;
    }

    for (S32 i = 0; i < playerCount; i++) {
        CURPLAYERS[i]->Reset();
        ((zMiniGamePufferoidsPlayer*)CURPLAYERS[i])->SetLives(GetAsset()->playerLives);
    }

    pickups.Reset();
    winner = -1;
    resetTimer = 0.0f;

    for (S32 i = 0; i < playerCount; i++) {
        if (statsText[i]) {
            zEntEvent(statsText[i], eEventVisible, 0.0f, 0.0f, 0.0f, 0.0f);
        }
    }

    zEntEvent(resultImage, eEventInvisible, 0.0f, 0.0f, 0.0f, 0.0f);
}

#if DEBUG || RELEASE
void zMiniGamePufferoids::AddTweaks(const char*)
{
}
#endif
