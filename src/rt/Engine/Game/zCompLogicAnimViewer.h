#ifndef ZCOMPLOGICANIMVIEWER_H
#define ZCOMPLOGICANIMVIEWER_H

#include "zICompLogic.h"

struct tweak_info;

class zCompLogicAnimViewer : public zICompLogic
{
    F32 mCurAnimCycleDuration;
    F32 mAutoActionTimer;
    S32 mAutoActionCount;
    F32 mTimer;

    static U32 mNeedTweaks;
    static bool mActionPressed;
    static bool mIsActive;
    static U32 mAutoAction;

public:
    zCompLogicAnimViewer();
#if (DEBUG || RELEASE) && !RT_FIRST_PLAYABLE
    static void AddStaticTweaks();
#endif
    virtual bool SystemEvent(xBase*, xBase*, U32, const F32*, xBase*, U32);
    static void ReadINI(bool sequenceOnly);
    static void CreateAnimTable(xAnimTable* table);
    virtual void Attached();
    virtual void Detached();
#if RT_FIRST_PLAYABLE
    virtual void Reset();
#endif
    static void AddAllTweaks();
    static void TweakCB_ReloadINI(const tweak_info&);
    static void TweakCB_Action(const tweak_info&);
    static void TweakCB_AutoAction(const tweak_info&);
    void SetAutoActionIteration(S32 iteration);
    void SetAnimationState();
    virtual void AllAttached();
    virtual void Update(xScene*, F32 dt);
    virtual void DebugRender();
};

#endif
