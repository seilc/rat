#ifndef ZCOMBAT_H
#define ZCOMBAT_H

#include "zHitParameters.h"
#include "xHierarchyBound.h"
#include "zCombatAttack.h"
#include "zCombatEffects.h"
#include "xSkyDome.h"

// xAnimState::UserFlags
// GUESSED NAMES
#define COMBATANIM_ATTACK 0x4000000
#define COMBATANIM_ATTACK_CONTINUE 0x8000000

// zCombatDamageInfo::flags
// GUESSED NAMES
#define k_ZCOMBATDAMAGEINFO_FORCE_KNOCKBACK 0x1
#define k_ZCOMBATDAMAGEINFO_FORCE_DAMAGE 0x2
#define k_ZCOMBATDAMAGEINFO_NO_RUMBLE 0x4
#define k_ZCOMBATDAMAGEINFO_NO_HIT_REACTION 0x8
#define k_ZCOMBATDAMAGEINFO_USE_HIT_LOCATION 0x10

struct zCombatDamageInfo
{
    zCombatDamageInfo() : flags(0) {}
    zCombatDamageInfo(xBase* from, S32 damage, zHitSource source, zHitTarget target, const xVec3& knockback, const xVec3& hitLocation, const xVec3& direction, S32 flags = 0)
        : flags(flags), from(from), damage(damage), source(source), target(target), knockback(knockback), hitLocation(hitLocation), direction(direction)
    {
    }

    S32 flags;
    xBase* from;
    S32 damage;
    zHitSource source;
    zHitTarget target;
    xVec3 knockback;
    xVec3 hitLocation;
    xVec3 direction;
};

struct zCombat
{
    struct sphereInfo
    {
        xSphere sphere;
        xSphere previousSphere;
    };

    class CheckForCollisionWrapper
    {
    public:
        CheckForCollisionWrapper(xEnt* _attacker, xSweptSphere* _sphere, zCombat* _combat, const xVec3* _move_dir)
            : attacker(_attacker), sphere(_sphere), combat(_combat), move_dir(_move_dir)
        {
        }

        bool operator()(xEnt& ent) const;

    private:
        xEnt* attacker;
        xSweptSphere* sphere;
        zCombat* combat;
        const xVec3* move_dir;
    };

    static const S32 MAX_HIT_OBJECTS = 24;

    xHierarchyBound bounds;
    U32 lastBoundUpdateTime;
    S16 currentHitPoints;
    S16 maximumHitPoints;
    U16 stateTableSize;
    const zCombatAttack* stateTable;
    const xAnimState* animationState;
    const zCombatAttack* runningAttack;
    F32 runningAttackTimer;
    xEnt* lastNPCDamaged;
    bool disableMovement;
    bool runningEffect;
    bool runningBlur;
    bool hitting;
    bool hitEnv;
    bool hitObject;
    bool forceReset;
    U8 hitObjectCount;
    xEnt* hitObjects[MAX_HIT_OBJECTS];
    S16 currentDamage;
    S16 lastHitDamage;
    zHitSource lastHitSource;
    zHitTarget lastHitTarget;
    sphereInfo location[MAX_HIT_BONES];
    S32 (*envCollisionCB)(xEnt*, xSweptSphere*, xEnv*);
    zCombatEffects::PunchEffect punchEffect;
    U32 effectParam;

    S32 Setup(const xHierarchyBoundInitData* initHierarchy, U32 boundsNumber);
    void Init(const xHierarchyBoundInitData* initHierarchy, F32 masterRadius, const zCombatAttack* stateTable,
              U16 stateTableSize, S32 hitPoints, F32 scale, const char* baseName, const char** boneNames, S32 boneCount);
    void PreUpdate(xEnt*, F32);
    bool ShouldRunEffect();
    zCombatAttack* FindAttackState(U32 id);
    void PostUpdate(xEnt* ent, F32 dt);
#if DEBUG || RELEASE
    void SetupTweaks(const char* base, xEnt* ent, const char** bones, S32 boneCount);
    void ExplodeCombatTweaks(const char* base, S32 baseSize);
#endif
    void UpdateSphere(xSphere* sphere, S32 boneNumber, const xMat4x3* mats, const xVec3* boneOffset);
    void UpdateBounds(xEnt* ent);
    void SendObjectHit(xEnt* attacker, xEnt* target, xSurface* surface, zHitTarget hitTarget, const xVec3* direction,
                       const xVec3* hit_loc, const xVec3* hit_norm, const xVec3* move_dir, bool hitEffect);
    void CheckForCollision(xEnt* attacker, xEnt* target, xSweptSphere* sphere, const xVec3* hitDirection);
    void CheckForCollisionEnv(xEnt* attacker, xEnv* env, xSweptSphere* sphere, const xVec3* hitDirection);
    void SweepSphere(xEnt* attacker, xVec3* pos1, xVec3* pos2, F32 radius);
    void CheckForHit(xEnt* attacker);
    void StartEffect(xEnt* attacker);
    void StopEffect(xEnt*);
    void RenderEffectModel(xEnt*);
    void RenderAfterEffect(xEnt*);
    void UpdateEffect(xEnt* attacker, F32 dt);
    void ContinueEffect();
    void StartBlur(xEnt* attacker);
    void StopBlur(xEnt* attacker);
    void UpdateBlur(xEnt* attacker, F32);

#if DEBUG || RELEASE
private:
    xEnt* DEBUG_ent;
    const char** DEBUG_bones;
    S32 DEBUG_boneCount;
#endif
};

void zCombatInit();
zCombatDamageInfo* zCombatGetActiveDamageInfo(); // UNUSED
void zCombatDamage(xEnt* ent, const zCombatDamageInfo& damageInfo);
U32 zCombatGetHitTarget(xEnt* attacker, xEnt* target);
U32 zCombatGetHitTarget(xVec3* attackerPos, xEnt* target);

inline zCombat* zCombatGetFrom(xEnt* ent)
{
    if (xSkyDome_EntityIsSkyDome(ent)) {
        return NULL;
    }
    return (zCombat*)ent->user_data;
}
inline zCombat* zCombatGetFrom(const xEnt* ent)
{
    if (xSkyDome_EntityIsSkyDome(ent)) {
        return NULL;
    }
    return (zCombat*)ent->user_data;
}

#endif
