#ifndef ZNPCCOMMON_H
#define ZNPCCOMMON_H

#include "zNPCBaseIN2.h"
#include "xEntDrive.h"
#include "iTime.h"
#include "zBehavior.h"
#include "zNPCPerception.h"
#include "zNPCGroup.h"
#include "zNPCOneLiner.h"
#include "zThrowable.h"
#include "zHitParameters.h"
#include "zNPCTypes.h"

struct xGroup;
class zNPCNavigate;
struct zNPCBlurInstance;
class zSwitchLever;
struct xModelAssetParam;
struct zNPCCombatInitData;

#if DEBUG || RELEASE
struct zDebugStoredEvents
{
    iTime storedTime;
    xBase* from;
    xBase* to;
    U32 to_event;
    F32* to_param;
    xBase* to_param_widget;
};

struct zDebugStoredAnimChanges
{
    iTime storedTime;
    char animName[256];
};
#endif

#define zNPC_ADD_BEHAVIOR(state, type)                                                            \
    if (!(state)) {                                                                               \
        (state) = new (eMemStaticType_0, eMemMgrTag_Enemy) type;                                  \
        addBehavior((state), -1);                                                                 \
    }

#if DEBUG || RELEASE
#define zNPC_STORE_EVENT(from, to, to_event, to_param, to_param_widget)                           \
    StoreEvent((from), (to), (to_event), (F32*)(to_param), (to_param_widget))
#else
#define zNPC_STORE_EVENT(from, to, to_event, to_param, to_param_widget)
#endif

#if DEBUG || RELEASE
#define zNPC_STORE_ANIM_CHANGE(npc) (npc)->StoreAnimChange()
#else
#define zNPC_STORE_ANIM_CHANGE(npc)
#endif

namespace zNPC {

class zNPCCommonMoveToTransient;
class zNPCCommonNukeTransient;
class zNPCCommonAnimTest;
class zNPCCommonPlayTaunt;
class zNPCCommonPlayCustomTransient;
class zNPCCommonInterestingIdle;

enum ezBlockDir
{
    ezBlockDir_None,
    ezBlockDir_Front,
    ezBlockDir_Around
};

class zNPCCommon : public zNPCBaseIN2
{
public:
    zNPCCommon();

    static void SceneSetup();
    static void create_anim_table(xAnimTable* table);

    template <class T>
    void addBehavior(zBehaviorImplementation<T>* new_behavior, S8 priority)
    {
        manager.addBehavior(new_behavior, this, priority);
    }

#if DEBUG || RELEASE
    void StoreEvent(xBase* from, xBase* to, U32 to_event, F32* to_param, xBase* to_param_widget);
    void StoreAnimChange();
#endif

    bool GetParameter(const char* name, F32* value, F32 defaultValue);
    zCombat* get_combat();
    void AboutToBeHitBy(xEnt* thrown);
    void SetRandomAnimSpeed(F32 inMin, F32 inMax);
    void SetRandomAnimSpeedAndTime(F32 inMin, F32 inMax);
    void SetRandomAnimTime();
    bool ShieldHasEnergyToDeploy();
    void TellTargetAboutUs();

    virtual ~zNPCCommon();
    virtual void init(zNPCInstance* init_inst);
    virtual void timestep(xScene* xscn, F32 dt);
    virtual void activate();
    virtual void deactivate();
    virtual void preupdate(F32 dt);
    virtual void reset();
    virtual void update_bounds();
    virtual void scene_setup();
    virtual void render_npc();
    virtual void render_npc_freezing();
    virtual void render_extra();
    virtual void post_render_cleanup();
    virtual bool systemEvent(xBase* from, xBase* to, U32 to_event, const F32* to_param, xBase* to_param_widget, U32 to_param_widget_id);
    virtual F32 get_shadow_strength();
    virtual xSndHandle play_sound(zAnimFxSoundGroup* sound);
    virtual void kill();
    virtual bool CanBeTargeted() { return manager.CanBeTargeted(); }
    virtual void ExitingSpawnState();
    virtual void PastUpdateDistCleanup();
    virtual void VisibilityCullCleanup();
#if DEBUG || RELEASE
    virtual void ForceEnterDeathState();
#endif
    virtual const char* get_type_name() const { return "other"; }
    virtual bool HasBlockAbility();
    virtual bool HasDodgeAbility() { return canDodge; }
    virtual bool HasJumpAbility() { return canJump; }
    virtual bool CanTakeDamage();
    virtual bool CanBeInterruptedForIncidental() { return manager.CanBeInterruptedForIncidental(); }
    virtual F32 GetAIHelperHintSafeDistance();
    virtual S32 GetNPCType() { return 0; }
    virtual U32 GetShadowBoneIndex();
    virtual S32 GetNukeBoneIndex();
    virtual void GetNukeBoneOffset(xVec3* offset);
    virtual void GetStunIconBoneOffset(xVec3* offset);
    virtual S32 GetShieldGeneratorBoneIndex();
    virtual void GetShieldGeneratorBoneOffset(xVec3* offset);
    virtual F32 GetShieldGeneratorBoneRotation();
    virtual bool CanHelperAITarget();
    virtual void GetPosFromBase(xBase* inBase, xVec3* outPos);
    virtual F32 GetFreezeTime();
    virtual F32 GetThawTime();
    virtual void UpdateBlurs(F32);
    virtual xSndGroupHandle GetOneLinerSoundHandle(ezNPCOneLinerType);
    xBound* GetOldBound() { return &oldBound; }
    virtual U32 GetInterestingIdleAnimID(U32) { return xStrHash("BU_L_Wait01"); }
    virtual U32 GetInterestingMovementAnimID(U32) { return xStrHash("SA_L_Walk01"); }
    virtual F32 GetInterestingIdleAnimTime(U32);
    virtual S32 GetMaxHitPoints();
    virtual U32 GetNPCIceType();
    virtual void InterestingIdleFX(U32);
    virtual void ResetInterestingIdleFX();
    virtual F32 GetShuffleAndTauntWaitTime();
    virtual void UpdateTauntFX(F32);
    virtual xEnt* GetAttackingPlayerEnt();
    virtual void SetAttackingPlayerEnt(xEnt* inAttackingPlayer, F32 inTime);
    virtual zNPCCombatInitData* GetCombatData();
    static void InitCombatAttacks() {}
    virtual void SetVariantFlags();
    virtual void change_bounds(F32 scale, xVec3 offset, bool use_bounding_box);
    virtual U32 GetVariant();
    virtual xGroup* GetInterestPointerGroup();
    virtual bool IsFrozen();
    virtual bool IsGrabbable();
    virtual F32 WeaponGetMaxRange();
    virtual bool HasRangeWeapon();

    behavior* get_current_behavior()
    {
        return manager.getCurrentBehavior();
    }

    virtual void BehaviorUpdate(F32);
    virtual void UpdateFrozen(F32 dt);
    virtual void before_anim_matrices(xAnimPlay* play, xQuat* quat, xVec3* tran, S32 boneCount);
    virtual void add_states(xAnimTable* table);
    virtual void add_transitions(xAnimTable* table);
    virtual void BuildStateMachine();
    virtual void SetDefaultAndEventStates();
    virtual void update_npc(F32 dt);
    virtual void GetNukeIconMatrix(xMat4x3* posMat);
    virtual F32 GetShieldMidHeight();
    virtual F32 GetShieldScale();
    virtual void GetShieldOffset(xVec3& offset);
    virtual F32 GetMaxShieldValue();
    virtual bool IsShielding();
    virtual bool FunkyCheatEffective();
    virtual F32 GetFunkyCheatScale();
    virtual void NPCFXUpdate(F32);
    virtual void NPCFXRender();
    virtual bool destroy_throwable(zThrowableSize) { return true; }
    virtual bool static_object_carry();
    virtual bool player_orient_carry() { return false; }
    virtual void damage(const zCombatDamageInfo& damageInfo);
    virtual void deliver_damage(const zCombatDamageInfo& damageInfo);
    virtual bool valid_damage(const zCombatDamageInfo& damageInfo);
    virtual ezHitReaction GetDamageHitReaction(const zCombatDamageInfo& damageInfo, ezHitReactionState inState);
    virtual bool ShouldEscapeGrab()
    {
        xASSERT_FMT_L(539, 0, "NPC %s has recieved a ShouldEscapeGrab() call when he cannot be grabbed.  This is a programming error", xSTAssetName(this));
        return false;
    }
    virtual bool grabbable(GrabType grabType);
    virtual bool giveBonus();
    virtual bool punchable();
    virtual bool Freeze(F32 intensity);
    virtual void culling_changed();
    virtual F32 GetMeshCircleRadius() { return 1.0f; }
    virtual U8 get_target_priority() const { return 10; }
    virtual zCombatDamageInfo* GetCurrentCombatInfo() const;
    virtual void SetCurrentCombatInfo(zCombatDamageInfo* info)
    {
        currentCombatInfo = *info;
    }
    virtual ezBlockDir GetBlockDirection() const;
    virtual void SetProjectileExtControl(bool);
    virtual F32 GetScreenBlockTolerance();
    virtual void debug_render();
    virtual void move();
    virtual F32 DistanceToPriorityTarget();
#if DEBUG || RELEASE
    virtual void debug_display();
    virtual void add_tweaks(const char* prefix);
    static void AddStaticTweaks() {}
#endif
    virtual F32 CalcTranslucency();
    virtual void activate_visible();
    virtual void deactivate_visible();

    xVec3 bound_offset;
    F32 move_speed_multiply;
    xEntDrive npcDrive;
    zNPCCommonMoveToTransient* moveToTransient;
    zNPCCommonNukeTransient* nukeTransient;
    zNPCCommonAnimTest* animTestState;
    zNPCCommonPlayTaunt* playTauntState;
    zNPCCommonPlayCustomTransient* playCustomTransient;
    zNPCCommonInterestingIdle* interestingIdleState;
    struct
    {
        bool human : 1;
        bool cast_shadow : 1;
        bool complex_shadow : 1;
        bool dying : 1;
        bool not_throw_target : 1;
        bool shouldGivePower : 1;
        bool hurtByPlayer : 1;
        bool carried : 1;
        bool invincible : 1;
        bool firstUpdate : 1;
        bool noDamageSmoke : 1;
        U8 pad2 : 5;
        U8 pad3 : 8;
        U8 old_chkby : 8;
    } commonFlags;
#if DEBUG || RELEASE
    zDebugStoredEvents storedEvents[8];
    zDebugStoredAnimChanges storedAnimChanges[8];
#endif
    zNPCNavigate* navigation_behavior;
    zBehaviorManager manager;
    F32 freezeValue;
    F32 freezeMultiplier;
    F32 freezeColorValue;
    bool skipThaw;
    bool inJumpVolume;
    bool inSlowEnemyCollisionVolume;
    bool canBlock;
    bool canDodge;
    bool canJump;
    bool canTakeDamage;
    bool delayedFinishedSpawningEvent;
    F32 nukeShockScaleRatio;
    F32 nukeRotation;
    F32 stunRotation;
    F32 stunAxisRotation;
    F32 nukeShockRotation;
    xEnt* killedBy;
    F32 shieldCurrent;
    F32 lastAnimTime;
    xSndHandle hackE3LoopingSoundHandle;
    zNPCBlurInstance* blurInstance;
    zSwitchLever* lever;
    S32 leverAction;
    zNPCPerception perception;
    F32 shadow_radius;
    S16 incredi_power_points;
    S32 grab_bone;
    xVec3 grab_offset;
    xVec3 surroundedMoveTo;
    bool surroundedValid;
    xVec3 shakeModelDisp;
#if DEBUG || RELEASE
    F32 tweak_scale;
    xVec3 tweak_offset;
    const char* debug_name;
    bool tweak_use_bounding_box;
    bool debug_output;
#endif

protected:
    static ezHitReaction hitReactionTable[NPC_TYPE_COUNT][zHRS_Total][zHS_COUNT];

    bool off_during_cinematic;
    F32 NPCFXdt;
    F32 near_target_radius;
    F32 mass;
    F32 cull_distance;
    group* group_data;
    zCombatDamageInfo currentCombatInfo;
    ezBlockDir blockDirection;
    S16 bound_bone;
    U16 sound_id_offset;
    U16 globalParametersSize;
    xModelAssetParam* globalParameters;
    U16 overrideParametersSize;
    xModelAssetParam* overrideParameters;
    F32 shadow_strength;
    F32 attackingPlayerTimer;
    xEnt* attackingPlayerEnt;
    xGroup* interestPointerGroup;
    xModelInstance* nukeIcon;
    xModelInstance* nukeRings[6];
    xModelInstance* stunIcon;
    xModelInstance* shieldGenerator;
    F32 destroyShieldGeneratorTimer;
    F32 destroyShieldSparkTimer;
    xBound oldBound;
    xEnt* aboutToBeHitBy;
    xEnt* lastHitBy;
    bool hitByThrowable;

public:
    F32 originalScale;
    bool ourDeathHasBeenRegistered;

#if DEBUG || RELEASE
protected:
#endif
    F32 prevAlpha;
};

xEnt* CheckForPlayerInRange2(xEnt* npc, F32 range2); // UNUSED
xEnt* FindClosestPlayer(xEnt* npc, F32* d2); // UNUSED

}

typedef zBehaviorImplementation<zNPC::zNPCCommon> zNPCCommonBehavior;

#endif
