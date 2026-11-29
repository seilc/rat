#ifndef ZNPCBASE_H
#define ZNPCBASE_H

#include "xBase.h"
#include "xMath3.h"
#include "xModelAsset.h"
#include "zNPCTypes.h"
#include "zNPCAsset.h"

class zICompLogic;
class zICompNPCEntity;
class zICompSteering;
class zICompPerception;
class zICompSound;
class zICompCombat;

struct xScene;

class zNPCBase : public xBase
{
protected:
    xVec3 lastPos;
    xVec3 lastOrientation;
    F32 updateCullDistance;
    eNPCType type;
    zNPCAssetRATS* npcAsset;
    U32 npcAssetSize;
    const xModelAssetInfo* modelAsset;
    zNPCBase* children;
    zNPCBase* parent;
    S32 numChildren;
    bool activated : 1;
    bool alive : 1;
    bool inUpdateDistance : 1;
    bool crossingUpdateDistance : 1;
    bool taggedForSpawn : 1;
    bool taggedForKill : 1;
    U32 pad : 26;

public:
    zNPCBase();

#if RT_FIRST_PLAYABLE
    virtual bool SystemEvent(xBase* from, xBase* to, U32 to_event, const F32* to_param, xBase* to_param_widget, U32 to_param_widget_id);
    virtual void UpdateNPCBaseData();
    virtual void Load(eNPCType type, const xModelAssetInfo* modelAsset, zNPCAssetRATS* npcAsset, U32 npcAssetSize);
#endif
    virtual bool Activate() = 0;
#if RT_FIRST_PLAYABLE
    virtual void Deactivate();
#else
    virtual void Deactivate() = 0;
#endif
    virtual void Spawn() {}
    virtual bool Kill() { return true; }
    virtual void Update(xScene* xscn, F32 dt) = 0;
    virtual void Render() = 0;
#if !RT_FIRST_PLAYABLE
    virtual void UpdateNPCBaseData();
    virtual void SceneEnter() {}
    virtual void SceneReset() {}
    virtual void SceneExit() {}
    virtual bool SystemEvent(xBase* from, xBase* to, U32 to_event, const F32* to_param, xBase* to_param_widget, U32 to_param_widget_id);
    virtual void Load(eNPCType type, const xModelAssetInfo* modelAsset, zNPCAssetRATS* npcAsset, U32 npcAssetSize);
#endif
    virtual void Reset();

    eNPCType GetNPCType() { return type; }
    zNPCAssetRATS* GetNPCAsset() { return npcAsset; }
    xVec3* GetLastPos() { return &lastPos; }
    xVec3* GetLastOrientation() { return &lastOrientation; }
    void GetChildren(zNPCBase** children, S32* number) { *children = this->children; *number = numChildren; }
    S32 GetNumberOfChildren() { return numChildren; }
    zNPCBase* GetParent() { return parent; }
    bool isActivated() { return activated; }
    zICompLogic* GetLogicComponent() { return npcLogicComp; }
    zICompNPCEntity* GetEntityComponent() { return npcEntityComp; }
    zICompSteering* GetSteeringComponent() { return npcSteeringComp; }
    zICompPerception* GetPerceptionComponent() { return npcPerceptionComp; }
    zICompSound* GetSoundComponent() { return npcSoundComp; }

    static void EventWrapper(xBase* from, xBase* to, U32 to_event, const F32* to_param, xBase* to_param_widget, U32 to_param_widget_id);

#if RT_FIRST_PLAYABLE
    void BaseTimeStep(xVec3* cullOrigin, xScene* xscn, F32 dt);
#else
    void TimeStep(xVec3* cullOrigin, xScene* xscn, F32 dt);
#endif
    void BaseRender();
#if RT_FIRST_PLAYABLE
    void BaseReset();
#endif
    void BaseUpdate(xScene* xscn, F32 dt);
    bool BaseSpawn();
    bool BaseActivate();
    void BaseDeactivate();
    void SetChildren(zNPCBase* firstChildren, S32 numChildren);
    void SetParent(zNPCBase* parent);

    void AllAttached();
    void PreUpdateAllComponents(xScene* xscn, F32 dt);
    void PostUpdateAllComponents(xScene* xscn, F32 dt);
    void DebugRenderAllComponents();
    bool ForwardEventToComponents(xBase* from, xBase* to, U32 to_event, const F32* to_param, xBase* to_param_widget, U32 to_param_widget_id);
    void DetachAllComponents();
#if RT_FIRST_PLAYABLE
    void ResetAllComponents();
#endif

protected:
    zICompLogic* npcLogicComp;
    zICompNPCEntity* npcEntityComp;
    zICompSteering* npcSteeringComp;
    zICompPerception* npcPerceptionComp;
    zICompSound* npcSoundComp;
    zICompCombat* npcCombatComp;
};

#endif
