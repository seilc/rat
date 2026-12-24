#ifndef ZSCRIPT_H
#define ZSCRIPT_H

#include "xBase.h"
#include "xScriptAsset.h"

// zScript::state
// GUESSED NAMES
#define k_ZSCRIPT_STATE_STOPPED 0
#define k_ZSCRIPT_STATE_RUNNING 1
#define k_ZSCRIPT_STATE_PAUSED 2

typedef struct _zScript : xBase
{
    xScriptAsset* tasset;
    xScriptEventAsset* current;
    U8 state;
    U8 pad[3];
    F32 time;
    F32 scaleFactor;
} zScript;

struct xScene;

void zScriptInit(void* b, void* tasset);
void zScriptInit(xBase* b, xScriptAsset* tasset);
void zScriptReset(zScript* t);
void zScriptSave(zScript* ent, xSerial* s);
void zScriptLoad(zScript* ent, xSerial* s);
void zScriptEventCB(xBase*, xBase* to, U32 toEvent, const F32* toParam, xBase*, U32);
void zScriptUpdate(xBase* to, xScene* sc, F32 dt);

#endif
