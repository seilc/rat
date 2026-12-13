#include "xCommon.h"
#include "zMiniGameDefendTheBase.h"

#include "xCollideSweptSphere.h"
#include "xColor.h"
#include "xDraw.h"
#include "xEvent.h"
#include "xGroup.h"
#include "xModel.h"
#include "xRand.h"
#include "xString.h"
#include "xstransvc.h"
#include "zEvent.h"
#include "zGlobals.h"
#include "zMiniGameDefendTheBasePlayer.h"
#include "zMiniGameManager.h"
#include "zOtherAsset.h"
#include "zScene.h"
#include "zTextBox.h"
#include "zUIImage.h"

#include <stdio.h>

#define MAX_ENEMIES 50 // GUESSED NAME

static zMiniGameDefendTheBaseEnemy sEnemies[MAX_ENEMIES];
static zMiniGameDefendTheBaseEnemy* sEnemyPool = sEnemies;

namespace
{
    xTWEAKABLE F32 DAMAGE_BASE_TIME = 2.0f;
    const U32 ENEMY_MODEL_ID = xStrHash("cube_2x2x2");
    const U32 P1_STATS_BOX_ID = xStrHash("P1 STATS");
    const U32 P2_STATS_BOX_ID = xStrHash("P2 STATS");
    const U32 WAVE_BOX_ID = xStrHash("WAVE TEXT");
    const U32 WAVE_DONE_BOX_ID = xStrHash("WAVE DONE TEXT");
    const U32 RESULT_IMG_ID = xStrHash("RESULT IMAGE");
    const U32 WIN_TEX_ID = xStrHash("HUD_win");
    const U32 P1_WIN_TEX_ID = xStrHash("HUD_win_01");
    const U32 P2_WIN_TEX_ID = xStrHash("HUD_win_02");
    const U32 LOSE_TEX_ID = xStrHash("HUD_lose");
}

void zMiniGameDefendTheBaseEnemy::Spawn(pointer_asset* pointer, F32 speed, S32 pIdx)
{
    RpAtomic* data = xModelFindAtomic(ENEMY_MODEL_ID);
    xASSERT_FMT_L(43, data, "Can't find model for enemy");
    if (!data) {
        return;
    }

    model = xModelInstanceAlloc(data, NULL, 0);
    xModelInstanceSetIDSafe_L(48, model, ENEMY_MODEL_ID);
    this->speed = speed;
    playerIdx = pIdx;

    xMat4x3Identity(&mat);
    mat.pos = pointer->loc;
    mat.pos.y = CURPLAYERS[pIdx]->frame->mat.pos.y;

    xVec3 target, toTgt;
    target = CURPLAYERS[pIdx]->frame->mat.pos;
    toTgt.Sub(target, mat.pos);
    toTgt.safe_normalize(xVec3::m_Null);
    F32 angleDiff = GetAngleDiff(&mat.at, &toTgt);
    ApplyAngleDiff(&mat, angleDiff, 0.0f, -1.0f);

    active = true;
}

void zMiniGameDefendTheBaseEnemy::Update(F32 dt)
{
    if (!active) {
        return;
    }

    if (mat.pos.Distance2(CURPLAYERS[playerIdx]->frame->mat.pos) < 0.001f) {
        Kill();
        return;
    }

    xSweptSphere sws;
    xVec3 start = mat.pos;
    xVec3 end = start;
    end.AddScale(mat.at, speed * dt);
    xSweptSpherePrepare(&sws, &start, &end, GetRadius(), 1);
    if (xSweptSphereToStatDyn(&sws, xglobals->sceneCur, NULL, k_XENT_COLLTYPE_PC, 0)) {
        if (damageBaseTimer < DAMAGE_BASE_TIME)
            damageBaseTimer += dt;
        else {
            xSweptSphereGetResults(&sws);
            xEnt* ent = (xEnt*)sws.optr;
            S32 player = ((zMiniGameDefendTheBase*)globals.mgManager->GetCurrentGame())->WhichPlayerBase(ent->id);
            if (player >= 0) {
                zEntEvent(ent, eEventHit, 0.0f);
                ((zMiniGameDefendTheBasePlayer*)CURPLAYERS[player])->RegisterBaseDamage();
            } else {
                mat.pos = end;
                damageBaseTimer = 0.0f;
            }
        }
    } else {
        mat.pos = end;
        damageBaseTimer = 0.0f;
    }
}

void zMiniGameDefendTheBaseEnemy::Render()
{
    if (!active) {
        return;
    }

    xMat4x3Copy((xMat4x3*)model->Mat, &mat);
    xModelRender(model);
    xDrawSetColor(g_RED);
    xDrawArrow(&mat.pos, &mat.at, true, 2.0f);
}

F32 zMiniGameDefendTheBaseEnemy::GetRadius()
{
    if (model) {
        return xModelGetLocalSBound(model)->r;
    } else {
        return 0.0f;
    }
}

void zMiniGameDefendTheBaseEnemy::Kill()
{
    active = false;
    if (model) {
        xModelInstanceFree_L(model, true, 138);
        model = NULL;
    }
}

void zMiniGameDefendTheBase::Wave::Init(zMiniGameAssetDefendTheBaseWave* a, S32 pc)
{
    asset = a;
    next = NULL;
    playerCount = pc;

    U32 spawnGroupIDTable[MAX_PLAYERS_PER_SCENE] = { asset->spawnGroupP1ID, asset->spawnGroupP2ID };

    for (S32 j = 0; j < playerCount; j++) {
        xGroup* group = (xGroup*)zSceneFindObject(spawnGroupIDTable[j]);
        if (group) {
            plyrData[j].pointerCount = xGroupGetCount(group);
            xASSERT_FMT_L(169, plyrData[j].pointerCount > 0, "Warning, empty spawn group.");
            plyrData[j].spawnPointers = (pointer_asset**)xMEMALLOC_L(plyrData[j].pointerCount * sizeof(pointer_asset*), 0, eMemMgrTag_MiniGame, 0, 170);

            for (S32 i = 0; i < plyrData[j].pointerCount; i++) {
                plyrData[j].spawnPointers[i] = (pointer_asset*)xSTFindAsset(xGroupGetItem(group, i));
            }
        }
    }
}

zMiniGameObject* zMiniGameDefendTheBase::Wave::Spawn(pointer_asset** pointers, S32 count, S32 playerIdx)
{
    S32 index = xrand_RandomRange(0, count - 1);
    zMiniGameDefendTheBaseEnemy* enemy = sEnemyPool;
    if (enemy) {
        sEnemyPool = (zMiniGameDefendTheBaseEnemy*)sEnemyPool->next;
        enemy->Spawn(pointers[index], asset->enemySpeed, playerIdx);
    }

    return enemy;
}

void zMiniGameDefendTheBase::Wave::Start()
{
    S32 numToSpawn = xrand_RandomRange(asset->initialMin, asset->initialMax);
    if (numToSpawn > 0) {
        for (S32 i = 0; i < numToSpawn; i++) {
            for (S32 j = 0; j < playerCount; j++) {
                zMiniGameDefendTheBaseEnemy* obj = (zMiniGameDefendTheBaseEnemy*)Spawn(plyrData[j].spawnPointers, plyrData[j].pointerCount, j);
                obj->next = activeEnemyList;
                activeEnemyList = obj;
            }
        }
    } else {
        numToSpawn = 0;
    }

    for (S32 k = 0; k < playerCount; k++) {
        plyrData[k].enemiesActive = numToSpawn;
        plyrData[k].enemiesToSpawn = asset->enemyCount - numToSpawn;
        plyrData[k].spawnTimer = xrand_RandomFloatRange(asset->delayMin, asset->delayMax);
    }
}

void zMiniGameDefendTheBase::Wave::Update(F32 dt)
{
    for (S32 i = 0; i < playerCount; i++) {
        plyrData[i].spawnTimer -= dt;
        if (plyrData[i].spawnTimer <= 0.0f && plyrData[i].enemiesToSpawn > 0) {
            S32 numToSpawn = xrand_RandomRange(asset->initialMin, asset->initialMax);
            if (numToSpawn > plyrData[i].enemiesToSpawn) {
                numToSpawn = plyrData[i].enemiesToSpawn;
            }

            for (S32 j = 0; j < numToSpawn; j++) {
                zMiniGameDefendTheBaseEnemy* enm = (zMiniGameDefendTheBaseEnemy*)Spawn(plyrData[i].spawnPointers, plyrData[i].pointerCount, i);
                if (enm) {
                    enm->next = activeEnemyList;
                    activeEnemyList = enm;
                    plyrData[i].enemiesActive++;
                    plyrData[i].enemiesToSpawn--;
                }
            }

            plyrData[i].spawnTimer = xrand_RandomFloatRange(asset->delayMin, asset->delayMax);
        }
    }

    zMiniGameDefendTheBaseEnemy* curr = activeEnemyList;
    zMiniGameDefendTheBaseEnemy* prev = NULL;
    while (curr) {
        zMiniGameDefendTheBaseEnemy* next = (zMiniGameDefendTheBaseEnemy*)curr->next;
        if (curr->IsActive())
            curr->Update(dt);
        else {
            plyrData[curr->GetPlayerIdx()].enemiesActive--;

            if (curr == activeEnemyList) {
                activeEnemyList = next;
            }
            else if (prev) {
                prev->next = next;
            }

            curr->next = sEnemyPool;
            sEnemyPool = curr;
        }

        prev = curr;
        curr = next;
    }
}

void zMiniGameDefendTheBase::Wave::Render()
{
    zMiniGameDefendTheBaseEnemy* obj = activeEnemyList;
    while (obj) {
        obj->Render();
        obj = (zMiniGameDefendTheBaseEnemy*)obj->next;
    }
}

bool zMiniGameDefendTheBase::Wave::WaveIsDone()
{
    bool done = true;
    for (S32 i = 0; i < playerCount; i++) {
        if (plyrData[i].enemiesActive > 0)
            return false;
        if (plyrData[i].enemiesToSpawn > 0)
            return false;
    }
    return true;
}

void zMiniGameDefendTheBase::Wave::ForceDone()
{
    zMiniGameDefendTheBaseEnemy* obj = activeEnemyList;
    while (obj) {
        zMiniGameDefendTheBaseEnemy* nextObj = (zMiniGameDefendTheBaseEnemy*)obj->next;
        obj->Kill();
        obj->next = sEnemyPool;
        sEnemyPool = obj;

        obj = nextObj;
    }
    activeEnemyList = NULL;

    for (S32 i = 0; i < playerCount; i++) {
        plyrData[i].enemiesActive = 0;
        plyrData[i].enemiesToSpawn = 0;
    }
}

zMiniGameDefendTheBase::zMiniGameDefendTheBase(zMiniGameAsset* a) : zMiniGameBase(a)
{
    gameType = MG_GAMETYPE_DEFENDTHEBASE;
}

void zMiniGameDefendTheBase::CreatePlayers(xDynAsset*)
{
    zScene* s = globals.sceneCur;
    S32 count = s->baseCount[eBaseTypePlayer];
    for (S32 i = 0; i < count; i++) {
        zPlayer* newPlayer = new (eMemStaticType_0, eMemMgrTag_Player) zMiniGameDefendTheBasePlayer;
        CURPLAYERS.PushBack(newPlayer);
        newPlayer->brain_id = eBrainType_Player_MG1;
        newPlayer->index = CURPLAYERS.size() - 1;
    }
}

void zMiniGameDefendTheBase::Init(xBase& data, xDynAsset& asset, size_t asset_size)
{
    if (globals.mgManager->IsMiniGameRunning()) {
        xASSERT_FMT_L(360, 0, "Currently we only support 1 mini game per scene");
        return;
    }

    xDynAssetValidate_L(364, asset, asset_size, zMiniGameAssetDefendTheBase, ZMINIGAME_TYPE_PREFIX ":DefendBaseConfig");
    zMiniGameDefendTheBase* instance = new (&data) zMiniGameDefendTheBase((zMiniGameAsset*)&asset);
    if (instance)
        globals.mgManager->RegisterMiniGame(instance);
    else
        xASSERT_FMT_L(369, 0, "Failed to create mini game instance");

    instance->InitWaves();

    instance->baseGroups[0] = (xGroup*)zSceneFindObject(((zMiniGameAssetDefendTheBase&)asset).p1BaseGroupID);
    instance->baseGroups[1] = (xGroup*)zSceneFindObject(((zMiniGameAssetDefendTheBase&)asset).p2BaseGroupID);

    for (S32 j = 0; j < MAX_PLAYERS_PER_SCENE; j++) {
        if (instance->baseGroups[j])
            ((zMiniGameDefendTheBasePlayer*)CURPLAYERS[j])->SetMaxBaseHP(xGroupGetCount(instance->baseGroups[j]) - 1);
    }

    for (S32 i = 0; i < MAX_ENEMIES - 1; i++) {
        sEnemyPool[i].next = &sEnemyPool[i + 1];
    }
}

void zMiniGameDefendTheBase::InitWaves()
{
    zMiniGameAssetDefendTheBase* a = GetAsset();
    xASSERT_FMT_L(392, a, "Asset is NULL.  Failed to load somehow?");

    zScene* s = globals.sceneCur;
    playerCount = s->baseCount[eBaseTypePlayer];
    xASSERT_FMT_L(396, playerCount > 0 && playerCount <= 4, "Invalid number of players.");

    U32 waveID = a->firstWaveID;
    Wave* curr = firstWave = NULL;
    while (waveID) {
        zMiniGameAssetDefendTheBaseWave* waveAsset = (zMiniGameAssetDefendTheBaseWave*)xSTFindAsset(waveID);
        // BUG: loops forever when a wave asset is missing
        if (waveAsset) {
            Wave* newWave = (Wave*)xMEMALLOC_L(sizeof(Wave), 0, eMemMgrTag_MiniGame, 0, 406);
            newWave->Init(waveAsset, playerCount);

            if (!curr) {
                firstWave = curr = newWave;
            } else {
                curr->next = newWave;
                curr = newWave;
            }

            waveID = waveAsset->nextWaveID;
        }
    }
}

void zMiniGameDefendTheBase::SceneSetup()
{
    zMiniGameBase::SceneSetup();

    statsText[0] = (ztextbox*)zSceneFindObject(P1_STATS_BOX_ID);
    statsText[1] = (ztextbox*)zSceneFindObject(P2_STATS_BOX_ID);
    statsText[2] = NULL;
    statsText[3] = NULL;

    waveText = (ztextbox*)zSceneFindObject(WAVE_BOX_ID);
    waveDoneText = (ztextbox*)zSceneFindObject(WAVE_DONE_BOX_ID);
    waveDoneText->set_text("Wave Completed!!");

    for (S32 i = 0; i < playerCount; i++) {
        if (statsText[i]) {
            zEntEvent(statsText[i], eEventVisible, 0.0f);
        }
    }
    zEntEvent(waveText, eEventVisible, 0.0f);

    resultImage = (zUIImage*)zSceneFindObject(RESULT_IMG_ID);
    resultImage->SetTexture(LOSE_TEX_ID);
    Reset();
}

void zMiniGameDefendTheBase::EndGame()
{
    gameDone = true;
    SetWinLoseDisplay();
}

void zMiniGameDefendTheBase::Update(F32 dt)
{
    if (gameDone) {
        return;
    }

    if (!currentWave) {
        return;
    }

    if (waitingForWaveDone) {
        waveDoneTimer -= dt;
        if (waveDoneTimer <= 0.0f) {
            waitingForWaveDone = false;
            zEntEvent(waveDoneText, eEventInvisible, 0.0f);
            waveNum++;
            currentWave = currentWave->next;
            if (currentWave)
                currentWave->Start();
        } else {
            return;
        }
    }

    if (playerCount == 1) {
        if (((zMiniGameDefendTheBasePlayer*)CURPLAYERS[0])->GetCurrentBaseHP() <= 0) {
            EndGame();
            return;
        }
    } else {
        S32 prevAlivePlayer = -1;
        S32 aliveCount = 0;
        for (S32 i = 0; i < playerCount; i++) {
            if (((zMiniGameDefendTheBasePlayer*)CURPLAYERS[i])->GetCurrentBaseHP() > 0) {
                prevAlivePlayer = i; aliveCount++;
            }
        }

        if (aliveCount == 1) {
            winner = prevAlivePlayer;
            EndGame();
        }
    }

    currentWave->Update(dt);
    if (currentWave->WaveIsDone()) {
        if (currentWave->next) {
            waitingForWaveDone = true;
            waveDoneTimer = 2.0f;
            zEntEvent(waveDoneText, eEventVisible, 0.0f);
        } else {
            if (playerCount == 1) {
                winner = 0;
            }
            EndGame();
        }
    }

    static char statsBuf[4][128];
    for (S32 j = 0; j < playerCount; j++) {
        sprintf(statsBuf[j], "Player %d\nKills: %d\nBase HP: %d", j + 1, ((zMiniGameDefendTheBasePlayer*)CURPLAYERS[j])->GetEnemiesKilled(), ((zMiniGameDefendTheBasePlayer*)CURPLAYERS[j])->GetCurrentBaseHP());
        statsText[j]->set_text(statsBuf[j]);
    }

    static char waveBuf[32];
    sprintf(waveBuf, "Wave %d", waveNum);
    waveText->set_text(waveBuf);
}

void zMiniGameDefendTheBase::SetWinLoseDisplay()
{
    for (S32 i = 0; i < playerCount; i++) {
        if (statsText[i]) {
            zEntEvent(statsText[i], eEventInvisible, 0.0f);
        }
    }
    zEntEvent(waveText, eEventInvisible, 0.0f);

    U32 texID;
    if (winner != -1) {
        if (playerCount == 1)
            texID = WIN_TEX_ID;
        else {
            if (winner == 0)
                texID = P1_WIN_TEX_ID;
            else
                texID = P2_WIN_TEX_ID;
        }
    } else {
        if (playerCount == 1) {
            texID = LOSE_TEX_ID;
        } else {
            texID = WIN_TEX_ID;
        }
    }

    resultImage->SetTexture(texID);
    zEntEvent(resultImage, eEventInvisible, 0.0f);
}

void zMiniGameDefendTheBase::Render()
{
    if (gameDone) {
        resultImage->Render();
    } else
        if (currentWave)
            currentWave->Render();
}

void zMiniGameDefendTheBase::Reset()
{
    zMiniGameBase::Reset();

    if (currentWave) {
        currentWave->ForceDone();
    }

    currentWave = firstWave;
    winner = -1;
    waveNum = 1;
    waitingForWaveDone = false;
    waveDoneTimer = 0.0f;
    currentWave->Start();
}

S32 zMiniGameDefendTheBase::WhichPlayerBase(U32 id)
{
    for (S32 i = 0; i < playerCount; i++) {
        if (baseGroups[i]) {
            for (U32 j = 0; j < xGroupGetCount(baseGroups[i]); j++) {
                if (id == xGroupGetItem(baseGroups[i], j))
                    return i;
            }
        }
    }

    return -1;
}

#if DEBUG || RELEASE
void zMiniGameDefendTheBase::AddTweaks(const char*)
{
}
#endif
