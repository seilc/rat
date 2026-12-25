#ifndef ZMINIGAMEGRAPESTOMPER_H
#define ZMINIGAMEGRAPESTOMPER_H

#include "zMiniGameBase.h"
#include "xSnd.h"
#include "zPlayerContainer.h"

#define NUM_PREP_STAGES 3 // GUESSED NAME

struct ztextbox;
class zUIImage;
class ResultScreen;

// zMiniGameAssetGrapeStomper::controlType
// GUESSED NAMES
#define k_ZGRAPESTOMPER_CONTROL_MASH 0
#define k_ZGRAPESTOMPER_CONTROL_WAGGLE 1
#define k_ZGRAPESTOMPER_CONTROL_ROTATE 2

struct zMiniGameAssetGrapeStomper : zMiniGameAsset
{
    enum { VERSION = 1 };

    F32 timeLimit;
    U32 controlType;
    U32 spitterGroupID;
};

class zMiniGameGrapeStomper : public zMiniGameBase
{
public:
    zMiniGameGrapeStomper(zMiniGameAsset* a);

    static void CreatePlayers(xDynAsset*);
    static void Init(xBase& data, xDynAsset& asset, size_t asset_size);
    virtual void SceneSetup();
    void CheckWinLoseConditions();
    void SetWinLoseDisplay();
    virtual void GameStartUpdate(F32 dt);
    virtual void StageStartUpdate(F32 dt);
    void SetTimerText();
    virtual void GamePlayUpdate(F32 dt);
    virtual void StageEndUpdate(F32 dt);
    virtual void GameEndUpdate(F32 dt);
    virtual void Render();
    virtual void Reset();
#if DEBUG || RELEASE
    virtual void AddTweaks(const char*);
#endif

    zMiniGameAssetGrapeStomper* GetAsset() const { return (zMiniGameAssetGrapeStomper*)asset; }

    virtual bool ShouldUpdatePlayer()
    {
        return gameState == GAMESTATE_GAME_PLAY && timer > 0.0f;
    }

    virtual bool ShouldRenderPlayer() { return true; }

    virtual bool IsPaused() { return gameState == GAMESTATE_GAME_END; }

protected:
    F32 timer;
    F32 prepStageTimer;
    S32 prepStageTexIdx;
    F32 gameEndTimer;
    F32 resultScreenDelayTimer;
    S32 highscore;
    S32 winner;
    F32 instructPauseTimer;
    xSndGroupHandle prepScreenSounds[NUM_PREP_STAGES];
    xSndGroupHandle resultSound;
    ztextbox* statsText[MAX_PLAYERS_PER_SCENE];
    ztextbox* timerText;
    zUIImage* resultImage;
    ResultScreen* rScreen;
};

#endif
