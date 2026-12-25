#ifndef ZHEISTNPCINTERFACE_H
#define ZHEISTNPCINTERFACE_H

#include "xEnt.h"
#include "zHeistMovementPath.h"
#include "zHeistNPCInterfaceAsset.h"

class zHeistDistractionObject;
class zHeistGangMemberInterfaceManager;
class zHeistLookoutPoint;
class zHeistNPCDetectorEnemyInterfaceManager;
class zNPCBase;

struct zHeistNPCDetectorPrivateFlags
{
    bool hasPatrolRoute : 1;
    bool detectionEnabled : 1;
    U32 Pad : 30;
};

class zHeistNPCDetectorViewBlocker : public xBase
{
    struct PrivateFlags
    {
        bool isViewed : 1;
        bool isBlocking : 1;
        U32 Pad : 30;
    };

public:
    zHeistNPCDetectorViewBlocker(zHeistNPCDetectorViewBlockerAsset* theAsset);

    static void Init(xBase& data, xDynAsset& asset, size_t asset_size);
    void EventCB(xBase*, U32 toEvent, const F32*, xBase*, U32);
    static void EventCB(xBase* from, xBase* to, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32 toParamWidgetID);
    void SceneEnter();
    bool CanBlock();
    void Update(F32);
    void SetViewedFrom(xVec3* viewedFrom, xColor* drawColor);
    void RenderOverlay();

    static void SetDetectorEnemyInterfaceManager(zHeistNPCDetectorEnemyInterfaceManager* inMgr) { detectorEnemyInterfaceManager = inMgr; }
    S32 GetViewBlockerArrayIdx() { return viewBlockerArrayIdx; }
    xVec3* GetLocation() { return xEntGetPos(blockerObject); }
    F32 GetBlockerRadius() { return blockerAsset->blockerRadius; }
    F32 GetSafeAreaLength() { return blockerAsset->safeAreaLength; }
    F32 GetSafeAreaHeight() { return blockerAsset->safeAreaHeight; }

protected:
    static zHeistNPCDetectorEnemyInterfaceManager* detectorEnemyInterfaceManager;

    PrivateFlags privateFlags;
    xEnt* blockerObject;
    xVec3 safeAreaOrientation;
    zHeistNPCDetectorViewBlockerAsset* blockerAsset;
    S32 viewBlockerArrayIdx;
};

// zHeistNPCDetectorEnemyInterface::detectionState
// GUESSED NAMES
#define k_ZHEISTNPC_STATE_IDLE 0
#define k_ZHEISTNPC_STATE_PATROL_FORWARD 1
#define k_ZHEISTNPC_STATE_PATROL_BACKWARD 2
#define k_ZHEISTNPC_STATE_ALERTED 3
#define k_ZHEISTNPC_STATE_DETECTED_PLAYER 4
#define k_ZHEISTNPC_STATE_GOTO_GANG_MEMBER 5
#define k_ZHEISTNPC_STATE_AT_GANG_MEMBER 6
#define k_ZHEISTNPC_STATE_GOTO_DISTRACTION 7
#define k_ZHEISTNPC_STATE_DISTRACTED 8

// zHeistNPCDetectorEnemyInterface::Detect
// GUESSED NAMES
#define k_ZHEISTNPC_DETECT_DETECTED 0
#define k_ZHEISTNPC_DETECT_ALERTED 1
#define k_ZHEISTNPC_DETECT_NONE 2

class zHeistNPCDetectorEnemyInterface : public xBase
{
public:
    xEnt* GetEnt();
    zNPCBase* GetNPCBase();
    void BuildPatrolRoute();
    S32 NextPatrolPoint();
    zHeistNPCDetectorEnemyInterface(zHeistNPCDetectorEnemyInterfaceAsset* theAsset);

    static void Init(xBase& data, xDynAsset& asset, size_t asset_size);
    void EventCB(xBase* from, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32);
    static void EventCB(xBase* from, xBase* to, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32 toParamWidgetID);
    void SceneEnter();
    void Update(F32 dt);
    void RenderOverlay();
    U32 Detect(xVec3* location);
    void ShowViewBlockerSafeAreas(zHeistNPCDetectorViewBlocker* blocker);

    static void SetDetectorEnemyInterfaceManager(zHeistNPCDetectorEnemyInterfaceManager* inMgr) { detectorEnemyInterfaceManager = inMgr; }
    S32 GetInterfaceArrayIdx() { return interfaceArrayIdx; }
    bool DetectionEnabled() { return privateFlags.detectionEnabled; }
    bool CanDetect() { return detectionState <= k_ZHEISTNPC_STATE_PATROL_BACKWARD && privateFlags.detectionEnabled; }

protected:
    static zHeistNPCDetectorEnemyInterfaceManager* detectorEnemyInterfaceManager;

    zHeistNPCDetectorPrivateFlags privateFlags;
    zHeistNPCDetectorEnemyInterfaceAsset* npcAsset;
    xBase* objBase;
    xEnt* detectedObj;
    S32 interfaceArrayIdx;
    S32 currentPoint;
    S32 numPatrolPoints;
    xMovePoint** patrolRoute;
    S32 detectionState;
    xMovePoint* destinationPoint;
    F32 distractTimer;
    zHeistDistractionObject* distractor;
    F32 detectionFOV;
    F32 alertFOV;
    xColor safeAreaColor;
};

class zHeistNPCDetectorEnemyInterfaceManager
{
public:
    void Init();
    void Reset(); // UNUSED
    void Exit();
    void RenderOverlays();
    void Update(F32 dt);
    S32 AddToInterfaceCount();
    S32 AddToViewBlockerCount();
    void RegisterInterface(zHeistNPCDetectorEnemyInterface* regInterface);
    void InsertInterface(zHeistNPCDetectorEnemyInterface* insInterface, S32 idx);
    void RegisterViewBlocker(zHeistNPCDetectorViewBlocker* regViewBlocker);
    void InsertViewBlocker(zHeistNPCDetectorViewBlocker* insViewBlocker, S32 idx);
    bool IsBlocked(xVec3* viewPos, xVec3* lookPos);

    S32 GetInterfaceCount() { return interfaceCount; }
    zHeistNPCDetectorEnemyInterface* GetInterface(S32 idx) { return idx < interfaceCount && idx >= 0 ? interfaceArray[idx] : NULL; }

protected:
    S32 interfaceCount;
    S32 viewBlockerCount;
    zHeistNPCDetectorEnemyInterface** interfaceArray;
    zHeistNPCDetectorViewBlocker** viewBlockerArray;
};

// zHeistGangMemberPrototypeNavData::direction
// GUESSED NAMES
#define k_ZHEISTGANG_DIRECTION_FORWARD 0
#define k_ZHEISTGANG_DIRECTION_BACKWARD 1
#define k_ZHEISTGANG_DIRECTION_NONE 2

struct zHeistGangMemberPrototypeNavData
{
    void Reset();
    S32 GetNextIdx();
    void SetDirection(S32 inDir);
    void SetStartingPointIdx(S32 inIdx);

    S32 GetCurrentIdx() { return currentMovePointIdx; }

private:
    S32 currentMovePointIdx;
    S32 direction;
};

// zHeistGangMemberInterface::actionType
// GUESSED NAMES
#define k_ZHEISTGANG_ACTION_MOVING 0
#define k_ZHEISTGANG_ACTION_PAUSED 1
#define k_ZHEISTGANG_ACTION_STOPPED 2
#define k_ZHEISTGANG_ACTION_DETECTED 3
#define k_ZHEISTGANG_ACTION_CAUGHT 4
#define k_ZHEISTGANG_ACTION_RETREATING 5
#define k_ZHEISTGANG_ACTION_WAITING 6

class zHeistGangMemberInterface : public xBase
{
    struct PrivateFlags
    {
        bool atStart : 1;
        bool on : 1;
        U32 pad : 30;
    };

public:
    zHeistGangMemberInterface(zHeistGangMemberInterfaceAsset* theAsset);

    static void Init(xBase& data, xDynAsset& asset, size_t asset_size);
    static void EventCB(xBase* from, xBase* to, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32 toParamWidgetID);
    void EventCB(xBase*, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32);
    void SceneEnter();
    void RenderOverlay(S32 selectedGangMember);
    void Update(F32 dt);
    void GetLocation(xVec3* gangMemberLoc);

    static void SetGangMemberInterfaceManager(zHeistGangMemberInterfaceManager* inMgr) { gangMemberInterfaceManager = inMgr; }
    S32 GetCurrentPathIdx() { return currPathIdx; }
    bool GetAtStart() { return privateFlags.atStart; }
    bool GetOn() { return privateFlags.on; }
    S32 GetInterfaceArrayIdx() { return interfaceArrayIdx; }
    S32 GetCurrentAction() { return actionType; }

protected:
    static zHeistGangMemberInterfaceManager* gangMemberInterfaceManager;

    S32 interfaceArrayIdx;
    zHeistGangMemberInterfaceAsset* gangMemberAsset;
    xEnt* gangMember;
    S32 currPathIdx;
    zHeistGangMemberPrototypeNavData navData;
    S32 actionType;
    xBase* actionObject;
    zHeistMovementPath* lastPath;
    PrivateFlags privateFlags;
};

class zHeistGangMemberInterfaceManager
{
public:
    void Init();
    void Reset(); // UNUSED
    void Exit();
    void RenderOverlays();
    void Update(F32 dt);
    void ResetSelection(zHeistLookoutPoint* lookoutPoint);
    S32 AddToInterfaceCount();
    void RegisterInterface(zHeistGangMemberInterface* regInterface);
    void InsertInterface(zHeistGangMemberInterface* insInterface, S32 idx);
    void PlayerSelectNextGangMember(zHeistLookoutPoint* lookoutPoint);
    void PlayerSelectPrevGangMember(zHeistLookoutPoint* lookoutPoint);
    void PlayerSelectNextPath();
    void PlayerSelectPrevPath();
    void ExecuteCommand();
    bool ValidSelectedGangMember(zHeistLookoutPoint* lookoutPoint);
    void CheckSelectedPath();

    S32 GetInterfaceCount() { return gangMemberInterfaceCount; }
    zHeistGangMemberInterface* GetInterface(S32 idx) { return idx < gangMemberInterfaceCount && idx >= 0 ? interfaceArray[idx] : NULL; }

protected:
    S32 gangMemberInterfaceCount;
    zHeistGangMemberInterface** interfaceArray;
    zHeistMovementPathManager* heistMovementPathManager;
    S32 selectedGangMemberIdx;
};

class zHeistNPCInterfaceManager
{
public:
    void Init();
    void Reset(); // UNUSED
    void Exit();
    void Update(F32 dt);
    void RenderOverlays();
    void ResetSelection(zHeistLookoutPoint* lookoutPoint);
    void SelectNextGangMember(zHeistLookoutPoint* lookoutPoint);
    void SelectPrevGangMember(zHeistLookoutPoint* lookoutPoint);
    void SelectNextPath();
    void SelectPrevPath();
    void ExecuteCommand();
    void CheckSelected(zHeistLookoutPoint* lookoutPoint);

protected:
    zHeistNPCDetectorEnemyInterfaceManager* heistNPCDetectorEnemyInterfaceManager;
    zHeistGangMemberInterfaceManager* heistGangMemberInterfaceManager;
};

#endif
