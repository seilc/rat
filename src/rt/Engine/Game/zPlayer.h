#ifndef ZPLAYER_H
#define ZPLAYER_H

#include "zPlayerAction.h"
#include "zBrainTypes.h"
#include "xModelBlur.h"
#include "zPlayerInput.h"
#include "zNPCAttacker.h"
#include "xEntDrive.h"
#include "zCombat.h"
#include "containers.h"

struct zSlideCam;
class zInteraction;

struct zPlayerCheckPoint
{
    xVec3 position;
    F32 rotation;
};

// zPlayer::controlOff
enum zControlOwner
{
    CONTROL_OWNER_GLOBAL = 0x1,
    CONTROL_OWNER_EVENT = 0x2,
    CONTROL_OWNER_OOB = 0x4,
    CONTROL_OWNER_INTERACTION = 0x8,
    CONTROL_OWNER_TALK_BOX = 0x10,
    CONTROL_OWNER_BLAST_DOORS = 0x20,
    CONTROL_OWNER_FLY_CAM = 0x200,
    CONTROL_OWNER_TURRET = 0x800,
    CONTROL_OWNER_REWARDANIM = 0x1000
};

enum ReticleOrder
{
    ROR_First,
    ROR_Last,
    ROR_None
};

// xAnimState::UserFlags
// GUESSED NAMES
#define PLAYERANIM_MOVE_MASK 0xF
#define PLAYERANIM_MOVE_SNEAK 0x1
#define PLAYERANIM_MOVE_WALK 0x2
#define PLAYERANIM_MOVE_RUN 0x3
#define PLAYERANIM_MOVE_AIR 0x4
#define PLAYERANIM_MOVE_RUN_FAST 0x5
#define PLAYERANIM_MOVE_DODGE 0x6
#define PLAYERANIM_MOVE_ATTACK 0x7
#define PLAYERANIM_MOVE_AIR_ATTACK 0x8
#define PLAYERANIM_MOVE_SKID 0x9
#define PLAYERANIM_MOVE_LAND_WALK 0xA
#define PLAYERANIM_MOVE_LAND_RUN 0xB
#define PLAYERANIM_MOVE_CARRY 0xC
#define PLAYERANIM_MOVE_GENERIC 0xD
#define PLAYERANIM_MOVE_GLIDE 0xE
#define PLAYERANIM_LEAN 0x10
#define PLAYERANIM_NO_TURN 0x20
#define PLAYERANIM_LEDGE 0x80
#define PLAYERANIM_NO_FOOTSTEPS 0x400
#define PLAYERANIM_THROW 0x800
#define PLAYERANIM_HIT 0x1000
#define PLAYERANIM_NO_MOVE 0x2000
#define PLAYERANIM_IDLE 0x2000000

// zPlayer::collisionFlags
#define zPLAYER_COLLISION_ENV 0x1
#define zPLAYER_COLLISION_NPC 0x2
// GUESSED NAMES
#define zPLAYER_COLLISION_STATDYN 0x4
#define zPLAYER_COLLISION_STAT 0x8
#define zPLAYER_COLLISION_PLAYER 0x20
#define zPLAYER_COLLISION_FARWALL 0x80

struct zPlayer : zEnt
{
#if DEBUG || RELEASE
    static const U32 BUTTON_COUNT = 12;
    static const char* BUTTON_NAMES[BUTTON_COUNT];
    static U32 BUTTON_DEFINITIONS[BUTTON_COUNT];
#endif
    static const S32 MAX_EXTRA_SPHERES = 5;

    zPlayerActionManager actionManager;
    S32 index;

    zPlayer();
    virtual void Init(xEntAsset* asset);
    virtual void SceneSetup();
    virtual void SceneEnter(zScene*);
    virtual void SceneExit(zScene*);
    virtual void BoundUpdate(xVec3* _pos) = 0;
    virtual bool AllowInteraction(zInteraction*) { return true; }
    virtual void AttackHit(bool) {}
    virtual void BeginUpdate(F32 dt);
    virtual void DefaultBeginUpdate(F32 dt);
    virtual void Update(F32 dt);
    virtual void DefaultUpdate(F32 dt);
    virtual void EndUpdate(F32 dt);
    virtual void DefaultEndUpdate(F32 dt);
    virtual void Move(xScene* s, F32 dt, xEntFrame* frame);
    virtual void DefaultMove(xScene*, F32, xEntFrame*) {}
    virtual void Render();
    virtual bool WasRendered() const { return Get_wasRendered(); }
    virtual void HandleEvent(xBase* from, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32 toParamWidgetID);
    virtual void Reset();
    virtual bool IsDead() const;
    virtual void Exit();
    virtual void Save(xSerial*) {}
    virtual void Load(xSerial*) {}
    virtual bool Damage(const zCombatDamageInfo& damageInfo);

    void SetLorezModelID(U32 id) { lorezModelID = id; }
    xEntDrive* GetDrive()
    {
        return &drv;
    }
    virtual xEnt* GetCarriedEntity() { return NULL; }
    virtual S32* GetHeadBones() { return NULL; }
    virtual void PostRenderCleanup() {}
    virtual void RenderCustomUI() {}
    virtual bool CanTakeDamage() const { return false; }
    virtual void LoadCheckPoint();
    virtual void LoadCheckPointB(xVec3 pos, F32 ang);
    virtual void StoreCheckPoint(const zPlayerCheckPoint& theCheckPoint);

    zPlayerCheckPoint& GetCheckPoint() { return checkPoint; }

    virtual void SetCamera() {}
    virtual void RenderEffects();

#if DEBUG || RELEASE
    virtual void SetupTweaks();
#endif

    xModelInstance* GetLorezModel() const { return lorezModel; }
    xModelInstance* GetHirezModel() const { return hirezModel; }

    virtual void GiveHealth(S32, bool) {}
    virtual void ResetHealth() {}
    virtual bool NeedsHealth() const { return false; }
    virtual const xVec3& GetFloorNormal() const { return floor_normal; }

    virtual bool IsFloorColliding() const { return Get_floor_collision() && CollisionOn(); }
    xEnt* GetFloorEntity() const { return floor_entity; }

    virtual const xVec3* GetFloorPosition() const { return &floor_pos; }
    virtual const char** GetBoneNames() const { return NULL; }
    virtual bool IsVisible() const { return true; }
    virtual void RenderTransparent(F32 alpha);

    void ResetStats()
    {
        playStats = PlayerStats();
    }

    virtual bool NeedsIncrediPower() const { return false; }
    virtual void GiveIncrediPower(S16, bool) {}
    virtual void TakeIncrediPower(F32) {}
    virtual bool IsSwimming() const { return false; }

    zPlayerInput& GetPlayerInput() { return playerInput; }

    F32 GetPredictedVelocityMag() const { return predictCurrVel; }
    void GetPredictedVelocity(xVec3& velocity) const; // UNUSED
    void SetPredictedVelocityMag(F32 magnitude); // UNUSED

    bool CollisionOn() const { return Get_collisionOn(); }

    virtual bool FindShortestCollision(xSweptSphere& sws, U32& collisionFlags, S32 penby, bool);
    virtual void FindStaticCollisions(const xSphere** spheres, S32 numSpheres, const xVec3& initialDisplacement, const xVec3& validDepenetration);
    virtual xVec3 get_target();
    F32 GetFallingTime() { return fallingTime; }
    virtual F32 GetScreenFadeTime() { return 0.5f; }
    virtual F32 StartScreenFadeAt() { return 0.0f; }
    virtual F32 PredictY(F32 time) const;

    void UseLorezModel(bool useLorez);
    static void zPlayerEventCB(xBase* from, xBase* to, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32 toParamWidgetID);
    void InitHitSoundsMap();
    void mblur_setup();
    S32 GetCollisionSpheres(const xSphere** sphereArray);
    static bool IsAnyCheating();
    S32 GetCameraFocus();
    xVec3 get_bone_world_position(S32 bone);
    void UpdatePlayerDrive(F32 dt);
    void Predict(xVec3* pos, F32 timeIntoFuture, F32 leadFactor, bool useTurn, bool useY = true);
    void CollideTrigger(xScene* sc);
    static F32 GetStartFadeDistance(); // UNUSED
    static F32 GetEndFadeDistance(); // UNUSED
    static U32 DepenQuery(xEnt* p, xEnt*, xScene*, F32, xCollis* coll); // UNUSED
    void QuickCullMergeExtraSpheres();
    xVec3 ResolveStaticCollisions(); // UNUSED
    void GetParameterList(const char* name, F32* value, S32 count, const F32* default_value);
    void CalcAnimSpeed(F32 mag, F32* animspeeds);
    bool mblur_active() const;
    bool mblur_activate(F32 lifetime, F32 alpha);
    void mblur_set_default_config();
    void mblur_set_config(F32 radius, F32 color_red, F32 color_green, F32 color_blue, F32 color_alpha, F32 card_dist,
                          F32 zbias, S32 max_card_renders);
    void mblur_set_lifetime(F32 value, F32 time);
    void mblur_set_alpha(F32 value, F32 time);
    void mblur_deactivate(); // UNUSED
    F32 mblur_get_lifetime() const; // UNUSED
    F32 mblur_get_lifetime_goal() const; // UNUSED
    F32 mblur_get_alpha() const; // UNUSED
    F32 mblur_get_alpha_goal() const; // UNUSED
    S32 NPCAttackerGetTotal(ezNPCAttackerType inType);
    static S32 NPCAttackerGetTotalForAll(ezNPCAttackerType inType); // UNUSED
    bool RoundRobinIsValid(); // UNUSED
    bool RoundRobinIsNPC(zNPC::zNPCCommon* isNPC); // UNUSED
    zNPC::zNPCCommon* RoundRobinGet(); // UNUSED
    bool HandleFlyCheat(xScene*, F32 dt, xEntFrame* frame);
    void Update_MiscDamage(F32);
#if DEBUG || RELEASE
    void Update_SlowMotion(F32);
#endif
    void GetParameter(const char* name, bool* value, bool default_value);
    void GetParameter(const char* name, F32* value, F32 default_value);
    void GetParameter(const char* name, U8* value, U8 default_value); // UNUSED
    void GetParameter(const char* name, U32* value, U32 default_value); // UNUSED
    void GetParameter(const char* name, S32* value, S32 default_value); // UNUSED
    void GetParameter(const char* name, S16* value, S16 default_value); // UNUSED
    void GetParameter(const char* name, xVec3* value, xVec3 default_value); // UNUSED
    void GetParameter(const char* name, const char** value, const char* default_value); // UNUSED
    void HeadScaleBeforeRender();
    void Update_PlaySoundInIdleAnim(F32 dt);
    void Update_Prediction(F32 dt);
#if DEBUG || RELEASE
    void AnimPhysicsDebugReset();
    void AnimPhysicsDebugUpdate(F32);
#endif
    void Update_BaseTimers(F32 dt);
    void Update_Fall(F32 dt);
    void RegisterDamage(S32 damage, zHitSource hitSource);
    void ReactiveAnimationCollision();
    void mblur_update(F32);
    void EnemyKilledComboUpdate(F32 dt);
    void RoundRobinUpdate(F32 dt);
    ReticleOrder GetReticleOrder(xEnt* ent) const;
    void Render_Reticle(xEnt*);
    void mblur_reset();
    void HandleCollision(xScene* sc, F32 dt, F32 settleRate);
    void Collide(xScene*, F32 dt, F32 settle_rate, F32 max_settle_amount, F32 ground_threshold);
    void CollideSettle(bool on_ground_last_frame, F32 dt, F32 settle_rate, F32 max_settle_amount, F32 ground_threshold);
    void AdjustDepenetration(xVec3& depenetration, F32 dt);
    void ComputeDepenetration(const xSphere** spheres, S32 num_spheres, const xVec3 initial_disp, xVec3& dpos);
    bool FindShortestCollision(const xSphere** spheres, S32 num_spheres, const xVec3& initial_disp, const xVec3& dir, F32 dist, SphereCollisionResults& results);
    void SweptSphereCollideCheckFloor(SphereCollisionResults& scene_collide);
    void SweptSphereCollideComputeResponse(S32 stuck_collisions, SphereCollisionResults* scene_collide, S32 depth, const xVec3& current_dir, xVec3& remaining_dpos);
    void SweptSphereCollide(const xSphere** spheres, S32 num_spheres, const xVec3& initial_disp, xVec3& dpos);
    bool IsNearLedgeNow() const;
    void mblur_get_center(xVec3& center);
    void mblur_refresh_test();
    void NPCAttackerAddPrvt(zNPC::zNPCCommon* addAttacker, S32 listIdx);
    zNPC::zNPCCommon* NPCAttackerGet(ezNPCAttackerType inType, S32 idx); // UNUSED
    void NPCAttackerAdd(zNPC::zNPCCommon* addAttacker);
    void NPCAttackerReset();
    void RoundRobinAttacking();
    static bool AllControlOff();

    virtual bool IsInteractioning() { return false; }

    bool CanSayOneLiner(); // UNUSED

    void Set_floor_collision() { zPlayerFlags |= (1 << 1); }
    void Set_floor_interior() { zPlayerFlags |= (1 << 2); }
    void Set_collisionOn() { zPlayerFlags |= (1 << 3); }
    void Set_gravityDisabled() { zPlayerFlags |= (1 << 4); }
    void Set_floor_is_npc() { zPlayerFlags |= (1 << 13); }
    void Set_cutsceneReady() { zPlayerFlags |= (1 << 14); }

    void Set_visible(bool bSet) { bSet ? (zPlayerFlags |= (1 << 6)) : (zPlayerFlags &= ~(1 << 6)); }
    void Set_refract(bool bSet) { bSet ? (zPlayerFlags |= (1 << 7)) : (zPlayerFlags &= ~(1 << 7)); }
    void Set_reflect(bool bSet) { bSet ? (zPlayerFlags |= (1 << 8)) : (zPlayerFlags &= ~(1 << 8)); }
    void Set_wasRendered(bool bSet) { bSet ? (zPlayerFlags |= (1 << 9)) : (zPlayerFlags &= ~(1 << 9)); }
    void Set_wasUpdated(bool bSet) { bSet ? (zPlayerFlags |= (1 << 10)) : (zPlayerFlags &= ~(1 << 10)); }
    void Set_nearEnemy(bool bSet) { bSet ? (zPlayerFlags |= (1 << 11)) : (zPlayerFlags &= ~(1 << 11)); }
    void Set_nearEnemyPrevious(bool bSet) { bSet ? (zPlayerFlags |= (1 << 12)) : (zPlayerFlags &= ~(1 << 12)); }
    void Set_defeated(bool bSet) { bSet ? (zPlayerFlags |= (1 << 15)) : (zPlayerFlags &= ~(1 << 15)); }
    void Set_cameraFocus(bool bSet) { bSet ? (zPlayerFlags |= (1 << 16)) : (zPlayerFlags &= ~(1 << 16)); }
    void Set_humanPlayer(bool bSet) { bSet ? (zPlayerFlags |= (1 << 18)) : (zPlayerFlags &= ~(1 << 18)); }
    void Set_cameraOverrideFocus(bool bSet) { bSet ? (zPlayerFlags |= (1 << 19)) : (zPlayerFlags &= ~(1 << 19)); }
    void Set_navMeshCollision(bool bSet) { bSet ? (zPlayerFlags |= (1 << 21)) : (zPlayerFlags &= ~(1 << 21)); }
    void Set_useBaseSphere(bool bSet) { bSet ? (zPlayerFlags |= (1 << 22)) : (zPlayerFlags &= ~(1 << 22)); }
    void Set_settlePass(bool bSet) { bSet ? (zPlayerFlags |= (1 << 23)) : (zPlayerFlags &= ~(1 << 23)); }

    bool Get_visible() const { return (zPlayerFlags >> 6) & 0x1; }
    bool Get_wasRendered() const { return (zPlayerFlags >> 9) & 0x1; }
    bool Get_nearEnemy() const { return (zPlayerFlags >> 11) & 0x1; }
    bool Get_nearEnemyPrevious() const { return (zPlayerFlags >> 12) & 0x1; }
    bool Get_cutsceneReady() const { return (zPlayerFlags >> 14) & 0x1; }
    bool Get_defeated() const { return (zPlayerFlags >> 15) & 0x1; }
    bool Get_cameraFocus() const { return (zPlayerFlags >> 16) & 0x1; }
    bool Get_walkingOn() const { return (zPlayerFlags >> 17) & 0x1; }
    bool Get_humanPlayer() const { return (zPlayerFlags >> 18) & 0x1; }
    bool Get_cameraOverrideFocus() const { return (zPlayerFlags >> 19) & 0x1; }
    bool Get_navMeshCollision() const { return (zPlayerFlags >> 21) & 0x1; }
    bool Get_useBaseSphere() const { return (zPlayerFlags >> 22) & 0x1; }
    bool Get_settlePass() const { return (zPlayerFlags >> 23) & 0x1; }

    void Clear_switch_to_slide() { zPlayerFlags &= ~(1 << 0); }
    void Clear_floor_collision() { zPlayerFlags &= ~(1 << 1); }
    void Clear_floor_interior() { zPlayerFlags &= ~(1 << 2); }
    void Clear_collisionOn() { zPlayerFlags &= ~(1 << 3); }
    void Clear_gravityDisabled() { zPlayerFlags &= ~(1 << 4); }
    void Clear_floor_is_npc() { zPlayerFlags &= ~(1 << 13); }
    void Clear_cutsceneReady() { zPlayerFlags &= ~(1 << 14); }

    bool Get_floor_collision() const { return (zPlayerFlags >> 1) & 0x1; }
    bool Get_collisionOn() const { return (zPlayerFlags >> 3) & 0x1; }
    bool Get_gravityDisabled() const { return (zPlayerFlags >> 4) & 0x1; }
    bool Get_floor_is_npc() const { return (zPlayerFlags >> 13) & 0x1; }

    bool Get_collision_underneath() const { return (zPlayerFlags >> 5) & 0x1; }
    void Set_collision_underneath() { zPlayerFlags |= (1 << 5); }
    void Clear_collision_underneath() { zPlayerFlags &= ~(1 << 5); }

    void Update_Control();

    void TurnControlOn(zControlOwner owner)
    {
        controlOff &= ~owner;
    }
    void TurnControlOff(zControlOwner owner)
    {
        controlOff |= owner;
    }

    bool IsCheating() const { return cheatMode; }

    U32 GetControlOff() const { return controlOff; }
    bool IsControlOn() const { return controlOff == 0; }

    zPad* GetPad()
    {
        return pad;
    }

    U32* GetHitSoundsMap() const { return hitSoundsMap; }

    virtual void SetEnemyIsNear(bool isit);
    virtual void EnemyKilled(zNPC::zNPCCommon* npc);
    virtual bool IsJumping() const = 0;
    virtual void ParseIni();
    xAnimTable* CreateAnimTable();
    virtual void AddStates(xAnimTable* table);
    virtual void AddTransitions(xAnimTable*) {}
    virtual void InitActions() = 0;
    virtual bool CollisionResponse(const xVec3& currentDir, const SphereCollisionResults& sceneCollide, xVec3& responseDpos);
    virtual bool DefaultCollisionResponse(const xVec3& current_dir, const SphereCollisionResults& scene_collide, xVec3& response_dpos);
    virtual void RegisterCollision(const SphereCollisionResults&) {}
    virtual bool StayOnGround();
    virtual bool CollideWithNPC() { return true; }
    virtual F32 InitialDepenetrationVelocity();
    virtual void ReactiveAnimationCollided() {}

    xSurface* GetFloorSurface() const
    {
        return floor_surface;
    }

    zCombat* GetCombat() const
    {
        return zCombatGetFrom(this);
    }

    zCombat* GetCombat()
    {
        return zCombatGetFrom(this);
    }

    S32 GetCurrentHitPoints() const
    {
        const zCombat* combat = GetCombat();
        if (combat) {
            return combat->currentHitPoints;
        }
        return 0;
    }

    S32 GetMaximumHitPoints() const
    {
        const zCombat* combat = GetCombat();
        if (combat) {
            return combat->maximumHitPoints;
        }
        return 0;
    }

    bool IsNearLedge() const
    {
        if (!currentIsNearLedgeValid) {
            currentIsNearLedgeValid = true;
            currentIsNearLedge = IsNearLedgeNow();
        }
        return currentIsNearLedge;
    }

    struct PlayerStats
    {
        S32 enemiesDefeated;
        S32 meleeDamage;
        S32 airMeleeDamage;
        S32 rangeDamage;
        S32 dodgeDamage;
        S32 finishingMoves;
        S32 damageTaken;
        S32 biggestCombo;
        S32 timesDefeated;
    };

    struct mblur_data
    {
        xModelBlur::config_data cfg;
        xModelBlur blur;
    };

    xVec3 trigLastFramePos;
    xScene* sc;
    xMat4x3 lastmat;
    PlayerStats playStats;
    eBrainType brain_id;
    xVec3 floor_pos;
    xVec3 floor_normal;
    xSphere extraSpheres[MAX_EXTRA_SPHERES];
    S32 numExtraSpheres;
    S32 zPlayerFlags;
    F32 collision_underneath_height;
    F32 collision_underneath_time;
    mblur_data* mblur;

protected:
    zPad* pad;
    F32 slipFadeTimer;
    S32 slide;
    F32 slideTimer;
    F32 controlOffTimer;
    F32 controlOnTime;
    U32 controlOff;
    U32 controlOnEvent;
    zPlayerCheckPoint checkPoint;
    bool cheatMode;
    zPlayerInput playerInput;
    xVec3 lastDeltaPos;
    F32 update_dt;
    F32 last_update_dt;
    xVec3 update_motion;
    xVec3 previous_position;
    xVec3 predictRotate;
    xVec3 predictTranslate;
    F32 predictAngV;
    xVec3 predictCurrDir;
    F32 predictCurrVel;
    zSlideCam* slideCam;
    xJSPHeader* floor_jsp;
    xClumpCollBSPTriangle* floor_bspTriangle;
    xVec3 floorNorm;
    S32 slope;
    F32 floor_collision_timer;
    F32 floor_distance;
    xEnt* floor_entity;
    U32 floor_oid;
    xSurface* floor_surface;
    U32 collisionFlags;
    mutable bool currentIsNearLedge;
    mutable bool currentIsNearLedgeValid;
    F32 fallingTime;
    F32 idleAnimationTimer;
    U32 lorezModelID;
    xModelInstance* lorezModel;
    xModelInstance* hirezModel;
    zNPCAttackerData npcAttacker[ezNPCAT_Total];
    zNPC::zNPCCommon* roundRobinMelee;
    F32 roundRobinTimeOut;
    F32 enemyKilledComboTimer;
    S32 enemyKilledCombo;

private:
    F32 depenetration_velocity;
    xEntShadow entShadow_embedded;
    xShadowSimpleCache simpShadow_embedded;
    U32 loaded_assetid;
    xEntDrive drv;
    U16 parametersSize;
    xModelAssetParam* parameters;
    xEnt* reticleTarget;
    RpAtomic* reticleModel;
    F32 reticleRot;
    F32 reticleAlpha;
    xMat4x3 reticleMat;
    F32 idleSoundTimer;
    U32 oldSlidePen;

#if DEBUG || RELEASE
    struct
    {
        static const S32 POS_COUNT_MAX = 180;

        bool debugging;
        xVec3 positions[POS_COUNT_MAX];
        xVec3 startPos;
        xVec3 endPos;
        S32 posCount;
    } physicsDebug;
#endif

public:
    U32* hitSoundsMap;
};

bool zPlayerIsOnScreen(xVec3 pos); // UNUSED

#endif
