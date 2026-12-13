#ifndef XTRIGGERASSET_H
#define XTRIGGERASSET_H

#include "xMath3.h"

struct xTriggerAsset
{
    xVec3 p[4];
    union
    {
        xVec3 direction;
        xVec3 safeAreaCenter;
        struct
        {
            U32 curveID;
            U32 cameraAID;
            U32 cameraBID;
        } camTransition;
    };
    U16 flags;
    U16 safeAreaRadius;
};

// xTriggerAsset::flags
enum
{
    eDirectionalTrigger = 0x1, // GUESSED NAME
    eJumpVolume = 0x2, // GUESSED NAME
    eNoEnterVolume = 0x4, // GUESSED NAME
    eSlowEnemyCollisionVolume = 0x8,
    eInteractionVolume = 0x10,
    eJumpFaceBlocked0 = 0x20, // GUESSED NAME
    eJumpFaceBlocked1 = 0x40, // GUESSED NAME
    eJumpFaceBlocked2 = 0x80, // GUESSED NAME
    eJumpFaceBlocked3 = 0x100, // GUESSED NAME
    eJumpFaceBlockedMask = 0x1E0, // GUESSED NAME
    ePlayerJumpVolume = 0x200, // GUESSED NAME
    eNPCJumpVolume = 0x400, // GUESSED NAME
    eHeightVolume = 0x800,
    eCameraTransitionVolume = 0x1000, // GUESSED NAME
    eNPCDeathVolume = 0x2000, // GUESSED NAME
    eSpecialVolumesMask = 0x380E
};

#endif
