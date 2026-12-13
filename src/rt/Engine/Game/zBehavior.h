#ifndef ZBEHAVIOR_H
#define ZBEHAVIOR_H

#include "xEnt.h"
#include "zCombat.h"
#include "zHashes.h"

class behavior;
struct zEntTrigger;
struct SphereCollisionResults;
struct zPlayer;

// behavior::behaviorFlags
static const U32 zBEHAVIORFLAG_Attack = 0x1; // GUESSED NAME
static const U32 zBEHAVIORFLAG_Uninterruptable = 0x2;
static const U32 zBEHAVIORFLAG_NukeImmune = 0x4; // GUESSED NAME
static const U32 zBEHAVIORFLAG_Jumping = 0x10;

enum GrabType
{
    eGrabTypeRemyStanding,
    eGrabTypeElastigirl,
    eGrabTypeCount
};

struct zTransientNodeData
{
    void* contextDataPtr[4];
    F32 contextDataF32[4];
    S32 contextDataS32[4];
};

struct zTransientNode
{
    behavior* transient;
    zTransientNodeData contextData;
};

class behavior
{
protected:
    xEnt* owner;

public:
    typedef bool(*testFunc)(xEnt*, behavior*, behavior*); // GUESSED NAME

    behavior();

    behavior* runTests(F32 seconds);
    void ClearTestWaitTimers();

    virtual bool inAnimState(const char* state, F32 look_ahead, xModelInstance* model) const;
    virtual bool inAnimState(U32 stateID, F32 look_ahead, xModelInstance* model) const;
    virtual bool inAnimStateRange(U32 stateIDstart, U32 stateIDend, F32 look_ahead, xModelInstance* model) const;
    virtual F32 getAnimDuration();
    virtual F32 getAnimTime();
    virtual bool isAnimStateStopped(const char* state, xModelInstance* model) const;
    virtual bool isAnimStateStopped(U32 stateID, xModelInstance* model) const;
    virtual U32 getThrowAnimCode() { return HASH_NPC; }
    virtual const char* getName() { return "behavior"; }
    virtual void setOwner(xEnt* new_owner) { owner = new_owner; }
    virtual xEnt* getOwner() { return owner; }
    virtual bool systemEvent(xBase*, xBase*, U32, const F32*, xBase*, U32) { return false; }
    virtual bool damage(zCombatDamageInfo&) { return false; }
    virtual void add_states(xAnimTable*) {}
    virtual void add_transitions(xAnimTable*) {}
    virtual void enterBehavior(const behavior* prev_behavior) = 0;
    virtual void updateBehavior(F32) {}
    virtual void exitBehavior() {}
    virtual void SetAsNotCurrent() {}
    virtual void SetAsCurrent() {}
    virtual void setup() {}
    virtual void reset() {}
    virtual void exit() {}
    virtual void setupTransientDataPtr(zTransientNodeData* inData) { transientData = inData; }
    virtual void addTest(behavior* destBehavior, testFunc inTestFunc);
    virtual void addTest(behavior* destBehavior, testFunc inTestFunc, char* description, F32 waitTime);
    virtual void replaceTest(behavior* oldDestBehavior, testFunc oldTestFunc, behavior* newDestBehavior, testFunc newTestFunc);
    virtual void replaceTest(behavior* oldDestBehavior, testFunc oldTestFunc, behavior* newDestBehavior, testFunc newTestFunc, char* description);
    virtual void insertTest(behavior* oldDestBehavior1, testFunc oldTestFunc1, behavior* oldDestBehavior2, testFunc oldTestFunc2, behavior* newDestBehavior, testFunc newTestFunc);
    virtual void insertTest(behavior* oldDestBehavior1, testFunc oldTestFunc1, behavior* oldDestBehavior2, testFunc oldTestFunc2, behavior* newDestBehavior, testFunc newTestFunc, char* description);
    virtual void setFlags(U32 inFlags) { behaviorFlags = inFlags; }
    virtual U32 getFlags() { return behaviorFlags; }
    virtual bool isAttackState();
    virtual void preRender() {}
    virtual void render() {}
    virtual bool runnable(F32) { return false; }
    virtual bool disableTargetTest() { return false; }
    virtual void beforeAnimMatrices(xAnimPlay*, xQuat*, xVec3*, S32) {}
    virtual bool grabbable(GrabType) { return false; }
    virtual bool punchable() { return true; }
    virtual bool DamageTransitionAllowable() { return true; }
    virtual bool DamageCanBeDealt() { return DamageTransitionAllowable(); }
    virtual bool EscapeNoEnterTransitionAllowable() { return true; }
    virtual bool JumpTransitionAllowable();
    virtual bool CoverTransitionAllowable() { return true; }
    virtual bool DodgeTransitionAllowable();
    virtual bool TreatNoEnterAsCollision() { return true; }
    virtual void NoEnterCollision(zEntTrigger*) {}
    virtual bool CanBeFrozen() { return true; }
    virtual bool collisionResponse(const xVec3&, const SphereCollisionResults&, xVec3&, bool) { return true; }
    virtual void registerCollision(const SphereCollisionResults&) {}
    virtual U32 ThrowableDestroy(void*, bool) { return 0; }
    virtual U32 ThrowableCollide(F32&, xEnt*, const xVec3*, const xVec3*, F32, F32, void*) { return 0; }
    virtual F32 delay() { return 0.0f; }
    virtual bool CanBeTargeted() { return true; }
    virtual bool CanBeInterruptedForIncidental() { return false; }
    virtual F32 GetAIHelperHintSafeDistance() { return 0.0f; }
    virtual bool isTransientComplete() { return false; }
    virtual void setAnimState(const char* new_state, F32 blend, xModelInstance* model);
    virtual void setAnimState(const char* new_state, F32 blend, F32 dest_time, xModelInstance* model);
    virtual void setAnimState(U32 new_stateID, F32 blend, xModelInstance* model);
    virtual void setAnimState(U32 new_stateID, F32 blend, F32 dest_time, xModelInstance* model);
    virtual bool hasAnimEnded(xModelInstance* model);

#if DEBUG || RELEASE
    virtual void debugDisplay() {}
    virtual void debugRender() {}
    virtual void addStaticTweaks() {}
    virtual void addTweaks(const char*) {}
    virtual const char* getTweakName() { return getName(); }
#endif

protected:
    struct testNode
    {
        testFunc testFunction;
        behavior* changeToBehavior;
        testNode* next;
#if DEBUG || RELEASE
        char* description;
#endif
        F32 waitTime;
        F32 remainingTime;
    };

    testNode testList;
    zTransientNodeData* transientData;

public:
    U32 type;
    U32 behaviorFlags;
};

template <class T>
class zBehaviorImplementation : public behavior
{
protected:
    T* owner;

public:
    virtual void enterBehavior(const zBehaviorImplementation<T>* prev_behavior) {}
    virtual void enterBehavior(const behavior* prev_behavior) {
        enterBehavior((const zBehaviorImplementation<T>*)prev_behavior);
    }
    virtual void setOwner(xEnt* new_owner) { owner = (T*)new_owner; behavior::setOwner(new_owner); }
};

struct behavior_node
{
    S32 priority;
    behavior* data;
    behavior_node* next;
    behavior_node* previous;
    F32 delay;
};

class zBehaviorManager
{
protected:
    behavior_node behaviorList;
    behavior_node* behaviorEndOfList;
    behavior* behaviorCurrentNonTransient;
    behavior* behaviorDefault;
    behavior* behaviorDamage;
    behavior* behaviorProjectile;
    behavior* behaviorCarry;
    behavior* behaviorThrow;
    behavior* behaviorFrozen;
    behavior* behaviorThaw;
    behavior* behaviorNuke;
    behavior* behaviorFrozenCarry;
    behavior* behaviorFrozenThrow;
    behavior* behaviorDeath;
    behavior* behaviorBlock;
    behavior* behaviorBlockHit;
    behavior* behaviorEscapeNoEnter;
    behavior* behaviorWaitNoEnter;
    behavior* behaviorJump;
    behavior* behaviorCover;
    behavior* behaviorShield;
    behavior* behaviorRangeAttack;
    behavior* behaviorFrozenDamage;
    zTransientNode* transientBehavior;
    S32 transientTotal;
    S32 transientMax;
    F32 inStateTimer;
    U32 enteredBehavior;

public:
    zBehaviorManager();

    behavior* getCurrentBehavior()
    {
        if (transientTotal <= 0) return behaviorCurrentNonTransient; return transientBehavior[transientTotal - 1].transient;
    }

    xEnt* getOwner() { return behaviorDefault->getOwner(); }
    void ResetTimeInState() { inStateTimer = 0.0f; }

    virtual bool TestForJumpBehaviorChange(F32);
    virtual bool TestForShieldBehaviorChange(F32);
    virtual bool TestForDeathVolumeBehaviorChange(F32);
    virtual void testForBehaviorChange(F32 dt);
    virtual bool testForCompleteChange(F32);
    virtual void setDefaultBehavior(behavior* inDefault) { behaviorDefault = inDefault; }
    virtual void preupdate(F32);
    virtual void update(F32 dt);
    virtual void staticSetup();
    virtual void reset();
    virtual void exit();
    virtual void add_states(xAnimTable* table);
    virtual void add_transitions(xAnimTable* table);
    virtual void preRender();
    virtual void render();
    virtual void beforeAnimMatrices(xAnimPlay* play, xQuat* quat, xVec3* tran, S32 boneCount);
    virtual bool systemEvent(xBase* from, xBase* to, U32 to_event, const F32* to_param, xBase* to_param_widget, U32 to_param_widget_id);
    virtual void nuke(xEnt*, xVec3* sourcePos, F32 inTime, F32 inRadius, F32 outRadius);
    virtual void damage(zCombatDamageInfo& damageInfo);
    virtual void carry(zPlayer*);
    virtual bool collisionResponse(const xVec3& current_dir, const SphereCollisionResults& scene_collide, xVec3& response_dpos);
    virtual void registerCollision(const SphereCollisionResults& scene_collide);
    virtual void RunDamageBehavior(behavior* dmgBehavior, zCombatDamageInfo& damageInfo);

#if DEBUG || RELEASE
    virtual void debugDisplay();
    virtual void debugRender();
    virtual void addTweaks(const char*);
#endif

    void setNukeBehavior(behavior* inNuke) { behaviorNuke = inNuke; }
    behavior* getDamageBehavior() { return behaviorDamage; }
    behavior* getProjectileBehavior() { return behaviorProjectile; }
    behavior* getFrozenBehavior() { return behaviorFrozen; }
    behavior* getCarryBehavior() { return behaviorCarry; }
    behavior* getThrowBehavior() { return behaviorThrow; }
    behavior* getFrozenCarryBehavior() { return behaviorFrozenCarry; }
    behavior* getFrozenThrowBehavior() { return behaviorFrozenThrow; }
    behavior* getDeathBehavior() { return behaviorDeath; }
    F32 GetAIHelperHintSafeDistance() { return getCurrentBehavior()->GetAIHelperHintSafeDistance(); }
    behavior* getBlockBehavior() { return behaviorBlock; }
    behavior* getBlockHitBehavior() { return behaviorBlockHit; }
    behavior* getEscapeNoEnterBehavior() { return behaviorEscapeNoEnter; }
    behavior* getJumpBehavior() { return behaviorJump; }
    behavior* getShieldBehavior() { return behaviorShield; }
    behavior* getFrozenDamageBehavior() { return behaviorFrozenDamage; }

    void createTransientStack(S32 inMax);
    bool CanBeTargeted();
    bool CanBeInterruptedForIncidental();
    bool IsFrozen();
    bool IsInDamageBehavior();
    bool IsCurrentBehavior(behavior* inBehavior); // UNUSED
    void addBehavior(behavior* new_behavior, S32 priority);
    void setBehavior(behavior* new_behavior);
    behavior* getBehavior(U32 type); // UNUSED
    void PushTransient(behavior* pushTransient, zTransientNodeData* initData);
    zTransientNodeData* GetPushedTransientData(); // UNUSED
    void PopTransient();
    void ResetTransients(bool enterCurBehavior);
    behavior* GetTransientTop(); // UNUSED

    template <class T>
    void addBehavior(zBehaviorImplementation<T>* new_behavior, T* owner, S32 priority)
    {
        new_behavior->setOwner(owner);
        addBehavior(new_behavior, priority);
    }
};

U32 ErrorCB(xAnimTransition*, xAnimSingle*, void*);

#endif
