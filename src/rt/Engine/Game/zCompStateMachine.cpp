#include "xCommon.h"
#include "zCompStateMachine.h"

#include "xGlobals.h"
#include "xPad.h"
#include "zNPCBase.h"

#include "decomp.h"

#include <stdio.h>
#include <string.h>

zCompStateMachine::zCompStateMachine()
{
    stateTable = NULL;
    numberOfStates = 0;
    states = NULL;
    globalState = NULL;
    currentState = NULL;
}

void zCompStateMachine::Update(xScene*, F32 dt)
{
    xASSERT_FMT_L(49, currentState, "The state machine has no current state!");

    if (currentState) {
        currentState->Update(owner, dt);

        RunStateTests(currentState, dt);
#if RT_FIRST_PLAYABLE
        currentState->CheckTranstitions(owner);
#endif
    }

    if (globalState) {
        globalState->Update(owner, dt);
    }

    HandleStateTranstitions();
}

bool zCompStateMachine::SystemEvent(xBase* from, xBase* to, U32 to_event, const F32* to_param, xBase* to_param_widget, U32 to_param_widget_id)
{
    if (currentState) {
        return currentState->SystemEvent(from, to, to_event, to_param, to_param_widget, to_param_widget_id);
    } else {
        return false;
    }
}

void zCompStateMachine::DebugRender()
{
    if (currentState) {
        currentState->DebugRender(owner);
    }
}

void zCompStateMachine::Attached()
{
    S32 initialStateEnum = GetInitialStateEnum();
    xASSERT_L(RT_FIRST_PLAYABLE ? 96 : 95, initialStateEnum<numberOfStates);
    if (initialStateEnum != -1) {
        currentState = states[initialStateEnum];

        defaultState = currentState;
    }

    S32 globalStateEnum = GetGlobalStateEnum();
    xASSERT_L(RT_FIRST_PLAYABLE ? 108 : 107, globalStateEnum<numberOfStates);
    if (globalStateEnum != -1) {
        // BUG: indexes with initialStateEnum, not globalStateEnum
        globalState = states[initialStateEnum];
    }

    eventsBuffer.Clear();

    for (S32 i = 0; i < numberOfStates; i++) {
        states[i]->Reset();
    }
}

void zCompStateMachine::AllAttached()
{
#if RT_FIRST_PLAYABLE
    zCompState* savedState = currentState;

    if (currentState) {
        currentState->Enter(owner);

        RunStateTests(currentState, 0.0f);
        currentState->CheckTranstitions(owner);
        HandleStateTranstitions();
    }

    if (currentState == savedState) {
        currentState->Activate(owner);
    }
#else
    if (currentState) {
        currentState->Enter(owner);
    }
#endif
}

void zCompStateMachine::Detached()
{
#if RT_FIRST_PLAYABLE
    eventsBuffer.Clear();

    while (currentState) {
        PopState(currentState->stateEnum);
        HandleStateTranstitions();
    }
    currentState = NULL;
#else
    if (currentState) {
        currentState->Exit(owner);

        currentState = NULL;
    }
#endif
}

#if RT_FIRST_PLAYABLE
void zCompStateMachine::Reset()
{
    Detached();

    Attached();

    AllAttached();
}
#endif

static S32 gStateMachineExtraMemUsed;

S32 zCompStateMachine::Initialize()
{
    gStateMachineExtraMemUsed = 0;

    stateTable = GetStateTable();

    xASSERT_L(RT_FIRST_PLAYABLE ? 198 : 154, stateTable);

    numberOfStates = 0;
    while (stateTable[numberOfStates].stateEnum != -1) {
        xASSERT_L(RT_FIRST_PLAYABLE ? 205 : 161, stateTable[numberOfStates].stateEnum == numberOfStates);
        numberOfStates++;
    }

    states = new (eMemStaticType_0, eMemMgrTag_Components) zCompState*[numberOfStates];
    gStateMachineExtraMemUsed = numberOfStates * sizeof(zCompState*);

    for (S32 i = 0; i < numberOfStates; i++) {
        states[i] = stateTable[i].newStateFunction(gStateMachineExtraMemUsed);
        states[i]->stateEnum = i;
        states[i]->stateMachine = this;
    }

    S32 initialStateEnum = GetInitialStateEnum();
    xASSERT_L(RT_FIRST_PLAYABLE ? 224 : 180, initialStateEnum<numberOfStates);
    if (initialStateEnum != -1) {
        currentState = states[initialStateEnum];

        defaultState = currentState;
    }

    S32 globalStateEnum = GetGlobalStateEnum();
    xASSERT_L(RT_FIRST_PLAYABLE ? 236 : 192, globalStateEnum<numberOfStates);
    if (globalStateEnum != -1) {
        // BUG: indexes with initialStateEnum, not globalStateEnum
        globalState = states[initialStateEnum];
    }

    SetupStateTranstitionTests();

    gStateMachineExtraMemUsed += eventsBuffer.Initialize(GetEventsBufferSize());
    return gStateMachineExtraMemUsed;
}

bool zCompStateMachine::RunStateTests(zCompState* ownerState, F32 dt)
{
    return RunTests(ownerState->tests, dt, ownerState);
}

bool zCompStateMachine::RunTests(zCompStateTest* tests, F32 dt, zCompState* ownerState)
{
    if (!tests) {
        return false;
    }

    bool CurStateChanging = false;
    zCompStateTest* curTest = tests;
    DECOMP_FORCEVREGS(CurStateChanging);

    do {
        curTest->remainingTime -= dt;
        if (curTest->remainingTime <= 0.0f) {
            curTest->remainingTime = curTest->period;

            if (curTest->testFunction(owner, currentState, curTest->toState)) {
                switch (curTest->transtitionType) {
                case eStateTransType_Switch:
                    AddTranstitionEvent(eStateTransType_Switch, ownerState, curTest->toState);
                    break;
                case eStateTransType_Push:
                    AddTranstitionEvent(eStateTransType_Push, ownerState, curTest->toState);
                    break;
                case eStateTransType_Pop:
                    AddTranstitionEvent(eStateTransType_Pop, ownerState, NULL);
                    break;
                }

                return true;
            }
        }

        curTest = curTest->next;
    } while (curTest);

    return CurStateChanging;
}

void zCompStateMachine::AppendTest(zCompStateTest* testToAppend, zCompStateTest** linkedList)
{
    if (!testToAppend) {
        xFAIL_MSG_L(RT_FIRST_PLAYABLE ? 326 : 282, "AppendTest function is called without a test to append");
        return;
    }

    if (!linkedList) {
        xFAIL_MSG_L(RT_FIRST_PLAYABLE ? 332 : 288, "AppendTest function is called without a linkedList");
        return;
    }

    zCompStateTest* curTest = *linkedList;

    if (!curTest) {
        *linkedList = testToAppend;
        return;
    }

    while (curTest->next) curTest = curTest->next;

    curTest->next = testToAppend;
}

zCompStateTest* zCompStateMachine::NewTest(zCompState* toState, zCompStateTestFunc test, eStateTranstitionType type, F32 testPeriod)
{
    zCompStateTest* newStateTest = new (eMemStaticType_0, eMemMgrTag_Components) zCompStateTest;
    if (!newStateTest) {
        xFAIL_MSG_L(RT_FIRST_PLAYABLE ? 359 : 315, "Not enough memory for a new state test.");
        return NULL;
    }

    gStateMachineExtraMemUsed += sizeof(zCompStateTest);

    newStateTest->toState = toState;
    newStateTest->testFunction = test;
    newStateTest->transtitionType = type;
    newStateTest->period = testPeriod;
    newStateTest->remainingTime = testPeriod;

    return newStateTest;
}

void zCompStateMachine::AddSwitchTest(S32 fromStateEnum, S32 toStateEnum, zCompStateTestFunc test, F32 testPeriod)
{
    zCompState* fromState = GetState(fromStateEnum);
    zCompState* toState = GetState(toStateEnum);
    xFAIL_RETURN_IF_L(RT_FIRST_PLAYABLE ? 379 : 335, !fromState);
    xFAIL_RETURN_IF_L(RT_FIRST_PLAYABLE ? 380 : 336, !toState);

    xFAIL_RETURN_IF_L(RT_FIRST_PLAYABLE ? 382 : 338, fromState == toState);

    zCompStateTest* newStateTest = NewTest(toState, test, eStateTransType_Switch, testPeriod);
    if (newStateTest)
        AppendTest(newStateTest, &fromState->tests);
}

void zCompStateMachine::AddPushTest(S32 fromStateEnum, S32 toStateEnum, zCompStateTestFunc test, F32 testPeriod)
{
    zCompState* fromState = GetState(fromStateEnum);
    zCompState* toState = GetState(toStateEnum);
    xFAIL_RETURN_IF_L(RT_FIRST_PLAYABLE ? 398 : 354, !fromState);
    xFAIL_RETURN_IF_L(RT_FIRST_PLAYABLE ? 399 : 355, !toState);

    xFAIL_RETURN_IF_L(RT_FIRST_PLAYABLE ? 401 : 357, fromState == toState);

    zCompStateTest* newStateTest = NewTest(toState, test, eStateTransType_Push, testPeriod);
    if (newStateTest)
        AppendTest(newStateTest, &fromState->tests);
}

void zCompStateMachine::AddPopTest(S32 fromStateEnum, zCompStateTestFunc test, F32 testPeriod)
{
    zCompState* fromState = GetState(fromStateEnum);
    xFAIL_RETURN_IF_L(RT_FIRST_PLAYABLE ? 416 : 372, !fromState);

    zCompStateTest* newStateTest = NewTest(NULL, test, eStateTransType_Pop, testPeriod);
    if (newStateTest)
        AppendTest(newStateTest, &fromState->tests);
}

void zCompStateMachine::SwitchState(S32 fromStateEnum, S32 toStateEnum)
{
    zCompState* fromState = GetState(fromStateEnum);
    xFAIL_RETURN_IF_L(RT_FIRST_PLAYABLE ? 438 : 394, !fromState);

    zCompState* toState = GetState(toStateEnum);
    xFAIL_RETURN_IF_L(RT_FIRST_PLAYABLE ? 441 : 397, !toState);

    AddTranstitionEvent(eStateTransType_Switch, fromState, toState);
}

void zCompStateMachine::PushState(S32 fromStateEnum, S32 toStateEnum)
{
    zCompState* fromState = GetState(fromStateEnum);
    xFAIL_RETURN_IF_L(RT_FIRST_PLAYABLE ? 450 : 406, !fromState);

    zCompState* toState = GetState(toStateEnum);
    xFAIL_RETURN_IF_L(RT_FIRST_PLAYABLE ? 453 : 409, !toState);

    AddTranstitionEvent(eStateTransType_Push, fromState, toState);
}

void zCompStateMachine::PopState(S32 stateEnum)
{
    zCompState* State = GetState(stateEnum);
    xFAIL_RETURN_IF_L(RT_FIRST_PLAYABLE ? 462 : 418, !State);

    AddTranstitionEvent(eStateTransType_Pop, State, NULL);
}

void zCompStateMachine::PushStateOnLast(S32 toStateEnum)
{
    zCompState* toState = GetState(toStateEnum);
    xFAIL_RETURN_IF_L(RT_FIRST_PLAYABLE ? 471 : 427, !toState);

    AddTranstitionEvent(eStateTransType_PushOnLast, NULL, toState);
}

void zCompStateMachine::SwitchLastState(S32 toStateEnum)
{
    zCompState* toState = GetState(toStateEnum);
    xFAIL_RETURN_IF_L(RT_FIRST_PLAYABLE ? 480 : 436, !toState);

    AddTranstitionEvent(eStateTransType_SwitchLast, NULL, toState);
}

void zCompStateMachine::AddTranstitionEvent(eStateTranstitionType transtitionType, zCompState* fromState, zCompState* toState)
{
    bool pushSuccessful = eventsBuffer.PushEvent(transtitionType, fromState, toState);
    xASSERT_FMT_L(RT_FIRST_PLAYABLE ? 495 : 451, pushSuccessful, "There is not enough space in the events buffer! This transtition will be ignored!");
}

zCompStateTransEventFIFO::zCompStateTransEventFIFO()
{
    eventsPool = NULL;
    poolSize = 0;
    poolUsed = 0;
    front = 0;
    end = 0;
}

S32 zCompStateTransEventFIFO::Initialize(S32 size)
{
    xASSERT_L(RT_FIRST_PLAYABLE ? 519 : 475, size>0);

    eventsPool = new (eMemStaticType_0, eMemMgrTag_Components) zCompStateTransEvent[size + 1];
    poolSize = size;
    poolUsed = 0;
    front = 0;
    end = 0;

    return (size + 1) * sizeof(zCompStateTransEvent);
}

zCompStateTransEventFIFO::zCompStateTransEventFIFO(zCompStateTransEvent* eventsPool, S32 size)
{
    this->eventsPool = eventsPool;

    poolSize = size - 1;
    poolUsed = 0;
    front = 0;
    end = 0;
}

bool zCompStateTransEventFIFO::PushEvent(eStateTranstitionType transtitionType, zCompState* fromState, zCompState* toState)
{
    if (poolUsed >= poolSize) {
        return false;
    }

    eventsPool[end].transtitionType = transtitionType;
    eventsPool[end].fromState = fromState;
    eventsPool[end].toState = toState;

    end++;
    if (end > poolSize) {
        end = 0;
    }

    poolUsed++;
    return true;
}

bool zCompStateTransEventFIFO::PushEvent(zCompStateTransEvent* event)
{
    xASSERT_L(RT_FIRST_PLAYABLE ? 572 : 528, event);
    return PushEvent(event->transtitionType, event->fromState, event->toState);
}

zCompStateTransEvent* zCompStateTransEventFIFO::PopEvent()
{
    if (poolUsed == 0) {
        return NULL;
    }

    S32 curEvent = front;
    front++;
    if (front > poolSize) {
        front = 0;
    }

    poolUsed--;

    return &eventsPool[curEvent];
}

void zCompStateTransEventFIFO::Clear()
{
    poolUsed = 0;
    front = 0;
    end = 0;
}

bool zCompStateTransEventFIFO::AppendDebugString(char* string, S32 stringSize, bool markLast)
{
    xASSERT_L(RT_FIRST_PLAYABLE ? 608 : 564, string);
    xASSERT_L(RT_FIRST_PLAYABLE ? 609 : 565, stringSize>0);

    char buffer[32];

    S32 curEventNum = front;

    while (curEventNum < end) {
        zCompStateTransEvent* curEvent = &eventsPool[curEventNum];

        if (markLast && curEventNum == end - 1) {
            if ((S32)(strlen(string) + 1) >= stringSize) {
                return false;
            }
            strcat(string, ">");
        }

        switch (curEvent->transtitionType) {
        case eStateTransType_Switch:
            sprintf(buffer, "%dsw%d ", curEvent->fromState->GetStateEnum(), curEvent->toState->GetStateEnum());
            break;
        case eStateTransType_Push:
            sprintf(buffer, "%dpu%d ", curEvent->fromState->GetStateEnum(), curEvent->toState->GetStateEnum());
            break;
        case eStateTransType_Pop:
            sprintf(buffer, "%dpo ", curEvent->fromState->GetStateEnum());
            break;
        case eStateTransType_SwitchLast:
            sprintf(buffer, "Lsw%d ", curEvent->toState->GetStateEnum());
            break;
        case eStateTransType_PushOnLast:
            sprintf(buffer, "Lpu%d ", curEvent->toState->GetStateEnum());
            break;
        }

        if ((S32)(strlen(string) + strlen(buffer)) >= stringSize) {
            return false;
        }
        strcat(string, buffer);

        if (++curEventNum > poolSize)
            curEventNum = 0;
    }

    return true;
}

#if DEBUG || RELEASE
// GUESSED NAMES
enum { DEBUG_EVENTS_FIFO_SIZE = 24 };
enum { MAX_TRANSITIONS = 16 };

zCompStateTransEvent debugEventsFifoPool[DEBUG_EVENTS_FIFO_SIZE];
static zCompStateTransEventFIFO debugEventsFifo(debugEventsFifoPool, DEBUG_EVENTS_FIFO_SIZE);
#endif

void zCompStateMachine::HandleStateTranstitions()
{
    zCompStateTransEvent* curEvent = eventsBuffer.PopEvent();

    if (!curEvent) {
        return;
    }

#if DEBUG || RELEASE
    debugEventsFifo.Clear();

    S32 stateTranstitionsNumber = 0;
#endif

    if (currentState) {
        currentState->Deactivate(owner);
    }

    while (curEvent) {
#if DEBUG || RELEASE
        debugEventsFifo.PushEvent(curEvent);

        if (++stateTranstitionsNumber > MAX_TRANSITIONS) {
            char debugText[256] = "In this frame, state transtitions reached the limit.\n";
            AppendDebugString(debugText, sizeof(debugText));
            xFAIL_MSG_L(RT_FIRST_PLAYABLE ? 724 : 674, debugText);
            return;
        }
#endif

        switch (curEvent->transtitionType) {
        case eStateTransType_Switch:
            HandleSwitch(curEvent->fromState, curEvent->toState);
            break;
        case eStateTransType_Push:
            HandlePush(curEvent->fromState, curEvent->toState);
            break;
        case eStateTransType_Pop:
            HandlePop(curEvent->fromState);
            break;
        case eStateTransType_SwitchLast:
            HandleSwitch(currentState, curEvent->toState);
            break;
        case eStateTransType_PushOnLast:
            HandlePush(currentState, curEvent->toState);
            break;
        default:
            xFAIL_MSG_L(RT_FIRST_PLAYABLE ? 748 : 698, "Unknown transtition Type??");
        }

#if RT_FIRST_PLAYABLE
        if (currentState) {
            RunStateTests(currentState, 0.0f);
            currentState->CheckTranstitions(owner);
        }
#endif

        curEvent = eventsBuffer.PopEvent();
    }

    if (currentState)
        currentState->Activate(owner);
}

void zCompStateMachine::HandleSwitch(zCompState* fromState, zCompState* toState)
{
    if (fromState != currentState) {
#if DEBUG || RELEASE
        char debugText[256] = "Wrong switch event sent to the state machine.Ignoring!\n";
        AppendDebugString(debugText, sizeof(debugText));
        xFAIL_MSG_L(RT_FIRST_PLAYABLE ? 779 : 721, debugText);
#endif
        return;
    }

    if (!toState) {
        xFAIL_MSG_L(RT_FIRST_PLAYABLE ? 787 : 729, "There is no state to switch to.Ignoring!");
        return;
    }

    if (toState->prevState) {
#if DEBUG || RELEASE
        char debugText[256] = "Trying to switch to a state, but state is already in the stack!Ignoring!\n";
        AppendDebugString(debugText, sizeof(debugText));
        xFAIL_MSG_L(RT_FIRST_PLAYABLE ? 797 : 739, debugText);
#endif
        return;
    }

    if (currentState) {
        currentState->Exit(owner);
    }

    zCompState* oldCurStatePrev;
    if (currentState) {
        oldCurStatePrev = currentState->prevState;
        currentState->prevState = NULL;
    } else {
        oldCurStatePrev = NULL;
    }

    currentState = toState;

    currentState->prevState = oldCurStatePrev;

    currentState->Enter(owner);

    RunStateTests(currentState, 0.0f);
}

void zCompStateMachine::HandlePop(zCompState* fromState)
{
    if (fromState != currentState) {
#if DEBUG || RELEASE
        char debugText[256] = "Wrong Pop event sent to the state machine.Ignoring!\n";
        AppendDebugString(debugText, sizeof(debugText));
        xFAIL_MSG_L(RT_FIRST_PLAYABLE ? 840 : 782, debugText);
#endif
        return;
    }

    if (!currentState) {
        xFAIL_MSG_L(RT_FIRST_PLAYABLE ? 848 : 790, "We are trying to pop a null state. There is no current state right now.Ignoring!");
        return;
    }

    currentState->Exit(owner);

    zCompState* prevState = currentState->prevState;
#if (DEBUG || RELEASE) && !RT_FIRST_PLAYABLE
    xASSERT_FMT_L(801, prevState, "Warning: We have no current state anymore!");
#endif

    currentState->prevState = NULL;

    currentState = prevState;

    if (currentState) {
        currentState->Resume(owner);
    }

#if !RT_FIRST_PLAYABLE
    if (currentState)
        RunStateTests(currentState, 0.0f);
#endif
}

void zCompStateMachine::HandlePush(zCompState* fromState, zCompState* toState)
{
    if (fromState != currentState) {
#if DEBUG || RELEASE
        char debugText[256] = "Wrong Push event sent to the state machine.Ignoring!\n";
        AppendDebugString(debugText, sizeof(debugText));
        xFAIL_MSG_L(RT_FIRST_PLAYABLE ? 878 : 827, debugText);
#endif
        return;
    }

    if (!toState) {
        xFAIL_MSG_L(RT_FIRST_PLAYABLE ? 886 : 835, "There is no state to push.Ignoring!");
        return;
    }

    if (toState->prevState) {
#if DEBUG || RELEASE
        char debugText[256] = "Trying to push a state, but state is already in the stack!Ignoring!\n";
        AppendDebugString(debugText, sizeof(debugText));
        xFAIL_MSG_L(RT_FIRST_PLAYABLE ? 896 : 845, debugText);
#endif
        return;
    }

    if (currentState) {
        currentState->Pause(owner);
    }

    currentState = toState;

    currentState->prevState = fromState;

    currentState->Enter(owner);

    RunStateTests(currentState, 0.0f);
}

bool zCompStateMachine::AppendDebugString(char* string, S32 stringSize)
{
    xASSERT_L(RT_FIRST_PLAYABLE ? 923 : 872, string);
    xASSERT_L(RT_FIRST_PLAYABLE ? 924 : 873, stringSize>0);

    char buffer1[128], buffer2[32];

    zNPCBase* npcBase = owner;
    sprintf(buffer1, "NPC:%s\n", xSceneID2Name((xScene*)xglobals->sceneCur, npcBase->id));

    if ((S32)(strlen(string) + strlen(buffer1)) >= stringSize) {
        return false;
    }
    strcat(string, buffer1);

    sprintf(buffer1, "Stack:");
    zCompState* state = currentState;
    while (state) {
        sprintf(buffer2, "%d<", state->GetStateEnum());
        strcat(buffer1, buffer2);
        state = state->prevState;
    }
    strcat(buffer1, "\n");

    if ((S32)(strlen(string) + strlen(buffer1)) >= stringSize) {
        return false;
    }
    strcat(string, buffer1);

#if DEBUG || RELEASE
    if (!debugEventsFifo.AppendDebugString(string, stringSize, true)) {
        return false;
    }
#endif

    if (!eventsBuffer.AppendDebugString(string, stringSize, false)) {
        return false;
    }

    return true;
}

zCompState::zCompState()
{
    prevState = NULL;
    tests = NULL;
}
