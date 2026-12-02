#ifndef ZNPCATTACKER_H
#define ZNPCATTACKER_H

#include "types.h"

namespace zNPC {
class zNPCCommon;
}

enum ezNPCAttackerType
{
    ezNPCAT_Melee,
    ezNPCAT_Range,
    ezNPCAT_All,
    ezNPCAT_Total
};

enum
{
    zPLAYER_MAX_ATTACKERS = 128
};

struct zNPCAttackerData
{
    zNPC::zNPCCommon* npcAttacker[zPLAYER_MAX_ATTACKERS];
    S32 npcAttackerTotal;
    S32 npcAttackerTotalLastFrame;
};

#endif
