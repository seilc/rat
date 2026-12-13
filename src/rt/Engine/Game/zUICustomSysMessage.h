#ifndef ZUICUSTOMSYSMESSAGE_H
#define ZUICUSTOMSYSMESSAGE_H

#include "zUICustom.h"
#include "xBase.h"
#include "zUIText.h"
#include "zUIImage.h"

#define MAX_INVISIBLE_UI ((U32)4) // GUESSED NAME

class zUICustomSysMessageManager : public zUICustom
{
public:
    zUICustomSysMessageManager(zUI* ui);

    virtual void Init();
    virtual bool IsSignalAllowed(U32 toEvent);
    void SetInvisible(zUI* uiElement);
    virtual bool HandleEvent(xBase* from, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32 toParamWidgetID);
    virtual void PreUpdate(F32 dt);
    void ShowSystemMessage(xBaseEventCallback cb, U32, U32 _toCBEvent, const F32* _toCBParams, xBase* _toCBto,
                           xBase* _toCBParamWidget, U32 _toCBParamWidgetID, const char* sys_message);
    S32 GetPortInititatedSystemMessage() const { return padPortInitiatedSystemMessage; }
    void SetPortInititatedSystemMessage(S32 value) { padPortInitiatedSystemMessage = value; }
    void SetInfoTimer(F32 value) { infoTimer = value; }
    virtual bool IsSystem(zUI* ptr)
    {
        return ptr == itemOkExtra || ptr == itemYesExtra || ptr == itemNoExtra || ptr == itemOk || ptr == itemYes ||
               ptr == itemNo || ptr == itemMsg;
    }

    xBaseEventCallback cb_function;
    U32 toCBEvent;
    F32 toCBParams[4];
    xBase* toCBto;
    xBase* toCBParamWidget;
    U32 toCBParamWidgetID;
    bool enablePrevScreenHandler;
    bool infoNoPressTriangle;
    zUI* fromUI;
    zUIText* itemOk;
    zUIText* itemYes;
    zUIText* itemNo;
    zUIText* itemMsg;
    zUIText* itemOkExtra;
    zUIText* itemYesExtra;
    zUIText* itemNoExtra;
    zUIImage* panelLowLeft;
    zUIImage* panelLowRight;
    zUIImage* panelUpLeft;
    zUIImage* panelUpRight;
    zUI* invisibleUI[MAX_INVISIBLE_UI];
    S32 invisibleUICount;

private:
    S32 padPortInitiatedSystemMessage;
    S32 lastPadPortInitiatedSystemMessage;
    F32 infoTimer;
};

extern bool gDontAutoMenu;
extern bool gSysMessageManager_active;
extern bool gPassAnyActveController;
extern zUI* pSysMessageManager;
extern zUICustom* pSysMessageManager_Custom;

#endif
