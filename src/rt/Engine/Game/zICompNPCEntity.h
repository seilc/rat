#ifndef ZICOMPNPCENTITY_H
#define ZICOMPNPCENTITY_H

#include "zIComponent.h"
#include "zNPCTypes.h"
#include "xEnt.h"
#include "xEntDrive.h"
#include "zNPCHelper.h"

class zNPCBase;

class zICompNPCEntityParams : public zCompParameters
{
public:
    zICompNPCEntityParams() { SetDefaults(); }

    F32 shadowRadiusPar;
    F32 shadowRadiusRatio;
    F32 modelScale;
    F32 boundScale;
    S32 boundBone;
    F32 boundRadius;
    F32 shadowStrength;
    xVec3 boundOffset;
    bool hasCollision : 1;
    bool noAttackDuringCinematic : 1;
    bool castShadow : 1;
    bool complexShadow : 1;
    bool useBoundingBox : 1;
    bool useShadowRadiusRatio : 1;

    virtual void SetDefaults()
    {
        shadowRadiusPar = 1.0f;
        shadowRadiusRatio = 1.25f;
        modelScale = 1.0f;
        boundScale = 1.0f;
        boundBone = -1;
        boundRadius = 0.0f;
        shadowStrength = 0.3f;

        boundOffset = xVec3::m_Null;

        hasCollision = true;
        noAttackDuringCinematic = true;
        castShadow = true;
        complexShadow = false;
        useBoundingBox = false;
        useShadowRadiusRatio = true;
    }
};

class zICompNPCEntity : public zIComponent<zNPCBase>, public xEnt
{
    xEntDrive* npcDrive;
    F32 shadowRadius;
    eNPCType type;
    const zICompNPCEntityParams* parameters;
    xSpringyAngle turnSpring;
    xVec3 acc;
    xVec3 oldAcc;
    U8 old_chkby;
    bool accUpdated;

public:
    static void BupdateWrapper(xEnt* ent, xVec3*);
    static void NPCBeforeAnimMatrices(xAnimPlay* play, xQuat* quat, xVec3* tran, S32 boneCount);
    static void EventWrapper(xBase* from, xBase* to, U32 to_event, const F32* to_param, xBase* to_param_widget, U32 to_param_widget_id);
    static void MoveWrapper(xEnt*, xScene*, F32, xEntFrame*); // UNUSED

    virtual void Attached();
    virtual void Detached();
    virtual S32 Initialize();
#if RT_FIRST_PLAYABLE
    virtual void Reset();
    void InitializeShadowFlag();
#else
    void Reset(zNPCBase* ownerNPC);
#endif
    void BeforeAnimMatrices(xAnimPlay*, xQuat*, xVec3*, S32);
    void InitializeBounds(xVec3& modelScale);
    void UpdateBounds();
    xVec3 GetBoneWorldPosition(S32 bone);
    xVec3 GetBoneWorldDirection(S32 bone, const xVec3& aim_direction); // UNUSED
    xVec3 GetBoneWorldPositionOffset(S32 bone, const xVec3& bone_local_offset); // UNUSED
    void Render();
    void SetDefaultLightKit(zNPCBase* ownerNPC);
    void SetAnimState(U32 new_stateID, F32 blend, xModelInstance* model);
    void SetAnimState(const char* new_state, F32 blend = 0.3f, xModelInstance* model = NULL);
    void SetAnimState(const char* new_state, F32 blend, F32 dest_time, xModelInstance* model);
    void SetAnimState(U32 new_stateID, F32 blend, F32 dest_time, xModelInstance* model);
    void SetAnimSpeed(F32 speed);
    F32 GetAnimTime();
    F32 GetAnimDuration();
    bool IsAnimationStopped(U32 AnimationID);
    bool IsAnimationTranstitionFinished(U32 AnimationID);
    virtual bool SystemEvent(xBase*, xBase*, U32 to_event, const F32*, xBase*, U32);
    void ApplyAnimPhysics();
    virtual void PreUpdate(xScene* xscn, F32 dt);
    virtual void Update(xScene*, F32 dt);
    virtual void PostUpdate(xScene* xscn, F32 dt);
    void ApplyAcc(xVec3& dAcc);
    void UpdateVelocity(F32 speedLimit, F32 dt);
    void ApplyVelConstraints(xVec3& dVel);
    void UpdatePosition(F32 dt);
#if RT_FIRST_PLAYABLE
    void ApplyPosConstraints(xVec3& dPos, F32 velCorrectionRatio);
#else
    void ApplyPosConstraints(xVec3& dPos);
#endif
    bool TurnToVelocityXZ(F32 dt, F32 turnSpringK);
    bool TurnToFaceXZ(const xVec3* target, F32 dt, F32 turnSpringK);
    void KillVelocity();
    void SetFrameFromHeading(xVec3& heading);
    void SetFrameFromYaw(F32 yaw);
    bool IsCollidingPlayer(); // UNUSED

    eNPCType GetNPCType() { return type; }
    xVec3* GetPosition() { return &frame->mat.pos; }
    xVec3* GetOldPosition() { return &frame->oldmat.pos; }
    xVec3* GetVelocity() { return &frame->vel; }
    xVec3* GetOldVelocity() { return &frame->oldvel; }
    xVec3* GetHeading() { return &frame->mat.at; }
    F32 GetYaw() { return xatan2(frame->mat.at.x, frame->mat.at.z); }
    xEntFrame* GetFrame() { return frame; }
    xMat4x3* GetFrameMat() { return &frame->mat; }
    xModelInstance* GetModel() { return model; }
    F32 GetModelScale() { return Params()->modelScale; }
    F32 GetDistance2(const xVec3* v) { return v->Distance2(frame->mat.pos); }
    F32 GetShadowStrength() { return parameters->shadowStrength; }
#if (DEBUG || RELEASE) && !RT_FIRST_PLAYABLE
    static void AddStaticTweaks() {}
#endif
    virtual void AllAttached() {}
    virtual void SetParameters(const zCompParameters* parameters) { this->parameters = (const zICompNPCEntityParams*)parameters; }
    U32 GetShadowBoneIndex() { return 0; }
    void RotateNPCLocalToWorld(xVec3& oWorld, const xVec3& iLocal);

private:
    const zICompNPCEntityParams* Params() { return parameters; }
};

inline void zICompNPCEntity::RotateNPCLocalToWorld(xVec3& oWorld, const xVec3& iLocal)
{
    zNPCHelper::RotateLocalToWorld(oWorld, iLocal, frame->mat.at);
}

void zICompNPCEntity_ScaleModel(xModelInstance* modelInst, xVec3& scale);

#endif
