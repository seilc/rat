#include "xCommon.h"
#include "zPlayerActionRopeClimb.h"

#include "xDraw.h"
#include "zContextObjectClimbableRope.h"

namespace
{
    xTWEAKABLE F32 DEAD_ZONE = 0.8f;
} // namespace

#if DEBUG || RELEASE
void zPlayerActionRopeClimb::AddTweaks()
{
    const char* prefix = "Player|Context Objects|Climbable Rope|";
    zContextObjectClimbableRope::AddStaticTweaks();

    xAUTOTWEAK_VAR(prefix, DEAD_ZONE, 0.0f, 1000.0f, NULL, NULL, 0, true);
}
#endif

void zPlayerActionRopeClimb::AddStates(xAnimTable* table)
{
    NewState(table, "RopeClimbReach01", AnimState_EndLoop, PLAYERANIM_ROPECLIMB_MOUNT);
    NewState(table, "RopeClimbGrab01", AnimState_EndTransition, PLAYERANIM_ROPECLIMB_MOUNT);
    NewState(table, "RopeClimbUpIdle01", AnimState_EndLoop, PLAYERANIM_ROPECLIMB_UP);
    NewState(table, "RopeClimbUpMove01", AnimState_EndLoop, PLAYERANIM_ROPECLIMB_MOVE | PLAYERANIM_ROPECLIMB_UP);
    NewState(table, "RopeClimbDownIdle01", AnimState_EndLoop, PLAYERANIM_ROPECLIMB_DOWN);
    NewState(table, "RopeClimbDownMove01", AnimState_EndLoop, PLAYERANIM_ROPECLIMB_MOVE | PLAYERANIM_ROPECLIMB_DOWN);
    NewState(table, "RopeClimbFlipUp01", AnimState_EndTransition, 0);
    NewState(table, "RopeClimbFlipDown01", AnimState_EndTransition, 0);
    NewState(table, "RopeClimbDismountUp01", AnimState_EndTransition, 0);
    NewState(table, "RopeClimbDismountDown01", AnimState_EndTransition, 0);
}

U32 zPlayerActionRopeClimb::StickUpCheck(xAnimTransition*, xAnimSingle*)
{
    return player->GetPlayerInput().stick1.y > DEAD_ZONE;
}

U32 zPlayerActionRopeClimb::StickDownCheck(xAnimTransition*, xAnimSingle*)
{
    return player->GetPlayerInput().stick1.y < -DEAD_ZONE;
}

U32 zPlayerActionRopeClimb::StickNeutralCheck(xAnimTransition*, xAnimSingle*)
{
    return xabs(player->GetPlayerInput().stick1.y) <= DEAD_ZONE;
}

U32 zPlayerActionRopeClimb::StartCheck(xAnimTransition*, xAnimSingle*)
{
    return GetCommonPlayer()->contextManager.CheckObjectType(ezContextObjectType_ClimbableRope);
}

U32 zPlayerActionRopeClimb::DismountCheck(xAnimTransition*, xAnimSingle*)
{
    return dismount;
}

U32 zPlayerActionRopeClimb::MountedCB(xAnimTransition*, xAnimSingle*)
{
    player->Set_gravityDisabled();
    player->frame->vel.assign(0.0f);
    return 0;
}

void zPlayerActionRopeClimb::AddActionTransitions(xAnimTable* table)
{
    AddActionTransition(table, "RopeClimbDismount*", "Fall01", NULL, 1000, 0.15f, AnimTransition_Default, 0);
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_RopeJump, table, "RopeClimbUp* RopeClimbDown*");
}

void zPlayerActionRopeClimb::AddInternalTransitions(xAnimTable* table)
{
    xAnimTableNewTransition(table, "RopeClimbReach01", "RopeClimbGrab01", anMountedCheck, anMountedCB, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "RopeClimbGrab01", "RopeClimbUpIdle01", NULL, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.15f);

    xAnimTableNewTransition(table, "RopeClimbUpIdle01", "RopeClimbUpMove01", anStickUpCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "RopeClimbUpMove01", "RopeClimbUpIdle01", anStickNeutralCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "RopeClimbFlipUp01", "RopeClimbUpMove01", anStickUpCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "RopeClimbFlipUp01", "RopeClimbUpIdle01", NULL, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "RopeClimbUp*", "RopeClimbFlipDown01", anStickDownCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "RopeClimbUpMove01", "RopeClimbDismountUp01", anDismountCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);

    xAnimTableNewTransition(table, "RopeClimbDownIdle01", "RopeClimbDownMove01", anStickDownCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "RopeClimbDownMove01", "RopeClimbDownIdle01", anStickNeutralCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "RopeClimbFlipDown01", "RopeClimbDownMove01", anStickDownCheck, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "RopeClimbFlipDown01", "RopeClimbDownIdle01", NULL, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "RopeClimbDown*", "RopeClimbFlipUp01", anStickUpCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "RopeClimbDownMove01", "RopeClimbDismountDown01", anDismountCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
}

void zPlayerActionRopeClimb::AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags)
{
    AddActionTransition(table, fromStates, "RopeClimbReach01", anStartCheck, priority, blend, flags, userFlags);
}

void zPlayerActionRopeClimb::Begin()
{
    dismount = false;
}

void zPlayerActionRopeClimb::Move(xScene* s, F32 dt, xEntFrame* frame)
{
    U32 animFlags = xEntGetAnimFlags(player);
    GetCommonPlayer()->HandleMovement(s, dt, frame);
    zContextObjectClimbableRope* rope = (zContextObjectClimbableRope*)GetContextObjectManager().GetCurrentObject();

    const xVec3& pos = player->frame->mat.pos;
    xVec3& dpos = player->frame->dpos;
    xDrawSetColor(g_BLUE);
    xDrawSphere(&pos, 0.5f);

    if (!(animFlags & PLAYERANIM_ROPECLIMB_MOUNT)) {
        if ((animFlags & (PLAYERANIM_ROPECLIMB_MOVE | PLAYERANIM_ROPECLIMB_UP)) == (PLAYERANIM_ROPECLIMB_MOVE | PLAYERANIM_ROPECLIMB_UP)) {
            dismount = rope->Ascend(dt);
        }
        else if ((animFlags & (PLAYERANIM_ROPECLIMB_MOVE | PLAYERANIM_ROPECLIMB_DOWN)) == (PLAYERANIM_ROPECLIMB_MOVE | PLAYERANIM_ROPECLIMB_DOWN)) {
            dismount = rope->Descend(dt);
        } else {
            rope->SwingInput(player->GetPlayerInput().stick1.x);
        }

        rope->UpdateClimberFrame();
    }

    rope->ClearCollisionFlags();
    GetCommonPlayer()->DoCollision(dt);
    rope->RestoreCollisionFlags();
}

void zPlayerActionRopeClimb::End()
{
    GetContextObjectManager().Dismount(GetCommonPlayer());
}

void zPlayerActionRopeJump::AddStates(xAnimTable* table)
{
    NewState(table, "RopeJumpUp01", AnimState_EndLoop, PLAYERANIM_MOVE_AIR);
    NewState(table, "RopeJumpDown01", AnimState_EndLoop, PLAYERANIM_MOVE_AIR);
}

void zPlayerActionRopeJump::AddActionTransitions(xAnimTable* table)
{
    zCommonPlayerActionsAirTransitions(manager, table, GetTransitionString());
}

void zPlayerActionRopeJump::AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags)
{
    AddActionTransition(table, fromStates, "RopeJumpUp01", anStartUpCheck, priority, blend, flags, userFlags);
    AddActionTransition(table, fromStates, "RopeJumpDown01", anStartDownCheck, priority, blend, flags, userFlags);
}

U32 zPlayerActionRopeJump::StartUpCheck(xAnimTransition*, xAnimSingle* anim)
{
    return player->GetPlayerInput().pressed.jump && (anim->State->UserFlags & PLAYERANIM_ROPECLIMB_UP);
}

U32 zPlayerActionRopeJump::StartDownCheck(xAnimTransition*, xAnimSingle* anim)
{
    return player->GetPlayerInput().pressed.jump && (anim->State->UserFlags & PLAYERANIM_ROPECLIMB_DOWN);
}
