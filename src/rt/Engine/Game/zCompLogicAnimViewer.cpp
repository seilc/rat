#include "xCommon.h"
#include "zCompLogicAnimViewer.h"

#include "iFile.h"
#include "xCam.h"
#include "xDebugTweak.h"
#include "xGlobals.h"
#include "xIni.h"
#include "xString.h"
#include "xTRC.h"
#include "xutil.h"
#include "zCam.h"
#include "zICompNPCEntity.h"
#include "zPad.h"
#include "zPlayer.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

U32 zCompLogicAnimViewer::mNeedTweaks = 2;
bool zCompLogicAnimViewer::mActionPressed;
bool zCompLogicAnimViewer::mIsActive;
U32 zCompLogicAnimViewer::mAutoAction;

#define MAX_AUTO_VALUES 2 // GUESSED NAME

namespace
{
    zCompLogicAnimViewer* viewer;

    inline S32 tolower(S32 c)
    {
        return (c | (c >> 1) & 0x20);
    }

    inline S32 tolower(char c)
    {
        return tolower((S32)c);
    }
} // namespace

class zIniString
{
public:
    zIniString(const char* str)
    {
        SetString(str);
    }

    void SetString(const char* str)
    {
        start = str;
        end = str;
        work[0] = 0;
    }

    void NextToken(char startAfter, char endAt)
    {
        StartSkip(startAfter);
        EndTo(endAt);
        copy(work, start, end);
    }

    void Skip(char c)
    {
        if (*end && *end == c)
            end++;
    }

    const char* TokenAsStr()
    {
        return work;
    }

    S32 TokenAsInt()
    {
        return atoi(TokenAsStr());
    }

    const char* EndTo(char c)
    {
        end = ToChar(start, c);
        return end;
    }

    const char* StartSkip(char c)
    {
        start = SkipChar(end, c);
        return start;
    }

    static const char* ToChar(const char* str, char c)
    {
        while (*str && *str != c)
            str++;
        return str;
    }

    static const char* SkipChar(const char* str, char c)
    {
        while (*str && *str == c)
            str++;
        return str;
    }

    static void copy(char* dest, const char* start, const char* end)
    {
        if (start != end)
            memcpy(dest, start, end - start);
        dest[end - start] = 0;
    }

private:
    char work[256];
    const char* start;
    const char* end;
};

class AnimFrameStepper
{
public:
    void Init(xModelInstance* model)
    {
        this->model = model;
        this->model->Flags &= (U16)~ModelInstance_UpdateAnim;
        paused = false;
        pendingStep = false;
        timer = 1.0f / 30.0f;
        stepFPS = 30;
        needsAligning = true;
        timeScale = 1.0f;
        frame = CalcFrame(model->Anim->Single);
    }

    F32 PreUpdate(F32 dt)
    {
        if (pendingStep) {
            pendingStep = false;
            needsAligning = false;
        }
        else if (!paused) {
            if (stepFPS == 30) {
                timeToAdvance = dt * timeScale;
                needsAligning = true;
            } else {
                timer -= dt;
                if (timer <= 0.0f) {
                    timeToAdvance = 1.0f / 30.0f;
                    if (needsAligning) {
                        timeToAdvance -= xfmod(model->Anim->Single->Time, 1.0f / 30.0f);
                    }
                    F32 timeInc = MAX(dt, MAX(1.0f / stepFPS, 1.0f / 30.0f));
                    timer += timeInc;
                } else {
                    timeToAdvance = 0.0f;
                }
                needsAligning = false;
            }
        } else {
            timeToAdvance = 0.0f;
            needsAligning = false;
        }
        return timeToAdvance;
    }

    F32 Update()
    {
        if (timeToAdvance > 0.0f) {
            AdvanceByTime(timeToAdvance);
        }
        frame = CalcFrame(model->Anim->Single);
        return timeToAdvance;
    }

    void Pause()
    {
        paused = true;
        if (needsAligning) {
            needsAligning = false;
            pendingStep = true;
            F32 remainder = xfmod(model->Anim->Single->Time, 1.0f / 30.0f);
            timeToAdvance = 1.0f / 30.0f - remainder;
        }
    }

    void Resume() { paused = false; }

    void AdvanceOneStep()
    {
        pendingStep = true;
        timeToAdvance = 1.0f / 30.0f;
    }

    static U32 CalcFrame(const xAnimSingle* single)
    {
        F32 frame = 30.0f * single->Time;
        return (U32)std::floorf(0.5f + frame) + 1;
    }

    void AdvanceByTime(F32 dt)
    {
        if (model->Anim) {
            xAnimPlayUpdate(model->Anim, dt);
        }
    }

    static void TweakCB_SingleStep(const tweak_info& info);
    static void TweakCB_SingleStepEnter(const tweak_info& info);
    static void TweakCB_SingleStepExit(const tweak_info& info);
    void AddTweaks(const char* prefix);

private:
    bool paused;
    bool pendingStep;
    F32 timer;
    F32 timeScale;
    U32 stepFPS;
    F32 timeToAdvance;
    U32 frame;
    bool needsAligning;
    xModelInstance* model;
};

void AnimFrameStepper::TweakCB_SingleStep(const tweak_info& info)
{
    ((AnimFrameStepper*)info.context)->AdvanceOneStep();
}

void AnimFrameStepper::TweakCB_SingleStepEnter(const tweak_info& info)
{
    ((AnimFrameStepper*)info.context)->Pause();
}

void AnimFrameStepper::TweakCB_SingleStepExit(const tweak_info& info)
{
    ((AnimFrameStepper*)info.context)->Resume();
}

void AnimFrameStepper::AddTweaks(const char* prefix)
{
#if DEBUG || RELEASE
    static const tweak_callback cb_tweak_single_step = { TweakCB_SingleStep, TweakCB_SingleStepEnter, TweakCB_SingleStepExit };
    char buf[256];

    sprintf(buf, "%sFrame", prefix);
    xTWEAK(buf, &frame, 0, 200, NULL, NULL, 0x7);
    sprintf(buf, "%sStep", prefix);
    xTWEAK_MESSAGE(buf, "Go!", &cb_tweak_single_step, this, 0x2);
    sprintf(buf, "%sFPS", prefix);
    xTWEAK(buf, &stepFPS, 1, 30, NULL, NULL, 0x6);
    sprintf(buf, "%sTime", prefix);
    xTWEAK(buf, &timeScale, 0.05f, 1.0f, NULL, NULL, 0x6);
#endif
}

static AnimFrameStepper sAnimFrameStepper;

class AnimViewerStates
{
public:
    struct StateConfig
    {
        const char* mName;
        U32 mHashID;
        char mFileName[64];
        bool mLooped;
        bool mHasInfo;
        xAnimState* mAnimState;

        void Init(const char* name)
        {
            mName = name;
            mHashID = xStrHash(name);
            strcpy(mFileName, name);
            mLooped = true;
            mHasInfo = false;
            mAnimState = NULL;
        }

        void SetFileName(const char* filename)
        {
            strncpy(mFileName, filename, sizeof(mFileName) - 1);
            mFileName[sizeof(mFileName) - 1] = 0;
            mHasInfo = true;
        }

        xAnimSingle* FindSingle(const xModelInstance* model) const
        {
            if (model) {
                xAnimSingle* single = model->Anim->Single;
                while (single) {
                    if (single->State && single->State->ID == mHashID)
                        return single;
                    single = single->Blend;
                }
            }
            return NULL;
        }
    };

    AnimViewerStates();
    S32 NumStates() const { return mNumStates; }
    StateConfig& operator[](S32 i)
    {
        xASSERT_FMT_L(380, i>=0 && i < mNumStates, "Anim state table index out of bounds");
        return mStates[i];
    }
    S32 IndexOf(const char* stateName); // UNUSED
    void ParseAnimInfo(const char* infoString);
    void CreateAnimTable(xAnimTable* table);

private:
    S32 mNumStates;
    S32 mNumActive;
    StateConfig mStates[16];
};

AnimViewerStates::AnimViewerStates()
{
    static char* stateNames[] = {
        "AnimA",
        "AnimB",
        "AnimC",
        "AnimD",
        "AnimE",
        "AnimF",
        "AnimG",
        "AnimH"
    };

    mNumStates = ARRAY_LENGTH(stateNames);
    for (S32 i = 0; i < mNumStates; i++) {
        mStates[i].Init(stateNames[i]);
    }
}

// UNUSED: needed to match (speculative code)
S32 AnimViewerStates::IndexOf(const char* stateName)
{
    for (S32 i = 0; i < NumStates(); i++) {
        if (xStricmp(stateName, (*this)[i].mName) == 0) {
            return i;
        }
    }
    return -1;
}

void AnimViewerStates::ParseAnimInfo(const char* infoString)
{
    zIniString info(infoString);

    info.NextToken(' ', ' ');
    S32 index = info.TokenAsInt() - 1;

    info.NextToken(' ', ',');
    zIniString anim(info.TokenAsStr());
    anim.NextToken(' ', '.');
    (*this)[index].SetFileName(anim.TokenAsStr());

    info.Skip(',');
    info.NextToken(' ', ' ');
    (*this)[index].mLooped = xStricmp("looped", info.TokenAsStr()) == 0;
}

void AnimViewerStates::CreateAnimTable(xAnimTable* table)
{
    for (S32 i = 0; i < NumStates(); i++) {
        if ((*this)[i].mHasInfo)
            (*this)[i].mAnimState = xAnimTableNewState(table, (*this)[i].mName, (*this)[i].mLooped ? AnimState_EndLoop : AnimState_EndStop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    }
}

AnimViewerStates sAnimViewerStates;

#define MAX_STEPS 16 // GUESSED NAME

class AnimSequence
{
public:
    struct Step
    {
        const AnimViewerStates::StateConfig* stateCfg;
        U32 blendFrames;
        U32 numRepeats;
#if DEBUG || RELEASE
        char tweakName[256];

        void UpdateTweaks(const xModelInstance* model);
        void AddTweaks(const char* prefix, S32 index);
#endif
        xAnimTransition* GetTransition() const;
        bool EndlessLooping() const { return numRepeats == 0; }
    };

#if DEBUG || RELEASE
    void UpdateTweaks();
    void AddTweaks(const char* prefix);
#endif
    bool Init(const char* seqString, AnimViewerStates& animStates);
    Step& CurrentStep() { return mSteps[mCurStep]; }
    Step& NextStep() { return mSteps[NextIndex()]; }

    void Update(F32)
    {
#if DEBUG || RELEASE
        UpdateTweaks();
#endif
    }

    void Advance() {
        if (mLoopsLeft > 1) {
            mLoopsLeft--;
            return;
        }

        mCurStep = NextIndex();
        mLoopsLeft = mSteps[mCurStep].numRepeats;
    }

    void SetModel(xModelInstance* model) { mModel = model; }

    S32 NextIndex()
    {
        if (mLoopsLeft > 1)
            return mCurStep;
        return mCurStep < mNumSteps - 1 ? mCurStep + 1 : 0;
    }

private:
    Step mSteps[MAX_STEPS];
    S32 mNumSteps;
    S32 mCurStep;
    U32 mLoopsLeft;
    xModelInstance* mModel;
#if DEBUG || RELEASE
    char mTweakPrefix[256];
#endif
};

#if DEBUG || RELEASE
void AnimSequence::Step::UpdateTweaks(const xModelInstance* model)
{
    char frameBuf[16];
    frameBuf[0] = 0;

    const xAnimSingle* single = stateCfg->FindSingle(model);
    if (single) {
        sprintf(frameBuf, "[%2d]", AnimFrameStepper::CalcFrame(single));
    }

    if (numRepeats > 1)
        sprintf(tweakName, "%s%s[%d]", frameBuf, stateCfg->mFileName, numRepeats);
    else
        sprintf(tweakName, "%s%s", frameBuf, stateCfg->mFileName);
}

void AnimSequence::Step::AddTweaks(const char* prefix, S32 index)
{
    char buf[256];

    sprintf(buf, "%s%2d Blend", prefix, index + 1);
    xTWEAK(buf, &blendFrames, 0, 60, NULL, NULL, 0x6);

    sprintf(buf, "%s%2d Name", prefix, index + 1);
    UpdateTweaks(NULL);
    xTWEAK_MESSAGE(buf, tweakName, NULL, NULL, 0x6);
}

void AnimSequence::UpdateTweaks()
{
    for (S32 i = 0; i < mNumSteps; i++) {
        mSteps[i].UpdateTweaks(mModel);
    }
}

void AnimSequence::AddTweaks(const char* prefix)
{
    strcpy(mTweakPrefix, prefix);
    for (S32 i = 0; i < mNumSteps; i++) {
        mSteps[i].AddTweaks(mTweakPrefix, i);
    }
}
#endif

bool AnimSequence::Init(const char* seqString, AnimViewerStates& animStates)
{
    U32 frames = 0;
    bool inTime = false;
    S32 prevAnim = 0;
    mCurStep = 0;
    mNumSteps = 0;

    for (S32 i = 0; seqString[i]; i++) {
        if (tolower(seqString[i]) >= 'a' && tolower(seqString[i]) <= 'z') {
            inTime = false;
            S32 index = tolower(seqString[i]) - 'a';
            xASSERT_L(594, index < animStates.NumStates());

            if (prevAnim == tolower(seqString[i])) {
                mSteps[mNumSteps - 1].numRepeats++;
            }
            else if (mNumSteps < MAX_STEPS) {
                prevAnim = tolower(seqString[i]);
                mSteps[mNumSteps].stateCfg = &animStates[index];
                mSteps[mNumSteps].blendFrames = frames;
                mSteps[mNumSteps].numRepeats = 1;
                if (seqString[i + 1] == '!') {
                    mSteps[mNumSteps].numRepeats = 0; prevAnim = 0;
                    i++;
                }
                mNumSteps++; frames = 0;
            }
        }
        else if (isdigit(seqString[i])) {
            xASSERT_FMT_L(620, !inTime, "Sequence has two times with no animation between");
            inTime = true;
            prevAnim = 0;
            frames = 0;
            while (isdigit(seqString[i])) {
                frames = frames * 10 + seqString[i] - '0';
                i++;
            }
            i--;
        }
    }

    if (inTime) {
        mSteps[0].blendFrames = frames;
    }

    mLoopsLeft = mSteps[0].numRepeats;
    return true;
}

xAnimTransition* AnimSequence::Step::GetTransition() const
{
    xAnimTransition* trans = xAnimTempTransitionAlloc();
    xASSERT_FMT_L(651, trans, "Out of Temporary Transitions!");
    trans->Dest = stateCfg->mAnimState;
    trans->SrcTime = 0.0f;
    trans->DestTime = 0.0f;
    trans->BlendRecip = 30.0f / blendFrames;
    trans->Flags |= 0x1;
    return trans;
}

static AnimSequence sAnimSequence;

class zAnimViewerCamera : public xCam
{
public:
    virtual void create()
    {
        xCam::create();
        coord_type = XCAM_COORD_CART;
        orient_type = XCAM_ORIENT_EULER;
    }

    virtual void update(xScene&, F32 dt)
    {
        if (!zCamGetDebugMode(NULL)) {
            StickAdjust(spatial.orient.euler.pitch, zPad::GetDebugPad()->GetAnalog1()->GetY(), SPEED_PITCH, dt);
            spatial.orient.euler.pitch = CLAMP(spatial.orient.euler.pitch, -M_PI_2, M_PI_2);

            StickAdjust(spatial.orient.euler.yaw, zPad::GetDebugPad()->GetAnalog2()->GetX(), -SPEED_YAW, dt);
            spatial.orient.euler.yaw = xClampAngle0_2PI(spatial.orient.euler.yaw);

            StickAdjust(distance, zPad::GetDebugPad()->GetAnalog2()->GetY(), -SPEED_DISTANCE, dt);
            distance = CLAMP(distance, MIN_DISTANCE, MAX_DISTANCE);
        }

        polar_to_cart(spatial.coord.cart, target, xClampAngle0_2PI(spatial.orient.euler.yaw - M_PI), spatial.orient.euler.pitch, distance);
        refresh_mat();
    }

    void Init(const xEnt* targetEnt)
    {
        target = *xEntGetCenter(targetEnt);
        xMat4x3& frame = *xEntGetFrame(targetEnt);
        distance = START_DISTANCE;
        spatial.orient.euler.yaw = xatan2(frame.right.x, frame.right.z);
        spatial.orient.euler.pitch = DEG2RAD(START_PITCH);
        spatial.orient.euler.roll = 0.0f;
    }

private:
    static void StickAdjust(F32& val, F32 adjustment, F32 scale, F32 dt)
    {
        val += dt * (adjustment * scale);
    }

    static void polar_to_cart(xVec3& loc, const xVec3& origin, F32 theta, F32 phi, F32 dist)
    {
        F32 cp = dist * icos(phi);
        loc.x = origin.x + cp * isin(theta);
        loc.y = origin.y + dist * isin(phi);
        loc.z = origin.z + cp * icos(theta);
    }

    static const F32 MAX_DISTANCE;
    static const F32 MIN_DISTANCE;
    static const F32 START_DISTANCE;
    static const F32 START_PITCH;
    static const F32 SPEED_PITCH;
    static const F32 SPEED_YAW;
    static const F32 SPEED_DISTANCE;

    F32 distance;
    xVec3 target;
};

const F32 zAnimViewerCamera::MAX_DISTANCE = 30.0f;
const F32 zAnimViewerCamera::MIN_DISTANCE = 1.0f;
const F32 zAnimViewerCamera::START_DISTANCE = 9.0f;
const F32 zAnimViewerCamera::START_PITCH = 15.0f;
const F32 zAnimViewerCamera::SPEED_PITCH = 1.0f;
const F32 zAnimViewerCamera::SPEED_YAW = 2.0f;
const F32 zAnimViewerCamera::SPEED_DISTANCE = 5.0f;

static zAnimViewerCamera sAnimViewerCamera;

zCompLogicAnimViewer::zCompLogicAnimViewer()
{
}

#if (DEBUG || RELEASE) && !RT_FIRST_PLAYABLE
void zCompLogicAnimViewer::AddStaticTweaks()
{
}
#endif

bool zCompLogicAnimViewer::SystemEvent(xBase*, xBase*, U32, const F32*, xBase*, U32)
{
    return false;
}

void zCompLogicAnimViewer::ReadINI(bool sequenceOnly)
{
    const char* ANIMVIEWER_INI = "AnimViewer.ini";
    U32 size;
    U32* buf = (U32*)xMEMPUSHTEMP_L(0x5000, 0, RT_FIRST_PLAYABLE ? 779 : 787);
    xASSERT_FMT_L(RT_FIRST_PLAYABLE ? 780 : 788, buf, "Failed to allocate temp memory. Making a permanent allocation");
    U32* file = iFileLoad(ANIMVIEWER_INI, buf, &size);

    if (file) {
        xIniFile* ini = xIniParse((char*)file, size);
        const char* iniString;

        if (!sequenceOnly) {
            const char* ANIMKEY = "Anim";
            for (S32 idx = 0; (iniString = xIniGetString(ini, ANIMKEY, NULL, idx));) {
                sAnimViewerStates.ParseAnimInfo(iniString);
            }
        }

        const char* SEQKEY = "Sequence";
        iniString = xIniGetString(ini, SEQKEY, "a");
        sAnimSequence.Init(iniString, sAnimViewerStates);
    } else {
        xASSERT_FMT_L(RT_FIRST_PLAYABLE ? 810 : 818, 0, "No %s file found. Defaulting to first animation only", ANIMVIEWER_INI);
        sAnimSequence.Init("a", sAnimViewerStates);
    }

    if (buf)
        xMEMPOPTEMP(buf);
}

void zCompLogicAnimViewer::CreateAnimTable(xAnimTable* table)
{
    ReadINI(false);
    sAnimViewerStates.CreateAnimTable(table);
    zICompLogic::CreateAnimTable(table);
}

void zCompLogicAnimViewer::Attached()
{
    xASSERT_FMT_L(RT_FIRST_PLAYABLE ? 840 : 848, viewer == NULL, "Attached: Multiple AnimViewers not supported! (Should only be one in SDF");
    viewer = this;
}

void zCompLogicAnimViewer::Detached()
{
    xASSERT_FMT_L(RT_FIRST_PLAYABLE ? 846 : 854, viewer != NULL, "Detached: Multiple AnimViewers not supported! (Should only be one in SDF");
    viewer = NULL;
}

#if RT_FIRST_PLAYABLE
void zCompLogicAnimViewer::Reset()
{
}
#endif

void zCompLogicAnimViewer::AddAllTweaks()
{
#if DEBUG || RELEASE
    static const tweak_callback cb_tweak_reload_ini = { TweakCB_ReloadINI };
    static const tweak_callback cb_tweak_action = { TweakCB_Action };
    static const tweak_callback cb_tweak_autoAction = { NULL, NULL, NULL, TweakCB_AutoAction };
    static const char* autoLabels[MAX_AUTO_VALUES] = { "Off", "On" };
    static const U32 autoValues[MAX_AUTO_VALUES] = { 0, 1 };

    xDebugResetTweaks();
    xTWEAK_MESSAGE("AnimViewer|Reload", "Go!", &cb_tweak_reload_ini, NULL, 0x4);
    xTWEAK_MESSAGE("AnimViewer|Action", "Go!", &cb_tweak_action, NULL, 0x4);
    xTWEAK_SELECT("AnimViewer|Auto", &mAutoAction, autoLabels, autoValues, MAX_AUTO_VALUES, &cb_tweak_autoAction, NULL, 0x4);
    sAnimSequence.AddTweaks("AnimViewer|");
    sAnimFrameStepper.AddTweaks("AnimViewer|");

    xDebugExpandTweak("AnimViewer");
    xDebugSelectTweak("AnimViewer|Reload");

    if (!zPad::GetDebugPad()->Active()) {
        zPad::GetDebugPad()->EnablePad();
        for (S32 i = 0; i < 3; i++) {
            if (xTRCPadGetPadStateIdx(i) == TRC_PadStatePresent) {
                zPad::GetDebugPad()->SetPadPort(xTRCPadGetPadPort(i));
                break;
            }
        }
    }

    if (xDebugModeGet() != 2) {
        xDebugModeSet(2);
    }
#endif
}

void zCompLogicAnimViewer::TweakCB_ReloadINI(const tweak_info&)
{
    ReadINI(true);
    mNeedTweaks = 1;
}

void zCompLogicAnimViewer::TweakCB_Action(const tweak_info&)
{
    mActionPressed = true;
}

void zCompLogicAnimViewer::TweakCB_AutoAction(const tweak_info&)
{
    mAutoAction = !mAutoAction;
    if (mAutoAction && sAnimSequence.CurrentStep().EndlessLooping()) {
        viewer->SetAutoActionIteration(0);
    }

    xDebugSelectTweak("AnimViewer|Reload");
    xDebugSelectTweak("AnimViewer|Auto");
}

void zCompLogicAnimViewer::SetAutoActionIteration(S32 iteration)
{
    if (iteration >= 5) {
        iteration = 0;
    }
    mAutoActionTimer = 2.0f * mCurAnimCycleDuration + 0.2f * (iteration * mCurAnimCycleDuration);
    mAutoActionCount = iteration;
}

void zCompLogicAnimViewer::SetAnimationState()
{
    zICompNPCEntity* compNPCEntity = owner->GetEntityComponent();
    if (compNPCEntity) {
        const AnimSequence::Step& step = sAnimSequence.CurrentStep();
        xAnimPlayStartTransition(compNPCEntity->model->Anim, step.GetTransition());
        mCurAnimCycleDuration = step.stateCfg->mAnimState->Data->Duration;
    } else {
        mCurAnimCycleDuration = 0.0f;
    }
}

void zCompLogicAnimViewer::AllAttached()
{
    mNeedTweaks = 2;
    SetAnimationState();
    if (sAnimSequence.CurrentStep().EndlessLooping()) {
        mTimer = 0.0f;
    } else {
        mTimer = mCurAnimCycleDuration;
    }

    mAutoActionTimer = 0.0f;
    mAutoActionCount = 0;

    xEntHide(CURPLAYERS[0]);

    xEnt* ent = owner->GetEntityComponent();
    sAnimSequence.SetModel(ent->model);
    sAnimFrameStepper.Init(ent->model);

    sAnimViewerCamera.create();
    sAnimViewerCamera.Init(ent);
}

void zCompLogicAnimViewer::Update(xScene*, F32 dt)
{
    mIsActive = true;

    if (!sAnimViewerCamera.started()) {
        zCamAdd(sAnimViewerCamera, true);
    }

    if (mNeedTweaks && --mNeedTweaks == 0) {
        AddAllTweaks();
    }

    bool transition = false;
    F32 stepped_dt = sAnimFrameStepper.PreUpdate(dt);
    if (sAnimSequence.CurrentStep().EndlessLooping()) {
        if (mAutoAction) {
            mAutoActionTimer -= stepped_dt;
            if (mAutoActionTimer <= 0.0f) {
                mActionPressed = true;
                SetAutoActionIteration(mAutoActionCount + 1);
            }
        }

        if (mActionPressed) {
            mActionPressed = false;
            transition = true;
        }
    } else {
        mActionPressed = false;
        mTimer -= stepped_dt;
        if (mTimer <= 0.0f) {
            transition = true;
        }
    }

    if (transition) {
        zICompNPCEntity* compNPCEntity = owner->GetEntityComponent();
        if (compNPCEntity) {
            sAnimSequence.Advance();
            SetAnimationState();
            const AnimSequence::Step& step = sAnimSequence.CurrentStep();
            if (!step.EndlessLooping()) {
                mTimer += mCurAnimCycleDuration;
                mTimer -= (1.0f / 30.0f) * sAnimSequence.NextStep().blendFrames;
                if (mTimer < 0.0f) {
                    mTimer = 0.0f;
                }
            }
        }
    }

    sAnimSequence.Update(sAnimFrameStepper.Update());
}

void zCompLogicAnimViewer::DebugRender()
{
}
