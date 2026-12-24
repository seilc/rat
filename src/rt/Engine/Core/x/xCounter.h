#ifndef XCOUNTER_H
#define XCOUNTER_H

#include "xBase.h"
#include "xCounterAsset.h"
#include "xFont.h"

struct xScene;

// xCounter::state
// GUESSED NAMES
#define k_XCOUNTER_STATE_IDLE 0
#define k_XCOUNTER_STATE_EXPIRED 1

typedef struct _xCounter : xBase
{
    xCounterAsset* asset;
    S16 count;
    U8 state;
    U8 pad;
#if DEBUG || RELEASE
    char stats[72];
#endif
} xCounter;

void xCounterInit();
void xCounterInit(void* b, void* asset);
void xCounterInit(xBase* b, xCounterAsset* asset);
void xCounterReset(xBase* b);
void xCounterSave(xCounter* ent, xSerial* s);
void xCounterLoad(xCounter* ent, xSerial* s);
void xCounterEventCB(xBase*, xBase* to, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32);
void xCounterUpdate(xBase* to, xScene* sc, F32); // UNUSED
void xCounterStartup(); // UNUSED
void xCounterParseTag(xtextbox::jot& j, const xtextbox&, const xtextbox&, const xtextbox::split_tag& splitTag); // UNUSED

#endif
