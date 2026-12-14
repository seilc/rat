#include "xCommon.h"
#include "zCompLogicWaiter.h"

#include "xCollideSweptSphere.h"
#include "xColor.h"
#include "xDebugTweak.h"
#include "xDraw.h"
#include "xEvent.h"
#include "xGlobals.h"
#include "xGrid.h"
#include "xMovePoint.h"
#include "xQuickCull.h"
#include "xScene.h"
#include "zCombat.h"
#include "zEntSimpleObj.h"
#include "zEvent.h"
#include "zGlobals.h"
#include "zGrid.h"
#include "zHashes.h"
#include "zICompNPCEntity.h"
#include "zNPCAssetWaiter.h"
#include "zNPCWaiter.h"
#include "zPlatform.h"
#include "zPlayer.h"
#include "zScene.h"

#include <stdio.h>
#include <string.h>

#define WAITER_NUM_SPHERES 5 // GUESSED NAME

namespace
{

F32 WAITER_BOUND_RADIUS = 0.25f;
F32 WAITER_BOUND_MIDRADIUS = 0.45f;
F32 WAITER_BOUND_YSHIFT = 0.1f;
F32 BIG_EPSILON = 0.01f;
F32 WAITER_COLLISION_REFLECTION_HORIZONTAL = 0.7f;
xTWEAKABLE F32 WAITER_TURN_SPEED = 6.0f;
xTWEAKABLE F32 WAITER_SPEED = 2.0f;
xTWEAKABLE F32 WAITER_IDLE_SPEED = 0.4f;
F32 showScalarVel;
xTWEAKABLE F32 KNOCKBACK_DIST = 5.0f;
U32 WAITER_TORSO = 3;
U32 WAITER_HEAD = 8;
U32 WAITER_LHAND = 21;
U32 WAITER_RHAND = 34;

} // namespace

#if DEBUG || RELEASE
void zCompLogicWaiter::AddStaticTweaks()
{
    char* prefix = "NPC|Waiter|";

    xAUTOTWEAK_VAR(prefix, WAITER_IDLE_SPEED, 0.0f, 10.0f, NULL, NULL, 0, true);
    xTWEAK("NPC|Waiter|Speed", &WAITER_SPEED, 0.0f, 25.0f, NULL, NULL, 0);
    xTWEAK("NPC|Waiter|Turn Speed", &WAITER_TURN_SPEED, 0.0f, 25.0f, NULL, NULL, 0);
    xTWEAK("NPC|Waiter|Torso", &WAITER_TORSO, 0, 100, NULL, NULL, 0);
    xTWEAK("NPC|Waiter|Head", &WAITER_HEAD, 0, 100, NULL, NULL, 0);
    xTWEAK("NPC|Waiter|Left Hand", &WAITER_LHAND, 0, 100, NULL, NULL, 0);
    xTWEAK("NPC|Waiter|Right Hand", &WAITER_RHAND, 0, 100, NULL, NULL, 0);
    xTWEAK("NPC|Waiter|Torso Radius", &WAITER_BOUND_MIDRADIUS, 0.0f, 25.0f, NULL, NULL, 0);
}
#endif

bool zCompLogicWaiter::SystemEvent(xBase*, xBase*, U32 to_event, const F32* to_param, xBase* to_param_widget, U32 to_param_widget_id)
{
    zICompNPCEntity* compNPCEntity = owner->GetEntityComponent();

    switch (to_event) {
    case eEventEnable:
        activated = true;
        break;
    case eEventDisable:
        activated = false;
        break;
    case eEventNPCPlayAnim:
    {
        char name[20];
        sprintf(name, "Custom0%1d", (S32)to_param[0]);
        compNPCEntity->SetAnimState(name);

        playingSpecialAnim = true;
        return true;
    }
    case eEventNPCMoveTo:
        xASSERT_FMT_L(118, to_param_widget != NULL && to_param_widget->baseType == eBaseTypeMovePoint,
                      "%s is not a move point", xSceneID2Name(xglobals->sceneCur, to_param_widget_id));
        if (to_param_widget != NULL && to_param_widget->baseType == eBaseTypeMovePoint) {
            curPatrolPoint = (xMovePoint*)to_param_widget;
        }
        break;
    default:
        break;
    }

    return false;
}

void zCompLogicWaiter::CreateAnimTable(xAnimTable* table)
{
    xAnimTableNewState(table, "Custom01", AnimState_EndStop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "WAITER_L_IDLE01", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "WAITER_L_RUN01", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "WAITER_L_HITREACT01", AnimState_EndStop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    zICompLogic::CreateAnimTable(table);
}

bool zCompLogicWaiter::MoveStartCheck(zICompNPCEntity* compNPCEntity)
{
    return scalarVel > WAITER_IDLE_SPEED && compNPCEntity->model->Anim->Single->State->ID == HASH_WAITER_L_IDLE01;
}

bool zCompLogicWaiter::MoveStopCheck(zICompNPCEntity* compNPCEntity)
{
    return scalarVel <= WAITER_IDLE_SPEED && compNPCEntity->model->Anim->Single->State->ID == HASH_WAITER_L_RUN01 && (curPatrolPoint == NULL || (arrived && timer > 0.0f));
}

bool zCompLogicWaiter::HitReactStartCheck(zICompNPCEntity* compNPCEntity)
{
    return compNPCEntity->model->Anim->Single->State->ID != HASH_WAITER_L_HITREACT01 && hitReactPending;
}

bool zCompLogicWaiter::HitReactStopCheck(zICompNPCEntity* compNPCEntity)
{
    return compNPCEntity->model->Anim->Single->State->ID == HASH_WAITER_L_HITREACT01 && isAnimStopped();
}

void zCompLogicWaiter::Attached()
{
    vel.x = 0.0f;
    vel.y = 0.0f;
    vel.z = -1.0f;
    preKnockbackVel = xVec3::m_Null;

    zNPCWaiter* npcWaiter = (zNPCWaiter*)owner;
    zNPCAssetWaiter* npcassWaiter = (zNPCAssetWaiter*)npcWaiter->GetNPCAsset();
    if (npcassWaiter->firstMovePoint == 0) {
        curPatrolPoint = NULL;
    } else {
        curPatrolPoint = (xMovePoint*)zSceneFindObject(npcassWaiter->firstMovePoint);
    }
    arrived = false;
    timer = 0.0f;
    hitReactPending = false;

    if (npcWaiter->isActivated())
        activated = true;
    else
        activated = false;
    playingSpecialAnim = false;

    animWalk[0] = 2.0f;
    animWalk[1] = 0.0f;
    animWalk[2] = 10.0f;
}

void zCompLogicWaiter::AllAttached()
{
    zICompNPCEntity* compNPCEntity = owner->GetEntityComponent();

    xASSERT_L(215, compNPCEntity);
    if (curPatrolPoint)
        compNPCEntity->SetAnimState("WAITER_L_RUN01");
    else
        compNPCEntity->SetAnimState("WAITER_L_IDLE01");
    oldPos = *(xVec3*)&compNPCEntity->model->Mat->pos;
}

void zCompLogicWaiter::knockback(xVec3* knockback)
{
    if (knockbackTimer <= 0.0f) {
        preKnockbackVel = vel;
        vel = *knockback;
        vel.y = 0.0f;
        knockbackTimer = 1.0f / 30.0f;
    }
    hitReactPending = true;
}

void zCompLogicWaiter::Update(xScene*, F32 dt)
{
    zICompNPCEntity* compNPCEntity = owner->GetEntityComponent();

    if (!activated) {
        return;
    }

    if (compNPCEntity == NULL)
        return;
    if (isAnimStopped()) {
        if (playingSpecialAnim) {
            zEntEvent(owner, owner, eEventNPCAnimStopped);
            playingSpecialAnim = false;
        }
        compNPCEntity->SetAnimState("WAITER_L_IDLE01");
    }

    xEntFrame* frame = compNPCEntity->GetFrame();

    if (knockbackTimer <= 0.0f) {
        if (curPatrolPoint == NULL || arrived) {
            vel = xVec3::m_Null;
        } else {
            xVec3 toDest;
            toDest.Sub(*curPatrolPoint->pos, frame->mat.pos);
            if (toDest.length2() > EPSILON) {
                toDest.normalize();
                zCompLogicWaiterTurnToFace(frame, &toDest, WAITER_TURN_SPEED, dt);

                vel = frame->mat.at;
                vel.Scale(WAITER_SPEED);
            }
        }
    }

    xVec3 newVelocity = vel;
    xVec3 newPos = newVelocity;
    newPos.Scale(dt);
    newPos.Add(frame->mat.pos);
    SphereCollision(&newPos, &newVelocity);

    ApplyCollisionRebounds(&newVelocity, frame);

    vel = newVelocity;

    xVec3 tempVelocity = vel;
    tempVelocity.y = 0.0f;
    scalarVel = tempVelocity.length();

    showScalarVel = scalarVel;
    if (MoveStartCheck(compNPCEntity))
        compNPCEntity->SetAnimState("WAITER_L_RUN01");
    if (MoveStopCheck(compNPCEntity))
        compNPCEntity->SetAnimState("WAITER_L_IDLE01");
    if (HitReactStartCheck(compNPCEntity))
        compNPCEntity->SetAnimState("WAITER_L_HITREACT01");
    if (HitReactStopCheck(compNPCEntity)) {
        compNPCEntity->SetAnimState("WAITER_L_RUN01");
    }
    hitReactPending = false;

    U32 animID = compNPCEntity->model->Anim->Single->State->ID;
    if (animID == HASH_WAITER_L_IDLE01)
        compNPCEntity->model->Anim->Single->CurrentSpeed = 1.0f;
    else
        compNPCEntity->model->Anim->Single->CurrentSpeed = scalarVel;

    DepenetrateCollisionList(&newPos, WAITER_BOUND_RADIUS);

    oldPos = newPos;

    newPos.Sub(frame->mat.pos);
    xVec3Init(frame->setDpos(), newPos.x, newPos.y, newPos.z);

    if (knockbackTimer > 0.0f) {
        knockbackTimer -= dt;
    }

    if (compNPCEntity && curPatrolPoint) {
        if (!arrived) {
            const xVec3* curPos = compNPCEntity->GetPosition();

            F32 mpArriveDistance = curPatrolPoint->asset->zoneRadius;
            if (mpArriveDistance == -1.0f) {
                mpArriveDistance = compNPCEntity->bound.sph.r;
            }

            if (curPatrolPoint->pos->Distance2(*curPos) < xsqr(mpArriveDistance)) {
                zEntEvent(owner, curPatrolPoint, eEventArrive);

                arrived = true;
                timer = curPatrolPoint->delay;
            }
        }
        else if (timer <= 0.0f) {
            xMovePoint* nextPatrolPoint;
            xMovePointGetNext(curPatrolPoint, NULL, &nextPatrolPoint, NULL);
            arrived = false;

            if (nextPatrolPoint == NULL) {
                curPatrolPoint = NULL;
                compNPCEntity->SetAnimState("WAITER_L_IDLE01");
            } else {
                curPatrolPoint = nextPatrolPoint;
            }
        } else {
            timer -= dt;
        }
    }
}

bool zCompLogicWaiter::operator()(xEnt& ent)
{
    if (numCollisions == MAX_COLLISIONS) {
        return false;
    }
    if (!(ent.chkby & k_XENT_COLLTYPE_NPC)) {
        return true;
    }

    xCollis* pCollis = &collisions[numCollisions];
    xBoundHitsBound(&bound[currBound], &ent.bound, pCollis);
    if (!(pCollis->flags & k_HIT_IT)) {
        return true;
    }

    S32 collisionsDetected = 0;
    if (ent.collLev == k_XENT_COLLLEV_MODEL) {
        xASSERT_L(441, MAX_COLLISIONS>=numCollisions);
        S32 maxCollisions = MAX_COLLISIONS - numCollisions;
        xASSERT_L(443, maxCollisions<255);
        xBoundHitsModel(&bound[currBound], ent.collModel, pCollis, maxCollisions, DEG2RAD(22.5f));

        for (S32 f = 0; f < maxCollisions; f++) {
            if (pCollis[f].flags & k_HIT_IT) {
                collisionsDetected++;
            } else {
                break;
            }
        }
        if (collisionsDetected == 0) {
            return true;
        }
    } else {
        collisionsDetected = 1;
    }

    for (S32 f = 0; f < collisionsDetected; f++) {
        pCollis[f].oid = ent.id;
        pCollis[f].optr = &ent;
        pCollis[f].mptr = ent.collModel;
    }

    numCollisions += collisionsDetected;
    return true;
}

void zCompLogicWaiter::SphereCollision(const xVec3* pNewPosition, const xVec3* pVelocity)
{
    zICompNPCEntity* compNPCEntity = owner->GetEntityComponent();
    xEntFrame* frame = compNPCEntity->GetFrame();

    xSphere collisionSphere[WAITER_NUM_SPHERES];
    S32 i;
    collisionSphere[0].center = *pNewPosition;
    collisionSphere[0].center.y += 0.1f + WAITER_BOUND_RADIUS;
    collisionSphere[0].r = WAITER_BOUND_RADIUS;
    xModelGetBoneLocationScaled(collisionSphere[1].center, *compNPCEntity->model, WAITER_TORSO);
    collisionSphere[1].r = WAITER_BOUND_MIDRADIUS;
    xModelGetBoneLocationScaled(collisionSphere[2].center, *compNPCEntity->model, WAITER_HEAD);
    collisionSphere[2].r = WAITER_BOUND_RADIUS;
    xModelGetBoneLocationScaled(collisionSphere[3].center, *compNPCEntity->model, WAITER_LHAND);
    collisionSphere[3].r = WAITER_BOUND_RADIUS;
    xModelGetBoneLocationScaled(collisionSphere[4].center, *compNPCEntity->model, WAITER_RHAND);
    collisionSphere[4].r = WAITER_BOUND_RADIUS;

    memset(collisions, 0, sizeof(collisions));
    for (i = 0; i < MAX_COLLISIONS; i++) {
        collisionUserFlags[i] = 0;
        collisions[i].flags = k_HIT_CALC_ALL;
    }

    currBound = 0;
    numCollisions = xSphereHitsEnv3(&collisionSphere[currBound], globals.sceneCur->env, collisions,
                                    MAX_JSP_COLLISIONS, 0.0f);

    for (currBound = 0; currBound < NUM_BOUNDS; currBound++) {
        bound[currBound].type = k_XBOUNDTYPE_SPHERE;
        bound[currBound].sph.r = WAITER_BOUND_RADIUS;
        xVec3Copy(&bound[currBound].sph.center, &collisionSphere[currBound].center);
        xQuickCullForSphere(&bound[currBound].qcd, &bound[currBound].sph);
        xGridCheckBound(colls_grid, bound[currBound], bound[currBound].qcd, *this);
        xGridCheckBound(colls_oso_grid, bound[currBound], bound[currBound].qcd, *this);
        xGridCheckBound(npcs_grid, bound[currBound], bound[currBound].qcd, *this);
    }

    const xSphere* extra_spheres[zPlayer::MAX_EXTRA_SPHERES];
    S32 num_spheres = CURPLAYERS[0]->GetCollisionSpheres(extra_spheres);
    xSweptSphere sws;
    xVec3 deltaPos;
    deltaPos.Sub(*pNewPosition, oldPos);

    for (i = 0; i < WAITER_NUM_SPHERES; i++) {
        xVec3 testNewPos = collisionSphere[i].center;
        xVec3 testOldPos;
        testOldPos.Sub(testNewPos, deltaPos);
        xSweptSpherePrepare(&sws, &testNewPos, &testOldPos, collisionSphere[i].r, 1);
        for (S32 j = 0; j < num_spheres; j++) {
            if (xSweptSphereToSphere(&sws, extra_spheres[j])) {
                xVec3 myPos = oldPos;
                xVec3 theirPos = *xEntGetPos(CURPLAYERS[0]);

                xVec3 knockback, delta;
                delta.Sub(theirPos, myPos);
                knockback.x = delta.x;
                knockback.y = 0.0f;
                knockback.z = delta.z;
                knockback.normalize();

                knockback *= KNOCKBACK_DIST;

                zCombatDamageInfo combatDamageInfo;
                combatDamageInfo.from = owner;
                combatDamageInfo.damage = 10;
                combatDamageInfo.source = zHS_GENERAL;
                combatDamageInfo.target = zHT_GENERAL;
                combatDamageInfo.knockback = knockback;
                combatDamageInfo.direction = xVec3::m_Null;
                combatDamageInfo.flags |= 0x1;

                CURPLAYERS[0]->Damage(combatDamageInfo);
            }
        }
    }

    U32 numGroundCollisions = 0;
    xVec3 averageGroundNormal;
    averageGroundNormal.assign(0.0f, 0.0f, 0.0f);

    for (i = 0; i < numCollisions; i++) {
        xASSERT_L(604, collisions[i].flags & k_HIT_IT);

        xEnt* pEntity = (xEnt*)collisions[i].optr;
        if (pEntity) {
            switch (pEntity->baseType) {
            case eBaseTypeNPC:
            case eBaseTypeNPCEntity:
            {
                zICompNPCEntity* npcEnt = (zICompNPCEntity*)pEntity;
                if (npcEnt == compNPCEntity) {
                    break;
                }
                xVec3 myPos = oldPos;
                xVec3 theirPos = *xEntGetPos(pEntity);

                xVec3 knockback, delta;
                delta.Sub(theirPos, myPos);
                knockback.x = delta.x;
                knockback.y = 0.0f;
                knockback.z = delta.z;
                knockback.normalize();

                knockback *= KNOCKBACK_DIST;

                zNPCBase* npcOwn = npcEnt->GetOwner();
                zICompLogic* logicComponent = npcOwn->GetLogicComponent();
                zCompLogicWaiter* waiterLogicComponent = (zCompLogicWaiter*)logicComponent;
                waiterLogicComponent->knockback(&knockback);

                collisionUserFlags[i] |= zCOLLISION_NPC;
                break;
            }
            case eBaseTypeStatic:
            case eBaseTypeCarryableObject:
            {
                zEntSimpleObj* pSimpleObj = (zEntSimpleObj*)pEntity;
                if (pSimpleObj->destructible) {
                    F32 hitParams[4] = { 1.0f, 1.0f, 0.0f, 0.0f };
                    zEntEvent(pEntity, eEventHit, hitParams);
                }
                break;
            }
            case eBaseTypePlatform:
            {
                zPlatform* pPlatform = (zPlatform*)pEntity;
                F32 hitParams[4] = { 1.0f, 1.0f, 0.0f, 0.0f };
                zEntEvent(pEntity, eEventHit, hitParams);
                if (pPlatform->destructible) {
                }
                break;
            }
            default:
                xFAIL_MSG_L(670, "Unknown entity type in NPCWaiter collision");
                break;
            }
        }

        xVec3 downVec = frame->mat.up;
        downVec.Negate();

        F32 collisionDownDist = xVec3Dot(&downVec, &collisions[i].tohit);
        bool isLowCollision = xVec3Dot(&downVec, &collisions[i].hdng) > WAITER_BOUND_YSHIFT / WAITER_BOUND_RADIUS && collisionDownDist > WAITER_BOUND_YSHIFT - BIG_EPSILON;

        bool isHighCollision = collisionDownDist < WAITER_BOUND_YSHIFT;

        F32 normDotUp = xVec3Dot(&g_Y3, &collisions[i].norm);
        normDotUp = CLAMP(normDotUp, 0.0f, 1.0f);
        F32 angleFromFlat = xacos(normDotUp);

        bool isSteepSurface = angleFromFlat > DEG2RAD(45.0f);

        bool drawLine = true;

        if (isSteepSurface) {
            collisionUserFlags[i] |= zCOLLISION_NEEDS_DEPEN_OUTER_BOUND;

            F32 normDot = xVec3Dot(&collisions[i].norm, pVelocity);
            if (normDot < 0.0f) {
                xDrawSetColor(g_RED);
                collisionUserFlags[i] |= zCOLLISION_NEEDS_REFLECTION;
            }
        }
        else if (!isSteepSurface && isLowCollision) {
            xDrawSetColor(g_GREEN);

            F32 downDist = xVec3Dot(&downVec, &collisions[i].tohit);
            F32 distFromMidShockPos = downDist - WAITER_BOUND_YSHIFT;
            if (distFromMidShockPos < 0.0f) {
                numGroundCollisions++;
                averageGroundNormal += collisions[i].norm;
                collisionUserFlags[i] |= zCOLLISION_NEEDS_DEPEN_OUTER_BOUND;
            }
        }
        else if (!isSteepSurface && !isLowCollision) {
            collisionUserFlags[i] |= zCOLLISION_NEEDS_REFLECTION | zCOLLISION_NEEDS_DEPEN_OUTER_BOUND;
        }
    }
}
void zCompLogicWaiter::ApplyCollisionRebounds(xVec3* pVelocity, xEntFrame* frame)
{
    F32 collisionReflectionHorizontal = WAITER_COLLISION_REFLECTION_HORIZONTAL;
    for (S32 i = 0; i < numCollisions; i++) {
        if (collisionUserFlags[i] & zCOLLISION_NEEDS_REFLECTION) {
            F32 normDot = xVec3Dot(&collisions[i].norm, pVelocity);
            if (normDot >= 0.0f) {
                continue;
            }
            xVec3 initialVel = *pVelocity;

            pVelocity->x = pVelocity->x - collisions[i].norm.x * (normDot * (1.0f + collisionReflectionHorizontal));
            pVelocity->z = pVelocity->z - collisions[i].norm.z * (normDot * (1.0f + collisionReflectionHorizontal));

            F32 vehicleWallAngle = xacos(xVec3Dot(&frame->mat.at, &collisions[i].norm));
            F32 VEHICLE_FRONT_ANGLE_RANGE = DEG2RAD(35.0f);
            if (vehicleWallAngle > M_PI - VEHICLE_FRONT_ANGLE_RANGE) {
                F32 forwardSpeed = xVec3Dot(&frame->mat.at, &initialVel);
                xVec3 forwardVel = frame->mat.at;
                forwardVel.Scale(forwardSpeed);

                F32 wallForce = xVec3Dot(&collisions[i].norm, &forwardVel);
                F32 CRASH_SPEED_THRESHOLD = 4.0f;
                if (wallForce > CRASH_SPEED_THRESHOLD) {
                }
            } else {
                xVec3 velocityDelta;
                velocityDelta.Sub(*pVelocity, initialVel);
                F32 verticalVelocityDelta = xabs(velocityDelta.y);
                F32 velocityDeltaSize = xVec3Length(&velocityDelta);
                if (velocityDeltaSize > 10.0f && xabs(collisions[i].norm.y) < 0.4f) {
                    F32 SIDE_KNOCK_MIN_VEL = 4.0f;
                    F32 SIDE_KNOCK_MAX_VEL = 10.0f;
                    F32 volumeFactor = (velocityDeltaSize - SIDE_KNOCK_MIN_VEL) / (SIDE_KNOCK_MAX_VEL - SIDE_KNOCK_MIN_VEL);
                    volumeFactor = CLAMP(volumeFactor, 0.0f, 1.0f);
                }
            }
        }
    }
}

void zCompLogicWaiter::DepenetrateCollisionList(xVec3* pPosition, F32)
{
    for (S32 i = 0; i < numCollisions; i++) {
        if (collisionUserFlags[i] & (zCOLLISION_NEEDS_DEPEN_OUTER_BOUND | zCOLLISION_NEEDS_DEPEN_INNER_BOUND)) {
            if (collisionUserFlags[i] & zCOLLISION_NEEDS_DEPEN_INNER_BOUND) {
                F32 innerBound = WAITER_BOUND_YSHIFT;
                F32 depenDepth = xVec3Length(&collisions[i].depen);

                xVec3 depen = collisions[i].depen;
                if (depenDepth > WAITER_BOUND_RADIUS - innerBound) {
                    F32 depenScale = (depenDepth - (WAITER_BOUND_RADIUS - innerBound)) / depenDepth;
                    depen *= depenScale;
                    pPosition->x += depen.x;
                    pPosition->z += depen.z;
                }
            } else {
                pPosition->x += collisions[i].depen.x;
                pPosition->z += collisions[i].depen.z;
            }
        }
    }
}

bool zCompLogicWaiterTurnToFace(xEntFrame* frame, const xVec3* target, F32 speedLimit, F32 dt)
{
    xVec3 currentFacing = frame->mat.at;
    xVec3Normalize(&currentFacing, &currentFacing);

    F32 dot = xVec3Dot(&currentFacing, target);
    if (dot < 0.95f) {
        xVec3 axis;
        xVec3Cross(&axis, &currentFacing, target);
        xVec3Normalize(&axis, &axis);

        F32 angle = xacos(dot);
        F32 maxAngle = speedLimit * dt;
        if (angle > maxAngle) {
            angle = maxAngle;
        }
        if (xVec3Dot(&frame->rot.axis, &axis) < 0.0f) {
            angle = -angle;
        }
        frame->drot.axis.assign(0.0f, 0.0f, 0.0f);
        frame->drot.angle = angle;

        frame->mode |= k_XENT_SET_DROT;
        return false;
    }
    return true;
}

bool zCompLogicWaiter::isAnimStopped() const
{
    zICompNPCEntity* compNPCEntity = owner->GetEntityComponent();

    xAnimState* astate = compNPCEntity->model->Anim->Single->State;

    if (astate->Flags & AnimState_EndMask) {
        return false;
    }
    return compNPCEntity->model->Anim->Single->Time >= astate->Data->Duration;
}
