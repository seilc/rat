#ifndef ZMINIGAMERATONBALLPLAYER_H
#define ZMINIGAMERATONBALLPLAYER_H

#include "zMiniGamePlayer.h"
#include "zFXLightDust.h"

class zMiniGameRatOnBallPlayer;
class zUIImage;
struct zParticleGeneratorEarthDust;

// zMiniGamePlayer::activePickupType (zMiniGameRatOnBallPlayer); zMiniGamePickupType::id
// GUESSED NAMES
#define k_ZRATONBALL_PICKUP_LIFE 0
#define k_ZRATONBALL_PICKUP_ACCELERATE 1
#define k_ZRATONBALL_PICKUP_FREEZE 2
#define k_ZRATONBALL_PICKUP_TURBO 3
#define k_ZRATONBALL_PICKUP_DECELERATE 4
#define k_ZRATONBALL_PICKUP_FREEZE_TRAP 5
#define k_ZRATONBALL_PICKUP_NO_TURBO 6

// zMiniGameRatOnBallPlayer::lifeState
// GUESSED NAMES
#define k_ZRATONBALL_LIFE_ACTIVE 0
#define k_ZRATONBALL_LIFE_RESPAWNING 1
#define k_ZRATONBALL_LIFE_DEAD 2

class zRatOnBallForces
{
public:
    void SetTurbo(xVec3& vec, xVec3& pos);
    void Dead();
    void RenderForce(xVec3 drawForce); // UNUSED
    void Render(); // UNUSED
    void Reset(zMiniGameRatOnBallPlayer* inPlayer);
    void SetArenaTiltVec(xVec3 tilt, F32);
    void SetCollisionVec(xVec3 col);
    void Update(zMiniGameRatOnBallPlayer* player, xMat4x3* directionMat, F32 dt);
    void Apply(xMat4x3* applyToMat, F32 dt);

    xVec3 GetVelocity() { return velocity; }
    xVec3 GetTurbo() { return turboVec; }

protected:
    xVec3 velocity;
    xVec3 stickVec;
    xVec3 turboVec;
    xVec3 collisionVec;
    xVec3 arenaTiltVec;
    zMiniGameRatOnBallPlayer* ourPlayer;
};

class zMiniGameRatOnBallAI
{
public:
    void Init(zMiniGameRatOnBallPlayer* inPlayer);
    void Reset();
    void ReevaluateTarget();
    void Update(F32 dt);

protected:
    zMiniGameRatOnBallPlayer* ourPlayer;
    zMiniGameRatOnBallPlayer* target;
    F32 reevaluateTargetTimer;
    F32 aiTurboAngle;
    F32 aiTurboChance;
    F32 aiTurboDistance;
};

class zMiniGameRatOnBallPlayer : public zMiniGamePlayer
{
public:
    void SetupRumbles();
    void DebugHacks();
    void Rumble(U32 rumbleType);
    virtual void Init(xEntAsset* asset);
    virtual void BeginUpdate(F32 dt);
    void UpdateOrientation(F32 dt);
    void UpdateTurbo(F32 dt);
    void UseTurbo();
    void UseAITurbo();
    virtual void SceneSetupUI(const char* prefix);
    virtual void SceneSetupBall(S32 idx);
    virtual void UpdateUI(F32);
    virtual void UpdateUIMarker(bool onff);
    void UpdateDead(F32);
    void StartUIMarker();
    void UpdateRespawningPause(F32 dt);
    void UpdateMarkerTimer(F32 dt);
    void UpdateActive(F32 dt);
    virtual void Update(F32 dt);
    virtual void EndUpdate(F32 dt);
    virtual void Render();
    virtual void SceneSetup();
    zUIImage* FindUIObject(const char* prefix, const char* desc);
    void DisplayWinnerIcon(bool visible);
    void SceneSetupParticles(S32 idx);
    virtual void Reset();
    virtual void Exit();
    bool IsPlayerColliding(zMiniGameRatOnBallPlayer* otherPlayer); // UNUSED
    void Depenetrate(zMiniGameRatOnBallPlayer* awayFrom);
    virtual void ApplyPickup(S32 applyPickup, F32 activeTime);
    virtual void AddStates(xAnimTable* table);
#if DEBUG || RELEASE
    virtual void SetupTweaks();
#endif

    virtual void BoundUpdate(xVec3*) {}

    virtual void InitActions() {}

    virtual bool IsJumping() const { return false; }
    bool IsActive() { return lifeState == k_ZRATONBALL_LIFE_ACTIVE; }
    bool IsStageDead() { return lifeState == k_ZRATONBALL_LIFE_DEAD; }
    zRatOnBallForces* GetForces() { return &forces; }

    void GameStartReset() { stagesWon = 0; }
    S32 GetStagesWon() { return stagesWon; }
    void StageWon() { stagesWon++; }

protected:
    xModelInstance* ballModel;

public:
    F32 turbo_emit_remaining;
    zFX::light_dust::config turbo_config;

protected:
    F32 respawnTimer;
    S32 lifeState;
    zRatOnBallForces forces;
    F32 turboTimer;
    zMiniGameRatOnBallAI ai;
    S32 lives;
    zUIImage* uiImage[9];
    zUIImage* uiMarker;
    zUIImage* uiStagesWon[3];
    zUIImage* uiWinner;
    S32 stagesWon;
    F32 markerTimer;
    zParticleGeneratorEarthDust* deathPGen;
    F32 deathPGenTimer;
    bool deathPGenOn;
};

#endif
