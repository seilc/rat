#ifndef ZHEISTMOVEMENTPATH_H
#define ZHEISTMOVEMENTPATH_H

#include "xBase.h"
#include "zHeistMovementPathAsset.h"

#include <rwcore.h>

struct xMovePoint;
class zHeistMovementPath;

class zHeistMovementPathManager
{
public:
    void Init();
    void Reset(); // UNUSED
    void Exit();
    void RenderOverlays();
    void RegisterPath(zHeistMovementPath* regPath);
    S32 AddToPathCount();
    void InsertPath(zHeistMovementPath* insPath, S32 idx);
    void SetDefaultPathSelect(S32 pathIdx, S32 atStart);
    void NextPathSelect(S32 pathIdx, S32 atStart);
    void PrevPathSelect(S32 pathIdx, S32 atStart);
    bool ValidSelectedPath();

protected:
    S32 pathCount;
    zHeistMovementPath** pathArray;
    S32 selectedPathIdx;
};

class zHeistMovementPath : public xBase
{
public:
    zHeistMovementPath(zHeistMovementPathAsset* theAsset);

    static void Init(xBase& data, xDynAsset& asset, size_t asset_size);
    void SceneEnter();
    bool ValidatePath();
    void RenderOverlay(S32 selectedPath);
    static void EventCB(xBase* from, xBase* to, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32 toParamWidgetID);
    void EventCB(xBase*, U32 toEvent, const F32*, xBase*, U32);
    void StoreConnectingPathIndices();
    S32 GetDefaultPathSelectIdx(S32 atStart);
    S32 GetNextPathSelectIdx(S32 currSelectIdx, S32 atStart);
    S32 GetPrevPathSelectIdx(S32 currSelectIdx, S32 atStart);
    bool ConnectedAtStart(S32 testIdx);
    bool ConnectedAtEnd(S32 testIdx);

    S32 GetPathArrayIdx() { return pathArrayIdx; }
    static void SetHeistMovementPathManager(zHeistMovementPathManager* inManager) { heistMovementPathManager = inManager; }
    bool Traversible() { return pathState == 0; }

protected:
    static zHeistMovementPathManager* heistMovementPathManager;

    zHeistMovementPathAsset* pathAsset;
    S32 pathArrayIdx;
    S32 numPoints;
    xMovePoint* startingPoint;
    xMovePoint* endingPoint;
    xMovePoint* gangMemberDetectionPoint;
    xMovePoint* enemyDetectionPoint;
    xMovePoint** movePointChain;
    RwIm3DVertex* vertexArray;
    S32 connectStartPathArrayIdx[MAX_CONNECTING_PATHS];
    S32 connectEndPathArrayIdx[MAX_CONNECTING_PATHS];
    U32 pathState;
};

#endif
