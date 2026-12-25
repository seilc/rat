#ifndef ZMINIME_H
#define ZMINIME_H

#include "xBase.h"
#include "xPad.h"
#include "zAnalogInputDeflectionAsset.h"
#include "zAnalogInputDirectionAsset.h"
#include "zAnalogInputTwiddlerAsset.h"
#include "zCMGPourWidgetAsset.h"

struct xEnt;
struct xIniFile;
struct zScene;

struct curve_node
{
    F32 t;
    F32 val;
};

// zMinigameActionBase::type
// GUESSED NAMES
#define k_ZMINIGAMEACTION_TYPE_EVENT 0
#define k_ZMINIGAMEACTION_TYPE_INPUT 1
#define k_ZMINIGAMEACTION_TYPE_TEXT 2

struct zMinigameActionBase
{
    S32 type;
    F32 time;
    S32 flags;
};

struct zMinigameEvent : zMinigameActionBase
{
    U32 toWidgetID;
    U32 event;
    F32 params[4];
};

// zMinigameInput::input
// GUESSED NAMES
#define k_ZMINIGAMEINPUT_PRESS_A 1
#define k_ZMINIGAMEINPUT_PRESS_B 2
#define k_ZMINIGAMEINPUT_PRESS_C 3
#define k_ZMINIGAMEINPUT_PRESS_D 4
#define k_ZMINIGAMEINPUT_PRESS_L1 5
#define k_ZMINIGAMEINPUT_PRESS_R1 6
#define k_ZMINIGAMEINPUT_PRESS_L2 7
#define k_ZMINIGAMEINPUT_PRESS_R2 8
#define k_ZMINIGAMEINPUT_STIR 9

// zMinigameInput::flags
// GUESSED NAMES
#define k_ZMINIGAMEINPUT_GROUP_AND 0x1
#define k_ZMINIGAMEINPUT_GROUP_OR 0x2
#define k_ZMINIGAMEINPUT_GROUP_MASK 0x3
#define k_ZMINIGAMEINPUT_GROUP_STOP 0x4

struct zMinigameInput : zMinigameActionBase
{
    U32 input;
    F32 frequency;
    F32 duration;
    U32 curveID;
};

struct zMinigameText : zMinigameActionBase
{
    U32 hintTextID;
    U32 textBoxID;
};

typedef union _zMinigameActions
{
    zMinigameEvent event;
    zMinigameInput input;
    zMinigameText text;
} zMinigameActions; // GUESSED NAME

// zMinigame::type
// GUESSED NAMES
#define k_ZMINIGAME_TYPE_DDR 0

class zMinigame
{
    F32 time;
    F32 score;
    zMinigameActions* current_action;
    U32 replyToID;
    bool groupAnd;
    bool groupOr;
    S32 groupType;

public:
    U32 minigameID;
    U32 active : 1;
    U32 type : 7;
    U32 stalled : 1;
    U32 flashy : 1;
    U32 padding : 22;
    U32 cameraID;
    zMinigameActions* actions;
    U32 action_count;

    void Start(U32 ID);
    void Stop();
    void Update(F32 dt);
    void Render();
};

struct PadValue
{
    F32 t;
    U32 on;
    xPad::analog_data stick[2];
};

#define PAD_HISTORY_SIZE 300 // GUESSED NAME

class PadHistory
{
    PadValue value[PAD_HISTORY_SIZE];
    PadValue* input;
    bool isStirring;
    F32 stirringFrequency;
    F32 stirringDuration;

public:
    void Reset();
    void Update(F32);
    void Render();
    void DetectStirring(F32, xPad*, S32 stick);
    bool IsStirring(F32& frequency, F32& duration);
};

class zMiniME
{
public:
    xResponseCurve* curves;
    U32* curveIDs;
    S32 curve_count;
    curve_node* curvepoints;
    zMinigame* minigames;
    S32 minigame_count;
    zMinigameActions* actions;
    PadHistory history;

    void HandleInput(F32 dt);
    static zMiniME& GetMgr();
    static void Init(xIniFile* ini);
    static void SceneEnter(zScene* zsc);
    static void ParseMGD(U32* buffer, U32 size);
    static void SceneExit();
    static void Update(F32 dt);
    static void Render();
    static void StartMinigame(U32 replyWidgetID, U32 minigameID, const F32* params);
    static void NewGoodFX();
    static void RenderGoodFX();
};

class zAnalogInput
{
public:
    static void Update(F32 dt);
    static void SceneEnter(zScene*);
    static void SceneExit();
};

class zAnalogInputDeflection : public xBase
{
    zAnalogInputDeflectionAsset* asset;
    xBase* output[MAX_DEFLECTION_OUTPUTS];

public:
    zAnalogInputDeflection(zAnalogInputDeflectionAsset* theAsset);

    static void Init(xBase& data, xDynAsset& asset, size_t asset_size);
    static void EventCB(xBase* from, xBase* to, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32 toParamWidgetID);
    void EventCB(xBase*, U32 toEvent, const F32*, xBase*, U32);
    void Update(F32);
};

class zAnalogInputDirection : public xBase
{
    zAnalogInputDirectionAsset* asset;
    xBase* output[MAX_DIRECTION_OUTPUTS];

public:
    zAnalogInputDirection(zAnalogInputDirectionAsset* theAsset);

    static void Init(xBase& data, xDynAsset& asset, size_t asset_size);
    static void EventCB(xBase* from, xBase* to, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32 toParamWidgetID);
    void EventCB(xBase*, U32 toEvent, const F32*, xBase*, U32);
    void Update(F32);
};

class zAnalogInputTwiddler : public xBase
{
    zAnalogInputTwiddlerAsset* asset;
    F32 value;
    xEnt* twiddlee;
    F32 inputNorm;

public:
    zAnalogInputTwiddler(zAnalogInputTwiddlerAsset* theAsset);

    static void Init(xBase& data, xDynAsset& asset, size_t asset_size);
    static void EventCB(xBase* from, xBase* to, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32 toParamWidgetID);
    void EventCB(xBase*, U32 toEvent, const F32* toParam, xBase*, U32);
    void Update(F32);
};

class zCMGPourWidget : public xBase
{
    zCMGPourWidgetAsset* asset;
    bool started;
    bool pouring;
    F32 currentVolume;
    F32 fillInput;
    F32 tiltInput;
    F32 fill;
    F32 spill;
    F32 foam;
    F32 score;
    xBase* flowOutput;
    xBase* fillOutput;

public:
    zCMGPourWidget(zCMGPourWidgetAsset* theAsset);

    static void Init(xBase& data, xDynAsset& asset, size_t asset_size);
    static void EventCB(xBase* from, xBase* to, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32 toParamWidgetID);
    void EventCB(xBase* from, U32 toEvent, const F32* toParam, xBase*, U32);
    void Update(F32 dt);
    void Render();
    static void RenderAll();
};

#endif
