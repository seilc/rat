#ifndef ZMISSION_H
#define ZMISSION_H

#include "xBase.h"
#include "zMissionAsset.h"
#include "zScript.h"

class zCheckpoint;
struct xSerial;

enum ezTaskCompletionStatus
{
    eTCS_Incomplete,
    eTCS_Completed
};

class zTask : public xBase
{
    friend class zMission;

public:
    static void Init(xBase& data, xDynAsset& dynasset, size_t asset_size);
    void Reset();
    void Setup();
    void HandleEvent(xBase*, U32 toEvent, const F32*, xBase*, U32);
    void Fail();
    void Complete();
    void TestForAvailability();
    void OnChangeInConditions();
    void Save(xSerial* s);
    void Load(xSerial* s);
#if DEBUG || RELEASE
    const char* GetTxtTaskStatus();
    const char* GetTxtTaskAvailable();
    const char* GetTxtRequired();
#endif

protected:
    zTaskAsset* asset;
    zCheckpoint* checkpoint;
    zTask* requiredTask[MAX_REQUIRED_TASKS];
    ezTaskAvailability available;
    ezTaskCompletionStatus completionStatus;
};

class zMission : public xBase
{
public:
    static void Init(xBase& data, xDynAsset& dynasset, size_t asset_size);
    void Reset();
    void Setup();
#if DEBUG || RELEASE
    const char* GetTxtMissionStatus();
    void DumpLog();
    static void AddStaticTweaks();
    void AddDebugTweaks();
#endif
    void Unlock();
    void Lock();
    void HandleEvent(xBase*, U32 toEvent, const F32*, xBase*, U32);
    void TestForUnlocking();
    void TestForCompletion();
    void OnChangeInConditions();
    static void OnChangeInMissionConditions();
    void Save(xSerial* s);
    void Load(xSerial* s);

protected:
    zMissionAsset* asset;
    zMission* requiredMission[MAX_REQUIRED_MISSIONS];
    zTask* missionTask[MAX_MISSION_TASKS];
    zScript* scriptReset;
    zScript* scriptCompletion;
    zScript* scriptFail;
    ezMissionStatus missionStatus;
};

#endif
