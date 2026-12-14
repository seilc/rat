#include "xCommon.h"
#include "zHeistMovementPath.h"

#include "xColor.h"
#include "xGlobals.h"
#include "xMovePoint.h"
#include "xPad.h"
#include "xRenderState.h"
#include "xScene.h"
#include "xVec3.h"
#include "zEvent.h"
#include "zHeistManager.h"
#include "zScene.h"

zHeistMovementPathManager* zHeistMovementPath::heistMovementPathManager;

zHeistMovementPath::zHeistMovementPath(zHeistMovementPathAsset* theAsset)
{
    xBaseInit(this, theAsset);

    if (linkCount)
        link = (xLinkAsset*)(theAsset + 1);
    else
        link = NULL;

    eventFunc = EventCB;
    pathAsset = theAsset;

    xASSERT_FMT_L(46, theAsset->startingPointId, "The heist path \"%s\" doesn't have a starting point entity specified", xSceneID2Name(xglobals->sceneCur, theAsset->id));
    startingPoint = (xMovePoint*)zSceneFindObject(theAsset->startingPointId);
    xASSERT_FMT_L(48, startingPoint, "The heist path \"%s\" can't find its starting point (ID=0x%08x)", xSceneID2Name(xglobals->sceneCur, theAsset->id), theAsset->startingPointId);

    xASSERT_FMT_L(50, theAsset->endingPointId, "The heist path \"%s\" doesn't have a ending point entity specified", xSceneID2Name(xglobals->sceneCur, theAsset->id));
    endingPoint = (xMovePoint*)zSceneFindObject(theAsset->endingPointId);
    xASSERT_FMT_L(52, endingPoint, "The heist path \"%s\" can't find its starting point (ID=0x%08x)", xSceneID2Name(xglobals->sceneCur, theAsset->id), theAsset->endingPointId);

    xASSERT_FMT_L(54, theAsset->gangMemberDetectionPointId, "The heist path \"%s\" doesn't have a gang member detection point entity specified", xSceneID2Name(xglobals->sceneCur, theAsset->id));
    gangMemberDetectionPoint = (xMovePoint*)zSceneFindObject(theAsset->gangMemberDetectionPointId);
    // BUG: checks endingPoint, not gangMemberDetectionPoint
    xASSERT_FMT_L(56, endingPoint, "The heist path \"%s\" can't find its starting point (ID=0x%08x)", xSceneID2Name(xglobals->sceneCur, theAsset->id), theAsset->gangMemberDetectionPointId);

    xASSERT_FMT_L(58, theAsset->enemyDetectionPointId, "The heist path \"%s\" doesn't have an enemy detection point entity specified", xSceneID2Name(xglobals->sceneCur, theAsset->id));
    enemyDetectionPoint = (xMovePoint*)zSceneFindObject(theAsset->enemyDetectionPointId);
    // BUG: checks endingPoint, not enemyDetectionPoint
    xASSERT_FMT_L(60, endingPoint, "The heist path \"%s\" can't find its starting point (ID=0x%08x)", xSceneID2Name(xglobals->sceneCur, theAsset->id), theAsset->enemyDetectionPointId);

    movePointChain = NULL;
    numPoints = 0;

    if (!heistMovementPathManager) {
        zHeistManager::Create();
    }

    xASSERT_L(71, heistMovementPathManager);
    if (heistMovementPathManager) {
        pathArrayIdx = heistMovementPathManager->AddToPathCount();
    }

    pathState = 0;
}

void zHeistMovementPath::Init(xBase& data, xDynAsset& asset, size_t asset_size)
{
    xDynAssetValidate_L(82, asset, asset_size, zHeistMovementPathAsset, "Heist_Path");
    new (&data) zHeistMovementPath((zHeistMovementPathAsset*)&asset);
}

void zHeistMovementPath::SceneEnter()
{
    heistMovementPathManager->RegisterPath(this);
    StoreConnectingPathIndices();
}

bool zHeistMovementPath::ValidatePath()
{
    if (startingPoint == endingPoint) {
        xASSERT_FMT_L(98, 0, "Invalid heist path in %s, starting and ending points are the same",
                      xSceneID2Name(xglobals->sceneCur, id));
        return false;
    }
    xMovePoint* next = startingPoint;
    numPoints = 1;
    while (next != endingPoint) {
        if (next->nodes && next->nodes[0]) {
            xASSERT_FMT_L(107, next->asset->numPoints == 1,
                          "A movepoint in the chain associated with %s contains multiple linked movepoints.", xSceneID2Name(xglobals->sceneCur, id));
            next = next->nodes[0];
            numPoints++;
        } else {
            xASSERT_FMT_L(113, 0, "Invalid heist path in %s, path never reaches end point",
                          xSceneID2Name(xglobals->sceneCur, id));
            return false;
        }

        if (next == startingPoint) {
            xASSERT_FMT_L(119, 0, "Invalid heist path in %s, path loops back to start",
                          xSceneID2Name(xglobals->sceneCur, id));
            return false;
        }
    }

    movePointChain = (xMovePoint**)xMEMALLOC_L(numPoints * sizeof(xMovePoint*), 0, eMemMgrTag_Heists, 0, 127);
    vertexArray = (RwIm3DVertex*)xMEMALLOC_L(numPoints * 2 * sizeof(RwIm3DVertex), 0, eMemMgrTag_Heists, 0, 128);

    next = startingPoint;
    for (S16 i = 0; i < numPoints; i++) {
        movePointChain[i] = next;
        if (next->nodes) {
            next = next->nodes[0];
        } else {
            xASSERT_L(140, i == (numPoints - 1));
            next = NULL;
        }
    }
    xASSERT_L(144, next == 0);

    return true;
}

void zHeistMovementPath::RenderOverlay(S32 selectedPath)
{
    xColor pathColor;

    if (selectedPath == GetPathArrayIdx()) {
        pathColor.r = 255;
        pathColor.g = 255;
        pathColor.b = 0;
        pathColor.a = 255;
    } else {
        pathColor.r = 0;
        pathColor.g = 255;
        pathColor.b = 0;
        pathColor.a = 255;
    }

    xVec3 forwardVec;
    forwardVec.Sub(*xMovePointGetPos(movePointChain[1]), *xMovePointGetPos(movePointChain[0]));
    forwardVec.safe_normalize(xVec3::m_UnitAxisX);
    for (S32 i = 0; i < numPoints; i++) {
        xVec3 centerPoint = *xMovePointGetPos(movePointChain[i]);
        xVec3 sidewaysVec;
        xVec3Cross(&sidewaysVec, &xVec3::m_UnitAxisY, &forwardVec);
        xVec3 rightPoint, leftPoint;
        rightPoint.Add(centerPoint, sidewaysVec);
        sidewaysVec.negate();
        leftPoint.Add(centerPoint, sidewaysVec);

        RwIm3DVertexSetPos(&vertexArray[i * 2], rightPoint.x, rightPoint.y, rightPoint.z);
        RwIm3DVertexSetRGBA(&vertexArray[i * 2], pathColor.r, pathColor.g, pathColor.b, pathColor.a);
        RwIm3DVertexSetNormal(&vertexArray[i * 2], 0.0f, 1.0f, 0.0f);

        RwIm3DVertexSetPos(&vertexArray[i * 2 + 1], leftPoint.x, leftPoint.y, leftPoint.z);
        RwIm3DVertexSetRGBA(&vertexArray[i * 2 + 1], pathColor.r, pathColor.g, pathColor.b, pathColor.a);
        RwIm3DVertexSetNormal(&vertexArray[i * 2 + 1], 0.0f, 1.0f, 0.0f);

        if (i + 1 < numPoints) {
            forwardVec.Sub(*xMovePointGetPos(movePointChain[i + 1]), *xMovePointGetPos(movePointChain[i]));
            forwardVec.safe_normalize(xVec3::m_UnitAxisX);
        }
    }

    RwBlendFunction srcBlend, destBlend;
    xRenderStateBlendModesGet(&srcBlend, &destBlend);
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, NULL);
    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)FALSE);
    xRenderStateBlendAndZModesSet(rwBLENDONE, rwBLENDZERO, TRUE, TRUE);

    RwIm3DTransform(vertexArray, numPoints * 2, NULL, rwIM3D_VERTEXXYZ | rwIM3D_VERTEXRGBA);
    RwIm3DRenderPrimitive(rwPRIMTYPETRISTRIP);
    RwIm3DEnd();

    xRenderStateBlendAndZModesSet(srcBlend, destBlend, TRUE, TRUE);
}

void zHeistMovementPath::EventCB(xBase* from, xBase* to, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32 toParamWidgetID)
{
    xASSERT_L(214, to);

    zHeistMovementPath* movementPath = (zHeistMovementPath*)to;

    xASSERT_L(218, movementPath->baseType == eBaseTypeHeistMovementPath);
    movementPath->EventCB(from, toEvent, toParam, toParamWidget, toParamWidgetID);
}

void zHeistMovementPath::EventCB(xBase*, U32 toEvent, const F32*, xBase*, U32)
{
    switch (toEvent) {
    case eEventSceneEnter:
        SceneEnter();
        break;

    case eEventOpenPath:
        pathState = 0;
        break;

    case eEventClosePath:
        pathState = 1;
        break;
    }
}

void zHeistMovementPath::StoreConnectingPathIndices()
{
    zHeistMovementPath *sPath, *ePath;
    for (S32 i = 0; i < MAX_CONNECTING_PATHS; i++) {
        if (pathAsset->connectStartPathIds[i]) {
            sPath = (zHeistMovementPath*)zSceneFindObject(pathAsset->connectStartPathIds[i]);
            connectStartPathArrayIdx[i] = sPath->GetPathArrayIdx();
        } else {
            connectStartPathArrayIdx[i] = -1;
        }

        if (pathAsset->connectEndPathIds[i]) {
            ePath = (zHeistMovementPath*)zSceneFindObject(pathAsset->connectEndPathIds[i]);
            connectEndPathArrayIdx[i] = ePath->GetPathArrayIdx();
        } else {
            connectEndPathArrayIdx[i] = -1;
        }
    }
}

S32 zHeistMovementPath::GetDefaultPathSelectIdx(S32 atStart)
{
    if (atStart) {
        for (S32 i = 0; i < MAX_CONNECTING_PATHS; i++) {
            if (connectStartPathArrayIdx[i] != -1) {
                return connectStartPathArrayIdx[i];
            }
        }
    } else {
        for (S32 i = 0; i < MAX_CONNECTING_PATHS; i++) {
            if (connectEndPathArrayIdx[i] != -1) {
                return connectEndPathArrayIdx[i];
            }
        }
    }

    return GetPathArrayIdx();
}

S32 zHeistMovementPath::GetNextPathSelectIdx(S32 currSelectIdx, S32 atStart)
{
    if (currSelectIdx == GetPathArrayIdx()) {
        return GetDefaultPathSelectIdx(atStart);
    }

    S32 i;
    if (atStart) {
        for (i = 0; i < MAX_CONNECTING_PATHS; i++) {
            if (connectStartPathArrayIdx[i] == currSelectIdx) {
                S32 prevSelectPath = i;
                i++;
                for (; i != prevSelectPath;) {
                    if (i >= MAX_CONNECTING_PATHS) {
                        return GetPathArrayIdx();
                    }
                    if (connectStartPathArrayIdx[i] != -1) {
                        return connectStartPathArrayIdx[i];
                    }
                    i++;
                }
            }
        }
    } else {
        for (i = 0; i < MAX_CONNECTING_PATHS; i++) {
            if (connectEndPathArrayIdx[i] == currSelectIdx) {
                S32 prevSelectPath = i;
                i++;
                for (; i != prevSelectPath;) {
                    if (i >= MAX_CONNECTING_PATHS) {
                        return GetPathArrayIdx();
                    }
                    if (connectEndPathArrayIdx[i] != -1) {
                        return connectEndPathArrayIdx[i];
                    }
                    i++;
                }
            }
        }
    }

    xASSERT_L(355, 0 &&"Programming error, the code shouldn't be able to get here");
    return GetPathArrayIdx();
}

S32 zHeistMovementPath::GetPrevPathSelectIdx(S32 currSelectIdx, S32 atStart)
{
    if (currSelectIdx == GetPathArrayIdx()) {
        if (atStart) {
            for (S32 i = MAX_CONNECTING_PATHS - 1; i > -1; i--) {
                if (connectStartPathArrayIdx[i] != -1) {
                    return connectStartPathArrayIdx[i];
                }
            }
        } else {
            for (S32 i = MAX_CONNECTING_PATHS - 1; i > -1; i--) {
                if (connectEndPathArrayIdx[i] != -1) {
                    return connectEndPathArrayIdx[i];
                }
            }
        }

        return GetPathArrayIdx();
    }

    S32 i;
    if (atStart) {
        for (i = MAX_CONNECTING_PATHS - 1; i > -1; i--) {
            if (connectStartPathArrayIdx[i] == currSelectIdx) {
                S32 prevSelectPath = i;
                i--;
                for (; i != prevSelectPath;) {
                    if (i < 0) {
                        return GetPathArrayIdx();
                    }
                    if (connectStartPathArrayIdx[i] != -1) {
                        return connectStartPathArrayIdx[i];
                    }
                    i--;
                }
            }
        }
    } else {
        for (i = MAX_CONNECTING_PATHS - 1; i > -1; i--) {
            if (connectEndPathArrayIdx[i] == currSelectIdx) {
                S32 prevSelectPath = i;
                i--;
                for (; i != prevSelectPath;) {
                    if (i < 0) {
                        return GetPathArrayIdx();
                    }
                    if (connectEndPathArrayIdx[i] != -1) {
                        return connectEndPathArrayIdx[i];
                    }
                    i--;
                }
            }
        }
    }

    xASSERT_L(439, 0 &&"Programming error, the code shouldn't be able to get here");
    return GetPathArrayIdx();
}

bool zHeistMovementPath::ConnectedAtStart(S32 testIdx)
{
    for (S32 i = 0; i < MAX_CONNECTING_PATHS; i++) {
        if (connectStartPathArrayIdx[i] == testIdx) {
            return true;
        }
    }
    return false;
}

bool zHeistMovementPath::ConnectedAtEnd(S32 testIdx)
{
    for (S32 i = 0; i < MAX_CONNECTING_PATHS; i++) {
        if (connectEndPathArrayIdx[i] == testIdx) {
            return true;
        }
    }
    return false;
}

void zHeistMovementPathManager::Init()
{
    pathCount = 0;
    pathArray = NULL;
    selectedPathIdx = 0;

    zHeistMovementPath::SetHeistMovementPathManager(this);
}

void zHeistMovementPathManager::Exit()
{
    zHeistMovementPath::SetHeistMovementPathManager(NULL);
}

void zHeistMovementPathManager::RenderOverlays()
{
    xASSERT_L(492, pathArray);
    if (!pathArray) {
        return;
    }

    for (S32 i = 0; i < pathCount; i++) {
        if (pathArray[i]->Traversible()) {
            pathArray[i]->RenderOverlay(selectedPathIdx);
        }
    }
}

void zHeistMovementPathManager::RegisterPath(zHeistMovementPath* regPath)
{
    if (regPath->ValidatePath()) {
        if (!pathArray) {
            pathArray = (zHeistMovementPath**)xMEMALLOC_L(pathCount * sizeof(zHeistMovementPath*), 0, eMemMgrTag_Heists, 0, 513);
        }
        InsertPath(regPath, regPath->GetPathArrayIdx());
    }
}

S32 zHeistMovementPathManager::AddToPathCount()
{
    S32 idx = pathCount;
    pathCount++;
    return idx;
}

void zHeistMovementPathManager::InsertPath(zHeistMovementPath* insPath, S32 idx)
{
    xASSERT_L(528, pathArray);
    xASSERT_L(529, idx < pathCount);
    pathArray[idx] = insPath;
}

void zHeistMovementPathManager::SetDefaultPathSelect(S32 pathIdx, S32 atStart)
{
    selectedPathIdx = pathArray[pathIdx]->GetDefaultPathSelectIdx(atStart);
}

void zHeistMovementPathManager::NextPathSelect(S32 pathIdx, S32 atStart)
{
    S32 tempIdx = selectedPathIdx;

    do {
        tempIdx = pathArray[pathIdx]->GetNextPathSelectIdx(tempIdx, atStart);
        if (tempIdx == selectedPathIdx && !pathArray[tempIdx]->Traversible()) {
            xASSERT_L(547, 0 &&"There are no available paths to select that are open");
            break;
        }
    } while (!pathArray[tempIdx]->Traversible());

    selectedPathIdx = tempIdx;
}

void zHeistMovementPathManager::PrevPathSelect(S32 pathIdx, S32 atStart)
{
    S32 tempIdx = selectedPathIdx;

    do {
        tempIdx = pathArray[pathIdx]->GetPrevPathSelectIdx(tempIdx, atStart);
        if (tempIdx == selectedPathIdx && !pathArray[tempIdx]->Traversible()) {
            xASSERT_L(564, 0 &&"There are no available paths to select that are open");
            break;
        }
    } while (!pathArray[tempIdx]->Traversible());

    selectedPathIdx = tempIdx;
}

bool zHeistMovementPathManager::ValidSelectedPath()
{
    return pathArray[selectedPathIdx]->Traversible();
}
