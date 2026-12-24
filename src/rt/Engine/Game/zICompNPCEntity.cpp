#include "xCommon.h"
#include "zICompNPCEntity.h"

#include "zGlobals.h"
#include "zGrid.h"
#include "zNPCBase.h"
#include "zPlayer.h"
#include "zScene.h"
#include "xDraw.h"

#include "decomp.h"

static zICompNPCEntityParams gDefaultNPCEntityParams;
static xTWEAKABLE bool DRAW_ANIM_PHYSICS = false;

void zICompNPCEntity::BupdateWrapper(xEnt* ent, xVec3*)
{
    zICompNPCEntity* npcEntity = (zICompNPCEntity*)ent;
    npcEntity->UpdateBounds();
}

void zICompNPCEntity::NPCBeforeAnimMatrices(xAnimPlay* play, xQuat* quat, xVec3* tran, S32 boneCount)
{
    zICompNPCEntity* npcEntity = (zICompNPCEntity*)(xEnt*)play->Object;
    npcEntity->BeforeAnimMatrices(play, quat, tran, boneCount);
}

void zICompNPCEntity::EventWrapper(xBase* from, xBase* to, U32 to_event, const F32* to_param, xBase* to_param_widget, U32 to_param_widget_id)
{
    zICompNPCEntity* npcEntity = (zICompNPCEntity*)(xEnt*)to;
    zNPCBase* npc = npcEntity->owner;

    zNPCBase::EventWrapper(from, npc, to_event, to_param, to_param_widget, to_param_widget_id);
}

void zICompNPCEntity_ScaleModel(xModelInstance* modelInst, xVec3& scale)
{
    if (scale != xVec3::m_Ones) {
        do {
            modelInst->Scale = scale;
            modelInst = modelInst->Next;
        } while (modelInst);
    }
}

void zICompNPCEntity::Attached()
{
    if (!parameters)
        parameters = &gDefaultNPCEntityParams;

    zNPCBase* ownerNPC = owner;

    const zNPCAssetRATS* npcAsset = ownerNPC->GetNPCAsset();

    type = ownerNPC->GetNPCType();

    xEntFrame* savedFrame = frame;
    xShadowSimpleCache* savedSimpShadow = simpShadow;
    xEntShadow* savedEntShadow = entShadow;

    xEntInit(this, (xEntAsset*)&npcAsset->ent_asset);
    bupdate = BupdateWrapper;
    eventFunc = EventWrapper;

    frame = savedFrame;
    simpShadow = savedSimpShadow;
    entShadow = savedEntShadow;

#if RT_FIRST_PLAYABLE
    memset(frame, 0, sizeof(xEntFrame));
    memset(npcDrive, 0, sizeof(xEntDrive));
    memset(simpShadow, 0, sizeof(xShadowSimpleCache));
    memset(entShadow, 0, sizeof(xEntShadow));
#endif

    baseType = eBaseTypeNPCEntity;

    collType = k_XENT_COLLTYPE_NPC;
    collLev = k_XENT_COLLLEV_BOUND;
    bound.type = k_XBOUNDTYPE_SPHERE;
    moreFlags |= k_MORE_FLAGS_HITTABLE;
    collis = NULL;
    baseFlags |= k_XBASE_IS_NPC;

    zEntParseModelInfo(this, npcAsset->ent_asset.modelInfoID);

    xEntInitForType(this);

    chkby |= k_XENT_COLLTYPE_DYN | k_XENT_COLLTYPE_NPC;
    penby = k_XENT_COLLTYPE_PC;

    if (!Params()->hasCollision)
        chkby &= (U8)~k_XENT_COLLTYPE_PC;

    old_chkby = chkby;

    if (linkCount)
        link = (xLinkAsset*)(npcAsset + 1);
    else
        link = NULL;

    if (Params()->castShadow) {
        if (Params()->complexShadow) {
            xVec3Copy(&entShadow->pos, &asset->pos);
            xVec3Init(&entShadow->vec, 0.0f, 1.0f, 0.0f);
            entShadow->shadowModel = NULL;
        }
    }

    xEntSetup(this);

    pflags &= (U8)~k_XENT_HAS_GRAVITY;

    if (Params()->castShadow) {
        xShadowSimple_CacheInit(simpShadow, this);
        if (!Params()->complexShadow) {
            xSphere s;
            xBoundGetSphere(s, bound);

            if (Params()->useShadowRadiusRatio)
                shadowRadius = s.r * Params()->shadowRadiusRatio;
            else
                shadowRadius = Params()->shadowRadiusPar;
            simpShadow->alpha = 0x50;
        }
    }

    if (model && model->Anim)
        model->Anim->BeforeAnimMatrices = NPCBeforeAnimMatrices;

    xGridAdd(&npcs_grid, this);
    xEntShow(this);
    xEntEnable(this);

    SetDefaultLightKit(owner);
#if RT_FIRST_PLAYABLE
    Reset();
#else
    Reset(owner);
#endif
}

void zICompNPCEntity::Detached()
{
#if RT_FIRST_PLAYABLE
    xModelInstanceFree_L(model, true, 228);
#endif
    chkby = k_XENT_COLLTYPE_NONE;
    penby = k_XENT_COLLTYPE_NONE;
    xGridRemove(&gridb);
    xEntHide(this);
    xEntDisable(this);
}

S32 zICompNPCEntity::Initialize()
{
    S32 extraMemUsed = 0;

    frame = new (eMemStaticType_0, eMemMgrTag_Components) xEntFrame;
    xASSERT_FMT_L(RT_FIRST_PLAYABLE ? 244 : 232, frame, "Not enough memory for frame. This will crash later.");
    memset(frame, 0, sizeof(xEntFrame));
    extraMemUsed += sizeof(xEntFrame);

    npcDrive = new (eMemStaticType_0, eMemMgrTag_Components) xEntDrive;
    xASSERT_FMT_L(RT_FIRST_PLAYABLE ? 250 : 238, npcDrive, "Not enough memory for npcDrive. This will crash later.");
    memset(npcDrive, 0, sizeof(xEntDrive));
    extraMemUsed += sizeof(xEntDrive);

    simpShadow = new (eMemStaticType_0, eMemMgrTag_Components) xShadowSimpleCache;
    xASSERT_FMT_L(RT_FIRST_PLAYABLE ? 256 : 244, simpShadow, "Not enough memory for simple shadow. This will crash later.");
    memset(simpShadow, 0, sizeof(xShadowSimpleCache));
    extraMemUsed += sizeof(xShadowSimpleCache);

    entShadow = new (eMemStaticType_0, eMemMgrTag_Components) xEntShadow;
    xASSERT_FMT_L(RT_FIRST_PLAYABLE ? 262 : 250, entShadow, "Not enough memory for simple shadow. This will crash later.");
    memset(entShadow, 0, sizeof(xEntShadow));
    extraMemUsed += sizeof(xEntShadow);

    return extraMemUsed;
}

#if RT_FIRST_PLAYABLE
void zICompNPCEntity::Reset()
{
    zNPCBase* ownerNPC = owner;

#else
void zICompNPCEntity::Reset(zNPCBase* ownerNPC)
{
#endif
    xEntReset(this, *ownerNPC->GetLastPos(), *ownerNPC->GetLastOrientation());

    xVec3 scaleFromFrame;
    xMat3x3GetScale(&frame->mat, &scaleFromFrame);

    scaleFromFrame *= Params()->modelScale;
    zICompNPCEntity_ScaleModel(model, scaleFromFrame);

    xMat3x3Normalize(&frame->mat, &frame->mat);
    xMat3x3Normalize((xMat3x3*)model->Mat, (xMat3x3*)model->Mat);

    frame->drot.axis = xVec3::m_UnitAxisY;
    frame->rot.axis = xVec3::m_UnitAxisY;

    F32 yaw = GetYaw();
    frame->rot.angle = yaw;

    turnSpring.SnapTo(yaw);
    acc = xVec3::m_Null;
    oldAcc = xVec3::m_Null;

    InitializeBounds(scaleFromFrame);

    chkby = old_chkby;
    penby = k_XENT_COLLTYPE_PC;
    if (Params()->castShadow) {
        if (!Params()->complexShadow) {
            simpShadow->alpha = 0x50;

            xSphere s;
            xBoundGetSphere(s, bound);

            if (Params()->useShadowRadiusRatio)
                shadowRadius = s.r * Params()->shadowRadiusRatio;
            else
                shadowRadius = Params()->shadowRadiusPar;
        }
    }

    xEntDriveInit(npcDrive, this);
    npcDrive->flags = k_XENTDRIVE_TURN_WITH_DRIVER;

    xModelInstance* m = model;
    while (m) {
        m->Alpha = 1.0f;
        m = m->Next;
    }
#if RT_FIRST_PLAYABLE
    InitializeShadowFlag();
#endif
}

#if RT_FIRST_PLAYABLE
void zICompNPCEntity::InitializeShadowFlag()
{
    flags |= k_XENT_NO_SHADOW;

    if (Params()->castShadow) {
        if (Params()->complexShadow)
            flags &= (U8)~k_XENT_NO_SHADOW;
    }
}
#endif

void zICompNPCEntity::BeforeAnimMatrices(xAnimPlay*, xQuat*, xVec3*, S32)
{
}

void zICompNPCEntity::InitializeBounds(xVec3& modelScale)
{
    modelScale *= Params()->boundScale;

    if (Params()->useBoundingBox) {
        bound.type = k_XBOUNDTYPE_OBB;

        xBoxForModel(bound.box.box, model, true);

        bound.box.box.upper.x -= model->Mat->pos.x;
        bound.box.box.upper.y -= model->Mat->pos.y;
        bound.box.box.upper.z -= model->Mat->pos.z;
        bound.box.box.lower.x -= model->Mat->pos.x;
        bound.box.box.lower.y -= model->Mat->pos.y;
        bound.box.box.lower.z -= model->Mat->pos.z;

        bound.mat = (xMat4x3*)model->Mat;

        F32 width = bound.box.box.upper.x - bound.box.box.lower.x;
        F32 height = bound.box.box.upper.y - bound.box.box.lower.y;
        F32 length = bound.box.box.upper.z - bound.box.box.lower.z;
        bound.box.box.lower.x += 0.5f * (width - width * modelScale.x);
        bound.box.box.lower.y += 0.5f * (height - height * modelScale.y);
        bound.box.box.lower.z += 0.5f * (length - length * modelScale.z);
        bound.box.box.upper.x -= 0.5f * (width - width * modelScale.x);
        bound.box.box.upper.y -= 0.5f * (height - height * modelScale.y);
        bound.box.box.upper.z -= 0.5f * (length - length * modelScale.z);
        bound.box.box.lower += Params()->boundOffset;
        bound.box.box.upper += Params()->boundOffset;

        bound.box.center.m_RwV3d = model->Mat->pos;
        bound.box.center.y += 0.5f * (bound.box.box.upper.y - bound.box.box.lower.y);
    }
    else if (Params()->boundRadius != 0.0f) {
        bound.type = k_XBOUNDTYPE_SPHERE;
        bound.sph.r = Params()->boundRadius;
        bound.sph.center = *(xVec3*)&model->Mat->pos;
        bound.sph.center.AddScale(*(xVec3*)&model->Mat->up, bound.sph.r);

        xVec3 boundOffset = Params()->boundOffset;
        bound.sph.center.AddScale(*(xVec3*)&model->Mat->up, boundOffset.y);
        bound.sph.center.AddScale(*(xVec3*)&model->Mat->right, boundOffset.x);
        bound.sph.center.AddScale(*(xVec3*)&model->Mat->at, boundOffset.z);
    } else {
        F32 sphereScale = MAX(modelScale.x, MAX(modelScale.y, modelScale.z));

        bound.type = k_XBOUNDTYPE_SPHERE;

        bound.sph.r = model->Data->boundingSphere.radius * sphereScale;
        bound.sph.center = *(xVec3*)&model->Mat->pos;
        bound.sph.center.AddScale(*(xVec3*)&model->Mat->up, bound.sph.r);

        xVec3 boundOffset = Params()->boundOffset;
        bound.sph.center.AddScale(*(xVec3*)&model->Mat->up, boundOffset.y);
        bound.sph.center.AddScale(*(xVec3*)&model->Mat->right, boundOffset.x);
        bound.sph.center.AddScale(*(xVec3*)&model->Mat->at, boundOffset.z);
    }
}

void zICompNPCEntity::UpdateBounds()
{
    switch (bound.type) {
    case k_XBOUNDTYPE_SPHERE:
    {
        if (Params()->boundBone != -1) {
            bound.sph.center = GetBoneWorldPosition(Params()->boundBone);
        } else {
            bound.sph.center = *(xVec3*)&model->Mat->pos;
            bound.sph.center.AddScale(*(xVec3*)&model->Mat->up, bound.sph.r);
        }

        xVec3 boundOffset = Params()->boundOffset;
        bound.sph.center.AddScale(*(xVec3*)&model->Mat->up, boundOffset.y);
        bound.sph.center.AddScale(*(xVec3*)&model->Mat->right, boundOffset.x);
        bound.sph.center.AddScale(*(xVec3*)&model->Mat->at, boundOffset.z);
        break;
    }
    case k_XBOUNDTYPE_OBB:
        bound.mat = (xMat4x3*)model->Mat;
        bound.box.center = *(xVec3*)&model->Mat->pos;
        bound.box.center.AddScale(*(xVec3*)&model->Mat->up, 0.5f * (bound.box.box.upper.y - bound.box.box.lower.y));
        break;
    default:
        xFAIL_MSG_L(RT_FIRST_PLAYABLE ? 476 : 442, "Unknown bound type");
        break;
    }

    if (bound.type != k_XBOUNDTYPE_NONE)
        xQuickCullForBound(&bound.qcd, &bound);

#if DEBUG
    xQuickCullDebugRegister(&bound.qcd);
#endif

    zGridUpdateEnt(this);
}

xVec3 zICompNPCEntity::GetBoneWorldPosition(S32 bone)
{
    xASSERT_L(RT_FIRST_PLAYABLE ? 504 : 470, bone<model->BoneCount);
    if (bone == -1)
        return *(xVec3*)&model->Mat->pos;

    xVec3 position;
    xMat4x3ToWorld(&position, (xMat4x3*)model->Mat, (xVec3*)&model->Mat[bone + 1].pos);
    return position;
}

void zICompNPCEntity::Render()
{
    xEntRender(this);
}

void zICompNPCEntity::SetDefaultLightKit(zNPCBase* ownerNPC)
{
    const zNPCAssetRATS* npcAsset = ownerNPC->GetNPCAsset();
    xLightKit* lightKit = NULL;

    zEnv* zen = globals.sceneCur->zen;
    xEnvAsset* easset = zen->easset;

    if (easset->objectLightKit)
        lightKit = (xLightKit*)xSTFindAsset(easset->objectLightKit);
    if (!lightKit && easset->bspLightKit)
        lightKit = (xLightKit*)xSTFindAsset(easset->bspLightKit);
    if (npcAsset->lightKitID)
        lightKit = (xLightKit*)xSTFindAsset(npcAsset->lightKitID);
    xASSERT_DESIGN_L(RT_FIRST_PLAYABLE ? 549 : 515, lightKit && model, "Bad initialization... Cannot set the default enemy light kit!");
    xModelSetLightKit(model, lightKit, 0.0f);
}

void zICompNPCEntity::SetAnimState(U32 new_stateID, F32 blend, xModelInstance* model)
{
    if (!model)
        model = this->model;
#if RT_FIRST_PLAYABLE
    if (!model || !model->Anim || !model->Anim->Table)
        return;
#endif
    xAnimTransition* transition = xAnimTempTransitionAlloc();
    if (blend == 0.0f) {
        transition->BlendRecip = 0.0f;
    } else {
        transition->BlendRecip = 1.0f / blend;
    }
    transition->Dest = xAnimTableGetStateID(model->Anim->Table, new_stateID);

    xASSERT_FMT_L(RT_FIRST_PLAYABLE ? 573 : 536, (transition->Dest), "0x%08x - destination state doesn't exists, fix me now !", new_stateID);
    if (transition->Dest)
        xAnimPlayStartTransition(model->Anim, transition);
}

void zICompNPCEntity::SetAnimState(const char* new_state, F32 blend, xModelInstance* model)
{
    SetAnimState(xStrHash(new_state), blend, model);
}

void zICompNPCEntity::SetAnimState(const char* new_state, F32 blend, F32 dest_time, xModelInstance* model)
{
    SetAnimState(xStrHash(new_state), blend, dest_time, model);
}

void zICompNPCEntity::SetAnimState(U32 new_stateID, F32 blend, F32 dest_time, xModelInstance* model)
{
    if (!model)
        model = this->model;
    if (!model || !model->Anim || !model->Anim->Table)
        return;
    xAnimTransition* transition = xAnimTempTransitionAlloc();
    if (blend == 0.0f) {
        transition->BlendRecip = 0.0f;
    } else {
        transition->BlendRecip = 1.0f / blend;
    }
    transition->Dest = xAnimTableGetStateID(model->Anim->Table, new_stateID);
    transition->DestTime = dest_time;

    xASSERT_FMT_L(RT_FIRST_PLAYABLE ? 613 : 576, (transition->Dest), "%d - destination state doesn't exists, fix me now !", new_stateID);
    if (transition->Dest)
        xAnimPlayStartTransition(model->Anim, transition);
}

void zICompNPCEntity::SetAnimSpeed(F32 speed)
{
    if (!model || !model->Anim || !model->Anim->Single)
        return;

    model->Anim->Single->CurrentSpeed = speed;
}

F32 zICompNPCEntity::GetAnimTime()
{
    if (!model || !model->Anim || !model->Anim->Single || !model->Anim->Single->State)
        return 0.0f;
    return model->Anim->Single->Time;
}

F32 zICompNPCEntity::GetAnimDuration()
{
    if (!model || !model->Anim || !model->Anim->Single || !model->Anim->Single->State)
        return 0.0f;
    return model->Anim->Single->State->Data->Duration;
}

bool zICompNPCEntity::IsAnimationStopped(U32 AnimationID)
{
    if (!model || !model->Anim || !model->Anim->Single || !model->Anim->Single->State)
        return false;

    xAnimState* astate = model->Anim->Single->State;

    if (AnimationID) {
        if (AnimationID != astate->ID)
            return false;
    }

    if (astate->Flags & AnimState_EndMask)
        return false;

    return model->Anim->Single->Time >= astate->Data->Duration && model->Anim->Single->CurrentSpeed == 0.0f;
}

bool zICompNPCEntity::IsAnimationTranstitionFinished(U32 AnimationID)
{
    if (!model || !model->Anim || !model->Anim->Single || !model->Anim->Single->State)
        return false;

    xAnimState* astate = model->Anim->Single->State;

    if (AnimationID) {
        if (AnimationID != astate->ID)
            return false;
    }

    return model->Anim->Single->BlendFactor == 0.0f;
}

bool zICompNPCEntity::SystemEvent(xBase*, xBase*, U32 to_event, const F32*, xBase*, U32)
{
    (void)to_event; // FAKEMATCH: unused reference
    return false;
}

void zICompNPCEntity::ApplyAnimPhysics()
{
    if (model->Anim && (model->Anim->Single->SingleFlags & AnimSingle_PhysDisp)) {
        if (model->Anim->Single->State->Data->FileFlags & AnimFile_PhysicsKillVelY)
            frame->vel.y = 0.0f;

        F32 yawDisp = model->Anim->Single->YawDisp;
        if (yawDisp != 0.0f) {
            xMat3x3 rot;
            xMat3x3RotY(&rot, yawDisp);
            xMat3x3Mul(&frame->mat, &rot, &frame->mat);
        }

        xVec3 disp;
        xMat3x3RMulVec(&disp, &frame->mat, &model->Anim->Single->PhysDisp);

        xVec3AddTo(frame->setDpos(), disp);

        xVec3Init(&model->Anim->Single->PhysDisp, 0.0f, 0.0f, 0.0f);
        model->Anim->Single->YawDisp = 0.0f;
        model->Anim->Single->SingleFlags &= ~AnimSingle_PhysDisp;

        if (DRAW_ANIM_PHYSICS) {
            xAnimSingle* single = model->Anim->Single;
            xAnimState* state = single->State;
            F32 time = 0.0f;
            xVec3 initPos, currPos, lastPos;
            F32 yaw;
            xMat3x3 rot;

            if (state->Data->PhysicsData) {
                xAnimPhysicsEval(state->Data->PhysicsData, single->Time, &initPos, &yaw);

                if (yaw != 0.0f) {
                    xMat3x3RotY(&rot, -yaw);
                    xMat3x3Mul(&rot, &rot, &frame->mat);
                } else {
                    xMat3x3Copy(&rot, &frame->mat);
                }

                xMat3x3RMulVec(&initPos, &rot, &initPos);
                xVec3Inv(&initPos, &initPos);
                xVec3AddTo(initPos, frame->mat.pos);
                xVec3AddTo(initPos, frame->getDpos());
                lastPos = initPos;

                xDrawSetColor(g_RED);
                while (time < state->Data->Duration) {
                    time += 0.008f;
                    xAnimPhysicsEval(state->Data->PhysicsData, time, &currPos, &yaw);
                    xMat3x3RMulVec(&currPos, &rot, &currPos);
                    xVec3AddTo(&currPos, &initPos);
                    xDrawLine(&lastPos, &currPos);
                    xVec3Copy(&lastPos, &currPos);
                }

                xVec3* table = state->Data->PhysicsData->tranTable;
                S32 count = state->Data->PhysicsData->tranCount;
                xVec3* finalPos = &table[count - 1];
                xprintf("AnimPhysics -> (%4.2f, %4.2f, %4.2f)\n", finalPos->x, finalPos->y, finalPos->z);
            }
        }
    }
}

void zICompNPCEntity::PreUpdate(xScene* xscn, F32 dt)
{
    if (model && frame) {
        xVec3Copy(&oldAcc, &acc);
        acc = xVec3::m_Null;

        xVec3Copy(&frame->oldvel, &frame->vel);
        frame->oldmat = frame->mat;
        xRotCopy(&frame->oldrot, &frame->rot);

        xMat4x3Copy(&frame->mat, xModelGetFrame(model));

        xVec3Init(frame->setDpos(), 0.0f, 0.0f, 0.0f);
        frame->mode = 0;
    }

    xEntDriveUpdate(npcDrive, xscn, dt);
}

void zICompNPCEntity::Update(xScene*, F32 dt)
{
    if (pflags & k_XENT_HAS_VELOCITY)
        xEntApplyPhysics(this, globals.sceneCur, dt);

    ApplyAnimPhysics();

    if (pflags & k_XENT_IS_MOVING)
        xEntMove(this, globals.sceneCur, dt);
}

void zICompNPCEntity::PostUpdate(xScene* xscn, F32 dt)
{
    if (Params()->castShadow && !Params()->complexShadow && simpShadow->alpha) {
        U32 boneIndex = GetShadowBoneIndex();
        if (boneIndex > model->BoneCount)
            boneIndex = 0;
        if (boneIndex == 0)
            xShadowSimple_Add(simpShadow, this, shadowRadius);
        else {
            xMat4x3 boneMat;
            xModelGetBoneMat(boneMat, *model, boneIndex);
            xShadowSimple_Add(simpShadow, &boneMat, shadowRadius);
        }
    }

    if (model)
        xModelUpdate(model, dt);

    xEntEndUpdate(this, xscn, dt);
}

void zICompNPCEntity::ApplyAcc(xVec3& dAcc)
{
    xVec3Add(acc, dAcc);
}

void zICompNPCEntity::UpdateVelocity(F32 speedLimit, F32 dt)
{
    xVec3* vel = &frame->vel;
    xVec3* oldVel = &frame->oldvel;

    xVec3 dAcc;
    xVec3Add(&dAcc, &acc, &oldAcc);
    xVec3SMulBy(&dAcc, 0.5f * dt);

    xVec3Add(vel, &dAcc, oldVel);

    F32 speed2 = vel->length2();
    if (speed2 > xsqr(speedLimit)) {
        F32 speed = xsqrt(speed2);
        vel->Scale(speedLimit / speed);
    }
}

void zICompNPCEntity::ApplyVelConstraints(xVec3& dVel)
{
    xVec3Add(frame->vel, dVel);
}

void zICompNPCEntity::UpdatePosition(F32 dt)
{
    if (pflags & k_XENT_HAS_VELOCITY)
        xEntApplyPhysics(this, globals.sceneCur, dt);

    ApplyAnimPhysics();

    if (pflags & k_XENT_IS_MOVING)
        xEntMove(this, globals.sceneCur, dt);
}
#if RT_FIRST_PLAYABLE
void zICompNPCEntity::ApplyPosConstraints(xVec3& dPos, F32 velCorrectionRatio)
#else
void zICompNPCEntity::ApplyPosConstraints(xVec3& dPos)
#endif
{
    xVec3Add(frame->mat.pos, dPos);

#if RT_FIRST_PLAYABLE
    frame->vel.Scale(velCorrectionRatio);
#endif
}

bool zICompNPCEntity::TurnToVelocityXZ(F32 dt, F32 turnSpringK)
{
    return TurnToFaceXZ(&frame->vel, dt, turnSpringK);
}

bool zICompNPCEntity::TurnToFaceXZ(const xVec3* target, F32 dt, F32 turnSpringK)
{
    xVec3 targetV = *target;

    targetV.y = 0.0f;
    F32 targetVDistance2 = targetV.length2();
#if RT_FIRST_PLAYABLE
    if (targetVDistance2 < 0.1f)
#else
    if (targetVDistance2 < EPSILON)
#endif
        return true;

    targetV.normalize();

    xVec3* currentHeading = &frame->mat.at;
    if (xVec3Dot(currentHeading, &targetV) > 0.9999f)
        return true;

    turnSpring.SetTension(turnSpringK);
    turnSpring = xatan2(targetV.x, targetV.z);

    if (turnSpringK < 100.0f)
        turnSpring.Update(dt);
    else
        turnSpring.Reset();

    F32 currentYaw = turnSpring;

    SetFrameFromYaw(currentYaw);

    if (xVec3Dot(currentHeading, &targetV) > 0.9999f)
        return true;
    return false;
}

void zICompNPCEntity::KillVelocity()
{
    frame->oldvel = xVec3::m_Null;
    frame->dvel = xVec3::m_Null;
    frame->vel = xVec3::m_Null;
}

void zICompNPCEntity::SetFrameFromHeading(xVec3& heading)
{
    xMat4x3* mat = &frame->mat;

    mat->at = heading;
    mat->up = xVec3::m_UnitAxisY;

    mat->right.x = heading.z;
    mat->right.y = 0.0f;
    mat->right.z = -heading.x;
}

void zICompNPCEntity::SetFrameFromYaw(F32 yaw)
{
    xVec3 heading;
    heading.x = isin(yaw);
    heading.y = 0.0f;
    heading.z = icos(yaw);
    SetFrameFromHeading(heading);
}

#if DEBUG || RELEASE
DECOMP_FORCEACTIVE("(xglobals->players)[i]->numExtraSpheres + 1 < 10", "CURPLAYERS[i]->numExtraSpheres + 1 < 10", "zPlayerContainer.h", "index >= 0 && index < numPlayers")
#endif
