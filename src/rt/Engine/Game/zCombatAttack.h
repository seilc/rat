#ifndef ZCOMBATATTACK_H
#define ZCOMBATATTACK_H

#include "xEnt.h"

struct zAnimCacheEntry;
struct zShrapnelAsset;

// GUESSED NAMES
#define MAX_HIT_BONES 4
#define MAX_EFFECT_BONES 2

enum zAttackHitEffect
{
    zAHE_NONE,
    zAHE_PUNCH_SMALL,
    zAHE_PUNCH_NORMAL,
    zAHE_PUNCH_HUGE,
    zAHE_KICK_SMALL,
    zAHE_KICK_NORMAL,
    zAHE_KICK_HUGE,
    zAHE_DOWN_SMASH_SMALL,
    zAHE_DOWN_SMASH_NORMAL,
    zAHE_DOWN_SMASH_HUGE,
    zAHE_COUNT
};

enum zAttackEffect
{
    zAE_NONE = 0x0,
    zAE_SIMPLE_STREAK = 0x1,
    zAE_BODY_SLAM_RINGS = 0x2,
    zAE_BODY_SLAM_DROP = 0x4,
    zAE_BODY_SLAM_LAND = 0x8,
    zAE_FIST_CONE = 0x10,
    zAE_TWO_BONE_STREAK = 0x20,
    zAE_PARTICLE_TRAIL = 0x40,
    zAE_COUNT = 0x41
};

// zCombatAttack::flags
// GUESSED NAMES, except zASF_USE_ENV_COLLISION_CB
#define zASF_DAMAGE_FALLOFF 0x1
#define zASF_STREAK_FOLLOWS_ATTACKER 0x2
#define zASF_USE_ENV_COLLISION_CB 0x4
#define zASF_MULTI_HIT 0x10

class zCombatAttack
{
public:
    typedef void(*hitCallback)(xEnt*, const zCombatAttack*, xEnt*, const xVec3*, const xVec3*); // GUESSED NAME

    struct hitBoneInfo
    {
        U16 bone;
        xVec3 boneOffset;
    };

    struct effectBone
    {
        U16 bone;
        zAnimCacheEntry* positionCache;
    };

    struct RumbleEffectParams
    {
        F32 startTime;
        U32 emitterID;
    };

    struct ShrapnelEffectParams
    {
        U32 id;
        zShrapnelAsset* asset;
        F32 startTime;
    };

    struct BlurEffectParams
    {
        F32 start;
        F32 end;
        F32 life;
        F32 alpha;
        F32 fadeInTime;
        F32 fadeOutTime;
    };

    struct FlashEffectParams
    {
        S16 alpha;
        F32 time;
    };

    U32 state;
    F32 attackStart;
    F32 attackEnd;
    F32 attackRadius;
    hitBoneInfo hitBones[MAX_HIT_BONES];
    S16 damage;
    U16 source;
    F32 velocityUp;
    F32 velocityAway;
    U32 flags;
    U16 effect;
    U16 hitEffect;
    F32 effectStart;
    F32 effectEnd;
    effectBone effectBones[MAX_EFFECT_BONES];
    RumbleEffectParams rumbleEffect;
    ShrapnelEffectParams shrapnelEffect;
    BlurEffectParams blurEffect;
    FlashEffectParams flashEffect;
    hitCallback hitCB;

    zCombatAttack();
};

#endif
