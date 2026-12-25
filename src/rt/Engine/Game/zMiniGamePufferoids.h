#ifndef ZMINIGAMEPUFFEROIDS_H
#define ZMINIGAMEPUFFEROIDS_H

#include "zMiniGameBase.h"
#include "zMiniGamePickups.h"
#include "zPlayerContainer.h"

struct pointer_asset;
struct ztextbox;
class zUIImage;

// zMiniGamePufferoidsPuff::state
// GUESSED NAMES
#define k_ZPUFFEROIDS_PUFF_DRIFTING 0
#define k_ZPUFFEROIDS_PUFF_LAUNCHED 1
#define k_ZPUFFEROIDS_PUFF_BOUNCING 2
#define k_ZPUFFEROIDS_PUFF_DEAD 3

class zMiniGamePufferoidsPuff
{
public:
    struct PuffInitData
    {
        pointer_asset* pointer;
        F32 speed;
    };

    void Init(PuffInitData* data);
    void Update(F32 dt);
    void Render();
    F32 GetRadius();
    void ProjectileHit(S32 owner, S32 value);
    void Kill();

    bool IsActive() { return state != k_ZPUFFEROIDS_PUFF_DEAD; }

    void GetSphere(xSphere& sph)
    {
        sph.center = mat.pos;
        sph.r = GetRadius();
    }

protected:
    S32 ownerIndex;
    F32 currentSize;
    F32 speed;
    F32 bounceTime;
    xMat4x3 mat;
    xModelInstance* models[MAX_PLAYERS_PER_SCENE + 1];
    S32 state;

public:
    zMiniGamePufferoidsPuff* next;
};

struct zMiniGameAssetPufferoidsStage : zMiniGameAsset
{
    U32 totalPuffs;
    U32 initialPuffs;
    U32 spawnMin;
    U32 spawnMax;
    F32 puffSpeed;
    U32 puffSpawnGroupID;
    U32 pickupSpawnGroupID;
    U32 nextStageID;
};

struct zMiniGameAssetPufferoids : zMiniGameAsset
{
    enum { VERSION = 1 };

    U32 playerLives;
    U32 firstStageID;
};

class zMiniGamePufferoids : public zMiniGameBase
{
public:
    zMiniGamePufferoids(zMiniGameAsset* a);

    static void CreatePlayers(xDynAsset*); // UNUSED
    static void Init(xBase& data, xDynAsset& asset, size_t asset_size);
    void SpawnPuffs(S32 num);
    void SetupStage(U32 id, bool resetPickup);
    virtual void SceneSetup();
    void CheckWinLoseConditions();
    void SetWinLoseDisplay();
    virtual void Update(F32 dt);
    virtual void Render();
    virtual void Reset();
#if DEBUG || RELEASE
    virtual void AddTweaks(const char*);
#endif

    zMiniGameAssetPufferoids* GetAsset() const { return (zMiniGameAssetPufferoids*)asset; }

    zMiniGamePufferoidsPuff* GetActivePuffs() { return activePuffs; }

protected:
    zMiniGamePickupController pickups;
    zMiniGameAssetPufferoidsStage* currStage;
    xGroup* puffSpawnGroup;
    U32 puffSpawned;
    zMiniGamePufferoidsPuff* freePuffs;
    zMiniGamePufferoidsPuff* activePuffs;
    F32 resetTimer;
    S32 winner;
    ztextbox* statsText[4];
    zUIImage* resultImage;
};

#endif
