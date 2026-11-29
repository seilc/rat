#include "xCommon.h"
#include "zCompLogicLeftArm.h"

#include "iModel.h"
#include "xAnim.h"
#include "xDebugTweak.h"
#include "xMath3.h"
#include "xModel.h"
#include "xPad.h"
#include "xString.h"
#include "zICompNPCEntity.h"
#include "zINPC.h"
#include "zMiniME.h"
#include "zScene.h"

#include <stdio.h>
#include <string.h>

struct AttachInfo
{
    const char* model_name;
    const char* anim_name;
    const char* obj_name;
    F32 start;
    F32 stop;
    xVec3 attach_offset;
    S32 bone;
    S32 right_idx;
    S32 up_idx;
    S32 at_idx;
    bool flip_right;
    bool flip_up;
    bool flip_at;
    U32 modelID;
    U32 animID;
    xEnt* obj;
    RwMatrix objmat;
    xVec3 objscale;
};

namespace
{
    xTWEAKABLE F32 anim_speed = 1.5f;
    xTWEAKABLE bool freeze = false;

    AttachInfo Attachments[] = {
        { "LingArm_Cake_L_bind.dff", "LEFTARM_L_UL01", "MG08_TUBE_SIMP", 0.3f, 1.59f, { 0.2f, 0.0f, 0.0f }, 9, 0, 1, 2, true, true, false },
        { "LingArm_Cake_L_bind.dff", "LEFTARM_L_LL01", "MG08_FLOWER_SIMP", 0.3f, 0.75f, { -0.2f, -0.8f, 0.0f }, 10, 0, 2, 1, false, false, false }
    };
} // namespace

enum eLeftArmState
{
    eLeftArmState_Idle,
    eLeftArmState_Stir,
    eLeftArmState_LL,
    eLeftArmState_UL
};

static zCompStateMachineTable gLeftArmStateMachineTable[] = {
    { eLeftArmState_Idle, zCompState_New<zLeftArmIdle> },
    { eLeftArmState_Stir, zCompState_New<zLeftArmStir> },
    { eLeftArmState_LL, zCompState_New<zLeftArmLL> },
    { eLeftArmState_UL, zCompState_New<zLeftArmUL> },
    { -1, NULL }
};

static void AttachEnt(AttachInfo* attach, xMat4x3* rootmat, xMat4x3* bonemat)
{
    xVec3* wtf[3] = { &bonemat->right, &bonemat->up, &bonemat->at };

    F32 sign = attach->flip_right ? -1.0f : 1.0f;
    attach->obj->model->Mat->right.x = sign * wtf[attach->right_idx]->x;
    attach->obj->model->Mat->right.y = sign * wtf[attach->right_idx]->y;
    attach->obj->model->Mat->right.z = sign * wtf[attach->right_idx]->z;
    sign = attach->flip_up ? -1.0f : 1.0f;
    attach->obj->model->Mat->up.x = sign * wtf[attach->up_idx]->x;
    attach->obj->model->Mat->up.y = sign * wtf[attach->up_idx]->y;
    attach->obj->model->Mat->up.z = sign * wtf[attach->up_idx]->z;
    sign = attach->flip_at ? -1.0f : 1.0f;
    attach->obj->model->Mat->at.x = sign * wtf[attach->at_idx]->x;
    attach->obj->model->Mat->at.y = sign * wtf[attach->at_idx]->y;
    attach->obj->model->Mat->at.z = sign * wtf[attach->at_idx]->z;
    *(xVec3*)&attach->obj->model->Mat->pos = bonemat->pos;

    xMat4x3Mul((xMat4x3*)attach->obj->model->Mat, (xMat4x3*)attach->obj->model->Mat, rootmat);

    xVec3AddScaled(*(xVec3*)&attach->obj->model->Mat->pos, bonemat->right, attach->attach_offset.x);
    xVec3AddScaled(*(xVec3*)&attach->obj->model->Mat->pos, bonemat->up, attach->attach_offset.y);
    xVec3AddScaled(*(xVec3*)&attach->obj->model->Mat->pos, bonemat->at, attach->attach_offset.z);

    attach->obj->model->Mat->right.x = attach->objscale.x * attach->obj->model->Mat->right.x;
    attach->obj->model->Mat->right.y = attach->objscale.y * attach->obj->model->Mat->right.y;
    attach->obj->model->Mat->right.z = attach->objscale.z * attach->obj->model->Mat->right.z;
    attach->obj->model->Mat->up.x = attach->objscale.x * attach->obj->model->Mat->up.x;
    attach->obj->model->Mat->up.y = attach->objscale.y * attach->obj->model->Mat->up.y;
    attach->obj->model->Mat->up.z = attach->objscale.z * attach->obj->model->Mat->up.z;
    attach->obj->model->Mat->at.x = attach->objscale.x * attach->obj->model->Mat->at.x;
    attach->obj->model->Mat->at.y = attach->objscale.y * attach->obj->model->Mat->at.y;
    attach->obj->model->Mat->at.z = attach->objscale.z * attach->obj->model->Mat->at.z;
}

static void HandleAttachments(xModelInstance* model, AttachInfo* attach, xQuat* quat, xVec3* trans, S32)
{
    iModelAnimMatrices(model->Data, quat, trans, &model->Mat[1]);

    xMat4x3 rootmat = *(xMat4x3*)&model->Mat[0];
    xMat4x3 bonemat = *(xMat4x3*)&model->Mat[attach->bone];

    AttachInfo* ap = Attachments;
    for (S32 i = 0; i < ARRAY_LENGTH(Attachments); i++, ap++) {
        if (ap == attach) {
            F32 time = model->Anim->Single->Time;
            if (time >= attach->start && time <= attach->stop) {
                if (attach->obj) {
                    xprintf("attach obj %s\n", attach->obj_name);
                    AttachEnt(attach, &rootmat, &bonemat);
                }
            }
            else if (attach->obj) {
                xprintf("detach obj %s\n", attach->obj_name);
                *attach->obj->model->Mat = attach->objmat;
            }
        } else {
            if (ap->obj) {
                xprintf("detach %s\n", ap->obj_name);
                *ap->obj->model->Mat = ap->objmat;
            }
        }
    }
}

static AttachInfo* FindAttachment(char* anim_name)
{
    AttachInfo* ap = Attachments;
    for (S32 i = 0; i < ARRAY_LENGTH(Attachments); i++, ap++) {
        if (xStricmp(ap->anim_name, anim_name) == 0)
            return ap;
    }
    return NULL;
}

zLeftArmIdle::zLeftArmIdle()
{
}

void zLeftArmIdle::Update(zNPCBase* owner, F32)
{
    zICompNPCEntity* compNPCEntity = owner->GetEntityComponent();
    xModelInstance* model = compNPCEntity->GetModel();
    model->Anim->Single->CurrentSpeed = freeze ? 0.0f : anim_speed;
}

void zLeftArmIdle::Enter(zNPCBase* owner)
{
    Resume(owner);
}

void zLeftArmIdle::Resume(zNPCBase* owner)
{
    zICompNPCEntity* compNPCEntity = owner->GetEntityComponent();
    if (compNPCEntity) {
        compNPCEntity->SetAnimState("LEFTARM_L_IDLE01");
    }
}

zLeftArmStir::zLeftArmStir()
{
}

void zLeftArmStir::Update(zNPCBase* owner, F32)
{
    zICompNPCEntity* compNPCEntity = owner->GetEntityComponent();
    xModelInstance* model = compNPCEntity->GetModel();
    model->Anim->Single->CurrentSpeed = freeze ? 0.0f : anim_speed;
}

void zLeftArmStir::Enter(zNPCBase* owner)
{
    Resume(owner);
}

void zLeftArmStir::Resume(zNPCBase* owner)
{
    zICompNPCEntity* compNPCEntity = owner->GetEntityComponent();
    if (compNPCEntity) {
        compNPCEntity->SetAnimState("LEFTARM_L_STIR01");
    }
}

zLeftArmLL::zLeftArmLL()
{
}

void zLeftArmLL::Update(zNPCBase* owner, F32)
{
    zICompNPCEntity* compNPCEntity = owner->GetEntityComponent();
    xModelInstance* model = compNPCEntity->GetModel();
    model->Anim->Single->CurrentSpeed = freeze ? 0.0f : anim_speed;
}

void zLeftArmLL::Enter(zNPCBase* owner)
{
    Resume(owner);
}

void zLeftArmLL::Resume(zNPCBase* owner)
{
    zICompNPCEntity* compNPCEntity = owner->GetEntityComponent();
    if (compNPCEntity) {
        compNPCEntity->SetAnimState("LEFTARM_L_LL01");
    }
}

zLeftArmUL::zLeftArmUL()
{
}

void zLeftArmUL::Update(zNPCBase* owner, F32)
{
    zICompNPCEntity* compNPCEntity = owner->GetEntityComponent();
    xModelInstance* model = compNPCEntity->GetModel();
    model->Anim->Single->CurrentSpeed = freeze ? 0.0f : anim_speed;
}

void zLeftArmUL::Enter(zNPCBase* owner)
{
    Resume(owner);

    attach = FindAttachment("LEFTARM_L_UL01");
}

void zLeftArmUL::Resume(zNPCBase* owner)
{
    zICompNPCEntity* compNPCEntity = owner->GetEntityComponent();
    if (compNPCEntity) {
        compNPCEntity->SetAnimState("LEFTARM_L_UL01");
    }
}

bool zCompLogicLeftArm::IsPlayerStirring(zNPCBase*, zCompState*, zCompState*)
{
    xPad* pad = &mPad[0];

    zMiniME& mgr = zMiniME::GetMgr();
    F32 frequency, duration;
    return mgr.history.IsStirring(frequency, duration);
}

bool zCompLogicLeftArm::IsPlayerDoneStirring(zNPCBase* owner, zCompState* fromState, zCompState* toState)
{
    return !IsPlayerStirring(owner, fromState, toState);
}

bool zCompLogicLeftArm::LLTriggered(zNPCBase*, zCompState*, zCompState*)
{
    xPad* pad = &mPad[0];

    return (pad->pressed & k_XPAD_D) ? true : false;
}

bool zCompLogicLeftArm::ULTriggered(zNPCBase*, zCompState*, zCompState*)
{
    xPad* pad = &mPad[0];

    return ((pad->pressed & k_XPAD_C) && !(pad->pressed & k_XPAD_D)) ? true : false;
}

bool zCompLogicLeftArm::IsAnimationStopped(zNPCBase* owner, zCompState*, zCompState*)
{
    zICompNPCEntity* compNPCEntity = owner->GetEntityComponent();

    xModelInstance* model = compNPCEntity->GetModel();
    xAnimState* astate = model->Anim->Single->State;
    return model->Anim->Single->Time >= astate->Data->Duration;
}

#if DEBUG || RELEASE
void zCompLogicLeftArm::AddStaticTweaks()
{
    char* prefix = "Cooking Minigames|DDR|LeftArm|";
    xAUTOTWEAK(prefix, "anim_speed", &anim_speed, -10.0f, 10.0f, NULL, NULL, 0, true);
    xAUTOTWEAK(prefix, "freeze", &freeze, 0, 1, NULL, NULL, 0, true);
}
#endif

void zCompLogicLeftArm::BeforeAnimMatrices(xAnimPlay* play, xQuat* quat, xVec3* tran, S32 boneCount)
{
    zICompNPCEntity* npcEntity = (zICompNPCEntity*)(xEnt*)play->Object;
    zCompLogicLeftArm* arm = (zCompLogicLeftArm*)zINPC::GetNPCLogic(npcEntity);
    if (arm)
        arm->before_anim_matrices(play, quat, tran, boneCount);
}

void zCompLogicLeftArm::before_anim_matrices(xAnimPlay* play, xQuat* quat, xVec3* tran, S32 boneCount)
{
    zICompNPCEntity* compNPCEntity = (zICompNPCEntity*)(xEnt*)play->Object;
    xModelInstance* model = compNPCEntity->GetModel();

    if (strcmp(model->Anim->Single->State->Name, "LEFTARM_L_LL01") == 0) {
        AttachInfo* attach = FindAttachment("LEFTARM_L_LL01");
        HandleAttachments(model, attach, quat, tran, boneCount);
    } else if (strcmp(model->Anim->Single->State->Name, "LEFTARM_L_UL01") == 0) {
        AttachInfo* attach = FindAttachment("LEFTARM_L_UL01");
        HandleAttachments(model, attach, quat, tran, boneCount);
    }
}

void zCompLogicLeftArm::CreateAnimTable(xAnimTable* table)
{
    xAnimTableNewState(table, "LEFTARM_L_IDLE01", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL, NULL, BeforeAnimMatrices);
    xAnimTableNewState(table, "LEFTARM_L_STIR01", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL, NULL, BeforeAnimMatrices);
    xAnimTableNewState(table, "LEFTARM_L_LL01", AnimState_EndStop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL, NULL, BeforeAnimMatrices);
    xAnimTableNewState(table, "LEFTARM_L_UL01", AnimState_EndStop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL, NULL, BeforeAnimMatrices);

    zICompLogic::CreateAnimTable(table);
}

void zCompLogicLeftArm::SetupStateTranstitionTests()
{
    AddSwitchTest(eLeftArmState_Idle, eLeftArmState_Stir, IsPlayerStirring);
    AddSwitchTest(eLeftArmState_Idle, eLeftArmState_LL, LLTriggered);
    AddSwitchTest(eLeftArmState_Idle, eLeftArmState_UL, ULTriggered);

    AddSwitchTest(eLeftArmState_Stir, eLeftArmState_Idle, IsPlayerDoneStirring);
    AddSwitchTest(eLeftArmState_Stir, eLeftArmState_LL, LLTriggered);
    AddSwitchTest(eLeftArmState_Stir, eLeftArmState_UL, ULTriggered);

    AddSwitchTest(eLeftArmState_LL, eLeftArmState_Idle, IsAnimationStopped);
    AddSwitchTest(eLeftArmState_LL, eLeftArmState_UL, ULTriggered);

    AddSwitchTest(eLeftArmState_UL, eLeftArmState_Idle, IsAnimationStopped);
    AddSwitchTest(eLeftArmState_UL, eLeftArmState_LL, LLTriggered);
}

S32 zCompLogicLeftArm::GetInitialStateEnum()
{
    return eLeftArmState_Idle;
}

zCompStateMachineTable* zCompLogicLeftArm::GetStateTable()
{
    return gLeftArmStateMachineTable;
}

void zCompLogicLeftArm::Attached()
{
    zCompStateMachine::Attached();
}

void zCompLogicLeftArm::AllAttached()
{
    zICompNPCEntity* compNPCEntity = owner->GetEntityComponent();
    xModelInstance* model = compNPCEntity->GetModel();

    for (S32 i = 0; i < ARRAY_LENGTH(Attachments); i++) {
        AttachInfo* entry = &Attachments[i];

        entry->modelID = xStrHash(entry->model_name);
        entry->animID = xStrHash(entry->anim_name);

        iprintf("Looking for attachment for model %s anim %s...\n", entry->model_name, entry->anim_name);

        if (entry->modelID == model->modelID) {
            U32 objID = xStrHash(entry->obj_name);
            iprintf("Model found, looking for obj %s\n", entry->obj_name);
            entry->obj = (xEnt*)zSceneFindObject(objID);
            if (entry->obj) {
                iprintf("Found attachment object %s\n", entry->obj_name);
                entry->objmat = *entry->obj->model->Mat;
                xMat3x3GetScale((xMat3x3*)&entry->objmat, &entry->objscale);
            }
        }
    }

#if DEBUG || RELEASE
    char* base_prefix = "Cooking Minigames|DDR|LeftArmAttach|";
    AttachInfo* entry = Attachments;
    for (S32 i = 0; i < ARRAY_LENGTH(Attachments); i++, entry++) {
        if (entry->obj) {
            char prefix[64];
            sprintf(prefix, "%s%s|", base_prefix, entry->obj_name);
            xAUTOTWEAK(prefix, "entry->bone", &entry->bone, 0, 25, NULL, NULL, 0, true);
            xAUTOTWEAK(prefix, "entry->start", &entry->start, 0.0f, 5.0f, NULL, NULL, 0, true);
            xAUTOTWEAK(prefix, "entry->stop", &entry->stop, 0.0f, 5.0f, NULL, NULL, 0, true);
            xAUTOTWEAK(prefix, "entry->right_idx", &entry->right_idx, 0, 2, NULL, NULL, 0, true);
            xAUTOTWEAK(prefix, "entry->up_idx", &entry->up_idx, 0, 2, NULL, NULL, 0, true);
            xAUTOTWEAK(prefix, "entry->at_idx", &entry->at_idx, 0, 2, NULL, NULL, 0, true);
            xAUTOTWEAK(prefix, "entry->flip_right", &entry->flip_right, 0, 1, NULL, NULL, 0, true);
            xAUTOTWEAK(prefix, "entry->flip_up", &entry->flip_up, 0, 1, NULL, NULL, 0, true);
            xAUTOTWEAK(prefix, "entry->flip_at", &entry->flip_at, 0, 1, NULL, NULL, 0, true);
            xAUTOTWEAK(prefix, "entry->attach_offset.x", &entry->attach_offset.x, -10.0f, 10.0f, NULL, NULL, 0, true);
            xAUTOTWEAK(prefix, "entry->attach_offset.y", &entry->attach_offset.y, -10.0f, 10.0f, NULL, NULL, 0, true);
            xAUTOTWEAK(prefix, "entry->attach_offset.z", &entry->attach_offset.z, -10.0f, 10.0f, NULL, NULL, 0, true);
        }
    }
#endif
}
