#ifndef ZCOMMONPLAYERACTIONS_H
#define ZCOMMONPLAYERACTIONS_H

#include "zCommonPlayer.h"
#include "zInteraction.h"

class zCommonPlayerAction : public zPlayerAction
{
public:
    zCommonPlayer* GetCommonPlayer() { return (zCommonPlayer*)player; }

    PLAYER_ACTION_DEST_CHECK(zCommonPlayerAction, LandCheck)
};

class zPlayerInteraction : public zCommonPlayerAction
{
public:
    virtual void Begin();
    virtual void End();

    U32 NotInteractingCheck(xAnimTransition* tran, xAnimSingle* anim);
    U32 StartCheck(zInteractionType type);
};

void zCommonPlayerActionsNormalTransitions(zPlayerActionManager* manager, xAnimTable* table, const char* fromState, U16 priority, F32 blend, U32 flags = 0, U32 userFlags = 0);
void zCommonPlayerActionsAirTransitions(zPlayerActionManager* manager, xAnimTable* table, const char* transitionString);

#endif
