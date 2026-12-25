#ifndef ZUICUSTOMSAVELOAD_H
#define ZUICUSTOMSAVELOAD_H

#include "zUICustom.h"

class zUIText;

class zUICustomNewGameManager : public zUICustom
{
public:
    zUICustomNewGameManager(zUI* ui); // UNUSED

    virtual void Init(); // UNUSED
    virtual bool HandleEvent(xBase* from, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32 toParamWidgetID); // UNUSED

    zUIText* backText;
};

// zUI_SysMessage's msgType
// GUESSED NAMES
#define k_ZUISAVELOAD_MSG_RESPONSE 0
#define k_ZUISAVELOAD_MSG_INFO 1
#define k_ZUISAVELOAD_MSG_CONFIRM 2
#define k_ZUISAVELOAD_MSG_CONTINUE 3
#define k_ZUISAVELOAD_MSG_CONTINUE_NO_SAVE 4
#define k_ZUISAVELOAD_MSG_FORMAT 5
#define k_ZUISAVELOAD_MSG_FORMAT_NO_SAVE 6
#define k_ZUISAVELOAD_MSG_CONFIRM_TRIANGLE 7

class zUICustomSaveLoadManager : public zUICustom
{
public:
    zUICustomSaveLoadManager(zUI* ui);

    virtual void Init();
    virtual bool HandleEvent(xBase* from, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32 toParamWidgetID);

    zUIText* backText;
    zUIText* selectText;
};

extern zUICustomSaveLoadManager* pUICustomSaveLoadManager;

#endif
