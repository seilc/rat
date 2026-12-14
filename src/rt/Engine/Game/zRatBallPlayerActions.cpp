#include "xCommon.h"
#include "zRatBallPlayerActions.h"

#include "xBound.h"
#include "xCollide.h"
#include "xColor.h"
#include "xDebugTweak.h"
#include "xDraw.h"
#include "xFile.h"
#include "xFX.h"
#include "xGrid.h"
#include "xHud.h"
#include "xQuickCull.h"
#include "xstransvc.h"
#include "zCam.h"
#include "zCombat.h"
#include "zEntSimpleObj.h"
#include "zEvent.h"
#include "zGlobals.h"
#include "zGrid.h"
#include "zNPCCommon.h"
#include "zPlatform.h"
#include "zRaftTrack.h"
#include "zScene.h"

#include "decomp.h"

#include <rpcollis.h>
#include <stdio.h>
#include <string.h>

static void InitAttackState(zCombatAttack* attack, char* state, F32 start, F32 end, F32 radius, U16 bone0, zHitSource source, S16 damage); // UNUSED
static void AddEffects(zCombatAttack* attack, zAttackHitEffect hitEffect, zAttackEffect effect, F32 start, F32 end, U16 bone0, U16 bone1, zCombatAttack::hitCallback hitCB); // UNUSED

static bool sShowNearestTrack;

namespace
{

xTWEAKABLE F32 GRAVITY = -50.0f;
xTWEAKABLE F32 MAX_ACCELERATION = 0.2f;
F32 min_speed = 20.5f;
F32 norm_speed = 22.5f;
F32 max_speed = 25.0f;
xTWEAKABLE F32 ORIENTATION_ELASTIC = 50.0f;
xTWEAKABLE F32 COLLISION_REFLECTION_VERTICAL = 0.2f;
xTWEAKABLE F32 COLLISION_REFLECTION_HORIZONTAL = 1.0f;
xTWEAKABLE F32 FAST_MULT = 1.5f;
xTWEAKABLE F32 MAX_ORIENT_ROT = 0.5f;
xTWEAKABLE F32 WEIGHT = 1.0f;
xTWEAKABLE F32 KNOCKBACK_DIST = 2.0f;
xTWEAKABLE F32 BIG_EPSILON = 0.01f;
bool fastTrack;

// zRatBallPlayerDrive::slideTrackSliding
static const U32 ZPLAYER_IS_TSLIDING = 0x1;

} // namespace

#if DEBUG || RELEASE
void zRatBallPlayerDrive::AddTweaks()
{
    char prefix[128];
    sprintf(prefix, "Player|Rafting|");

    xAUTOTWEAK_VAR(prefix, min_speed, 0.0f, 0.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, norm_speed, 0.0f, 0.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, max_speed, 0.0f, 0.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, currSpeed, 0.0f, 0.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, GRAVITY, -1000.0f, 0.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, velocity.x, 0.0f, 0.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, velocity.y, 0.0f, 0.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, velocity.z, 0.0f, 0.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, ORIENTATION_ELASTIC, 1.0f, 1000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, MAX_ORIENT_ROT, 0.0f, 360.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_VAR(prefix, FAST_MULT, 1.0f, 5.0f, NULL, NULL, 0, true);
    xTWEAK_BOOL("Player|Rafting|Fast Track", &fastTrack, NULL, NULL, 0);
}
#endif

void zRatBallPlayerDrive::AddStates(xAnimTable* table)
{
    NewState(table, "Idle01", AnimState_EndLoop, 0);
    NewState(table, "Walk01", AnimState_EndLoop, 0);
}

void zRatBallPlayerDrive::AddActionTransitions(xAnimTable*)
{
}

void zRatBallPlayerDrive::AddInternalTransitions(xAnimTable* table)
{
    xAnimTableNewTransition(table, "Idle01", "Walk01", anMoveStartCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.15f);
    xAnimTableNewTransition(table, "Walk01", "Idle01", anMoveStopCheck, NULL, 0, 0, 0.0f, 0.0f, 1000, 0, 0.3f);
}

U32 zRatBallPlayerDrive::MoveStartCheck(xAnimTransition*, xAnimSingle*)
{
    return 0;
}

U32 zRatBallPlayerDrive::MoveStopCheck(xAnimTransition*, xAnimSingle*)
{
    return 0;
}

void zRatBallPlayerDrive::AddTransitionsFrom(xAnimTable*, const char*, U16, F32, U32, U32)
{
}

void zRatBallPlayerDrive::Setup()
{
    numTracks = 0;
    for (S32 i = 0; i < globals.sceneCur->num_base; i++) {
        if (globals.sceneCur->base[i]->baseType == eBaseTypeRaftTrack) {
            xASSERT_L(224, numTracks < MAX_NUMTRACKS);
            trackList[numTracks++] = (zRaftTrack*)globals.sceneCur->base[i];
        }
    }
}

void zRatBallPlayerDrive::Reset()
{
    inGroundContact = true;
    velocity = xVec3::m_Null;
    oldVelocity = xVec3::m_Null;
    started = false;
    acc = xVec3::m_Null;

    physicsMat = player->frame->mat;

    xAnimPlaySetState(player->model->Anim->Single, xAnimTableGetState(player->model->Anim->Table, "Idle01"));
    manager->SetCurrentAction(this);
}

void zRatBallPlayerDrive::Begin()
{
    initPending = true;
    xAnimPlaySetState(player->model->Anim->Single, xAnimTableGetState(player->model->Anim->Table, "Idle01"));
    physicsMat = player->frame->mat;
}

void zRatBallPlayerDrive::End()
{
}

void zRatBallPlayerDrive::Move(xScene* s, F32 dt, xEntFrame* frame)
{
    if (initPending) {
        physicsMat = player->frame->mat;
        initPending = false;
    }
    if (!player->HandleFlyCheat(s, dt, frame)) {
        if (((zRatBallPlayer*)player)->isOn) {
            Physics(dt, frame);
        }
    }
}

void zRatBallPlayerDrive::Physics(F32 dt, xEntFrame*)
{
    F32 x, z, stickCameraAngle, analogMag, mult, minSpeed, maxSpeed, normalSpeed;

    SlideTrackUpdate();
    mult = slideFastTrack ? FAST_MULT : 1.0f;
    minSpeed = slideMinSpeed * mult;
    maxSpeed = slideMaxSpeed * mult;
    normalSpeed = slideNormSpeed * mult;

    min_speed = minSpeed;
    max_speed = maxSpeed;
    norm_speed = normalSpeed;

    player->GetPlayerInput().GetAnalog1(x, z, stickCameraAngle, analogMag);

    xVec3 force = xVec3::m_Null;

    xVec3 current = slideTrackDir;
    F32 testlen = current.length();

    xVec3 arrowBase = player->frame->mat.pos;
    arrowBase.y += 1.0f;
    xDrawSetColor(g_RED);
    xDrawArrow(&arrowBase, &slideTrackDir, false, 3.0f);

    xMat4x3 playerAbsMat;
    xMat4x3Copy(&playerAbsMat, &zCamGetMatrix());

    F32 deltaAccel = 0.0f;
    if (analogMag > 0.001f) {
        F32 camAngle = xatan2(playerAbsMat.right.z, playerAbsMat.right.x);
        stickCameraAngle = xClampAngle0_2PI(stickCameraAngle);

        xMat3x3 drot;
        xMat3x3Rot(&drot, &xVec3::m_UnitAxisY, stickCameraAngle);
        xVec3 dir, zeroAngDir;
        zeroAngDir.x = playerAbsMat.at.x;
        zeroAngDir.z = playerAbsMat.at.z;
        xMat3x3RMulVec(&dir, &drot, &zeroAngDir);

        force = playerAbsMat.right;
        force.y = 0.0f;
        force.Scale(isin(stickCameraAngle));

        xDrawSetColor(g_GREEN);
        xDrawArrow(&arrowBase, &force, false, 3.0f);

        deltaAccel = icos(stickCameraAngle);
    }

    force.Add(current);

    force.y += GRAVITY * dt;

    xVec3* entVel = &velocity;
    xVec3* entOldVel = &oldVelocity;

    F32 speed = entVel->length();

    acc.Scale(force, 1.0f / WEIGHT);
    xVec3Add(entVel, &acc, entOldVel);

    if (deltaAccel == 0.0f) {
        if (speed < normalSpeed)
            deltaAccel = 0.5f;
        else
            deltaAccel = -0.5f;
    }

    F32 newSpeed = speed + deltaAccel * MAX_ACCELERATION;

    if (newSpeed > maxSpeed) {
        deltaAccel = -1.0f;
        newSpeed = speed + deltaAccel * MAX_ACCELERATION;
    }
    else if (newSpeed < minSpeed) {
        deltaAccel = 1.0f;
        newSpeed = speed + deltaAccel * MAX_ACCELERATION;
    }

    entVel->safe_normalize(xVec3::m_Null);
    entVel->Scale(newSpeed);

    currSpeed = entVel->length();

    xVec3 newPos;
    newPos.AddScale(physicsMat.pos, velocity, dt);

    xVec3 newVelocity = *entVel;

    xVec3 groundNormal;
    SphereCollision(&newPos, &newVelocity, &inGroundContact, &groundNormal);

    ApplyCollisionRebounds(&newVelocity);

    DepenetrateCollisionList(&newPos, RB_PLSBOUND_RADIUS);

    xVec3 oldPos = player->frame->mat.pos;
    PreventPoppingThroughWorld(&oldPos, &newPos, &newVelocity);

    physicsMat.pos = newPos;
    *entVel = newVelocity;
    player->frame->mat = physicsMat;
    oldVelocity = velocity;

    xVec3 testVel = velocity;
    testVel.safe_normalize(xVec3::m_Null);

    if (slideNormal.length2() > EPSILON) {
        xMat3x3 rotMat;
        xVec3 tempUp = player->frame->mat.up;
        if (!xVec3Rotate(&rotMat, &tempUp, &slideNormal, DEG2RAD(MAX_ORIENT_ROT)))
            xMat3x3RMulVec(&tempUp, &rotMat, &tempUp);
        player->frame->mat.up = tempUp;
    }
    if (testVel.length2() > EPSILON)
        player->frame->mat.at = testVel;
    player->frame->mat.right.cross(player->frame->mat.up, player->frame->mat.at);
    player->frame->mat.at.cross(player->frame->mat.right, player->frame->mat.up);
}

bool zRatBallPlayerDrive::operator()(xEnt& ent)
{
    if (numCollisions == MAX_COLLISIONS) {
        return false;
    }
    if (!(ent.chkby & k_XENT_COLLTYPE_PC)) {
        return true;
    }

    xCollis* pCollis = &collisions[numCollisions];
    xBoundHitsBound(&bound[currBound], &ent.bound, pCollis);
    if (!(pCollis->flags & k_HIT_IT)) {
        return true;
    }

    S32 collisionsDetected = 0;
    if (ent.collLev == k_XENT_COLLLEV_MODEL) {
        xASSERT_L(528, MAX_COLLISIONS>=numCollisions);
        S32 maxCollisions = MAX_COLLISIONS - numCollisions;
        xASSERT_L(530, maxCollisions<255);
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

void zRatBallPlayerDrive::SphereCollision(const xVec3* pNewPosition, const xVec3* pVelocity, bool* pInGroundContact, xVec3* pGroundNormal)
{
    xSphere collisionSphere[NUM_BOUNDS];
    S32 i;
    collisionSphere[0].center = *pNewPosition;
    collisionSphere[0].r = RB_PLSBOUND_RADIUS;

    memset(collisions, 0, sizeof(collisions));
    for (i = 0; i < MAX_COLLISIONS; i++) {
        collisionUserFlags[i] = 0;
        collisions[i].flags = k_HIT_CALC_ALL;
    }

    currBound = 0;
    numCollisions = 0;
    for (currBound = 0; currBound < NUM_BOUNDS; currBound++) {
        numCollisions += xSphereHitsEnv3(&collisionSphere[currBound], globals.sceneCur->env, &collisions[numCollisions], MAX_JSP_COLLISIONS, 0.0f);
    }

    for (currBound = 0; currBound < NUM_BOUNDS; currBound++) {
        bound[currBound].type = k_XBOUNDTYPE_SPHERE;
        bound[currBound].sph.r = RB_PLSBOUND_RADIUS;
        xVec3Copy(&bound[currBound].sph.center, &collisionSphere[currBound].center);
        xQuickCullForSphere(&bound[currBound].qcd, &bound[currBound].sph);
        xGridCheckBound(colls_grid, bound[currBound], bound[currBound].qcd, *this);
        xGridCheckBound(colls_oso_grid, bound[currBound], bound[currBound].qcd, *this);
        xGridCheckBound(npcs_grid, bound[currBound], bound[currBound].qcd, *this);
    }

    U32 numGroundCollisions = 0;
    xVec3 averageGroundNormal;
    averageGroundNormal.assign(0.0f, 0.0f, 0.0f);

    for (i = 0; i < numCollisions; i++) {
        xASSERT_L(616, collisions[i].flags & k_HIT_IT);

        xEnt* pEntity = (xEnt*)collisions[i].optr;
        if (pEntity) {
            switch (pEntity->baseType) {
            case eBaseTypeNPC:
            case eBaseTypeNPCEntity:
            {
                xVec3 playerPos = *xEntGetPos(CURPLAYERS[0]);
                xVec3 npcPos = *xEntGetPos(pEntity);

                xVec3 knockback, delta;
                delta.Sub(npcPos, playerPos);
                knockback.x = delta.x;
                knockback.y = 0.0f;
                knockback.z = delta.z;
                knockback.normalize();

                knockback *= KNOCKBACK_DIST;

                ((zNPC::zNPCCommon*)pEntity)->damage(zCombatDamageInfo(CURPLAYERS[0], 0, zHS_KNOCKBACK, zHT_GENERAL, knockback, xVec3::m_Null, xVec3::m_Null));

                F32 hitParams[6] = { 0.0f, 34.0f, 0.0f, velocity.x, velocity.y, velocity.z };
                zEntEvent(CURPLAYERS[0], pEntity, eEventHit, hitParams);
                break;
            }
            case eBaseTypeStatic:
            case eBaseTypeCarryableObject:
            {
                zEntSimpleObj* pSimpleObj = (zEntSimpleObj*)pEntity;
                if (pSimpleObj->destructible) {
                    F32 hitParams[4] = { 1.0f, 1.0f, 0.0f, 0.0f };
                    zEntEvent(pEntity, eEventHit, hitParams);
                    collisions[i].flags &= ~k_HIT_IT;
                    continue;
                }
                break;
            }
            case eBaseTypePlatform:
            {
                zPlatform* pPlatform = (zPlatform*)pEntity;
                F32 hitParams[4] = { 1.0f, 1.0f, 0.0f, 0.0f };
                zEntEvent(pEntity, eEventHit, hitParams);
                if (pPlatform->destructible) {
                    collisions[i].flags &= ~k_HIT_IT;
                    continue;
                }
                break;
            }
            default:
                xFAIL_MSG_L(681, "Unknown entity type in vehicle collision");
                break;
            }
        }

        xVec3 downVec = player->frame->mat.up;
        downVec.Negate();

        F32 collisionDownDist = xVec3Dot(&downVec, &collisions[i].tohit);
        bool isLowCollision = xVec3Dot(&downVec, &collisions[i].hdng) > RB_boundYShift / RB_PLSBOUND_RADIUS && collisionDownDist > RB_boundYShift - BIG_EPSILON;

        bool isHighCollision = collisionDownDist < RB_boundYShift;

        F32 normDotUp = xVec3Dot(&g_Y3, &collisions[i].norm);
        normDotUp = CLAMP(normDotUp, 0.0f, 1.0f);
        F32 angleFromFlat = xacos(normDotUp);

        bool isSteepSurface = angleFromFlat > DEG2RAD(30.0f);

        bool drawLine = true;
        if (isSteepSurface && !isLowCollision) {
            collisionUserFlags[i] = zCOLLISION_NEEDS_DEPEN_OUTER_BOUND;

            F32 normDot = xVec3Dot(&collisions[i].norm, pVelocity);
            if (normDot < 0.0f) {
                xDrawSetColor(g_RED);
                collisionUserFlags[i] |= zCOLLISION_NEEDS_REFLECTION;
            }
        }
        else if (!isSteepSurface && isLowCollision) {
            xDrawSetColor(g_GREEN);

            F32 downDist = xVec3Dot(&downVec, &collisions[i].tohit);
            F32 distFromMidShockPos = downDist - RB_boundYShift;
            if (distFromMidShockPos < 0.0f) {
                numGroundCollisions++;
                averageGroundNormal += collisions[i].norm;
                collisionUserFlags[i] = zCOLLISION_NEEDS_DEPEN_INNER_BOUND;
            }
        }
        else if (!isSteepSurface && !isLowCollision) {
            collisionUserFlags[i] = zCOLLISION_NEEDS_REFLECTION | zCOLLISION_NEEDS_DEPEN_INNER_BOUND;
        }

        if (drawLine) {
            DECOMP_FORCEVREGS(0);
        }
    }

    if (numGroundCollisions) {
        averageGroundNormal /= (F32)numGroundCollisions;
        xVec3Normalize(&averageGroundNormal, &averageGroundNormal);
    }

    *pGroundNormal = averageGroundNormal;
    *pInGroundContact = numGroundCollisions != 0;
}

void zRatBallPlayerDrive::ApplyCollisionRebounds(xVec3* pVelocity)
{
    for (S32 i = 0; i < numCollisions; i++) {
        if (collisionUserFlags[i] & zCOLLISION_NEEDS_REFLECTION) {
            F32 normDot = xVec3Dot(&collisions[i].norm, pVelocity);
            if (normDot >= 0.0f) {
                continue;
            }

            F32 normDotUp = xVec3Dot(&g_Y3, &collisions[i].norm);
            normDotUp = CLAMP(normDotUp, 0.0f, 1.0f);
            F32 angleFromFlat = xacos(normDotUp);
            bool isSteepSurface = angleFromFlat > DEG2RAD(30.0f);
            if (isSteepSurface) {
                xVec3 tempNorm = collisions[i].norm;
                tempNorm.y = 0.0f;
                tempNorm.normalize();
                normDot = xVec3Dot(&tempNorm, pVelocity);
                pVelocity->x = pVelocity->x - tempNorm.x * (normDot * (1.0f + COLLISION_REFLECTION_HORIZONTAL));
                pVelocity->z = pVelocity->z - tempNorm.z * (normDot * (1.0f + COLLISION_REFLECTION_HORIZONTAL));
            } else {
                pVelocity->y = pVelocity->y - collisions[i].norm.y * (normDot * (1.0f + COLLISION_REFLECTION_VERTICAL));
                pVelocity->x = pVelocity->x - collisions[i].norm.x * (normDot * (1.0f + COLLISION_REFLECTION_HORIZONTAL));
                pVelocity->z = pVelocity->z - collisions[i].norm.z * (normDot * (1.0f + COLLISION_REFLECTION_HORIZONTAL));
            }
        }
    }
}

void zRatBallPlayerDrive::DepenetrateCollisionList(xVec3* pPosition, F32)
{
    for (S32 i = 0; i < numCollisions; i++) {
        if (collisionUserFlags[i] & (zCOLLISION_NEEDS_DEPEN_OUTER_BOUND | zCOLLISION_NEEDS_DEPEN_INNER_BOUND)) {
            if (collisionUserFlags[i] & zCOLLISION_NEEDS_DEPEN_INNER_BOUND) {
                F32 innerBound = RB_boundYShift;
                F32 depenDepth = xVec3Length(&collisions[i].depen);

                xVec3 depen = collisions[i].depen;
                if (depenDepth > RB_PLSBOUND_RADIUS - innerBound) {
                    F32 depenScale = (depenDepth - (RB_PLSBOUND_RADIUS - innerBound)) / depenDepth;
                    depen *= depenScale;
                    *pPosition += depen;
                }
            } else {
                *pPosition += collisions[i].depen;
            }
        }
    }
}

void zRatBallPlayerDrive::PreventPoppingThroughWorld(const xVec3* pStartPosition, xVec3* pEndPosition, xVec3* pVelocity)
{
    xVec3 startPos, endPos, direction;
    startPos = *pStartPosition;
    endPos = *pEndPosition;
    direction.Sub(endPos, startPos);
    F32 rayLength = xVec3Normalize(&direction, &direction);
    xRay3 ray;
    xCollis collision;
    xVec3Copy(&ray.origin, &startPos);
    xVec3Copy(&ray.dir, &direction);
    ray.max_t = rayLength;
    ray.min_t = 0.0f;
    ray.flags = XRAY3_USE_MIN | XRAY3_USE_MAX;
    collision.flags = k_HIT_CALC_DIST | k_HIT_CALC_NORM;

    xRayHitsEnv(&ray, globals.sceneCur->env, &collision);

    xDrawSetColor(g_GREEN);
    if (collision.flags & k_HIT_IT) {
        S32 a = 0;
        xDrawSetColor(g_RED);
        *pEndPosition = startPos;

        F32 normDot = xVec3Dot(&collision.norm, pVelocity);
        if (normDot < 0.0f) {
            pVelocity->y = pVelocity->y - collision.norm.y * (normDot * (1.0f + COLLISION_REFLECTION_VERTICAL));
            pVelocity->x = pVelocity->x - collision.norm.x * (normDot * (1.0f + COLLISION_REFLECTION_HORIZONTAL));
            pVelocity->z = pVelocity->z - collision.norm.z * (normDot * (1.0f + COLLISION_REFLECTION_HORIZONTAL));
        }
    }
}

static RpCollisionTriangle* TrackCollTriCB(RpIntersection*, RpCollisionTriangle* collTriangle, F32, void* data); // UNUSED

struct TrackPolyData
{
    xVec3 center;
    xMat4x3* mat;
    xEnt* testEnt;
    S32 triIndex;
    xVec3 vert[3];
    F32 neardist;
    xVec3 nearpt;
    S32 nearvert;
    S32 nearedge;
    xEnt* foundEnt;
    xVec3 norm;
    F32 currMinSpeed;
    F32 currNormSpeed;
    F32 currMaxSpeed;
    F32 minSpeed;
    F32 normSpeed;
    F32 maxSpeed;
};

static RpCollisionTriangle* nearestTrackCB(RpIntersection*, RpCollisionTriangle* collTriangle, F32, void* data)
{
    TrackPolyData* tpoly = (TrackPolyData*)data;
    F32 currnear = tpoly->neardist;
    xVec3 currpt;
    S32 currvert, curredge;
    xVec3 xformVert[4], xformNorm;
    S32 i;

    xMat4x3ToWorld(&xformVert[0], tpoly->mat, (xVec3*)collTriangle->vertices[0]);
    xMat4x3ToWorld(&xformVert[1], tpoly->mat, (xVec3*)collTriangle->vertices[1]);
    xMat4x3ToWorld(&xformVert[2], tpoly->mat, (xVec3*)collTriangle->vertices[2]);
    xMat3x3RMulVec(&xformNorm, tpoly->mat, (xVec3*)&collTriangle->normal);

#if DEBUG || RELEASE
    if (sShowNearestTrack) {
        xDrawSetColor(g_WHITE);
        xDrawLine(xformVert[0].x, xformVert[0].y + 0.25f, xformVert[0].z, xformVert[1].x,
                  xformVert[1].y + 0.25f, xformVert[1].z);
        xDrawLine(xformVert[1].x, xformVert[1].y + 0.25f, xformVert[1].z, xformVert[2].x,
                  xformVert[2].y + 0.25f, xformVert[2].z);
        xDrawLine(xformVert[2].x, xformVert[2].y + 0.25f, xformVert[2].z, xformVert[0].x,
                  xformVert[0].y + 0.25f, xformVert[0].z);
    }
#endif

    F32 pdx[3], pdz[3], pcross[3];
    for (i = 0; i < 3; i++) {
        pdx[i] = tpoly->center.x - xformVert[i].x;
        pdz[i] = tpoly->center.z - xformVert[i].z;
    }
    pcross[0] = pdx[0] * pdz[1] - pdz[0] * pdx[1];
    pcross[1] = pdx[1] * pdz[2] - pdz[1] * pdx[2];
    pcross[2] = pdx[2] * pdz[0] - pdz[2] * pdx[0];
    if ((pcross[0] >= 0.0f && pcross[1] >= 0.0f && pcross[2] >= 0.0f) || (pcross[0] <= 0.0f && pcross[1] <= 0.0f && pcross[2] <= 0.0f)) {
        tpoly->neardist = 0.0f;
        tpoly->vert[0] = xformVert[0];
        tpoly->vert[1] = xformVert[1];
        tpoly->vert[2] = xformVert[2];
        tpoly->triIndex = collTriangle->index;
        tpoly->foundEnt = tpoly->testEnt;
        tpoly->norm = xformNorm;
        tpoly->minSpeed = tpoly->currMinSpeed;
        tpoly->normSpeed = tpoly->currNormSpeed;
        tpoly->maxSpeed = tpoly->currMaxSpeed;
#if DEBUG || RELEASE
        if (sShowNearestTrack) {
            DBprintf(DBML_DISP, "Nearest Track [%s]\n", xSTAssetName(tpoly->foundEnt->id));
        }
#endif
        return NULL;
    }

    F32 numer, denom, t, closedist2, testdist2;
    closedist2 = HUGE;
    xformVert[3] = xformVert[0];

    for (i = 0; i < 3; i++) {
        xVec3 edgevec, centvec;
        edgevec.x = xformVert[i + 1].x - xformVert[i].x;
        edgevec.y = xformVert[i + 1].y - xformVert[i].y;
        edgevec.z = xformVert[i + 1].z - xformVert[i].z;
        centvec.x = tpoly->center.x - xformVert[i].x;
        centvec.y = tpoly->center.y - xformVert[i].y;
        centvec.z = tpoly->center.z - xformVert[i].z;
        numer = v3dot(centvec., edgevec.);
        denom = xsqr(edgevec.x) + xsqr(edgevec.y) + xsqr(edgevec.z);
        if (denom < 0.000001f) {
            return collTriangle;
        }

        if (numer <= 0.0f) {
            testdist2 = xsqr(centvec.x) + xsqr(centvec.y) + xsqr(centvec.z);
            if (testdist2 < currnear) {
                currnear = testdist2;
                currpt = xformVert[i];
                currvert = i;
                curredge = -1;
            }
        } else if (numer < denom) {
            xVec3 testpt;
            t = numer / denom;
            testpt.x = xformVert[i].x + t * edgevec.x;
            testpt.y = xformVert[i].y + t * edgevec.y;
            testpt.z = xformVert[i].z + t * edgevec.z;
            testdist2 = xsqr(tpoly->center.x - testpt.x) + xsqr(tpoly->center.y - testpt.y) + xsqr(tpoly->center.z - testpt.z);
            if (testdist2 < currnear) {
                currnear = testdist2;
                currpt = testpt;
                currvert = -1;
                curredge = i;
            }
        }
    }

    if (currnear != tpoly->neardist) {
        tpoly->vert[0] = xformVert[0];
        tpoly->vert[1] = xformVert[1];
        tpoly->vert[2] = xformVert[2];
        tpoly->neardist = currnear;
        tpoly->nearpt = currpt;
        tpoly->nearvert = currvert;
        tpoly->nearedge = curredge;
        tpoly->triIndex = collTriangle->index;
        tpoly->foundEnt = tpoly->testEnt;
        tpoly->norm = xformNorm;
        tpoly->minSpeed = tpoly->currMinSpeed;
        tpoly->normSpeed = tpoly->currNormSpeed;
        tpoly->maxSpeed = tpoly->currMaxSpeed;
    }

#if DEBUG || RELEASE
    if (sShowNearestTrack) {
        DBprintf(DBML_DISP, "Nearest Track [%s]\n", xSTAssetName(tpoly->foundEnt->id));
    }
#endif

    return collTriangle;
}

static F32 det3x3top1(F32 m21, F32 m22, F32 m23, F32 m31, F32 m32, F32 m33)
{
    return m22 * m33 - m32 * m23 - m21 * m33 + m31 * m23 + m21 * m32 - m31 * m22;
}

void zRatBallPlayerDrive::SlideTrackUpdate()
{
    xCollis colltmp;
    xSphere collsph;
    xQCData qcd;
    RpIntersection isect;
    collsph.center = *(xVec3*)&player->model->Mat->pos;
    collsph.r = 2.0f * player->bound.sph.r;
    xQuickCullForSphere(&qcd, &collsph);

    xVec3* center;
    TrackPolyData tpoly;
    S32 triIndex;

    tpoly.neardist = HUGE;
    tpoly.triIndex = -1; triIndex = -1;
    tpoly.center = *(xVec3*)&player->model->Mat->pos;
    isect.type = rpINTERSECTSPHERE;
    isect.t.sphere.center = player->model->Mat->pos;
    isect.t.sphere.radius = 2.0f * player->bound.sph.r;
    center = (xVec3*)&isect.t.sphere.center;

    for (S32 iRaftTrack = 0; iRaftTrack < numTracks; iRaftTrack++) {
        zRaftTrack* curRaftTrack = trackList[iRaftTrack];
        if (!curRaftTrack->trackCount) {
            continue;
        }
        tpoly.currMinSpeed = curRaftTrack->asset->minSpeed;
        tpoly.currNormSpeed = curRaftTrack->asset->normSpeed;
        tpoly.currMaxSpeed = curRaftTrack->asset->maxSpeed;

        for (S32 i = 0; i < curRaftTrack->trackCount; i++) {
            xEnt* trackEnt = curRaftTrack->trackEnt[i];
            if (xQuickCullIsects(&qcd, &trackEnt->bound.qcd)) {
                colltmp.flags = 0;
                xSphereHitsBound(&collsph, &trackEnt->bound, &colltmp);
                if (colltmp.flags & k_HIT_IT) {
                    RwFrame* frame = RpAtomicGetFrame(trackEnt->model->Data);
                    frame->ltm = *trackEnt->model->Mat;

                    tpoly.mat = (xMat4x3*)trackEnt->model->Mat;
                    tpoly.testEnt = trackEnt;
                    tpoly.currMinSpeed = curRaftTrack->asset->minSpeed;
                    tpoly.currNormSpeed = curRaftTrack->asset->normSpeed;
                    tpoly.currMaxSpeed = curRaftTrack->asset->maxSpeed;
                    RpAtomicForAllIntersections(trackEnt->model->Data, &isect, nearestTrackCB,
                                                &tpoly);
                }
            }
        }
    }

    if (tpoly.neardist < 1.1f * player->bound.sph.r) {
        triIndex = tpoly.triIndex;
    }

    if (triIndex != -1) {
        RpGeometry* geom = RpAtomicGetGeometry(tpoly.foundEnt->model->Data);
        RpTriangle* tri = &RpGeometryGetTriangles(geom)[triIndex];
        RwTexCoords* tex = RpGeometryGetVertexTexCoords(geom, rwTEXTURECOORDINATEINDEX0);
        RwV3d* vert = RpMorphTargetGetVertices(RpGeometryGetMorphTarget(geom, 0));
        RwUInt16* triidx = tri->vertIndex;

        xVec3 transformedVert0, transformedVert1, transformedVert2;
        xMat4x3ToWorld(&transformedVert0, (xMat4x3*)tpoly.foundEnt->model->Mat, (xVec3*)&vert[triidx[0]]);
        xMat4x3ToWorld(&transformedVert1, (xMat4x3*)tpoly.foundEnt->model->Mat, (xVec3*)&vert[triidx[1]]);
        xMat4x3ToWorld(&transformedVert2, (xMat4x3*)tpoly.foundEnt->model->Mat,
                       (xVec3*)&vert[triidx[2]]);

        F32 denom = det3x3top1(transformedVert0.x, transformedVert1.x, transformedVert2.x,
                               transformedVert0.z, transformedVert1.z, transformedVert2.z);
        if (xabs(denom) >= EPSILON) {
            F32 vcenter = (-tex[triidx[0]].v * det3x3top1(center->x, transformedVert1.x, transformedVert2.x, center->z, transformedVert1.z, transformedVert2.z)
                           + -tex[triidx[1]].v * det3x3top1(transformedVert0.x, center->x, transformedVert2.x, transformedVert0.z, center->z, transformedVert2.z)
                           + -tex[triidx[2]].v * det3x3top1(transformedVert0.x, transformedVert1.x, center->x, transformedVert0.z, transformedVert1.z, center->z)) / denom;
            F32 dvdx = (-tex[triidx[0]].v * det3x3top1(center->x + 1.0f, transformedVert1.x, transformedVert2.x, center->z, transformedVert1.z, transformedVert2.z)
                        + -tex[triidx[1]].v * det3x3top1(transformedVert0.x, center->x + 1.0f, transformedVert2.x, transformedVert0.z, center->z, transformedVert2.z)
                        + -tex[triidx[2]].v * det3x3top1(transformedVert0.x, transformedVert1.x, center->x + 1.0f, transformedVert0.z, transformedVert1.z, center->z)) / denom;
            F32 dvdz = (-tex[triidx[0]].v * det3x3top1(center->x, transformedVert1.x, transformedVert2.x, center->z + 1.0f, transformedVert1.z, transformedVert2.z)
                        + -tex[triidx[1]].v * det3x3top1(transformedVert0.x, center->x, transformedVert2.x, transformedVert0.z, center->z + 1.0f, transformedVert2.z)
                        + -tex[triidx[2]].v * det3x3top1(transformedVert0.x, transformedVert1.x, center->x, transformedVert0.z, transformedVert1.z, center->z + 1.0f)) / denom;
            dvdx -= vcenter;
            dvdz -= vcenter;
            F32 mag = xsqrt(xsqr(dvdx) + xsqr(dvdz));
            if (mag >= EPSILON) {
                slideTrackDir.x = dvdx / mag;
                slideTrackDir.z = dvdz / mag;
                slideTrackSliding |= ZPLAYER_IS_TSLIDING;
                slideNotGroundedSinceSlide = true;
                xDrawSetColor(0, 0, 0);
                xDrawLine(center->x, center->y, center->z, center->x + 100.0f * dvdx, center->y, center->z + 100.0f * dvdz);
                slideNormal = tpoly.norm;
                slideMinSpeed = tpoly.minSpeed;
                slideNormSpeed = tpoly.normSpeed;
                slideMaxSpeed = tpoly.maxSpeed;
            }
        }
    } else {
        slideTrackDir.x = 0.0f;
        slideTrackDir.z = 0.0f;
        slideNormal = xVec3::m_Null;
    }

    tpoly.neardist = HUGE;
    tpoly.triIndex = -1; triIndex = -1;

    for (S32 iRaftTrack = 0; iRaftTrack < numTracks; iRaftTrack++) {
        zRaftTrack* curRaftTrack = trackList[iRaftTrack];
        for (S32 i = 0; i < curRaftTrack->fastTrackCount; i++) {
            xEnt* trackEnt = curRaftTrack->fastTrackEnt[i];
            if (xQuickCullIsects(&qcd, &trackEnt->bound.qcd)) {
                colltmp.flags = 0;
                xSphereHitsBound(&collsph, &trackEnt->bound, &colltmp);
                if (colltmp.flags & k_HIT_IT) {
                    RwFrame* frame = RpAtomicGetFrame(trackEnt->model->Data);
                    frame->ltm = *trackEnt->model->Mat;

                    tpoly.mat = (xMat4x3*)trackEnt->model->Mat;
                    tpoly.testEnt = trackEnt;
                    RpAtomicForAllIntersections(trackEnt->model->Data, &isect, nearestTrackCB,
                                                &tpoly);
                }
            }
        }
    }
    if (tpoly.neardist < 1.1f * player->bound.sph.r) {
        triIndex = tpoly.triIndex;
    }

    if (triIndex != -1)
        slideFastTrack = true;
    else
        slideFastTrack = false;
    fastTrack = slideFastTrack;
}
