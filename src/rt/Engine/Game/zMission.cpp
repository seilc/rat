#include "xCommon.h"
#include "zMission.h"

#include "xDebugTweak.h"
#include "xSpacePartitionTree.h"
#include "xEvent.h"
#include "xserializer.h"
#include "xstransvc.h"
#include "zCheckpoint.h"
#include "zEntTrigger.h"
#include "zEvent.h"
#include "zScene.h"

#include <stdio.h>

#if DEBUG || RELEASE
static bool sDebugOutput = true;
#endif
static bool sConditionMadeChange;

#if DEBUG || RELEASE
#define TASK_LOG(msg)                           \
    if (sDebugOutput)                           \
        printf("TASK LOG: (%s) %s\n", xSTAssetName(id), msg)
#define MISSION_LOG(msg)                        \
    if (sDebugOutput)                           \
        printf("MISSION LOG: (%s) %s\n", xSTAssetName(id), msg)
#define MISSION_WARNING(cond, msg)              \
    if (cond)                                   \
        printf("MISSION WARNING: (%s) %s\n", xSTAssetName(id), msg)
#else
#define TASK_LOG(msg)
#define MISSION_LOG(msg)
#define MISSION_WARNING(cond, msg)
#endif

static void TaskEventWrapper(xBase* from, xBase* to, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32 toParamWidgetID)
{
    ((zTask*)to)->HandleEvent(from, toEvent, toParam, toParamWidget, toParamWidgetID);
}

void zTask::Init(xBase& data, xDynAsset& dynasset, size_t asset_size)
{
    xDynAssetValidate_L(37, dynasset, asset_size, zTaskAsset, "logic:Task");

    xBaseInit(&data, &dynasset);

    zTask* newTask = (zTask*)&data;
    newTask->asset = (zTaskAsset*)&dynasset;
    newTask->eventFunc = TaskEventWrapper;
    newTask->baseFlags |= k_XBASE_IS_PERSISTENT;

    if (newTask->linkCount)
        newTask->link = (xLinkAsset*)(newTask->asset + 1);
    else
        newTask->link = NULL;
}

void zTask::Reset()
{
}

void zTask::Setup()
{
    checkpoint = (zCheckpoint*)zSceneFindObject(asset->checkpointID);

    for (S32 i = 0; i < MAX_REQUIRED_TASKS; i++) {
        requiredTask[i] = (zTask*)zSceneFindObject(asset->requiredTask[i]);
    }

    available = asset->initialAvailability;
    completionStatus = eTCS_Incomplete;

    baseFlags |= k_XBASE_IS_PERSISTENT;
}

void zTask::HandleEvent(xBase*, U32 toEvent, const F32*, xBase*, U32)
{
    switch (toEvent) {
    case eEventReset:
        TASK_LOG("Reset event");
        Reset();
        break;
    case eEventTaskFail:
        TASK_LOG("Fail event");
        Fail();
        break;
    case eEventTaskComplete:
        TASK_LOG("Complete event");
        Complete();
        break;
    }
}

void zTask::Fail()
{
    TASK_LOG("Fail, setting as incomplete");
    completionStatus = eTCS_Incomplete;
    zEntEvent(this, eEventTaskWasFailed);
    zMission::OnChangeInMissionConditions();
}

void zTask::Complete()
{
    TASK_LOG("Complete, setting as complete");
    completionStatus = eTCS_Completed;

    if (checkpoint)
        checkpoint->Activate();
    zEntEvent(this, eEventTaskWasCompleted);
    zMission::OnChangeInMissionConditions();
}

void zTask::TestForAvailability()
{
    if (completionStatus == eTCS_Completed && available == eTS_Unavailable) {
        TASK_LOG("Forcing task to be made available as it is complete");
        available = eTS_Available;
        sConditionMadeChange = true;
        zEntEvent(this, eEventTaskWasMadeAvailable);
    }
}

void zTask::OnChangeInConditions()
{
    TestForAvailability();
}

void zTask::Save(xSerial* s)
{
    xASSERT_L(140, s);

    if (available == eTS_Unavailable)
        s->Write_b1(0);
    else
        s->Write_b1(1);

    if (completionStatus == eTCS_Incomplete)
        s->Write_b1(0);
    else
        s->Write_b1(1);
}

void zTask::Load(xSerial* s)
{
    xASSERT_L(156, s);

    U32 input = 0;
    s->Read_b1(&input);
    if (input == 0)
        available = eTS_Unavailable;
    else
        available = eTS_Available;

    input = 0;
    s->Read_b1(&input);
    if (input == 0)
        completionStatus = eTCS_Incomplete;
    else
        completionStatus = eTCS_Completed;
}

#if DEBUG || RELEASE
const char* zTask::GetTxtTaskStatus()
{
    static char* taskTxt[] = { "Incomplete", "Completed" };
    return taskTxt[completionStatus];
}

const char* zTask::GetTxtTaskAvailable()
{
    static char* taskTxt[] = { "Unavailable", "Available" };
    return taskTxt[available];
}

const char* zTask::GetTxtRequired()
{
    static char* taskTxt[] = { "Required", "Bonus" };
    if (asset->required) {
        return taskTxt[0];
    } else {
        return taskTxt[1];
    }
}
#endif

static void MissionEventWrapper(xBase* from, xBase* to, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32 toParamWidgetID)
{
    ((zMission*)to)->HandleEvent(from, toEvent, toParam, toParamWidget, toParamWidgetID);
}

void zMission::Init(xBase& data, xDynAsset& dynasset, size_t asset_size)
{
    xDynAssetValidate_L(208, dynasset, asset_size, zMissionAsset, "logic:Mission");

    xBaseInit(&data, &dynasset);

    zMission* newMission = (zMission*)&data;
    newMission->asset = (zMissionAsset*)&dynasset;
    newMission->eventFunc = MissionEventWrapper;
    newMission->baseFlags |= k_XBASE_IS_PERSISTENT;

#if DEBUG || RELEASE
    newMission->AddDebugTweaks();
    AddStaticTweaks();
#endif

    if (newMission->linkCount)
        newMission->link = (xLinkAsset*)(newMission->asset + 1);
    else
        newMission->link = NULL;
}

void zMission::Reset()
{
}

void zMission::Setup()
{
    for (S32 i = 0; i < MAX_REQUIRED_MISSIONS; i++) {
        requiredMission[i] = (zMission*)zSceneFindObject(asset->requiredMission[i]);
    }

    for (S32 i = 0; i < MAX_MISSION_TASKS; i++) {
        missionTask[i] = (zTask*)zSceneFindObject(asset->task[i]);
    }

    missionStatus = asset->initialLockStatus;

    baseFlags |= k_XBASE_IS_PERSISTENT;
}

#if DEBUG || RELEASE
const char* zMission::GetTxtMissionStatus()
{
    static char* missionTxt[] = { "Locked", "Unlocked", "Completed" };
    return missionTxt[missionStatus];
}

void zMission::DumpLog()
{
    printf("\n%s: %s\n", xSTAssetName(id), GetTxtMissionStatus());

    bool found = false;
    for (S32 i = 0; i < MAX_REQUIRED_MISSIONS; i++) {
        if (requiredMission[i]) {
            printf("Required Mission: %s (%s)\n", xSTAssetName(requiredMission[i]->id), requiredMission[i]->GetTxtMissionStatus());
            found = true;
        }
    }
    if (!found) {
        printf("No required missions.\n");
    }

    found = false;
    for (S32 i = 0; i < MAX_MISSION_TASKS; i++) {
        if (missionTask[i])
            found = true;
    }

    if (!found)
        printf("No tasks.\n");
    else {
        printf("Tasks:\n");
        for (S32 i = 0; i < MAX_MISSION_TASKS; i++) {
            zTask* t = missionTask[i];
            if (t)
                printf("     %s, %s, %s, %s\n", xSTAssetName(t->id), t->GetTxtTaskStatus(), t->GetTxtTaskAvailable(), t->GetTxtRequired());
        }
    }
}

static xBase* _DumpLogCB(xBase* obj, zScene*, void*)
{
    zMission* mission = (zMission*)obj;
    mission->DumpLog();
    return mission;
}

static void zMissionDumpALog(const tweak_info&)
{
    printf(" MISSION STATUS DUMP\n-=-=-=-=-=-=-=-=-=-=-\n");
    zSceneForAllBase(_DumpLogCB, eBaseTypeMission, NULL);
}

void zMission::AddStaticTweaks()
{
    static bool alreadyAdded = false;
    if (alreadyAdded) {
        return;
    }

    static const tweak_callback cb_dump_a_log = { zMissionDumpALog };
    const char* prefix = "Missions|";
    xAUTOTWEAK_MESSAGE(prefix, "Current Status", "Log!", &cb_dump_a_log, NULL, 0, false);

    alreadyAdded = true;
}

void zMission::AddDebugTweaks()
{
}
#endif

void zMission::Unlock()
{
    MISSION_LOG("zMission::Unlock");
    // BUG: != instead of ==
    MISSION_WARNING(missionStatus != eMS_Unlocked, "Unlocking an already unlocked mission.");
    MISSION_WARNING(missionStatus != eMS_Completed, "Unlocking an already completed mission, ignoring.");

    if (missionStatus != eMS_Completed)
        missionStatus = eMS_Unlocked;
    OnChangeInMissionConditions();
}

void zMission::Lock()
{
    MISSION_LOG("zMission::Lock");
    // BUG: != instead of ==
    MISSION_WARNING(missionStatus != eMS_Locked, "Locking an already locked mission.");

    missionStatus = eMS_Locked;
    OnChangeInMissionConditions();
}

void zMission::HandleEvent(xBase*, U32 toEvent, const F32*, xBase*, U32)
{
    switch (toEvent) {
    case eEventReset:
        MISSION_LOG("Reset event");
        Reset();
        break;
    case eEventMissionUnlock:
        MISSION_LOG("Unlock event");
        Unlock();
        break;
    case eEventMissionLock:
        MISSION_LOG("Lock event");
        Lock();
        break;
    }
}

void zMission::TestForUnlocking()
{
    if (missionStatus != eMS_Locked) {
        return;
    }

    for (S32 i = 0; i < MAX_REQUIRED_MISSIONS; i++) {
        zMission* rq = requiredMission[i];
        if (rq) {
            if (rq->missionStatus != eMS_Completed)
                return;
        }
    }

    MISSION_LOG("Unlocking mission");
    sConditionMadeChange = true;
    missionStatus = eMS_Unlocked;
    zEntEvent(this, eEventMissionWasUnlocked);
}

void zMission::TestForCompletion()
{
    if (missionStatus == eMS_Completed) {
        return;
    }

    if (missionStatus == eMS_Locked) {
        return;
    }

    for (S32 i = 0; i < MAX_MISSION_TASKS; i++) {
        zTask* task = missionTask[i];
        if (task) {
            if (task->asset->required) {
                if (task->available == eTS_Unavailable) {
                    return;
                }

                if (task->completionStatus != eTCS_Completed)
                    return;
            }
        }
    }

    MISSION_LOG("Completing mission");
    sConditionMadeChange = true;
    missionStatus = eMS_Completed;
    zEntEvent(this, eEventMissionWasCompleted);
}

void zMission::OnChangeInConditions()
{
    TestForUnlocking();
    TestForCompletion();
}

static xBase* _MissionIterator(xBase* obj, zScene*, void*)
{
    zMission* mission = (zMission*)obj;
    mission->OnChangeInConditions();
    return mission;
}

static xBase* _TaskIterator(xBase* obj, zScene*, void*)
{
    zTask* task = (zTask*)obj;
    task->OnChangeInConditions();
    return task;
}

void zMission::OnChangeInMissionConditions()
{
    do {
        sConditionMadeChange = false;
        zSceneForAllBase(_TaskIterator, eBaseTypeTask, NULL);
    } while (sConditionMadeChange);

    do {
        sConditionMadeChange = false;
        zSceneForAllBase(_MissionIterator, eBaseTypeMission, NULL);
    } while (sConditionMadeChange);
}

void zMission::Save(xSerial* s)
{
    xASSERT_L(521, s);

    U32 output;
    switch (missionStatus) {
    case eMS_Locked:
        output = 0;
        break;
    case eMS_Unlocked:
        output = 1;
        break;
    case eMS_Completed:
        output = 2;
        break;
    default:
        xASSERT_L(536, !"Unknown missionStatus when saving");
    }

    s->Write_b2(output);
}

void zMission::Load(xSerial* s)
{
    xASSERT_L(546, s);

    U32 input = 0;
    s->Read_b2(&input);

    switch (input) {
    case 0:
        missionStatus = eMS_Locked;
        break;
    case 1:
        missionStatus = eMS_Unlocked;
        break;
    case 2:
        missionStatus = eMS_Completed;
        break;
    default:
        xASSERT_L(563, !"Unknown missionStatus when loading");
        missionStatus = eMS_Unlocked;
    }
}
