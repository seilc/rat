#ifndef ZCOMMONPLAYERACTIONS_H
#define ZCOMMONPLAYERACTIONS_H

#include "zCommonPlayer.h"

class zCommonPlayerAction : public zPlayerAction
{
public:
    zCommonPlayer* GetCommonPlayer() { return (zCommonPlayer*)player; }

    PLAYER_ACTION_DEST_CHECK(zCommonPlayerAction, LandCheck)
};

void zCommonPlayerActionsNormalTransitions(zPlayerActionManager* manager, xAnimTable* table, const char* fromState, U16 priority, F32 blend, U32 flags = 0, U32 userFlags = 0);
void zCommonPlayerActionsAirTransitions(zPlayerActionManager* manager, xAnimTable* table, const char* transitionString);

#endif
