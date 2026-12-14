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
            t->state == 1 ? "Run"
                : t->state == 2 ? "Expired"
                : t->state == 0 ? "Idle"
                : "???",
            t->secondsLeft);
    return b;
}
