#ifndef ZINTERACTION_H
#define ZINTERACTION_H

#include "xBase.h"
#include "xCollide.h"
#include "xMath3.h"
#include "zInteractionAsset.h"
#include "zOtherAsset.h"

struct xAnimSingle;
struct xAnimTable;
struct xAnimTransition;
struct xEnt;
struct xLight;
struct zCommonPlayer;
struct zEntTrigger;
struct zScene;

enum zInteractionType
{
    eInteractionTypeSwitchLever,
    eInteractionTypeLaunch,
    eInteractionTypeLookoutPoint,
    eInteractionTypeDistractionPoint,
    eInteractionTypeCount
};

class zInteraction : public xBase
{
protected:
    zCommonPlayer* interactingPlayer;
    zInteractionAsset* asset;
    zInteractionType type;
    xEnt* object;
    bool activated;
    bool available;

public:
    zInteraction(zInteractionAsset* theAsset);
    void Reset();

    virtual void Start(zCommonPlayer* player) { interactingPlayer = player; }
    virtual void Stop();
    virtual void Ready() {}
    zInteractionType GetType() const { return type; }
    xEnt* GetObject() { return object; }
    bool IsInteractionable() const { return activated && available; }
};

class zTriggerInteraction : public zInteraction
{
public:
    zTriggerInteraction(zTriggerInteractionAsset* theAsset);
    void Reset();
    void Update(F32 dt); // UNUSED
    void Render();
    bool CheckTrigger(zCommonPlayer* player);
    bool StartInteracting(zCommonPlayer* player);

protected:
    F32 logoAlpha;
    zEntTrigger* trigger;
};

enum zSwitchLeverState
{
    eSwitchLeverOff,
    eSwitchLeverOn,
    eSwitchLeverSwitchingOff,
    eSwitchLeverSwitchingOn,
    eSwitchLeverCount
};

class zSwitchLever : public zTriggerInteraction
{
public:
    static void Init(xBase& data, xDynAsset& asset, size_t asset_size);
    static void EventCB(xBase* from, xBase* to, U32 toEvent, const F32* toParam, xBase* toParamWidget,
                        U32 toParamWidgetID);
    static void SceneReset(zScene* zsc);

    zSwitchLever(zSwitchLeverAsset* theAsset);
    void SwitchedOn();
    void SwitchedOff();
    void SwitchChangeCB(xAnimTransition*, xAnimSingle* anim);
    void Reset();
    void CollisionOn();
    void CollisionOff();
    void EventCB(xBase* from, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32 toParamWidgetID);
    void Activate(bool active);
    virtual void Start(zCommonPlayer* thePlayer);
    virtual void Stop();
    void Update(F32 dt);
    void Render();
    virtual void Ready();
    bool Available();
    bool Lock(xEnt* ent); // UNUSED
    void Unlock(xEnt* ent); // UNUSED

    bool Switching() { return state == eSwitchLeverSwitchingOff || state == eSwitchLeverSwitchingOn; }
    zSwitchLeverAsset* GetAsset() { return (zSwitchLeverAsset*)asset; }
    zSwitchLeverState GetState() { return state; }

protected:
    pointer_asset playerLocation;
    xLight* light;
    zSwitchLeverState state;
    F32 animPercent;
    xEnt* lockedEntity;
    xBase* sparksOff;
    xBase* sparksOn;
    F32 collisionTempOffTimer;
};

struct LeavesState
{
    bool have_bone_pos;
    xVec3 last_bone_pos;
    F32 num_leaves;
};

enum zLaunchState
{
    eLaunchStateReleased,
    eLaunchStateIntro,
    eLaunchStateWindupGrab,
    eLaunchStateWindupReelIn,
    eLaunchStateWindupFlingWait,
    eLaunchStateFlingBegin,
    eLaunchStateFlungLift,
    eLaunchStateFlungFall,
    eLaunchStateFlungLand,
    eLaunchStateCount,
    eLaunchStateForceSize = FORCEENUMSIZEINT
};

class zLaunch : public zInteraction
{
public:
    static void Init(xBase& data, xDynAsset& asset, size_t asset_size);
    static void EventCB(xBase* from, xBase* to, U32 toEvent, const F32* toParam, xBase* toParamWidget,
                        U32 toParamWidgetID);
    static xAnimTable* CreateAnimTable();

    void SceneInit();
    zLaunch(zLaunchAsset* theAsset);
    void Reset();
    void StartBlur();
    void StopBlur();
    bool CheckPlayer(zCommonPlayer* player, F32& maxAlpha, F32& yaw, F32& yawDiff);
    void WindupGrab();
    void Update(F32 dt);
    void Render();
    void EarlyQuit();
    void GotoLiftState();
    void EventCB(xBase* from, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32 toParamWidgetID);

    zLaunchAsset* GetAsset() const { return (zLaunchAsset*)asset; }
    zLaunchState GetState() const { return launchState; }
    F32 GetJumpYaw() const { return jumpYaw; }
    void Release() { launchState = eLaunchStateReleased; }

protected:
    F32 jumpYaw;
    xVec3* target;
    F32 initYaw;
    F32 deltaYaw;
    xVec3 initPos;
    F32 currAlpha;
    xParabola path;
    F32 param;
    zLaunchState launchState;

public:
    xMat4x3 playerMat;
    LeavesState leaves;
};

void zInteraction_SceneInit(zScene* zsc);
void zInteraction_SceneReset(zScene* zsc);
void zInteraction_Update(F32 dt);
void zInteraction_Render();
void zInteraction_AddTweaks();
void zLaunch_SceneInit(zScene* zsc);
void zLaunch_SceneReset(zScene* zsc);

#endif
