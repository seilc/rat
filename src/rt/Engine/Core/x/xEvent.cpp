#include "xCommon.h"
#include "xEvent.h"

#include "containers.h"
#include "xPtankPool.h"
#include "xOutputMgr.h"
#include "zHashes.h"
#include "zScene.h"
#include "zEnt.h"
#include "zEvent.h"

#if DEBUG || RELEASE
#define MAX_REENTRANT_COUNT 32

char zEventLogBuf[MAX_EVENT_LOG_LINES][256];
#endif

S32 zEventLogBufInit;
U32 gThisPlayer;
U32 gThisCameraTarget;

void zEntEvent(char* to, U32 toEvent)
{
    xASSERT_L(52, to);
    U32 id = xStrHash(to);
    xBase* sendTo = zSceneFindObject(id);
    if (sendTo)
        zEntEvent(sendTo, toEvent);
    else
        xOutWarn("EVENT", "zEntEvent unable to find %s\n", to);
}

void zEntEvent(U32 toID, U32 toEvent)
{
    xASSERT_L(77, toID);

    xBase* sendTo;
    sendTo = zSceneFindObject(toID);
    if (sendTo)
        zEntEvent(sendTo, toEvent);
    else
        xOutWarn("EVENT", "zEntEvent unable to find object with HashID %x\n", toID);
}
void zEntEvent(U32 toID, U32 toEvent, F32 toParam0, F32 toParam1, F32 toParam2, F32 toParam3)
{
    xASSERT_L(90, toID);
    xBase* sendTo;
    F32 toParam[4];
    toParam[0] = toParam0;
    toParam[1] = toParam1;
    toParam[2] = toParam2;
    toParam[3] = toParam3;

    sendTo = zSceneFindObject(toID);
    if (sendTo)
        zEntEvent(sendTo, toEvent, toParam);
    else
        xOutWarn("EVENT", "zEntEvent unable to find object with HashID %x\n", toID);
}

void zEntEvent(xBase* from, U32 fromEvent, xBase* to, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32 toParamWidgetID, ForceEvent forceEvent)
{
    xFAIL_RETURN_IF_L(127, to == NULL);

#if DEBUG || RELEASE
    static S32 reentrantCount = 0;

    reentrantCount++;
    xASSERT_FMT_L(134, reentrantCount < MAX_REENTRANT_COUNT, "Circular links detected!");

    zEventDebugLog(from, fromEvent, to, toEvent, toParam);

    if (from && to) {
        if (from == to) {
            if (fromEvent == toEvent) {
                xEventDebugLogDump();
                xASSERT_L(150, fromEvent != toEvent);
            }
        }
    }

    xOutInfo("EVENT", "zEntEvent: %s\n", zEventLogBuf[19]);
#endif

    if (to->baseType != eBaseTypeNPC) {
        if (toEvent == eEventDisable)
            xBaseDisable(to);
        else if (toEvent == eEventEnable)
            xBaseEnable(to);
    }

    if (to->eventFunc) {
        if (xBaseIsEnabled(to) || forceEvent == FE_YES || toEvent == eEventDebugReset) {
            to->eventFunc(from, to, toEvent, toParam, toParamWidget, toParamWidgetID);
            if (to->baseFlags & k_XBASE_IS_ENTITY) {
                if (toEvent == eEventCollisionOn || toEvent == eEventCollision_Visible_On) {
                    ((xEnt*)to)->collisionEventReceived = 1;
                }
                else if (toEvent == eEventCollisionOff || toEvent == eEventCollision_Visible_Off) {
                    ((xEnt*)to)->collisionEventReceived = 2;
                }
            }
        }
    }

    if (xBaseIsEnabled(to)) {
        if (to->linkCount > 0) {
            xASSERT_FMT_L(209, to->link, "to %s", xSTAssetName(to));

            const xLinkAsset* idx = to->link;
            for (S32 i = 0; i < to->linkCount; i++, idx++) {
                xASSERT_L(215, idx);

                xBase* sendTo;

                if (toEvent != idx->srcEvent)
                    continue;
                if (idx->chkAssetID) {
                    if (!from)
                        continue;
                    if (idx->chkAssetID != from->id)
                        continue;
                }

                if (idx->dstAssetID == HASH_THIS_PLYR) {
                    sendTo = zSceneFindObject(gThisPlayer);
                } else {
                    sendTo = zSceneFindObject(idx->dstAssetID);
                }
                if (!sendTo)
                    continue;
                xBase* b = NULL;
                if (idx->paramWidgetAssetID) {
                    if (idx->paramWidgetAssetID == HASH_THIS_CAM_TARGET) {
                        b = zSceneFindObject(gThisCameraTarget);
                    } else {
                        b = zSceneFindObject(idx->paramWidgetAssetID);
                        if (!b)
                            b = (xBase*)xSTFindAsset(idx->paramWidgetAssetID);
                    }
                }
                zEntEvent(to, toEvent, sendTo, idx->dstEvent, idx->param, b, idx->paramWidgetAssetID);
            }
        }
    }

#if DEBUG || RELEASE
    reentrantCount--;
#endif
}

void xEventDebugLogDump()
{
#if DEBUG || RELEASE
    iprintf("========================================== EVENT LOG DUMP [BEGIN]\n");

    for (S32 i = 0; i < MAX_EVENT_LOG_LINES; i++) {
        if (zEventLogBuf[i])
            iprintf(zEventLogBuf[i]);
    }
    iprintf("========================================== EVENT LOG DUMP [END]\n");
#endif
}
