#include "xCommon.h"
#include "zTimer.h"

#include "xTimer.h"
#include "zScene.h"

static xBase* zTimeDebugModeIteratorCB(xBase* b, zScene* s, void*);

void zTimerDebugModeCB()
{
    zSceneForAllBase(zTimeDebugModeIteratorCB, eBaseTypeTimer);
}

static xBase* zTimeDebugModeIteratorCB(xBase* b, zScene* s, void*)
{
    xTimer* t = (xTimer*)b;

    xASSERT_L(67, b);
    xASSERT_L(68, s);
    xASSERT_L(69, b->baseType == eBaseTypeTimer);

    xprintf("%s %s (sec=%f)\n",
            zSceneGetName(t),
            t->state == k_XTIMER_STATE_RUN ? "Run"
                : t->state == k_XTIMER_STATE_EXPIRED ? "Expired"
                : t->state == k_XTIMER_STATE_IDLE ? "Idle"
                : "???",
            t->secondsLeft);
    return b;
}
