#ifndef ZMINIGAMERATONBALL_H
#define ZMINIGAMERATONBALL_H

#include "zMiniGameBase.h"
#include "zMiniGamePickups.h"

#define NUM_ONION_SLICES 7 // GUESSED NAME

struct xEnt;
class zUIImage;
class zMiniGameRatOnBallPlayer;

// zMiniGameAssetRatOnBallStage::stageType
// GUESSED NAMES
#define k_ZRATONBALL_STAGE_PLAIN 0
#define k_ZRATONBALL_STAGE_TILT 1
#define k_ZRATONBALL_STAGE_DROP 2
#define k_ZRATONBALL_STAGE_TILT_DROP 3

struct zMiniGameAssetRatOnBallStage : zMiniGameAsset
{
    F32 timeLimit;
    U32 pickupSpawnGroupID;
    U32 nextStageID;
    S32 stageType;
};

struct zMiniGameAssetRatOnBall : zMiniGameAsset
{
    enum { VERSION = 1 };

    U32 playerSpawnGroupID;
    U32 firstStageID;
};

enum zMiniGameOnionState
{
    ezMGOS_On,
    ezMGOS_Shaking,
    ezMGOS_Dropping,
    ezMGOS_Off,
    ezMGOS_Total
};

struct zMiniGameOnion
{
    zMiniGameOnionState state;
    F32 stateTimer;
    xEnt* ent;
};

// zMiniGameRatOnBall::tiltState
// GUESSED NAMES
#define k_ZRATONBALL_TILT_NEGATIVE 0
#define k_ZRATONBALL_TILT_LEVEL 1
#define k_ZRATONBALL_TILT_POSITIVE 2

// zMiniGameRatOnBall::stageEndState
// GUESSED NAMES
#define k_ZRATONBALL_END_STAGE_WON 0
#define k_ZRATONBALL_END_GAME_WON 1
#define k_ZRATONBALL_END_STAGE_LOST 2

class zMiniGameRatOnBall : public zMiniGameBase
{
public:
    zMiniGameRatOnBall(zMiniGameAsset* a);

    static void CreatePlayers(xDynAsset*);
    static void Init(xBase& data, xDynAsset& asset, size_t asset_size);
    void StageSetup(U32 stageID, bool resetTypes);
    virtual void SceneSetup();
    void PlayerCollisions(F32);
    void GetOnionY(xVec3* inPos);
    void OnionCollisions(F32);
    void TiltStageUpdate(F32 dt);
    void DropStageUpdate(F32 dt);
    void ShowRatsAndHUD();
    virtual void GameStartEnter();
    virtual void GameStartUpdate(F32 dt);
    void ReadySteadyGo();
    virtual void StageStartEnter();
    virtual void StageStartUpdate(F32 dt);
    bool TestStageWinConditions(F32);
    bool TestGameWinConditions(F32);
    bool TestStageLoseConditions(F32);
    virtual void GamePlayEnter();
    virtual void GamePlayUpdate(F32 dt);
    virtual void StageEndEnter();
    virtual void StageEndExit();
    virtual void StageEndUpdate(F32 dt);
    virtual void GameEndEnter();
    virtual void GameEndUpdate(F32);
    virtual void Render();
    virtual void Reset();
    virtual void SetRespawnPosition(xMat4x3* mat);
    F32 GetArenaRadius();
    F32 GetArenaBufferRadius();
#if DEBUG || RELEASE
    virtual void AddTweaks(const char* prefix);
#endif

    virtual bool ShouldUpdatePlayer() { return gameState == GAMESTATE_GAME_PLAY; }

    virtual bool ShouldRenderPlayer() { return true; }

    virtual bool IsPaused() { return gameState == GAMESTATE_GAME_END; }

protected:
    S32 tiltState;
    F32 tiltTimer;
    F32 zT;
    bool displayInstructions;
    F32 displayInstructionsTimer;
    U32 stageEndSetupStage;
    zMiniGamePickupController pickups;
    zMiniGameAssetRatOnBall* gameConfig;
    zMiniGameAssetRatOnBallStage* currentStage;
    F32 stageTimer;
    zMiniGameOnion onionSlice[NUM_ONION_SLICES];
    S32 activeSlices;
    F32 dropTimer;
    F32 prepScreenTimer;
    S32 prepScreenTexIdx;
    zUIImage* msgImage;
    zUIImage* uiYouLose;
    F32 stageEndTimer;
    S32 stageEndState;
    zMiniGameRatOnBallPlayer* stageWinner;
    S32 stageWinnerIdx;
    zMiniGameRatOnBallPlayer* gameWinner;
    S32 gameWinnerIdx;
};

#endif
