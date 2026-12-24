#include "xCommon.h"
#include "zPlayerActionWallClimb.h"

#include "xCollideSweptSphere.h"
#include "xDraw.h"
#include "xSurface.h"
#include "zCam.h"
#include "zScene.h"
#include "zSurface.h"

namespace
{
    xTWEAKABLE F32 CLIMBING_SPEED = 3.5f;
    xTWEAKABLE xVec3 HAND_POS = { 0.5f, 2.0f, 0.5f };
    xTWEAKABLE xVec3 FOOT_POS = { 0.5f, 0.1f, 0.5f };
    xTWEAKABLE F32 WALL_TOLERANCE = 2.5f;
    xTWEAKABLE F32 BLEND_VEL_QUAT = 40.0f;
    xTWEAKABLE F32 BLEND_VEL_POS_MAX = 8.0f;
    xTWEAKABLE F32 LAND_POS = 0.5f;
    xTWEAKABLE F32 SWEPT_SPHERE_DIST = 1.0f;
    xTWEAKABLE F32 SWEPT_SPHERE_TOLER = 0.3f;

    bool IsClimbableSurface(xSurface* surface)
    {
        if (surface == NULL) {
            return false;
        }
        zSurfaceProps* props = (zSurfaceProps*)surface->moprops;
        return props != NULL && (props->asset->phys_flags & k_ZSURFASSETBASE_CLIMBABLE);
    }

    bool RayHitsScene(const xRay3& ray)
    {
        xCollis collisionResults;
        memset(&collisionResults, 0, sizeof(collisionResults));
        collisionResults.dist = HUGE;
        xRayHitsSceneFlags(globals.sceneCur, &ray, &collisionResults, k_XENT_COLLTYPE_PC, k_XENT_COLLTYPE_STAT | k_XENT_COLLTYPE_DYN | k_XENT_COLLTYPE_NPC | k_XENT_COLLTYPE_ENV);

        return collisionResults.flags & k_HIT_IT;
    }
} // namespace

#if DEBUG || RELEASE
void zPlayerActionWallClimb::AddTweaks()
{
    const char* prefix = "Player|Context Objects|Wall Climb|";
    xAUTOTWEAK_VAR(prefix, CLIMBING_SPEED, 0.0f, 1000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, HAND_POS, 0, 0, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, FOOT_POS, 0, 0, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, WALL_TOLERANCE, 0.0f, 100.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, BLEND_VEL_QUAT, 0.0f, 100.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, BLEND_VEL_POS_MAX, 0.0f, 1000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, LAND_POS, 0.0f, 1000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, SWEPT_SPHERE_DIST, 0.0f, 1000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, SWEPT_SPHERE_TOLER, 0.0f, 1000.0f, NULL, NULL, 0, true);
}
#endif

U32 zPlayerActionWallClimb::ValidDeltaPos(const xVec3& dpos, xVec3* points)
{
    xVec3 limbWorldPos;

    xMat4x3ToWorld(&limbWorldPos, &player->frame->mat, &HAND_POS);
    limbWorldPos.Add(dpos);
    if (!ValidLimbPos(limbWorldPos, points[0])) {
        return 0;
    }

    limbWorldPos.AddScale(player->frame->mat.right, -2.0f * HAND_POS.x);
    if (!ValidLimbPos(limbWorldPos, points[1])) {
        return 1;
    }

    xMat4x3ToWorld(&limbWorldPos, &player->frame->mat, &FOOT_POS);
    limbWorldPos.Add(dpos);
    if (!ValidLimbPos(limbWorldPos, points[3])) {
        return 3;
    }

    limbWorldPos.AddScale(player->frame->mat.right, -2.0f * FOOT_POS.x);
    if (!ValidLimbPos(limbWorldPos, points[2])) {
        return 2;
    }
    return 4;
}

bool zPlayerActionWallClimb::ValidLimbPos(const xVec3& pos, xVec3& actualPos)
{
    xRay3 ray;
    ray.dir = player->frame->mat.at;

    ray.origin = pos;
    ray.origin.AddScale(ray.dir, 0.5f * -WALL_TOLERANCE);

    xDrawSetColor(g_RED);
    xDrawArrow(&ray.origin, &ray.dir, false, WALL_TOLERANCE);

    ray.min_t = 0.0f;
    ray.max_t = WALL_TOLERANCE;
    ray.flags = XRAY3_USE_MAX;

    xCollis collisionResults;
    memset(&collisionResults, 0, sizeof(collisionResults));
    collisionResults.dist = HUGE;

    bool hit;
    if (isObject) {
        xQCData quickCullData;
        xQuickCullForRay(&quickCullData, &ray);
        xRayHitsEntFlags(globals.sceneCur, &ray, &collisionResults, &quickCullData, object, k_XENT_COLLTYPE_PC);
        hit = collisionResults.dist < HUGE;
    } else {
        xRayHitsJSP(&ray, jsp, &collisionResults);
        if (!(collisionResults.flags & k_HIT_IT)) {
            return false;
        }
        hit = IsClimbableSurface(zSurfaceGetSurface(&collisionResults));
    }
    if (hit) {
        actualPos = ray.origin;
        actualPos.AddScale(ray.dir, collisionResults.dist);
        return true;
    } else {
        return false;
    }
}

void zPlayerActionWallClimb::AddStates(xAnimTable* table)
{
    NewState(table, "WallGrab01", AnimState_EndTransition, PLAYERANIM_WALLCLIMB_GRAB);
    NewState(table, "WallClimbing01", AnimState_EndLoop, PLAYERANIM_WALLCLIMB_CLIMB);
    NewState(table, "WallClimbUp01", AnimState_EndTransition, PLAYERANIM_LEDGE | PLAYERANIM_NO_TURN);
    NewState(table, "WallClimbLand01", AnimState_EndTransition, PLAYERANIM_LEDGE | PLAYERANIM_NO_TURN);
}

void zPlayerActionWallClimb::AddInternalTransitions(xAnimTable* table)
{
    xAnimTableNewTransition(table, "WallGrab01", "WallClimbing01", NULL, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "WallClimbUp01", "WallClimbLand01", NULL, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 1001, 0, 0.0f);
    xAnimTableNewTransition(table, "WallClimbing01", "WallClimbUp01", anClimbUpCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
}

void zPlayerActionWallClimb::AddActionTransitions(xAnimTable* table)
{
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_WallClimbJump, table, "WallClimbing#");
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Launch, table, "WallClimbing#");

    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Walk, table, "WallClimbLand01");
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Run, table, "WallClimbLand01");
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Jump, table, "WallClimbLand01");
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Dodge, table, "WallClimbLand01");
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Hit, table, "WallClimbLand01");

    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Defeated, table, "WallClimbLand01");
    manager->AddStandardTransitionsTo(ezCommonPlayerActions_Punch, table, "WallClimbLand01");

    zCommonPlayerActionsNormalTransitions(manager, table, "WallClimbLand01", 1000, 0.1f);
}

void zPlayerActionWallClimb::AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags)
{
    AddActionTransition(table, fromStates, "WallGrab01", anStartCheck, priority, blend, flags, userFlags);
}

void zPlayerActionWallClimb::TryClimbUp(const xVec3& dpos)
{
    xRay3 ray;
    ray.dir = player->frame->mat.at;

    const F32 backUpDist = 0.5f * WALL_TOLERANCE;

    xMat4x3ToWorld(&ray.origin, &player->frame->mat, &HAND_POS);
    ray.origin.Add(dpos);

    ray.min_t = 0.0f;
    ray.max_t = player->bound.sph.r + (backUpDist + LAND_POS);
    ray.flags = XRAY3_USE_MAX;

    xDrawSetColor(g_PIMP_GOLD);
    xDrawArrow(&ray.origin, &ray.dir, false, ray.max_t);

    if (RayHitsScene(ray)) {
        return;
    }

    ray.origin.AddScale(player->frame->mat.right, -2.0f * HAND_POS.x);
    xDrawSetColor(g_PIMP_GOLD);
    xDrawArrow(&ray.origin, &ray.dir, false, ray.max_t);
    if (RayHitsScene(ray)) {
        return;
    }

    xVec3 start = ray.origin;
    start.AddScale(player->frame->mat.right, HAND_POS.x);
    xVec3 end = start;
    end.y -= SWEPT_SPHERE_TOLER;
    start.y += SWEPT_SPHERE_DIST - SWEPT_SPHERE_TOLER;

    xSweptSphere sws(start, end, player->bound.sph.r, 0);
    if (xSweptSphereToScene(&sws, globals.sceneCur, player, k_XENT_COLLTYPE_PC, 0)) {
        xSweptSphereGetResults(&sws);
        if (sws.dist >= SWEPT_SPHERE_DIST - 2.0f * SWEPT_SPHERE_TOLER) {
            climbUp = true;
        }
    }
}

void zPlayerActionWallClimb::Move(xScene* s, F32 dt, xEntFrame* frame)
{
    if (climbUp) {
        player->DefaultMove(s, dt, frame);
        return;
    }
    xDrawSphere(&player->frame->mat.pos, 0.5f);

    U32 animFlags = xEntGetAnimFlags(player);
    if (!mount) {
        xVec3 dpos;
        dpos.assign(0.0f);

        if (animFlags & PLAYERANIM_WALLCLIMB_CLIMB) {
            F32 x = player->GetPlayerInput().stick1.x;
            F32 y = player->GetPlayerInput().stick1.y;
            player->model->Anim->Single->BilinearLerp[0] = 1.0f + -x;
            player->model->Anim->Single->BilinearLerp[1] = 1.0f + -y;

            F32 translation = CLIMBING_SPEED * dt;
            dpos.Scale(player->frame->mat.right, x * translation);
            dpos.AddScale(player->frame->mat.up, y * translation);
        }

        xVec3 points[4];
        U32 failedLimb = ValidDeltaPos(dpos, points);
        if (failedLimb == 4) {
            xPlane targetPlane;
            targetPlane.BestFit(points, 4);

            xVec3 destPos;
            destPos.Add(player->frame->mat.pos, dpos);

            F32 distance = (targetPlane.d - targetPlane.norm.dot(player->frame->mat.pos)) / targetPlane.norm.dot(player->frame->mat.at);
            destPos.AddScale(player->frame->mat.at, distance);
            destPos.AddScale(targetPlane.norm, -HAND_POS.z);
            player->frame->dpos.Sub(destPos, player->frame->mat.pos);

            F32 length2 = player->frame->dpos.length2();
            F32 maxTranslation = BLEND_VEL_POS_MAX * dt;
            if (length2 > xsqr(maxTranslation)) {
                player->frame->dpos.Scale(maxTranslation / xsqrt(length2));
            }

            xMat3x3 orientationMatrix;
            xMat3x3LookVec5(orientationMatrix, targetPlane.norm, player->frame->mat.up);
            xQuatFromMat(&targetOrientation, &orientationMatrix);
        }
        else if (failedLimb == 0 && dpos.y > 0.0f) {
            TryClimbUp(dpos);
        }
    }

    xCam::spring_interp(orientation, orientationVel, orientation, targetOrientation, dt, BLEND_VEL_QUAT);

    if (mount && xQuatEquals(&orientation, &targetOrientation)) {
        mount = false;
    }

    xQuatToMat(&orientation, &player->frame->mat);

    GetCommonPlayer()->HandleMovement(s, dt, frame);
}

void zPlayerActionWallClimb::Reset()
{
    mount = false;
}

void zPlayerActionWallClimb::Begin()
{
    climbUp = false;
    player->frame->vel.assign(0.0f);
    player->Set_gravityDisabled();
    player->Set_settlePass(false);

    zCamGetDefault()->set_mount_min_offset_tweak(2.2f);
}

void zPlayerActionWallClimb::End()
{
    player->Clear_gravityDisabled();
    player->Set_settlePass(true);

    zCamGetDefault()->set_mount_min_offset_tweak(0.0f);
}

U32 zPlayerActionWallClimb::StartCheck(xAnimTransition*, xAnimSingle*)
{
    return mount;
}

U32 zPlayerActionWallClimb::ClimbUpCheck(xAnimTransition*, xAnimSingle*)
{
    return climbUp;
}

void zPlayerActionWallClimb::NotifyCollision(const xVec3&, const SphereCollisionResults& sceneCollide)
{
    if (manager->GetCurrentActionID() == GetID()) {
        return;
    }

    if (!player->GetPlayerInput().on.contextMove) {
        return;
    }

    if (!IsClimbableSurface(zSurfaceGetSurface(sceneCollide.oid, sceneCollide.optr, sceneCollide.mptr))) {
        return;
    }

    isObject = sceneCollide.optr != NULL;
    if (isObject) {
        object = (xEnt*)sceneCollide.optr;
    } else {
        jsp = sceneCollide.jsp;
    }

    xVec3 points[4];
    U32 failedLimb = ValidDeltaPos(player->frame->dpos, points);
    if (failedLimb != 4) {
        return;
    }

    xQuatFromMat(&orientation, &player->frame->mat);

    xMat3x3 orientationMatrix;
    xVec3 targetDir = sceneCollide.normal;
    targetDir.negate();
    xMat3x3LookVec5(orientationMatrix, targetDir, player->frame->mat.up);
    xQuatFromMat(&targetOrientation, &orientationMatrix);
    mount = true;
}

namespace
{
    xTWEAKABLE xVec3 JUMP_VEL = { 0.0f, 14.0f, -2.5f };
} // namespace

#if DEBUG || RELEASE
void zPlayerActionWallClimbJump::AddTweaks()
{
    const char* prefix = "Player|Context Objects|Wall Climb|";
    xAUTOTWEAK_VAR(prefix, JUMP_VEL, 0, 0, NULL, NULL, 0, true);
}
#endif

void zPlayerActionWallClimbJump::AddStates(xAnimTable* table)
{
    NewState(table, "WallClimbJump01", AnimState_EndTransition, PLAYERANIM_MOVE_AIR);
}

void zPlayerActionWallClimbJump::AddActionTransitions(xAnimTable* table)
{
    zCommonPlayerActionsAirTransitions(manager, table, GetTransitionString());
}

void zPlayerActionWallClimbJump::AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags)
{
    AddActionTransition(table, fromStates, "WallClimbJump01", anStartCheck, priority, blend, flags, userFlags);
}

void zPlayerActionWallClimbJump::Begin()
{
    xMat3x3 playerMat = player->frame->mat;
    xMat3x3RMulVec(&player->frame->vel, &playerMat, &JUMP_VEL);
}

U32 zPlayerActionWallClimbJump::StartCheck(xAnimTransition*, xAnimSingle*)
{
    return player->GetPlayerInput().pressed.jump;
}
