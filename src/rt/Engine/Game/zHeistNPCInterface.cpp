#include "xCommon.h"
#include "zHeistNPCInterface.h"

#include "xDraw.h"
#include "xMovePoint.h"
#include "zCommonPlayer.h"
#include "zDestructible.h"
#include "zEvent.h"
#include "zHeistInteractionObject.h"
#include "zHeistLookoutPoint.h"
#include "zHeistManager.h"
#include "zINPC.h"
#include "zScene.h"

void zHeistNPCInterfaceManager::Init()
{
    heistNPCDetectorEnemyInterfaceManager = (zHeistNPCDetectorEnemyInterfaceManager*)xMEMALLOC_L(sizeof(zHeistNPCDetectorEnemyInterfaceManager), 0, eMemMgrTag_Heists, 0, 43);
    heistGangMemberInterfaceManager = (zHeistGangMemberInterfaceManager*)xMEMALLOC_L(sizeof(zHeistGangMemberInterfaceManager), 0, eMemMgrTag_Heists, 0, 44);

    heistNPCDetectorEnemyInterfaceManager->Init();
    heistGangMemberInterfaceManager->Init();
}

void zHeistNPCInterfaceManager::Exit()
{
    heistNPCDetectorEnemyInterfaceManager->Exit();
    heistGangMemberInterfaceManager->Exit();

    heistNPCDetectorEnemyInterfaceManager = NULL;
    heistGangMemberInterfaceManager = NULL;
}

void zHeistNPCInterfaceManager::RenderOverlays()
{
    heistNPCDetectorEnemyInterfaceManager->RenderOverlays();
    heistGangMemberInterfaceManager->RenderOverlays();
}

void zHeistNPCInterfaceManager::Update(F32 dt)
{
    S32 numDetectors = heistNPCDetectorEnemyInterfaceManager->GetInterfaceCount();

    zCommonPlayer* player = (zCommonPlayer*)CURPLAYERS[0];

    if (!player->Get_Hidden()) {
        for (S32 i = 0; i < numDetectors; i++) {
            zHeistNPCDetectorEnemyInterface* detector = heistNPCDetectorEnemyInterfaceManager->GetInterface(i);

            if (detector->CanDetect()) {
                xVec3 playerCenter;
                xBoundGetCenter(&player->bound, &playerCenter);
                U32 hasBeenDetected = detector->Detect(&playerCenter);
                if (hasBeenDetected == k_ZHEISTNPC_DETECT_DETECTED) {
                    zEntEvent(player, detector, eEventDetected);
                    zEntEvent(player, eEventDetected);
                }
                else if (hasBeenDetected == k_ZHEISTNPC_DETECT_ALERTED) {
                    zEntEvent(player, detector, eEventAlerted);
                    zEntEvent(player, eEventAlerted);
                } else {
                    S32 numGangMembers = heistGangMemberInterfaceManager->GetInterfaceCount();
                    for (S32 j = 0; j < numGangMembers; j++) {
                        zHeistGangMemberInterface* gangMember = heistGangMemberInterfaceManager->GetInterface(j);
                        xVec3 gangMemberLoc;
                        gangMember->GetLocation(&gangMemberLoc);
                        if (gangMember->GetOn()) {
                            hasBeenDetected = detector->Detect(&gangMemberLoc);
                        } else {
                            hasBeenDetected = k_ZHEISTNPC_DETECT_NONE;
                        }

                        if (hasBeenDetected == k_ZHEISTNPC_DETECT_DETECTED) {
                            zEntEvent(gangMember, eEventDetected, NULL, detector, detector->id);
                            break;
                        }
                        else if (hasBeenDetected == k_ZHEISTNPC_DETECT_ALERTED) {
                            zEntEvent(gangMember, detector, eEventAlerted);
                            zEntEvent(gangMember, eEventAlerted);
                            break;
                        }
                    }
                }
            }
        }
    }
    heistNPCDetectorEnemyInterfaceManager->Update(dt);
    heistGangMemberInterfaceManager->Update(dt);
}

void zHeistNPCInterfaceManager::ResetSelection(zHeistLookoutPoint* lookoutPoint)
{
    heistGangMemberInterfaceManager->ResetSelection(lookoutPoint);
}

void zHeistNPCInterfaceManager::SelectNextGangMember(zHeistLookoutPoint* lookoutPoint)
{
    heistGangMemberInterfaceManager->PlayerSelectNextGangMember(lookoutPoint);
}

void zHeistNPCInterfaceManager::SelectPrevGangMember(zHeistLookoutPoint* lookoutPoint)
{
    heistGangMemberInterfaceManager->PlayerSelectPrevGangMember(lookoutPoint);
}

void zHeistNPCInterfaceManager::SelectNextPath()
{
    heistGangMemberInterfaceManager->PlayerSelectNextPath();
}

void zHeistNPCInterfaceManager::SelectPrevPath()
{
    heistGangMemberInterfaceManager->PlayerSelectPrevPath();
}

void zHeistNPCInterfaceManager::ExecuteCommand()
{
    heistGangMemberInterfaceManager->ExecuteCommand();
}

void zHeistNPCInterfaceManager::CheckSelected(zHeistLookoutPoint* lookoutPoint)
{
    if (!heistGangMemberInterfaceManager->ValidSelectedGangMember(lookoutPoint)) {
        heistGangMemberInterfaceManager->PlayerSelectNextGangMember(lookoutPoint);
    }
    heistGangMemberInterfaceManager->CheckSelectedPath();
}

zHeistNPCDetectorEnemyInterfaceManager* zHeistNPCDetectorViewBlocker::detectorEnemyInterfaceManager;

zHeistNPCDetectorViewBlocker::zHeistNPCDetectorViewBlocker(zHeistNPCDetectorViewBlockerAsset* theAsset)
{
    xBaseInit(this, theAsset);

    blockerAsset = theAsset;

    xASSERT_FMT_L(194, theAsset->blockerObjectId, "The npc detector view blocker \"%s\" doesn't have an object specified", xSceneID2Name(xglobals->sceneCur, theAsset->id));
    blockerObject = (xEnt*)zSceneFindObject(theAsset->blockerObjectId);
    xASSERT_FMT_L(196, blockerObject, "The npc detector view blocker \"%s\" can't find its object (ID=0x%08x)", xSceneID2Name(xglobals->sceneCur, theAsset->id), theAsset->blockerObjectId);

    eventFunc = EventCB;

    if (linkCount)
        link = (xLinkAsset*)(theAsset + 1);
    else
        link = NULL;

    if (!detectorEnemyInterfaceManager) {
        zHeistManager::Create();
    }

    xASSERT_L(212, detectorEnemyInterfaceManager);
    viewBlockerArrayIdx = detectorEnemyInterfaceManager->AddToViewBlockerCount();
    privateFlags.isViewed = 0;
    privateFlags.isBlocking = 1;
}

void zHeistNPCDetectorViewBlocker::Init(xBase& data, xDynAsset& asset, size_t asset_size)
{
    xDynAssetValidate_L(220, asset, asset_size, zHeistNPCDetectorViewBlockerAsset, "NPC_Detector_View_Blocker");
    new (&data) zHeistNPCDetectorViewBlocker((zHeistNPCDetectorViewBlockerAsset*)&asset);
}

void zHeistNPCDetectorViewBlocker::EventCB(xBase*, U32 toEvent, const F32*, xBase*, U32)
{
    switch (toEvent) {
    case eEventSceneEnter:
        SceneEnter();
        break;

    case eEventBlockerOn:
        privateFlags.isBlocking = 1;
        break;

    case eEventBlockerOff:
        privateFlags.isBlocking = 0;
        break;
    }
}

void zHeistNPCDetectorViewBlocker::EventCB(xBase* from, xBase* to, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32 toParamWidgetID)
{
    xASSERT_L(248, to);

    zHeistNPCDetectorViewBlocker* blocker = (zHeistNPCDetectorViewBlocker*)to;

    xASSERT_L(252, blocker->baseType == eBaseTypeHeistNPCDetectorViewBlocker);
    blocker->EventCB(from, toEvent, toParam, toParamWidget, toParamWidgetID);
}

void zHeistNPCDetectorViewBlocker::SceneEnter()
{
    detectorEnemyInterfaceManager->RegisterViewBlocker(this);
}

bool zHeistNPCDetectorViewBlocker::CanBlock()
{
    if (blockerObject) {
        zDestructible* destTemp = zDestructibleGetFromEntity(blockerObject);
        if (destTemp) {
            return privateFlags.isBlocking && destTemp->active;
        } else {
            return privateFlags.isBlocking;
        }
    }

    xASSERT_ONCE_L(276, 0 &&"No blocker object");

    return privateFlags.isBlocking;
}

void zHeistNPCDetectorViewBlocker::Update(F32)
{
    privateFlags.isViewed = 0;
}

void zHeistNPCDetectorViewBlocker::SetViewedFrom(xVec3* viewedFrom, xColor* drawColor)
{
    privateFlags.isViewed = 1;

    if (!CanBlock()) {
        return;
    }

    xDrawSetColor(*drawColor);

    xVec3 viewVec = *xEntGetPos(blockerObject);
    viewVec.Sub(*viewedFrom);
    viewVec.y = 0.0f;

    F32 distance = xVec3Length(&viewVec);

    viewVec.normalize();

    F32 viewAngle = xasin(blockerAsset->blockerRadius / distance);

    xVec3 rightVec = viewVec;
    xVec3 leftVec = viewVec;
    rightVec.rotateY(viewAngle);
    leftVec.rotateY(0.75f * viewAngle);

    xVec3 rightBottomFront, rightBottomBack, rightTopFront, rightTopBack, leftBottomFront, leftBottomBack, leftTopFront, leftTopBack;
    rightBottomFront = rightVec;
    rightBottomFront.Scale(xsqrt(xsqr(distance) - xsqr(blockerAsset->blockerRadius)));

    rightBottomBack = rightBottomFront;
    rightBottomBack.AddScale(rightVec, xsqrt(xsqr(blockerAsset->safeAreaLength) + 2.0f * blockerAsset->blockerRadius * blockerAsset->safeAreaLength));

    rightTopFront = rightBottomFront;
    rightTopFront.y += blockerAsset->safeAreaHeight;

    rightTopBack = rightBottomBack;
    rightTopBack.y += blockerAsset->safeAreaHeight;

    leftBottomFront = leftVec;
    leftBottomFront.Scale(xsqrt(xsqr(distance) - xsqr(blockerAsset->blockerRadius)));

    leftBottomBack = leftBottomFront;
    leftBottomBack.AddScale(leftVec, xsqrt(xsqr(blockerAsset->safeAreaLength) + 2.0f * blockerAsset->blockerRadius * blockerAsset->safeAreaLength));

    leftTopFront = leftBottomFront;
    leftTopFront.y += blockerAsset->safeAreaHeight;

    leftTopBack = leftBottomBack;
    leftTopBack.y += blockerAsset->safeAreaHeight;

    xVec3 basePoint;
    basePoint = *viewedFrom;
    basePoint.y = xEntGetPos(blockerObject)->y;
    xVec3 rbf, rbb, rtf, rtb, lbf, lbb, ltf, ltb;
    for (S32 i = 0; i < 8; i++) {
        rbf = rbb = rtf = rtb = lbf = lbb = ltf = ltb = basePoint;

        rbf.Add(rightBottomFront);
        rbb.Add(rightBottomBack);
        rtf.Add(rightTopFront);
        rtb.Add(rightTopBack);

        lbf.Add(leftBottomFront);
        lbb.Add(leftBottomBack);
        ltf.Add(leftTopFront);
        ltb.Add(leftTopBack);

        xDrawLine(&rbf, &rbb);
        xDrawLine(&rbb, &rtb);
        xDrawLine(&rtb, &rtf);
        xDrawLine(&rtf, &rbf);

        xDrawLine(&lbf, &lbb);
        xDrawLine(&lbb, &ltb);
        xDrawLine(&ltb, &ltf);
        xDrawLine(&ltf, &lbf);

        xDrawLine(&rbf, &lbf);
        xDrawLine(&rbb, &lbb);
        xDrawLine(&rtf, &ltf);
        xDrawLine(&rtb, &ltb);

        rightBottomFront.rotateY(-viewAngle / 4.0f);
        rightBottomBack.rotateY(-viewAngle / 4.0f);
        rightTopFront.rotateY(-viewAngle / 4.0f);
        rightTopBack.rotateY(-viewAngle / 4.0f);

        leftBottomFront.rotateY(-viewAngle / 4.0f);
        leftBottomBack.rotateY(-viewAngle / 4.0f);
        leftTopFront.rotateY(-viewAngle / 4.0f);
        leftTopBack.rotateY(-viewAngle / 4.0f);
    }
}

void zHeistNPCDetectorViewBlocker::RenderOverlay()
{
}

zHeistNPCDetectorEnemyInterfaceManager* zHeistNPCDetectorEnemyInterface::detectorEnemyInterfaceManager;

inline xEnt* zHeistNPCDetectorEnemyInterface::GetEnt()
{
    if (GetNPCBase()) {
        return ((zNPCBase*)objBase)->GetEntityComponent();
    }

    return (xEnt*)objBase;
}

inline zNPCBase* zHeistNPCDetectorEnemyInterface::GetNPCBase()
{
    if (zINPC::IsNPCBase(objBase)) {
        return (zNPCBase*)objBase;
    }
    return NULL;
}

void zHeistNPCDetectorEnemyInterface::BuildPatrolRoute()
{
    xASSERT_L(422, npcAsset);
    xMovePoint** tempArray = (xMovePoint**)xMEMPUSHTEMP_L(128 * sizeof(xMovePoint*), 0, 423);
    memset(tempArray, 0, 128 * sizeof(xMovePoint*));

    xASSERT_FMT_L(426, npcAsset->startingMovePointId, "The npc detector interface \"%s\" doesn't have a starting move point specified", xSceneID2Name(xglobals->sceneCur, npcAsset->id));
    tempArray[0] = (xMovePoint*)zSceneFindObject(npcAsset->startingMovePointId);
    // BUG: prints objId, not startingMovePointId
    xASSERT_FMT_L(428, tempArray[0], "The npc detector interface \"%s\" can't find its starting move point (ID=0x%08x)", xSceneID2Name(xglobals->sceneCur, npcAsset->id), npcAsset->objId);

    for (numPatrolPoints = 1;
         tempArray[numPatrolPoints - 1] && tempArray[numPatrolPoints - 1]->asset->numPoints &&
         tempArray[numPatrolPoints - 1]->nodes[0] != tempArray[0] && numPatrolPoints < 128;
         numPatrolPoints++) {
        tempArray[numPatrolPoints] = tempArray[numPatrolPoints - 1]->nodes[0];
    }
    xASSERT_L(439, numPatrolPoints < 128);
    xMEMPOPTEMP(tempArray);
    patrolRoute = (xMovePoint**)xMEMALLOC_L(numPatrolPoints * sizeof(xMovePoint*), 0, eMemMgrTag_Heists, 0, 441);
    patrolRoute[0] = (xMovePoint*)zSceneFindObject(npcAsset->startingMovePointId);
    for (S32 j = 1; j < numPatrolPoints; j++) {
        patrolRoute[j] = patrolRoute[j - 1]->nodes[0];
    }

    if (GetNPCBase()) {
        F32 params[4];
        params[0] = npcAsset->speed;
        zEntEvent(objBase, eEventNPCPatrol, params, patrolRoute[0], patrolRoute[0]->id);
    }
}

S32 zHeistNPCDetectorEnemyInterface::NextPatrolPoint()
{
    switch (detectionState) {
    case k_ZHEISTNPC_STATE_PATROL_FORWARD:
        if (currentPoint == numPatrolPoints - 1) {
            if (patrolRoute[currentPoint]->asset->numPoints && patrolRoute[currentPoint]->nodes[0] == patrolRoute[0]) {
                currentPoint = 0;
                return currentPoint;
            }

            detectionState = k_ZHEISTNPC_STATE_PATROL_BACKWARD;
            return --currentPoint;
        }

        return ++currentPoint;

    case k_ZHEISTNPC_STATE_PATROL_BACKWARD:
        if (currentPoint == 0) {
            if (patrolRoute[numPatrolPoints - 1]->asset->numPoints && patrolRoute[numPatrolPoints - 1]->nodes[0] == patrolRoute[0]) {
                currentPoint = numPatrolPoints - 1;
                return currentPoint;
            }

            detectionState = k_ZHEISTNPC_STATE_PATROL_FORWARD;
            return ++currentPoint;
        }

        return --currentPoint;

    default:
        xASSERT_L(506, 0 &&"Attempting to get a patrol point when not patrolling");
        return 0;
    }
}

zHeistNPCDetectorEnemyInterface::zHeistNPCDetectorEnemyInterface(zHeistNPCDetectorEnemyInterfaceAsset* theAsset)
{
    xBaseInit(this, theAsset);

    npcAsset = theAsset;
    eventFunc = EventCB;

    if (linkCount)
        link = (xLinkAsset*)(theAsset + 1);
    else
        link = NULL;

    if (!detectorEnemyInterfaceManager) {
        zHeistManager::Create();
    }

    xASSERT_L(533, detectorEnemyInterfaceManager);
    interfaceArrayIdx = detectorEnemyInterfaceManager->AddToInterfaceCount();

    currentPoint = 0;
    detectedObj = NULL;
    distractor = NULL;
    privateFlags.detectionEnabled = 1;
    detectionFOV = DEG2RAD(npcAsset->detectionFOV);
    alertFOV = DEG2RAD(npcAsset->alertFOV);

    if (npcAsset->startingMovePointId) {
        detectionState = k_ZHEISTNPC_STATE_PATROL_FORWARD;
        privateFlags.hasPatrolRoute = 1;
    } else {
        detectionState = k_ZHEISTNPC_STATE_IDLE;
        privateFlags.hasPatrolRoute = 0;
    }

    safeAreaColor.r = xrand_RandomInt32() % 255;
    safeAreaColor.g = xrand_RandomInt32() % (255 - safeAreaColor.r);
    safeAreaColor.b = 255 - safeAreaColor.r - safeAreaColor.g;
    safeAreaColor.a = 255;
}

void zHeistNPCDetectorEnemyInterface::Init(xBase& data, xDynAsset& asset, size_t asset_size)
{
    xDynAssetValidate_L(562, asset, asset_size, zHeistNPCDetectorEnemyInterfaceAsset, "NPC_Detector_Interface");
    new (&data) zHeistNPCDetectorEnemyInterface((zHeistNPCDetectorEnemyInterfaceAsset*)&asset);
}

void zHeistNPCDetectorEnemyInterface::EventCB(xBase* from, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32)
{
    switch (toEvent) {
    case eEventSceneEnter:
        SceneEnter();
        break;

    case eEventDetectionEnable:
        privateFlags.detectionEnabled = 1;
        break;

    case eEventDetectionDisable:
        privateFlags.detectionEnabled = 0;
        break;

    case eEventDetected:
        if (from && from->baseType == eBaseTypeHeistGangMemberInterface) {
            detectionState = k_ZHEISTNPC_STATE_GOTO_GANG_MEMBER;
            xASSERT_L(592, toParamWidget);
            xASSERT_L(593, toParamWidget->baseType == eBaseTypeMovePoint);
            destinationPoint = (xMovePoint*)toParamWidget;

            if (GetNPCBase()) {
                F32 params[4];
                params[0] = npcAsset->speed;
                zEntEvent(GetNPCBase(), eEventStop);
                zEntEvent(GetNPCBase(), eEventNPCMoveTo, params, toParamWidget, toParamWidget->id);
            }
            detectedObj = (xEnt*)from;
            break;
        }

        xASSERT_L(607, from && from->baseType == eBaseTypePlayer);

        detectedObj = (xEnt*)from;
        detectionState = k_ZHEISTNPC_STATE_DETECTED_PLAYER;
        if (GetNPCBase() && privateFlags.hasPatrolRoute) {
            zEntEvent(GetNPCBase(), eEventStop);
        }

        break;

    case eEventAlerted:
        if (privateFlags.hasPatrolRoute && GetNPCBase()) {
            zEntEvent(GetNPCBase(), eEventStop);
        }
        detectionState = k_ZHEISTNPC_STATE_ALERTED;
        detectedObj = (xEnt*)from;
        break;

    case eEventAlertedFromDetected:
        detectionState = k_ZHEISTNPC_STATE_ALERTED;
        detectedObj = (xEnt*)from;
        break;

    case eEventPacified:
        detectedObj = NULL;
        if (privateFlags.hasPatrolRoute) {
            if (GetNPCBase()) {
                F32 params[4];
                params[0] = npcAsset->speed;
                zEntEvent(GetNPCBase(), eEventNPCPatrol, params, patrolRoute[0], patrolRoute[0]->id);
            }
            detectionState = k_ZHEISTNPC_STATE_PATROL_FORWARD;
        } else {
            detectionState = k_ZHEISTNPC_STATE_IDLE;
        }
        break;

    case eEventDistracted:
        if (detectionState != k_ZHEISTNPC_STATE_GOTO_DISTRACTION && detectionState != k_ZHEISTNPC_STATE_DISTRACTED) {
            xASSERT_L(662, from);
            if (from->baseType == eBaseTypeDistractionPoint) {
                distractor = (zHeistDistractionObject*)from;
            }
            xASSERT_L(667, toParam);
            distractTimer = toParam[0];

            if (detectedObj) {
                zEntEvent(detectedObj, eEventDistracted);
                detectedObj = NULL;
            }

            if (GetEnt()) {
                zEntEvent(GetEnt(), eEventStop);
            }

            detectionState = k_ZHEISTNPC_STATE_GOTO_DISTRACTION;
            xASSERT_L(683, toParamWidget);
            xASSERT_L(684, toParamWidget->baseType == eBaseTypeMovePoint);
            destinationPoint = (xMovePoint*)toParamWidget;
            if (GetNPCBase()) {
                F32 params[4];
                params[0] = npcAsset->speed;
                zEntEvent(GetNPCBase(), eEventStop);
                zEntEvent(GetNPCBase(), eEventNPCMoveTo, params, toParamWidget, toParamWidget->id);
            }
        }
        break;
    }
}

void zHeistNPCDetectorEnemyInterface::EventCB(xBase* from, xBase* to, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32 toParamWidgetID)
{
    xASSERT_L(700, to);

    zHeistNPCDetectorEnemyInterface* npcInt = (zHeistNPCDetectorEnemyInterface*)to;

    xASSERT_L(704, npcInt->baseType == eBaseTypeHeistNPCDetectorInterface);
    npcInt->EventCB(from, toEvent, toParam, toParamWidget, toParamWidgetID);
}

void zHeistNPCDetectorEnemyInterface::SceneEnter()
{
    xASSERT_FMT_L(712, npcAsset->objId, "The npc detector interface \"%s\" doesn't have an npc object specified", xSceneID2Name(xglobals->sceneCur, npcAsset->id));
    xBase* tBase = zSceneFindObject(npcAsset->objId);
    xASSERT_FMT_L(714, tBase, "The npc detector interface \"%s\" can't find its npc detector object (ID=0x%08x)", xSceneID2Name(xglobals->sceneCur, npcAsset->id), npcAsset->objId);

    objBase = tBase;

    detectorEnemyInterfaceManager->RegisterInterface(this);
    if (privateFlags.hasPatrolRoute) {
        BuildPatrolRoute();
    }
}

void zHeistNPCDetectorEnemyInterface::Update(F32 dt)
{
    if (GetEnt() && npcAsset->renderFOVLines && privateFlags.detectionEnabled) {
        xColor drawColor;
        drawColor.r = 255;
        drawColor.g = 255;
        drawColor.b = 0;
        drawColor.a = 255;

        xDrawSetColor(drawColor);

        xVec3 rVec = xEntGetFrame(GetEnt())->at;
        xVec3 straightVec = rVec;
        xVec3 entPos = *xEntGetPos(GetEnt());
        F32 theta;
        for (S32 j = 0; j < 3; j++) {
            theta = -alertFOV / 2.0f;
            for (S32 i = 0; i < 16; i++) {
                rVec = straightVec;
                rVec.rotateY(theta);
                rVec.Scale(npcAsset->alertRadius);
                rVec.Add(entPos);
                xDrawLine(&entPos, &rVec);
                theta += alertFOV / 16.0f;
            }
            entPos.y += npcAsset->detectionHeight / 2.0f;
        }

        drawColor.r = 255;
        drawColor.g = 0;
        drawColor.b = 0;
        drawColor.a = 255;

        xDrawSetColor(drawColor);

        rVec = xEntGetFrame(GetEnt())->at;
        straightVec = rVec;
        entPos = *xEntGetPos(GetEnt());

        for (S32 j = 0; j < 3; j++) {
            theta = -detectionFOV / 2.0f;
            for (S32 i = 0; i < 16; i++) {
                rVec = straightVec;
                rVec.rotateY(theta);
                rVec.Scale(npcAsset->detectionRadius);
                rVec.Add(entPos);
                xDrawLine(&entPos, &rVec);
                theta += detectionFOV / 16.0f;
            }
            entPos.y += npcAsset->detectionHeight / 2.0f;
        }
    }

    xVec3 detectedObjCenter;
    if (detectedObj) {
        if (detectedObj->baseType == eBaseTypePlayer) {
            xBoundGetCenter(&detectedObj->bound, &detectedObjCenter);
        }
        else if (detectedObj->baseType == eBaseTypeHeistGangMemberInterface) {
            ((zHeistGangMemberInterface*)detectedObj)->GetLocation(&detectedObjCenter);
        } else {
            xASSERT_L(797, 0 &&"Unsupported detected obj.  This is a programming error");
        }
    }

    switch (detectionState) {
    case k_ZHEISTNPC_STATE_PATROL_FORWARD:
    case k_ZHEISTNPC_STATE_PATROL_BACKWARD:
        if (!GetNPCBase()) {
            if (xVec3Dist2(patrolRoute[currentPoint]->pos, xEntGetPos(GetEnt())) < xsqr(0.2f)) {
                zEntEvent(GetEnt(), patrolRoute[currentPoint], eEventArrive);
                currentPoint = NextPatrolPoint();
            }

            xVec3 facing;
            facing.Sub(*patrolRoute[currentPoint]->pos, *xEntGetPos(GetEnt()));
            xASSERT_L(817, facing.length2() > EPSILON);
            F32 moveDist = npcAsset->speed * dt;
            F32 fLength = facing.length();
            if (fLength < moveDist) {
                moveDist = fLength;
            }

            facing.normalize();
            xEntGetFrame(GetEnt())->pos.AddScale(facing, moveDist);
            xEntGetFrame(GetEnt())->at = facing;
            xEntGetFrame(GetEnt())->right.cross(facing, xEntGetFrame(GetEnt())->up);
            break;
        }

        return;

    case k_ZHEISTNPC_STATE_GOTO_GANG_MEMBER:
        if (!GetNPCBase()) {
            if (xVec3Dist2(destinationPoint->pos, xEntGetPos(GetEnt())) < xsqr(0.2f)) {
                zEntEvent(GetEnt(), destinationPoint, eEventArrive);
                detectionState = k_ZHEISTNPC_STATE_AT_GANG_MEMBER;
                break;
            }

            xVec3 moveVec = *destinationPoint->pos;
            moveVec.Sub(*xEntGetPos(GetEnt()));
            xASSERT_L(849, moveVec.length2() > EPSILON);
            F32 moveDist = npcAsset->speed * dt;
            F32 fLength = moveVec.length();
            if (fLength < moveDist) {
                moveDist = fLength;
            }

            moveVec.normalize();
            moveVec.Scale(moveDist);
            xVec3Add(xEntGetFrame(GetEnt())->pos, moveVec);
            break;
        }
        else if (GetEnt()) {
            if (xVec3Dist2(destinationPoint->pos, xEntGetPos(GetEnt())) < xsqr(GetEnt()->bound.sph.r)) {
                detectionState = k_ZHEISTNPC_STATE_AT_GANG_MEMBER;
            }
            break;
        }

    case k_ZHEISTNPC_STATE_AT_GANG_MEMBER:
        return;

    case k_ZHEISTNPC_STATE_GOTO_DISTRACTION:
        if (!GetNPCBase()) {
            if (xVec3Dist2(destinationPoint->pos, xEntGetPos(GetEnt())) < xsqr(0.2f)) {
                zEntEvent(GetEnt(), destinationPoint, eEventArrive);
                detectionState = k_ZHEISTNPC_STATE_DISTRACTED;
                break;
            }

            xVec3 moveVec = *destinationPoint->pos;
            moveVec.Sub(*xEntGetPos(GetEnt()));
            xASSERT_L(888, moveVec.length2() > EPSILON);
            F32 moveDist = npcAsset->speed * dt;
            F32 fLength = moveVec.length();
            if (fLength < moveDist) {
                moveDist = fLength;
            }

            moveVec.normalize();
            moveVec.Scale(moveDist);
            xVec3Add(xEntGetFrame(GetEnt())->pos, moveVec);
            break;
        }
        else if (GetEnt()) {
            if (xVec3Dist2(destinationPoint->pos, xEntGetPos(GetEnt())) < xsqr(GetEnt()->bound.sph.r)) {
                detectionState = k_ZHEISTNPC_STATE_DISTRACTED;
            }
            break;
        }

    case k_ZHEISTNPC_STATE_DISTRACTED:
        distractTimer -= dt;
        if (distractTimer < 0.0f) {
            if (distractor) {
                distractor->Stop();
                distractor = NULL;
            }
            zEntEvent(this, eEventFinishedDistraction);

            if (!GetNPCBase()) {
                if (privateFlags.hasPatrolRoute) {
                    detectionState = k_ZHEISTNPC_STATE_PATROL_FORWARD;
                    break;
                }

                detectionState = k_ZHEISTNPC_STATE_IDLE;
                break;
            }

            if (privateFlags.hasPatrolRoute) {
                F32 params[4];
                params[0] = npcAsset->speed;
                zEntEvent(GetNPCBase(), eEventNPCPatrol, params, patrolRoute[0], patrolRoute[0]->id);
                detectionState = k_ZHEISTNPC_STATE_PATROL_FORWARD;
            } else {
                detectionState = k_ZHEISTNPC_STATE_IDLE;
            }
        }
        break;

    case k_ZHEISTNPC_STATE_IDLE:
        return;

    case k_ZHEISTNPC_STATE_DETECTED_PLAYER: {
        xASSERT_L(957, detectedObj && detectedObj->baseType == eBaseTypePlayer);

        if (!privateFlags.detectionEnabled) {
            zEntEvent(detectedObj, eEventPacified);
            zEntEvent(this, eEventPacified);
            detectedObj = NULL;
            break;
        }

        U32 hasBeenDetected = Detect(&detectedObjCenter);

        if (hasBeenDetected == k_ZHEISTNPC_DETECT_NONE) {
            zEntEvent(detectedObj, eEventPacified);
            zEntEvent(this, eEventPacified);
            detectedObj = NULL;
        }
        else if (hasBeenDetected == k_ZHEISTNPC_DETECT_ALERTED) {
            zEntEvent(detectedObj, this, eEventAlertedFromDetected);
            zEntEvent(detectedObj, eEventAlertedFromDetected);
        }
        break;
    }

    case k_ZHEISTNPC_STATE_ALERTED: {
        xASSERT_L(988, detectedObj);

        if (!privateFlags.detectionEnabled) {
            zEntEvent(detectedObj, eEventPacified);
            zEntEvent(this, eEventPacified);
            detectedObj = NULL;
            break;
        }
        U32 hasBeenDetected;
        if (detectedObj && detectedObj->baseType == eBaseTypePlayer) {
            hasBeenDetected = Detect(&detectedObjCenter);
        } else {
            xASSERT_L(1007,
                      detectedObj && detectedObj->baseType == eBaseTypeHeistGangMemberInterface);
            zHeistGangMemberInterface* gangMember = (zHeistGangMemberInterface*)detectedObj;
            xVec3 gangMemberLoc;
            gangMember->GetLocation(&gangMemberLoc);
            hasBeenDetected = Detect(&gangMemberLoc);
        }
        if (hasBeenDetected == k_ZHEISTNPC_DETECT_NONE) {
            zEntEvent(detectedObj, eEventPacified);
            zEntEvent(this, eEventPacified);
            detectedObj = NULL;
        }
        else if (hasBeenDetected == k_ZHEISTNPC_DETECT_DETECTED) {
            if (detectedObj->baseType == eBaseTypePlayer) {
                zEntEvent(detectedObj, this, eEventDetected);
                zEntEvent(detectedObj, eEventDetected);
            } else {
                xASSERT_L(1032, detectedObj->baseType == eBaseTypeHeistGangMemberInterface);
                zEntEvent(detectedObj, eEventDetected, NULL, this, id);
            }
        }
        break;
    }
    }
}

void zHeistNPCDetectorEnemyInterface::RenderOverlay()
{
}

U32 zHeistNPCDetectorEnemyInterface::Detect(xVec3* location)
{
    xASSERT_L(1050, npcAsset->detectionRadius <= npcAsset->alertRadius);
    xASSERT_L(1051, detectionFOV <= alertFOV);

    if (GetEnt()) {
        xVec3 testLoc = *location;
        xVec3 npcEntLoc;
        xVec3Copy(&npcEntLoc, xEntGetPos(GetEnt()));
        if (npcEntLoc.y - npcAsset->detectBelowDist > location->y || npcEntLoc.y + npcAsset->detectionHeight < location->y) {
            return k_ZHEISTNPC_DETECT_NONE;
        }
        testLoc.y = npcEntLoc.y;
        if (xVec3Dist2(&testLoc, &npcEntLoc) < xsqr(npcAsset->alertRadius)) {
            xVec3 toLoc = *location;
            toLoc.y = npcEntLoc.y;
            toLoc.Sub(npcEntLoc);
            toLoc.normalize();

            if (xEntGetFacingDirection(GetEnt())->dot(toLoc) > icos(alertFOV / 2.0f)) {
                if (detectorEnemyInterfaceManager->IsBlocked(&npcEntLoc, location)) {
                    return k_ZHEISTNPC_DETECT_NONE;
                }

                if (xVec3Dist2(&testLoc, &npcEntLoc) < xsqr(npcAsset->detectionRadius)) {
                    if (xEntGetFacingDirection(GetEnt())->dot(toLoc) >= icos(detectionFOV / 2.0f)) {
                        return k_ZHEISTNPC_DETECT_DETECTED;
                    }
                }
                return k_ZHEISTNPC_DETECT_ALERTED;
            }
        }
    }
    return k_ZHEISTNPC_DETECT_NONE;
}

void zHeistNPCDetectorEnemyInterface::ShowViewBlockerSafeAreas(zHeistNPCDetectorViewBlocker* blocker)
{
    if (GetEnt()) {
        xVec3 npcLoc, blockerLoc;
        xBoundGetCenter(&GetEnt()->bound, &npcLoc);
        blockerLoc = *blocker->GetLocation();
        npcLoc.y = blockerLoc.y;
        if (xVec3Dist2(&blockerLoc, &npcLoc) <= xsqr(npcAsset->alertRadius)) {
            xVec3 toLoc = blockerLoc;
            toLoc.Sub(npcLoc);
            toLoc.normalize();

            if (xEntGetFacingDirection(GetEnt())->dot(toLoc) >= icos(alertFOV / 2.0f)) {
                xBoundGetCenter(&GetEnt()->bound, &npcLoc);
                blocker->SetViewedFrom(&npcLoc, &safeAreaColor);
            }
        }
    }
}

void zHeistNPCDetectorEnemyInterfaceManager::Init()
{
    zHeistNPCDetectorEnemyInterface::SetDetectorEnemyInterfaceManager(this);
    zHeistNPCDetectorViewBlocker::SetDetectorEnemyInterfaceManager(this);
}

void zHeistNPCDetectorEnemyInterfaceManager::Exit()
{
    zHeistNPCDetectorEnemyInterface::SetDetectorEnemyInterfaceManager(NULL);
}

void zHeistNPCDetectorEnemyInterfaceManager::RenderOverlays()
{
    for (S32 i = 0; i < interfaceCount; i++) {
        interfaceArray[i]->RenderOverlay();
    }
    for (S32 i = 0; i < viewBlockerCount; i++) {
        viewBlockerArray[i]->RenderOverlay();
    }
}

void zHeistNPCDetectorEnemyInterfaceManager::Update(F32 dt)
{
    for (S32 i = 0; i < interfaceCount; i++) {
        interfaceArray[i]->Update(dt);
        if (interfaceArray[i]->DetectionEnabled()) {
            for (S32 j = 0; j < viewBlockerCount; j++) {
                interfaceArray[i]->ShowViewBlockerSafeAreas(viewBlockerArray[j]);
            }
        }
    }

    for (S32 i = 0; i < viewBlockerCount; i++) {
        viewBlockerArray[i]->Update(dt);
    }
}

S32 zHeistNPCDetectorEnemyInterfaceManager::AddToInterfaceCount()
{
    S32 idx = interfaceCount;
    interfaceCount++;
    return idx;
}

S32 zHeistNPCDetectorEnemyInterfaceManager::AddToViewBlockerCount()
{
    S32 idx = viewBlockerCount;
    viewBlockerCount++;
    return idx;
}

void zHeistNPCDetectorEnemyInterfaceManager::RegisterInterface(zHeistNPCDetectorEnemyInterface* regInterface)
{
    if (!interfaceArray) {
        interfaceArray = (zHeistNPCDetectorEnemyInterface**)xMEMALLOC_L(interfaceCount * sizeof(zHeistNPCDetectorEnemyInterface*), 0, eMemMgrTag_Heists, 0, 1187);
    }
    InsertInterface(regInterface, regInterface->GetInterfaceArrayIdx());
}

void zHeistNPCDetectorEnemyInterfaceManager::InsertInterface(zHeistNPCDetectorEnemyInterface* insInterface, S32 idx)
{
    xASSERT_L(1194, interfaceArray);
    xASSERT_L(1195, idx < interfaceCount);
    interfaceArray[idx] = insInterface;
}

void zHeistNPCDetectorEnemyInterfaceManager::RegisterViewBlocker(zHeistNPCDetectorViewBlocker* regViewBlocker)
{
    if (!viewBlockerArray) {
        viewBlockerArray = (zHeistNPCDetectorViewBlocker**)xMEMALLOC_L(viewBlockerCount * sizeof(zHeistNPCDetectorViewBlocker*), 0, eMemMgrTag_Heists, 0, 1203);
    }
    InsertViewBlocker(regViewBlocker, regViewBlocker->GetViewBlockerArrayIdx());
}

void zHeistNPCDetectorEnemyInterfaceManager::InsertViewBlocker(zHeistNPCDetectorViewBlocker* insViewBlocker, S32 idx)
{
    xASSERT_L(1210, viewBlockerArray);
    xASSERT_L(1211, idx < viewBlockerCount);
    viewBlockerArray[idx] = insViewBlocker;
}

bool zHeistNPCDetectorEnemyInterfaceManager::IsBlocked(xVec3* viewPos, xVec3* lookPos)
{
    F32 yCoeff = lookPos->x - viewPos->x;
    F32 xCoeff = lookPos->z - viewPos->z;
    F32 divisor = xsqr(xCoeff) + xsqr(yCoeff);
    F32 dividend, x, y, blockerRadius;
    xVec3* blockerPos;
    zHeistNPCDetectorViewBlocker* blocker;

    for (S32 i = 0; i < viewBlockerCount; i++) {
        blocker = viewBlockerArray[i];
        if (!blocker->CanBlock()) {
            continue;
        }

        blockerPos = blocker->GetLocation();
        blockerRadius = blocker->GetBlockerRadius();
        x = viewPos->x - blockerPos->x;
        y = viewPos->z - blockerPos->z;

        if (xsqr(x) + xsqr(y) > xsqr(yCoeff) + xsqr(xCoeff)) {
            continue;
        }

        dividend = y * yCoeff - x * xCoeff;
        dividend *= dividend;

        if (dividend / divisor <= xsqr(blockerRadius)) {
            if (xsqr(blockerRadius + blocker->GetSafeAreaLength()) >= xVec2Dist2(blockerPos->x, blockerPos->z, lookPos->x, lookPos->z)) {
                if (lookPos->y < blocker->GetLocation()->y + blocker->GetSafeAreaHeight() && lookPos->y > blocker->GetLocation()->y) {
                    return true;
                }
            }
        }
    }

    return false;
}

void zHeistGangMemberInterfaceManager::Init()
{
    heistMovementPathManager = (zHeistMovementPathManager*)xMEMALLOC_L(sizeof(zHeistMovementPathManager), 0, eMemMgrTag_Heists, 0, 1282);
    heistMovementPathManager->Init();

    zHeistGangMemberInterface::SetGangMemberInterfaceManager(this);

    selectedGangMemberIdx = 0;
}

void zHeistGangMemberInterfaceManager::Exit()
{
    heistMovementPathManager->Exit();

    heistMovementPathManager = NULL;

    zHeistGangMemberInterface::SetGangMemberInterfaceManager(NULL);
}

void zHeistGangMemberInterfaceManager::RenderOverlays()
{
    heistMovementPathManager->RenderOverlays();
    xASSERT_L(1307, interfaceArray);
    if (interfaceArray) {
        for (S32 i = 0; i < gangMemberInterfaceCount; i++) {
            interfaceArray[i]->RenderOverlay(selectedGangMemberIdx);
        }
    }
}

void zHeistGangMemberInterfaceManager::Update(F32 dt)
{
    for (S32 i = 0; i < gangMemberInterfaceCount; i++) {
        interfaceArray[i]->Update(dt);
    }
}

void zHeistGangMemberInterfaceManager::ResetSelection(zHeistLookoutPoint* lookoutPoint)
{
    selectedGangMemberIdx = 0;
    PlayerSelectNextGangMember(lookoutPoint);
    zHeistGangMemberInterface* currGangMember = interfaceArray[selectedGangMemberIdx];
    heistMovementPathManager->SetDefaultPathSelect(currGangMember->GetCurrentPathIdx(), currGangMember->GetAtStart());
}

S32 zHeistGangMemberInterfaceManager::AddToInterfaceCount()
{
    S32 idx = gangMemberInterfaceCount;
    gangMemberInterfaceCount++;
    return idx;
}

void zHeistGangMemberInterfaceManager::RegisterInterface(zHeistGangMemberInterface* regInterface)
{
    if (!interfaceArray) {
        interfaceArray = (zHeistGangMemberInterface**)xMEMALLOC_L(gangMemberInterfaceCount * sizeof(zHeistGangMemberInterface*), 0, eMemMgrTag_Heists, 0, 1348);
    }
    InsertInterface(regInterface, regInterface->GetInterfaceArrayIdx());
}

void zHeistGangMemberInterfaceManager::InsertInterface(zHeistGangMemberInterface* insInterface, S32 idx)
{
    xASSERT_L(1355, interfaceArray);
    xASSERT_L(1356, idx < gangMemberInterfaceCount);
    interfaceArray[idx] = insInterface;
}

void zHeistGangMemberInterfaceManager::PlayerSelectNextGangMember(zHeistLookoutPoint* lookoutPoint)
{
    if (gangMemberInterfaceCount == 1) {
        return;
    }

    S32 startIdx = selectedGangMemberIdx;

    do {
        if (selectedGangMemberIdx == gangMemberInterfaceCount - 1) {
            selectedGangMemberIdx = 0;
        } else {
            selectedGangMemberIdx++;
        }

        if (selectedGangMemberIdx == startIdx) {
            return;
        }
    } while (!ValidSelectedGangMember(lookoutPoint));

    zHeistGangMemberInterface* currGangMember = interfaceArray[selectedGangMemberIdx];
    heistMovementPathManager->SetDefaultPathSelect(currGangMember->GetCurrentPathIdx(), currGangMember->GetAtStart());
}

void zHeistGangMemberInterfaceManager::PlayerSelectPrevGangMember(zHeistLookoutPoint* lookoutPoint)
{
    if (gangMemberInterfaceCount == 1) {
        return;
    }

    S32 startIdx = selectedGangMemberIdx;

    do {
        if (selectedGangMemberIdx == 0) {
            selectedGangMemberIdx = gangMemberInterfaceCount - 1;
        } else {
            selectedGangMemberIdx--;
        }

        if (selectedGangMemberIdx == startIdx) {
            return;
        }
    } while (!ValidSelectedGangMember(lookoutPoint));

    zHeistGangMemberInterface* currGangMember = interfaceArray[selectedGangMemberIdx];
    heistMovementPathManager->SetDefaultPathSelect(currGangMember->GetCurrentPathIdx(), currGangMember->GetAtStart());
}

void zHeistGangMemberInterfaceManager::PlayerSelectNextPath()
{
    zHeistGangMemberInterface* currGangMember = interfaceArray[selectedGangMemberIdx];
    heistMovementPathManager->NextPathSelect(currGangMember->GetCurrentPathIdx(), currGangMember->GetAtStart());
}

void zHeistGangMemberInterfaceManager::PlayerSelectPrevPath()
{
    zHeistGangMemberInterface* currGangMember = interfaceArray[selectedGangMemberIdx];
    heistMovementPathManager->PrevPathSelect(currGangMember->GetCurrentPathIdx(), currGangMember->GetAtStart());
}

void zHeistGangMemberInterfaceManager::ExecuteCommand()
{
    if (interfaceArray[selectedGangMemberIdx]->GetOn() && interfaceArray[selectedGangMemberIdx]->GetCurrentAction() == k_ZHEISTGANG_ACTION_WAITING) {
        zHeistMovementPath* selectedPath = heistMovementPathManager->GetPath(heistMovementPathManager->GetSelectedPathIdx());
        zHeistMovementPath* currentPath = heistMovementPathManager->GetPath(interfaceArray[selectedGangMemberIdx]->GetCurrentPathIdx());
        xASSERT_L(1443, selectedPath);
        xASSERT_L(1444, currentPath);

        F32 params[4];
        if (selectedPath->ConnectedAtStart(currentPath->GetPathArrayIdx())) {
            params[0] = 0.0f;
        }
        else if (selectedPath->ConnectedAtEnd(currentPath->GetPathArrayIdx())) {
            params[0] = selectedPath->GetNumPoints() - 1;
        }
        else if (selectedPath == currentPath) {
            if (interfaceArray[selectedGangMemberIdx]->GetAtStart()) {
                params[0] = 0.0f;
            } else {
                params[0] = selectedPath->GetNumPoints() - 1;
            }
        } else {
            xASSERT_L(1468, 0 &&"Paths not connected properly");
        }

        zEntEvent(interfaceArray[selectedGangMemberIdx], eEventHeistExecute, params, selectedPath, selectedPath->id);
    }
    else if (interfaceArray[selectedGangMemberIdx]->GetOn() && (interfaceArray[selectedGangMemberIdx]->GetCurrentAction() == k_ZHEISTGANG_ACTION_MOVING || interfaceArray[selectedGangMemberIdx]->GetCurrentAction() == k_ZHEISTGANG_ACTION_STOPPED)) {
        zEntEvent(interfaceArray[selectedGangMemberIdx], eEventHeistExecute);
    }
}

bool zHeistGangMemberInterfaceManager::ValidSelectedGangMember(zHeistLookoutPoint* lookoutPoint)
{
    zHeistGangMemberInterface* currGangMember;
    xVec3 lookFromLoc, lookAtVecX, lookVecX;

    currGangMember = interfaceArray[selectedGangMemberIdx];
    currGangMember->GetLocation(&lookVecX);
    lookoutPoint->GetLookAtVec(lookAtVecX);
    lookoutPoint->GetLookFromPos(lookFromLoc);
    lookVecX.Sub(lookFromLoc);

    lookVecX.y = 0.0f;
    lookAtVecX.y = 0.0f;

    lookVecX.normalize();
    lookAtVecX.normalize();

    F32 dotx = lookVecX.dot(lookAtVecX);
    F32 coslookx = icos(lookoutPoint->GetFOV() / 2.0f + lookoutPoint->GetAngleMaxX());

    return currGangMember->GetOn() && dotx > coslookx;
}

void zHeistGangMemberInterfaceManager::CheckSelectedPath()
{
    if (!heistMovementPathManager->ValidSelectedPath()) {
        zHeistGangMemberInterface* currGangMember = interfaceArray[selectedGangMemberIdx];
        heistMovementPathManager->NextPathSelect(currGangMember->GetCurrentPathIdx(), currGangMember->GetAtStart());
    }
}

void zHeistGangMemberPrototypeNavData::Reset()
{
    currentMovePointIdx = 0;
    direction = k_ZHEISTGANG_DIRECTION_NONE;
}

S32 zHeistGangMemberPrototypeNavData::GetNextIdx()
{
    S32 retVal = direction;
    switch (direction) {
    case k_ZHEISTGANG_DIRECTION_FORWARD:
        currentMovePointIdx++;
        break;

    case k_ZHEISTGANG_DIRECTION_BACKWARD:
        currentMovePointIdx--;
        break;

    case k_ZHEISTGANG_DIRECTION_NONE:
        xASSERT_L(1542, 0 &&"Uninitialized zHeistGangMemberPrototypeNavData structure");
        break;
    }

    return retVal;
}

void zHeistGangMemberPrototypeNavData::SetDirection(S32 inDir)
{
    direction = inDir;
}

void zHeistGangMemberPrototypeNavData::SetStartingPointIdx(S32 inIdx)
{
    currentMovePointIdx = inIdx;
}

zHeistGangMemberInterfaceManager* zHeistGangMemberInterface::gangMemberInterfaceManager;

zHeistGangMemberInterface::zHeistGangMemberInterface(zHeistGangMemberInterfaceAsset* theAsset)
{
    xBaseInit(this, theAsset);

    gangMemberAsset = theAsset;

    xASSERT_FMT_L(1569, theAsset->gangMemberId, "The gang member interaction \"%s\" doesn't have a gang member object specified", xSceneID2Name(xglobals->sceneCur, theAsset->id));
    gangMember = (xEnt*)zSceneFindObject(theAsset->gangMemberId);
    xASSERT_FMT_L(1571, gangMember, "The gang member interface \"%s\" can't find its gang member object (ID=0x%08x)", xSceneID2Name(xglobals->sceneCur, theAsset->id), theAsset->gangMemberId);

    eventFunc = EventCB;

    if (linkCount)
        link = (xLinkAsset*)(theAsset + 1);
    else
        link = NULL;

    if (!gangMemberInterfaceManager) {
        zHeistManager::Create();
    }

    xASSERT_L(1587, gangMemberInterfaceManager);
    interfaceArrayIdx = gangMemberInterfaceManager->AddToInterfaceCount();

    privateFlags.atStart = 1;
    privateFlags.on = 1;
    actionType = k_ZHEISTGANG_ACTION_WAITING;
    navData.Reset();
}

void zHeistGangMemberInterface::Init(xBase& data, xDynAsset& asset, size_t asset_size)
{
    xDynAssetValidate_L(1598, asset, asset_size, zHeistGangMemberInterfaceAsset, "Gang_Member_Interface");
    new (&data) zHeistGangMemberInterface((zHeistGangMemberInterfaceAsset*)&asset);
}

void zHeistGangMemberInterface::EventCB(xBase* from, xBase* to, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32 toParamWidgetID)
{
    xASSERT_L(1605, to);

    zHeistGangMemberInterface* gangMemberInt = (zHeistGangMemberInterface*)to;

    xASSERT_L(1609, gangMemberInt->baseType == eBaseTypeHeistGangMemberInterface);
    gangMemberInt->EventCB(from, toEvent, toParam, toParamWidget, toParamWidgetID);
}

void zHeistGangMemberInterface::EventCB(xBase*, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32)
{
    if (privateFlags.on || toEvent == eEventGangMemberOn || toEvent == eEventSceneEnter) {
        switch (toEvent) {
        case eEventSceneEnter:
            SceneEnter();
            break;

        case eEventPause:
            if (actionType == k_ZHEISTGANG_ACTION_MOVING) {
                actionType = k_ZHEISTGANG_ACTION_PAUSED;
            }
            break;

        case eEventUnpause:
            if (actionType == k_ZHEISTGANG_ACTION_PAUSED) {
                actionType = k_ZHEISTGANG_ACTION_MOVING;
            }
            break;

        case eEventHeistExecute:
            switch (actionType) {
            case k_ZHEISTGANG_ACTION_WAITING: {
                xASSERT_L(1650, gangMemberAsset->startingPathId);
                xASSERT_L(1651, toParamWidget->baseType == eBaseTypeHeistMovementPath);
                actionObject = toParamWidget;
                lastPath = (zHeistMovementPath*)toParamWidget;
                actionType = k_ZHEISTGANG_ACTION_MOVING;

                S32 startingPoint = toParam[0];

                if (startingPoint == 0) {
                    navData.SetDirection(k_ZHEISTGANG_DIRECTION_FORWARD);
                    navData.SetStartingPointIdx(0);
                    currPathIdx = ((zHeistMovementPath*)actionObject)->GetPathArrayIdx();
                    privateFlags.atStart = 0;
                } else {
                    navData.SetDirection(k_ZHEISTGANG_DIRECTION_BACKWARD);
                    navData.SetStartingPointIdx(startingPoint);
                    currPathIdx = ((zHeistMovementPath*)actionObject)->GetPathArrayIdx();
                    privateFlags.atStart = 1;
                }
                break;
            }

            case k_ZHEISTGANG_ACTION_MOVING:
                actionType = k_ZHEISTGANG_ACTION_STOPPED;
                break;

            case k_ZHEISTGANG_ACTION_STOPPED:
                actionType = k_ZHEISTGANG_ACTION_MOVING;
                break;
            }
            break;

        case eEventDetected:
            xASSERT_L(1689, toParamWidget);
            if (lastPath) {
                zEntEvent(this, toParamWidget, eEventDetected, NULL, lastPath->GetEnemyDetectionPoint(), lastPath->GetEnemyDetectionPoint()->id);
                actionType = k_ZHEISTGANG_ACTION_DETECTED;
                break;
            }
            break;
        case eEventDistracted:
            if (actionType == k_ZHEISTGANG_ACTION_CAUGHT || actionType == k_ZHEISTGANG_ACTION_DETECTED) {
                actionType = k_ZHEISTGANG_ACTION_RETREATING;
                privateFlags.atStart = !privateFlags.atStart;
                if (gangMemberAsset->startingPathId)
                    currPathIdx = lastPath->GetPathArrayIdx();
            }
            break;

        case eEventGangMemberOn:
            privateFlags.on = 1;
            break;

        case eEventGangMemberOff:
            privateFlags.on = 0;
            break;
        }
    }
}

void zHeistGangMemberInterface::SceneEnter()
{
    if (gangMemberAsset->startingPathId) {
        zHeistMovementPath* startPath = (zHeistMovementPath*)zSceneFindObject(gangMemberAsset->startingPathId);
        currPathIdx = startPath->GetPathArrayIdx();
    }

    gangMemberInterfaceManager->RegisterInterface(this);
}

void zHeistGangMemberInterface::RenderOverlay(S32 selectedGangMember)
{
    if (privateFlags.on) {
        xColor gangMemberColor;
        if (selectedGangMember == GetInterfaceArrayIdx()) {
            gangMemberColor.r = 255;
            gangMemberColor.g = 0;
            gangMemberColor.b = 0;
            gangMemberColor.a = 255;
        } else {
            gangMemberColor.r = 0;
            gangMemberColor.g = 0;
            gangMemberColor.b = 255;
            gangMemberColor.a = 255;
        }
        xDrawSetColor(gangMemberColor);
        xVec3 boxCorner1 = *xEntGetPos(gangMember);
        xVec3 boxCorner2 = *xEntGetPos(gangMember);
        boxCorner1.x += 1.5f;
        boxCorner1.y += 1.5f;
        boxCorner1.z += 1.5f;
        boxCorner2.x -= 1.5f;
        boxCorner2.y -= 1.5f;
        boxCorner2.z -= 1.5f;

        xDrawBox(boxCorner1.x, boxCorner1.y, boxCorner1.z, boxCorner2.x, boxCorner2.y, boxCorner2.z);
    }
}

void zHeistGangMemberInterface::Update(F32 dt)
{
    if (privateFlags.on) {
        switch (actionType) {
        case k_ZHEISTGANG_ACTION_MOVING: {
            zHeistMovementPath* movePath = (zHeistMovementPath*)actionObject;
            xMovePoint* curMovePoint = movePath->GetMovePoint(navData.GetCurrentIdx());
            if (!curMovePoint) {
                actionType = k_ZHEISTGANG_ACTION_WAITING;
                navData.Reset();
                break;
            }
            if (xVec3Dist2(curMovePoint->pos, xEntGetPos(gangMember)) < xsqr(0.2f)) {
                zEntEvent(gangMember, curMovePoint, eEventArrive);
                navData.GetNextIdx();
                curMovePoint = movePath->GetMovePoint(navData.GetCurrentIdx());
                if (!curMovePoint) {
                    actionType = k_ZHEISTGANG_ACTION_WAITING;
                    navData.Reset();
                    break;
                }
            }

            xVec3 moveVec = *curMovePoint->pos;
            xVec3Sub(&moveVec, &moveVec, xEntGetPos(gangMember));
            if (moveVec.length2() > EPSILON) {
                F32 moveDist = gangMemberAsset->speed * dt;
                F32 fLength = moveVec.length();
                if (fLength < moveDist) {
                    moveDist = fLength;
                }

                moveVec.normalize();

                xMat4x3* frameMat = xEntGetFrame(gangMember);
                frameMat->at = moveVec;
                frameMat->up = xVec3::m_UnitAxisY;
                frameMat->right.cross(frameMat->at, frameMat->up);

                xVec3SMul(moveVec, moveVec, moveDist);
                xVec3Add(frameMat->pos, moveVec);
                break;
            }
            break;
        }
        case k_ZHEISTGANG_ACTION_DETECTED: {
            if (!gangMemberAsset->startingPathId) {
                actionType = k_ZHEISTGANG_ACTION_CAUGHT;
                break;
            }
            if (xVec3Dist2(lastPath->GetGangMemberDetectionPoint()->pos, xEntGetPos(gangMember)) < xsqr(0.2f)) {
                zEntEvent(gangMember, lastPath->GetGangMemberDetectionPoint(), eEventArrive);
                actionType = k_ZHEISTGANG_ACTION_CAUGHT;
                break;
            }

            xVec3 moveVec = *lastPath->GetGangMemberDetectionPoint()->pos;
            xVec3Sub(&moveVec, &moveVec, xEntGetPos(gangMember));
            xASSERT_L(1852, moveVec.length2() > EPSILON);
            F32 moveDist = gangMemberAsset->speed * dt;
            F32 fLength = moveVec.length();
            if (fLength < moveDist) {
                moveDist = fLength;
            }

            moveVec.normalize();
            moveVec.Scale(moveDist);
            xVec3Add(xEntGetFrame(gangMember)->pos, moveVec);
            break;
        }

        case k_ZHEISTGANG_ACTION_CAUGHT:
            return;

        case k_ZHEISTGANG_ACTION_RETREATING:
            xMovePoint* targetPoint;
            if (privateFlags.atStart) {
                targetPoint = lastPath->GetMovePoint(0);
            } else {
                targetPoint = lastPath->GetMovePoint(lastPath->GetNumPoints() - 1);
            }

            if (xVec3Dist2(targetPoint->pos, xEntGetPos(gangMember)) < xsqr(0.2f)) {
                zEntEvent(gangMember, targetPoint, eEventArrive);
                actionType = k_ZHEISTGANG_ACTION_WAITING;
                navData.Reset();
                break;
            }

            xVec3 moveVec = *targetPoint->pos;
            xVec3Sub(&moveVec, &moveVec, xEntGetPos(gangMember));
            xASSERT_L(1895, moveVec.length2() > EPSILON);
            F32 moveDist = gangMemberAsset->speed * dt;
            F32 fLength = moveVec.length();
            if (fLength < moveDist) {
                moveDist = fLength;
            }

            moveVec.normalize();
            moveVec.Scale(moveDist);
            xVec3Add(xEntGetFrame(gangMember)->pos, moveVec);
            break;
        }
    }
}

void zHeistGangMemberInterface::GetLocation(xVec3* gangMemberLoc)
{
    xASSERT_L(1915, gangMember);
    if (gangMember) {
        xBoundGetCenter(&gangMember->bound, gangMemberLoc);
    } else {
        gangMemberLoc = NULL;
    }
}
