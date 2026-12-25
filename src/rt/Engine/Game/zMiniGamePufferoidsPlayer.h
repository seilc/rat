#ifndef ZMINIGAMEPUFFEROIDSPLAYER_H
#define ZMINIGAMEPUFFEROIDSPLAYER_H

#include "zMiniGamePlayer.h"

class zMiniGamePufferoidsShot;

// zMiniGamePlayer::activePickupType (zMiniGamePufferoidsPlayer); zMiniGamePickupType::id
// GUESSED NAMES
#define k_ZPUFFEROIDS_PICKUP_LIFE 0
#define k_ZPUFFEROIDS_PICKUP_LONG_RANGE 1
#define k_ZPUFFEROIDS_PICKUP_TRIPLE_SHOT 2
#define k_ZPUFFEROIDS_PICKUP_POWER_SHOT 3
#define k_ZPUFFEROIDS_PICKUP_SHIELD 4

// zMiniGamePufferoidsPlayer::state
// GUESSED NAMES
#define k_ZPUFFEROIDS_PLAYER_ACTIVE 0
#define k_ZPUFFEROIDS_PLAYER_FELL 1
#define k_ZPUFFEROIDS_PLAYER_INVINCIBLE 2
#define k_ZPUFFEROIDS_PLAYER_DEAD 3

class zMiniGamePufferoidsPlayer : public zMiniGamePlayer
{
public:
    virtual void Init(xEntAsset* asset);
    virtual void BeginUpdate(F32 dt);
    void UpdateOrientation(F32 dt);
    void UpdatePosition(F32 dt);
    virtual void ApplyPickup(S32 applyPickup, F32 activeTime);
    void HitByPuff();
    zMiniGamePufferoidsShot* GetFreeShot();
    virtual void Update(F32 dt);
    virtual void EndUpdate(F32 dt);
    virtual void Render();
    virtual void SceneSetup();
    virtual void Reset();
    virtual void Exit();

    virtual void BoundUpdate(xVec3*) {}

    virtual void InitActions() {}

    virtual void AddStates(xAnimTable* table);

    virtual bool IsJumping() const { return false; }

    void AddScore()
    {
        score++;
    }

    S32 GetScore() { return score; }

    void SetLives(S32 l)
    {
        lives = l;
    }

    S32 GetLives() { return lives; }

protected:
    S32 state;
    xMat3x3 restoreMat;
    S32 lives;
    S32 score;
    F32 invincibleTimer;
    F32 fellTimer;
    bool trip;
    bool skipRender;
    S32 skipCounter;
    zMiniGamePufferoidsShot* shots;
};

#endif
