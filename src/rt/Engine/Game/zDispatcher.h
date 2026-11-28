#ifndef ZDISPATCHER_H
#define ZDISPATCHER_H

#include "types.h"

struct xBase;

void ZDSP_elcb_event(xBase* from, xBase* xb, U32 toEvent, const F32* toParam = NULL, xBase* toParamWidget = NULL, U32 toParamWidgetID = 0);

#endif
