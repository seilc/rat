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
    eDirectionalTrigger = 0x1,
    eJumpVolume = 0x2,
    eNoEnterVolume = 0x4,
    eSlowEnemyCollisionVolume = 0x8,
    eInteractionVolume = 0x10,
    eJumpFaceBlocked0 = 0x20,
    eJumpFaceBlocked1 = 0x40,
    eJumpFaceBlocked2 = 0x80,
    eJumpFaceBlocked3 = 0x100,
    eJumpFaceBlockedMask = 0x1E0,
    ePlayerJumpVolume = 0x200,
    eNPCJumpVolume = 0x400,
    eHeightVolume = 0x800,
    eCameraTransitionVolume = 0x1000,
    eNPCDeathVolume = 0x2000,
    eSpecialVolumesMask = 0x380E
};

#endif
