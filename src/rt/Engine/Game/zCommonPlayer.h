#ifndef ZCOMMONPLAYER_H
#define ZCOMMONPLAYER_H

#include "zPlayer.h"
#include "zContextObject.h"
#include "zPlayerConstrainer.h"
#include "zPlayerOneLinerData.h"
#include "zGlobals.h"
#include "xJaw.h"

struct pointer_asset;
struct zParEmitter;
struct zSurfAssetIN;
class zCarryableObject;
class zNPCBase;
class zSpringboard;

enum zCommonPlayerUpgradeType
{
    ezCommonPlayerUpgradeType_Melee,
    ezCommonPlayerUpgradeType_AirMelee,
    ezCommonPlayerUpgradeType_Distance,
    ezCommonPlayerUpgradeType_Health,
    ezCommonPlayerUpgradeType_NukeCnt,
    ezCommonPlayerUpgradeType_Count
};

enum zCommonPlayerUpgradeLevel
{
    ezCommonPlayerUpgradeLevel_Normal,
    ezCommonPlayerUpgradeLevel_Level1,
    ezCommonPlayerUpgradeLevel_Level2,
    ezCommonPlayerUpgradeLevel_Count
};

enum ezCommonPlayerRumbleType // GUESSED NAME
{
    // GUESSED NAMES, except ezCommonPlayerRumbleType_Count
    ezCommonPlayerRumbleType_Small,
    ezCommonPlayerRumbleType_Medium,
    ezCommonPlayerRumbleType_Large,
    ezCommonPlayerRumbleType_Count
};

// zCommonPlayer::MoveInfo
// GUESSED NAMES
#define k_MOVEINFO_IDLE 0x1
#define k_MOVEINFO_WALK 0x2
#define k_MOVEINFO_RUN 0x4
#define k_MOVEINFO_SNEAK 0x8

// zCommonPlayer::AttackFX::flags
// GUESSED NAMES
#define k_ATTACKFX_PUNCH_STARS 0x1
#define k_ATTACKFX_UPGRADE 0x2
#define k_ATTACKFX_PUNCH_STREAK 0x4
#define k_ATTACKFX_LEFT_HAND 0x100
#define k_ATTACKFX_RIGHT_HAND 0x200

struct zCommonPlayer : zPlayer
{
    enum LedgeState
    {
        LedgeState_None,
        LedgeState_JumpInterp,
        LedgeState_Grab,
        LedgeState_Count,
        LedgeState_ForceSize = FORCEENUMSIZEINT
    };

    struct LedgeGrabParams
    {
        LedgeState state;
        struct
        {
            bool hasGrabbedLedge : 1;
            bool inLedgeAnim : 1;
            bool foundValidLedge : 1;
            U32 pad : 27;
        } flags;
        F32 delay;
        xVec3 playerToLedge;
        xVec3 player_bound_pos;
        xVec3 grab_position;
        xVec3 flipUpTrans;
    };

    struct FootLockInfo
    {
        xVec3 offset;
        S32 bone;
        xVec3 lockPos;
    };

    class StepFX
    {
        struct zFootstepDetect
        {
            xVec3 last_emit_position;
            bool was_lifted;
        };

        class zDecalEmitterList;

        zSurfAssetIN* currentSurface;
        zSurfAssetIN* lastSurface;
        F32 lastSurfaceTime;
        zFootstepDetect footsteps[2];
        zDecalEmitterList* decals;
        F32 dust_emit_time_L;
        F32 dust_time_L;
        F32 dust_emit_remaining_L;
        F32 dust_emit_time_R;
        F32 dust_time_R;
        F32 dust_emit_remaining_R;

    public:
        struct zDecalEmitterWithID;

        void Init_StepFX();
        void Update_StepFXLeaveCurrentSurface();
        zSurfAssetIN* Update_StepFXGetNewSurface(zCommonPlayer* player);
        void Update_StepFXUpdateLastSurface(F32 dt);
        void Update_StepFXSurfaces(F32 dt, zCommonPlayer* player);
        void Update_StepFX(F32 dt, U32 leftAnkleIndex, U32 leftToeIndex, U32 rightAnkleIndex, U32 rightToeIndex, zCommonPlayer* player);
        bool Update_StepFXDetect(F32 dt, zFootstepDetect& footstep, const xVec3& anklePos, const xVec3& toePos, zCommonPlayer* player);
        void Update_StepFXDust(F32 dt, const xVec3& unprojAnklePos, const xVec3& unprojToePos, const xPlane& plane, zCommonPlayer* player, F32, F32);
        void Update_StepFXEmit(F32 dt, const xVec3& unprojAnklePos, const xVec3& unprojToePos, const xPlane& plane, xSndGroupHandle sound, zParEmitter* emitter, zDecalEmitterWithID* decal, zCommonPlayer* player);
    };

    enum HitType
    {
        eHitType_None = -1,
        eHitType_BackGround,
        eHitType_FrontGround,
        eHitType_BackAir,
        eHitType_FrontAir,
        eHitType_BackPlayerHit,
        eHitType_FrontPlayerHit,
        eHitType_InfiniteFall,
        eHitType_FallInGoo
    };

    struct Point
    {
        F32 value;
        F32 time;
    };

    struct MoveSupressParams
    {
        Point points[3];
        bool pointsInitialized[3];
        bool verified_init;
        U32 num_segments;
        F32 cur_time;
        F32 cur_supression;
    };

    struct AttackFX
    {
        U32 anim;
        F32 start;
        F32 end;
        U16 flags;
        U8 upgrade;
        U8 bone;
        F32 dt;
        xMat4x3* mat;
        U32 num;
        void* data;
    };

    enum AutoMoveMode
    {
        eAutoMoveOff,
        eAutoMoveMoving,
        eAutoMoveInterp
    };

    struct zPlayerCarryInfo
    {
        zCarryableObject* grabbed;
        U32 grabbedModelID;
        U32 animCode;
        xVec3 targetVelocity;
        U32 lerpedIn;
        xMat4x3 spin;
        xQuat startQuat;
        xQuat endQuat;
        xVec3 objScale;
        xVec3 physicsTranslation;
        F32 radius;
        bool orientToPlayer;
        bool destroyed;
        F32 targetRot;
        F32 startRot;
        U32 grabTarget;
        xVec3 grabOffset;
        F32 grabLerpLast;
        U32 grabYclear;
        F32 grab_emit_remaining;
        F32 grab_dust_time;

        void Reset();
    };

    static U32 NUKE_CAPACITY_START;
#if DEBUG || RELEASE
    static const S32 MAX_STATES = 16;
#endif

    zContextObjectManager contextManager;
    bool has_picked_up_incredimeter;
    bool has_picked_up_health;
    bool has_grabbed_zipline;
#if DEBUG || RELEASE
    xLight* light;
    bool lightOn;
#endif
    F32 stickFlickMinTimer;
    F32 stickFlickMaxTimer;
    F32 stickFlickAngle;
    F32 stickFlickUnit[2];
    LedgeGrabParams ledge;

protected:
    zPlayerOneLinerData oneLinerData;
    F32 collisionMasterRadius;

public:
    S32 surfaceDamage;
    zHitSource surfaceSource;
    xVec3 surfaceKnockback;

protected:
    F32 surfAccelWalk;
    F32 surfAccelRun;
    F32 surfDecelIdle;
    F32 surfDecelSkid;
    F32 surfSlickRatio;
    F32 surfSlickTimer;
    F32 surfPeakRatio;
    F32 surfMaxSpeed;
    F32 surfSlipTimer;
    F32 dust_emit_time;
    F32 dust_time;
    F32 dust_emit_remaining;
    F32 smoke_emit_increment;
    F32 max_smoke_emit_time;
    F32 smoke_emit_timer;
    F32 smoke_emit_remaining;
    F32 smoke_offset;
    FootLockInfo leftFoot;
    FootLockInfo rightFoot;

public:
    StepFX stepfx;

private:
    F32 hangTimer;
    F32 last_dt;

public:
    HitType currentHitType;
    xVec3 damageVec;
    F32 hitTimer;
    S32 hitJuggleCount;

private:
    MoveSupressParams move_supress;

public:
    zInteraction* currAction;
    F32 walkToActionTimer;
    F32 autoMoveSpeed;
    AutoMoveMode autoMoveMode;
    F32 autoMoveDist;
    pointer_asset* autoMovePointer;
    xBase* autoMoveSender;
    F32 extraIdleTimer;
    zSpringboard* springboard;
    zNPCBase* interactingNPC;
    F32 walkLerp;
    S32 finishingMove;
    zNPC::zNPCCommon* lastHitNPC;

protected:
    U32 powerUpTbl[5];

private:
    U32 expPoints;
    U32 expPointsToUpgrade;
    U32 nukes;
    U8 speed;

public:
    U32 upgradeLevel;
    U32 uCommonPlayerFlags;

private:
    xMat4x3 playerAbsMat;
    xVec3 lastFloorNorm;
    F32 maxVelmag;
    F32 leanLerp;
    F32 moveSpeedNormal[6];
    F32 moveSpeedJump[6];
    F32 normalTurnFactor;
    F32 attackTurnFactor;
    F32 airTurnFactor;
    F32 stoppedTurnSpeedUp;
    F32 animWalk[3];
    F32 animRun[3];
#if DEBUG || RELEASE
    xAnimState* lastState;
    xAnimState* stateStack[MAX_STATES];
#endif
    struct
    {
        S16 incrediPower;
    } checkpoint;
    bool shouldTurnToFace;
    bool allowTurnToFaceAbort;
    F32 turnToFaceAngle;
    F32 turnToFaceSpeed;
    F32 lastMag;
    F32 lastAngle;
    F32 moveAcceleration;
    F32 moveDeceleration;
    F32 runTimer;
    F32 minimumRunTime;
    F32 turnInPlaceTimer;
    F32 stickMagnitude;
    F32 stickAngle;
    F32 facingAngle;
    bool facingAngleValid;
    bool useThrowTarget;
    xVec3 throwTarget;
    F32 skidStopDeceleration;
    F32 skidStopDecelTime;
    F32 skidStopLerpTime;
    zPlayerConstrainer constrainer;
    bool pushedPlayerLastFrame;
    xVec3 pushedPlayerEnemyPos;

public:
    zPlayerCarryInfo carry;

    zCommonPlayer();
    virtual void Init(xEntAsset* asset);
    void LoadSetupUpgrades();
    void LoadINIUpgrades(U32* upgrades);
    virtual void Reset();
    virtual void Exit() { zPlayer::Exit(); }
    virtual void AttackHit(bool);
    virtual void Save(xSerial* serial);
    virtual void Load(xSerial* serial);
    virtual void DefaultUpdate(F32 dt);
    void SetModelAlpha(F32 alpha);
    void SetExternalColorControl(bool set);
    void ResetFade();
    void StartFadeIn();
    void UpdateFade(F32 dt);
    virtual void DefaultEndUpdate(F32 dt);
    void UpdateGrabObject(F32 dt);
    void RemoveCarriedObject();
    virtual void Render();
    virtual void RenderCustomUI();
    virtual void PostRenderCleanup();
    virtual bool DefaultCollisionResponse(const xVec3& currentDir, const SphereCollisionResults& sceneCollide, xVec3& responseDpos);
    void HandleControl(F32 dt);
    void HandleMovement(xScene*, F32 dt, xEntFrame* frame);
    void HandleCustomWidgetCollisions(xScene*, F32);
    void DoCollision(F32 dt);
    virtual void DefaultMove(xScene* s, F32 dt, xEntFrame* frame);
    bool GotoInteraction(zInteraction* action, pointer_asset* pointer);
    void StopInteraction(zInteraction* action);
    virtual void HandleEvent(xBase* from, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32 toParamWidgetID);
    virtual S32 EnvCollision(xSweptSphere* sphere, xEnv*);
    void DamagedFX(zHitSource source, const xVec3& hitLocation);
    virtual void EnemyKilled(zNPC::zNPCCommon* npc);
    virtual bool Damage(const zCombatDamageInfo& damageInfo);
    virtual bool CanTakeDamage() const { return globals.settings.TakeDamage != 0; }
    bool IsBadlyHurt() const { return GetCombat()->currentHitPoints <= GetCombat()->maximumHitPoints / 4; }
    virtual bool IsDead() const;
    F32 GetHealthPercentage();
    virtual void GiveHealth(S32 hitPoints, bool from_pickup);
    virtual void ResetHealth();
    virtual bool IsFloorColliding() const;
    virtual const xVec3* GetFloorPosition() const;
    virtual F32 PredictY(F32 time) const;
    virtual bool IsJumping() const;
    virtual bool NeedsHealth() const;
    virtual bool IsVisible() const { return true; }
    virtual void BreakGrab() {}
    S32 GetSpeed() const { return speed; }
    void DisableGravity(bool gravityDisabled) { if (gravityDisabled) Set_gravityDisabled(); else Clear_gravityDisabled(); }
    virtual void BeforeAnimMatrices(xAnimPlay*, xQuat*, xVec3*, S32) {}
    virtual void LoadUpgrades();
    virtual void ParseIni();
    bool IsSneaking() const;
    U32 MoveInfo() const;
#if DEBUG || RELEASE
    static void ReloadUpgradesCB(const tweak_info& info);
    virtual void SetupTweaks();
#endif
    void Update_Motion(F32 dt);
    void BoundUpdateBottomSphere(F32 radius);
    xVec3 GetBoundOffset();
    void BoundUpdateMidSphere(U32 chestBone, F32 radius);
    virtual void BoundUpdate(xVec3* _pos);
    void Update_CommonTimers(F32);
    void EGenUpdate(F32);
    virtual void BeginUpdate(F32 dt);
    virtual void DefaultBeginUpdate(F32 dt);
    void Update_Camera(F32);
    virtual xVec3 get_target();
    void ApplyAnimPhysics(F32);
    void InitCombat(zCombatAttack* attackTableStates, U16 attackTableStateCount);
#if DEBUG || RELEASE
    void DrawBounds() const;
#endif
    void Update_Velocity(F32 dt);
    virtual bool StayOnGround();
    virtual void RegisterCollision(const SphereCollisionResults& sceneCollide);
    void Update_FlyCheatMode(F32);
    F32 GetFacingAngle() const; // UNUSED
    F32 GetAngleCameraSpace(F32 angle);
    bool OnLedge() { return ledge.state != LedgeState_None; }
    F32 LerpTableEval(F32 phase, const F32* lerpTable, S32 numLerp); // UNUSED
    void HandleArrive(xBase* sender);
    F32 CalcMag(F32 mag, F32* speeds); // UNUSED
    bool AutoDampenControls(F32* angle, F32* mag, F32);
    void InitMoveSupression(U32 num_segments); // UNUSED
    void InitMoveSupression(U32 point_num, F32 time, F32 value); // UNUSED
    void Update_MoveSupression(F32 dt);
    F32 ProcessMovementSupression(F32 unsupressed_magnitude);
    void LeanUpdate(F32 diffAngle, F32 dt);
    xVec3* GetPosVec(xBase* target); // UNUSED
    virtual bool DoCriticalCollisionCheck() const;
    virtual xHierarchyBoundInitData* GetHierarchyBoundInitData() const { return NULL; }
    virtual F32 GetHierarchyMasterRadius() const { return 0.0f; }
    void EmitDust() { dust_time = dust_emit_time; }
    F32 GetSurfSlickRatio() { return surfSlickRatio; }
    virtual void AbsControl(F32 x, F32 z, F32 dt);
    bool IsEnemyNear() const { return Get_nearEnemy(); }
    void Init_Ledge();
    bool LedgeMove(F32 dt);
    void Update_Ledge(F32 dt);
    bool Update_LedgeHandleDetect(xNearFloorPoly& nfpoly, xVec3& centerPos, xVec3&);
    virtual void Rumble(U32 rumbleType);
    virtual void SetupRumbles();
    void ResetInvincibilityTimer();
    void SetInvincibilityTimerRespawn(); // UNUSED
    virtual void HandleFootstepCustom(zSurfAssetIN*) {}
    virtual void SavedFriend();
    virtual void AddStates(xAnimTable* table);
    virtual void AddTransitions(xAnimTable* table);
    void SetTurnToFace(F32 angle, F32 speed, bool allowAbort); // UNUSED
    void SetTurnToFace(const xVec3& vector, F32 speed, bool allowAbort); // UNUSED
    bool GetTurnToFace() const; // UNUSED
    virtual bool IsInteractioning() { return currAction != NULL; }
    virtual bool AllowInteraction(zInteraction*) { return true; }
    zCommonPlayerUpgradeLevel GetUpgradeLevel(zCommonPlayerUpgradeType forThisType);
    virtual void SetUpgrade(zCommonPlayerUpgradeType forThisType, zCommonPlayerUpgradeLevel level);
    virtual void UpdateAttackFX(F32 dt) = 0;
    void InitAttackFX(AttackFX* list, U32 len);
    void MoveJaw(xJawSpeaker speaker, xVec3* jawTranslation, xQuat* jawQuat);
    F32 GetNoiseLevel();
    static F32 GetCarrySphereCorrection();
    zCommonPlayer* GetOtherPlayer() const;
    xModelInstance* GetAtomic(S32 atomic); // UNUSED
    void GetBonePos(xVec3* result, S32 index, const xVec3* offset, xMat4x3* matArray);
    void GetBoneDir(xVec3* result, S32 index, const xVec3* dir, xMat4x3* matArray); // UNUSED
    void GetBoneMat(xMat4x3* result, S32 index, xMat4x3* matArray); // UNUSED

    void Set_upCloseAndPersonal() { uCommonPlayerFlags |= (1 << 0); }
    void Set_turning() { uCommonPlayerFlags |= (1 << 1); }
    void Set_stopping() { uCommonPlayerFlags |= (1 << 4); }
    void Set_FadeIn() { uCommonPlayerFlags |= (1 << 12); }
    void Set_Invincibility() { uCommonPlayerFlags |= (1 << 13); }
    void Set_UseMidSphere() { uCommonPlayerFlags |= (1 << 14); }
    void Set_Hidden() { uCommonPlayerFlags |= (1 << 15); }

    void Clear_turning() { uCommonPlayerFlags &= ~(1 << 1); }
    void Clear_stopping() { uCommonPlayerFlags &= ~(1 << 4); }
    void Clear_stopAiming() { uCommonPlayerFlags &= ~(1 << 5); }
    void Clear_ForceDeltaPos() { uCommonPlayerFlags &= ~(1 << 11); }
    void Clear_FadeIn() { uCommonPlayerFlags &= ~(1 << 12); }
    void Clear_Invincibility() { uCommonPlayerFlags &= ~(1 << 13); }
    void Clear_UseMidSphere() { uCommonPlayerFlags &= ~(1 << 14); }
    void Clear_Hidden() { uCommonPlayerFlags &= ~(1 << 15); }

    bool Get_turning() const { return (uCommonPlayerFlags >> 1) & 0x1; }
    bool Get_stopping() const { return (uCommonPlayerFlags >> 4) & 0x1; }
    bool Get_usingPower() const { return (uCommonPlayerFlags >> 8) & 0x1; }
    bool Get_turretTime() const { return (uCommonPlayerFlags >> 9) & 0x1; }
    bool Get_ForceDeltaPos() const { return (uCommonPlayerFlags >> 11) & 0x1; }
    bool Get_FadeIn() const { return (uCommonPlayerFlags >> 12) & 0x1; }
    bool Get_Invincibility() const { return (uCommonPlayerFlags >> 13) & 0x1; }
    bool Get_UseMidSphere() const { return (uCommonPlayerFlags >> 14) & 0x1; }
    bool Get_Hidden() const { return (uCommonPlayerFlags >> 15) & 0x1; }

    F32 GetRunTimer() { return runTimer; }
    F32 GetMinimumRunTime() { return minimumRunTime; }

    U32 GetExperiencePoints() { return expPoints; }
    void ClearExperiencePoints() { expPoints = 0; }
    U32 GetExperiencePointsToUpgrade();
    void SetExperiencePointsToUpgrade(U32 points) { expPointsToUpgrade = points; }
    void GiveExperiencePoints(U32 points);
    S32 TakeExperiencePoints(U32 points); // UNUSED
    S32 GetAvailableUpgradePoints();
    inline U32 GetNukes(); // UNUSED
    inline U32 GetNukeCapacity(); // UNUSED
    void GiveNuke(U32 num); // UNUSED
    S32 TakeNuke(U32 num); // UNUSED
    void ClearNukes() { nukes = 0; }
};

// zCommonPlayer::speed
// GUESSED NAMES
#define k_ZPLAYER_SPEED_IDLE 0
#define k_ZPLAYER_SPEED_WALK 1
#define k_ZPLAYER_SPEED_RUN 2

inline void zCommonPlayer::zPlayerCarryInfo::Reset()
{
    grabbed = NULL;
    animCode = 0;
    grabTarget = 0;
    destroyed = false;
}

extern F32 CENTER_OF_MASS_HEIGHT;

#if DEBUG
void wp_add(const xVec3& pt); // UNUSED
void wp_check(const xVec3& pt, F32 radius); // UNUSED
#endif

#endif
