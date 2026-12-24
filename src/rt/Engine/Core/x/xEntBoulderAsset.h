#ifndef XENTBOULDERASSET_H
#define XENTBOULDERASSET_H

#include "xDynAsset.h"
#include "xSndMgr.h"

// xEntBoulderAsset::flags
// GUESSED NAMES
#define k_XENTBOULDERASSET_NO_BOUNCE 0x1
#define k_XENTBOULDERASSET_DAMAGE_PLAYER 0x2
#define k_XENTBOULDERASSET_IGNORE_DESTRUCTIBLES 0x4
#define k_XENTBOULDERASSET_DAMAGE_NPCS 0x8
#define k_XENTBOULDERASSET_HURT_BY_SURFACE 0x10
#define k_XENTBOULDERASSET_KILLED_BY_OOB 0x20
#define k_XENTBOULDERASSET_SURFACE_MASK 0x70
#define k_XENTBOULDERASSET_HIT_BY_NPC 0x80
#define k_XENTBOULDERASSET_HIT_BY_PLAYER 0x100
#define k_XENTBOULDERASSET_KILL_TIMER 0x200
#define k_XENTBOULDERASSET_FORCED_AXIS 0x400
#define k_XENTBOULDERASSET_AXIS_RIGHT 0x800
#define k_XENTBOULDERASSET_AXIS_UP 0x1000

struct xEntBoulderAsset
{
    F32 gravity;
    F32 mass;
    F32 bounce;
    F32 friction;
    F32 maxVel;
    F32 maxAngVel;
    F32 stickiness;
    F32 bounceDamp;
    U32 flags;
    F32 killtimer;
    U32 hitpoints;
    union
    {
        U32 uSoundGroupHash;
        xSndGroupHandle soundID;
    };
    F32 minSoundVel;
    F32 maxSoundVel;
    F32 fSphereRadius;
    U8 uPad0;
    U8 uPad1;
    U8 uPad2;
    U8 uBoneIndex;
    F32 fInitNonCollideTime;
};

// xBoulderGeneratorAsset::flags
#define k_XBOULDERGENERATORASSET_LOCAL_SPACE 0x1 // GUESSED NAME

struct xBoulderGeneratorAsset : xDynAsset
{
    enum { VERSION = 1 };

    U32 object;
    xVec3 offset;
    F32 offsetRand;
    xVec3 initvel;
    F32 velAngleRand;
    F32 velMagRand;
    xVec3 rotation;
    U32 flags;
};

#endif
