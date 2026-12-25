#ifndef ZNPCCOMMONBEHAVIOR_H
#define ZNPCCOMMONBEHAVIOR_H

#include "zNPCCommon.h"
#include "zNPCMove.h"
#include "zNPCInterestPointerAsset.h"

class zNPCCustomAV;
struct pointer_asset;

namespace zNPC {

class zNPCInterestPointer : public xBase
{
public:
    static void Init(xBase& data, xDynAsset& asset, size_t asset_size);

    bool Seize();
    bool Release();

    zNPCInterestPointerAsset* interestPointerAsset;

protected:
    S32 seized;
};

void zNPCInterestPointerInit(zNPCInterestPointer* data, zNPCInterestPointerAsset* asset);

class zNPCCommonAnimTest : public zNPCCommonBehavior
{
public:
    virtual const char* getName() { return "zNPCCommonAnimTest"; }
    virtual void enterBehavior(const zNPCCommonBehavior* prev_behavior);
    virtual void updateBehavior(F32 dt);
    virtual bool grabbable(GrabType) { return true; }
    virtual bool DamageTransitionAllowable() { return true; }
};

class zNPCCommonPlayTaunt : public zNPCCommonBehavior
{
public:
    virtual const char* getName() { return "zNPCCommonPlayTaunt"; }
    virtual void enterBehavior(const zNPCCommonBehavior* prev_behavior);
    virtual void updateBehavior(F32 dt);
    virtual bool isTransientComplete();
    virtual bool DamageTransitionAllowable() { return true; }
    virtual bool EscapeNoEnterTransitionAllowable() { return true; }

    F32 playTimer;
};

class zNPCCommonNukeTransient : public npc_nuke
{
public:
    static void create_anim_table(xAnimTable* table);

    virtual const char* getName() { return "zNPCCommonNukeTransient"; }
    virtual void enterBehavior(const zNPCCommonBehavior* prev_behavior);
    virtual void updateBehavior(F32 dt);
    virtual bool isTransientComplete();
    virtual bool grabbable(GrabType) { return false; }
    virtual bool EscapeNoEnterTransitionAllowable() { return false; }
};

// zNPCCommonMoveToTransient::movingState
// GUESSED NAMES
#define k_ZNPCMOVETO_STATE_MOVING 0
#define k_ZNPCMOVETO_STATE_FACING 1
#define k_ZNPCMOVETO_STATE_ARRIVED 2
#define k_ZNPCMOVETO_STATE_DONE 3

class zNPCCommonMoveToTransient : public zNPCMove
{
public:
    virtual const char* getName() { return "zNPCCommonMoveToTransient"; }
    virtual void setup();
    virtual void enterBehavior(const zNPCCommonBehavior* prev_behavior);
    virtual void exitBehavior();
    virtual void updateBehavior(F32 dt);
    virtual bool isTransientComplete();

    F32 GetCloseEnoughToTargetDistance() { return closeEnoughToTargetDist; }
    void SetCloseEnoughToTargetDistance(F32 inDist) { closeEnoughToTargetDist = inDist; }

    xEnt* GetMoveToEnt();
    xVec3* GetMoveToPosition();
    bool HasReachedTarget();
    pointer_asset* HasPointer();
    bool UpdateFacedDirection(F32 dt);

    virtual bool grabbable(GrabType) { return true; }

protected:
    S32 movingState;
    F32 closeEnoughToTargetDist;
};

class zNPCCommonPlayCustomTransient : public zNPCMove
{
public:
    virtual const char* getName() { return "zNPCCommonPlayCustomTransient"; }
    virtual void setup();
    virtual void enterBehavior(const zNPCCommonBehavior* prev_behavior);
    virtual void exitBehavior();
    virtual void updateBehavior(F32 dt);
    virtual bool isTransientComplete();
    virtual bool DamageTransitionAllowable() { return !owner->get_instance()->InSpawnState(); }
    virtual bool DodgeTransitionAllowable() { return false; }
    virtual bool CanBeFrozen() { return false; }

    zNPCCustomAV* customAV;
    S32 exitOntoNavmesh;
};

class zNPCCommonInterestingIdle : public zNPCMove
{
public:
    virtual const char* getName() { return "zNPCCommonInterestingIdle"; }
    virtual void enterBehavior(const zNPCCommonBehavior* prev_behavior);
    virtual void exitBehavior();
    virtual void SetAsNotCurrent();
    virtual void updateBehavior(F32 dt);
    virtual bool grabbable(GrabType) { return true; }

    bool UpdateFacedDirection(F32 dt);
    zNPCInterestPointer* PickInterestPointer();

protected:
    bool firstUpdate;
    bool arrivedAtInterestPointer;
    U32 idleAnimID;
    U32 movementAnimID;
    F32 timeInIdle;
    F32 timeElapsedInIdle;
    zNPCInterestPointer* interestPointer;
};

bool zNPCCommonIdleToInterestingIdleTest(xEnt* owner, behavior*, behavior*); // UNUSED

}

#endif
