#ifndef ZMINIGAMEDEFENDTHEBASE_H
#define ZMINIGAMEDEFENDTHEBASE_H

#include "zMiniGameBase.h"
#include "zPlayerContainer.h"
#include "xMath3.h"

struct pointer_asset;
struct xGroup;
struct ztextbox;
class zUIImage;

class zMiniGameDefendTheBaseEnemy : public zMiniGameObject
{
public:
    virtual void Init(void*) {}
    void Spawn(pointer_asset* pointer, F32 speed, S32 pIdx);
    virtual void Update(F32 dt);
    virtual void Render();
    virtual F32 GetRadius();
    virtual void Kill();

    xVec3& GetPosition() { return mat.pos; }
    S32 GetPlayerIdx() { return playerIdx; }

protected:
    S32 playerIdx;
    xMat4x3 mat;
    F32 speed;
    F32 damageBaseTimer;
};

struct zMiniGameAssetDefendTheBaseWave : zMiniGameAsset
{
    S32 enemyCount;
    F32 enemySpeed;
    S32 initialMin;
    S32 initialMax;
    F32 delayMin;
    F32 delayMax;
    U32 spawnGroupP1ID;
    U32 spawnGroupP2ID;
    U32 nextWaveID;
};

struct zMiniGameAssetDefendTheBase : zMiniGameAsset
{
    enum { VERSION = 1 };

    U32 playerModelGroupID;
    F32 coolDown;
    U32 p1BaseGroupID;
    U32 p2BaseGroupID;
    U32 firstWaveID;
};

class zMiniGameDefendTheBase : public zMiniGameBase
{
public:
    class Wave
    {
        struct PlayerData
        {
            S32 pointerCount;
            pointer_asset** spawnPointers;
            S32 enemiesActive;
            S32 enemiesToSpawn;
            F32 spawnTimer;
        };

        zMiniGameAssetDefendTheBaseWave* asset;
        zMiniGameDefendTheBaseEnemy* activeEnemyList;
        S32 playerCount;
        PlayerData plyrData[MAX_PLAYERS_PER_SCENE];

    public:
        Wave* next;

        void Init(zMiniGameAssetDefendTheBaseWave* a, S32 pc);
        zMiniGameObject* Spawn(pointer_asset** pointers, S32 count, S32 playerIdx);
        void Start();
        void Update(F32 dt);
        void Render();
        bool WaveIsDone();
        void ForceDone();
        void Reset(); // UNUSED

        zMiniGameDefendTheBaseEnemy* GetActiveEnemyList() { return activeEnemyList; }
    };

    zMiniGameDefendTheBase(zMiniGameAsset* a);

    static void CreatePlayers(xDynAsset*);
    static void Init(xBase& data, xDynAsset& asset, size_t asset_size);
    void InitWaves();

    zMiniGameAssetDefendTheBase* GetAsset() const { return (zMiniGameAssetDefendTheBase*)asset; }

    virtual void SceneSetup();
    void EndGame();
    virtual void Update(F32 dt);
    void SetWinLoseDisplay();
    virtual void Render();
    virtual void Reset();
    S32 WhichPlayerBase(U32 id);
#if DEBUG || RELEASE
    virtual void AddTweaks(const char*);
#endif

    zMiniGameDefendTheBaseEnemy* GetActiveEnemyList()
    {
        if (currentWave) {
            return currentWave->GetActiveEnemyList();
        }
        return NULL;
    }

    F32 GetPlayerCoolDown()
    {
        return GetAsset()->coolDown;
    }

protected:
    Wave* firstWave;
    Wave* currentWave;
    S32 waveNum;
    bool waitingForWaveDone;
    F32 waveDoneTimer;
    S32 winner;
    xGroup* baseGroups[MAX_PLAYERS_PER_SCENE];
    ztextbox* statsText[MAX_PLAYERS_PER_SCENE];
    ztextbox* waveText;
    ztextbox* waveDoneText;
    zUIImage* resultImage;
};

#endif
