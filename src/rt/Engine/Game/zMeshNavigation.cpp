#include "xCommon.h"
#include "zMeshNavigation.h"

#include "xCollideSweptSphere.h"
#include "xColor.h"
#include "xDebugTweak.h"
#include "xDraw.h"
#include "xEntMotion.h"
#include "xEvent.h"
#include "xHud.h"
#include "xNavigationMeshAsset.h"
#include "zBase.h"
#include "zEvent.h"
#include "zGlobals.h"
#include "zMeshCircle.h"
#include "zMeshPosition.h"
#include "zNPCCommon.h"
#include "zPlayer.h"
#include "zScene.h"

#define MAX_COLLISION_DEPTH 8 // GUESSED NAME

namespace
{
    xTWEAKABLE F32 STEERING_FAKE_VELOCITY = 8.0f;
    xTWEAKABLE F32 STEERING_PUSHVEC_SCALE = 0.8f;
    xTWEAKABLE bool STEERING_DEBUG_RENDER = false;

    xVec2 GetMeshDirection(zMeshPosition& start, const zMeshPosition& destination, F32 radius, xVec2& leftNormal, xVec2& rightNormal)
    {
        xVec2 destinationPoint, startPoint;
        destination.GetPoint2D(destinationPoint);
        start.GetPoint2D(startPoint);

        xVec2 difference;
        difference.Sub(destinationPoint, startPoint);
        if (difference.length2() <= EPSILON) {
            return g_O2;
        }

        xVec2 portal[2];
        S32 portalSide = start.GetPortal(destination, portal, radius);
        if (portalSide == -1) {
            if (leftNormal.x || leftNormal.y) {
                xASSERT_L(76, rightNormal.x || rightNormal.y);

                if (destinationPoint.dot(rightNormal) < startPoint.dot(rightNormal)) {
                    xVec2 direction = { rightNormal.y, -rightNormal.x };
                    direction.normalize();
                    return direction;
                }

                if (destinationPoint.dot(leftNormal) < startPoint.dot(leftNormal)) {
                    xVec2 direction = { -leftNormal.y, leftNormal.x };
                    direction.normalize();
                    return direction;
                }
            }

            xVec2 direction = destinationPoint - startPoint;
            direction.normalize();
            return direction;
        }

        if (leftNormal.x || leftNormal.y) {
            xASSERT_L(103, rightNormal.x || rightNormal.y);

            if (portal[0].dot(rightNormal) < startPoint.dot(rightNormal)) {
                xVec2 direction = { rightNormal.y, -rightNormal.x };
                direction.normalize();
                return direction;
            }

            if (portal[1].dot(leftNormal) < startPoint.dot(leftNormal)) {
                xVec2 direction = { -leftNormal.y, leftNormal.x };
                direction.normalize();
                return direction;
            }

            if (portal[1].dot(rightNormal) > startPoint.dot(rightNormal)) {
                rightNormal.assign(-(portal[1].y - startPoint.y), portal[1].x - startPoint.x);
            }

            if (portal[0].dot(leftNormal) > startPoint.dot(leftNormal)) {
                leftNormal.assign(portal[0].y - startPoint.y, -(portal[0].x - startPoint.x));
            }
        } else {
            leftNormal.assign(portal[0].y - startPoint.y, -(portal[0].x - startPoint.x));
            rightNormal.assign(-(portal[1].y - startPoint.y), portal[1].x - startPoint.x);
        }
        start.AdvanceThroughPortal(portalSide);
        return GetMeshDirection(start, destination, radius, leftNormal, rightNormal);
    }

    xVec2 GetMeshDirection(const zMeshPosition& start, const zMeshPosition& destination, F32 radius)
    {
        zMeshPosition nonConstStart = start;
        xVec2 leftNormal = { 0.0f, 0.0f };
        xVec2 rightNormal = { 0.0f, 0.0f };
        return GetMeshDirection(nonConstStart, destination, radius, leftNormal, rightNormal);
    }
} // namespace

bool zMeshNavigationGetDirection(const zMeshPosition& start, const zMeshPosition& destination, F32 radius, xVec3& direction)
{
    xFAIL_RETURN_VALUE_IF_L(165, start.Valid() == false, false);
    xFAIL_RETURN_VALUE_IF_L(166, destination.Valid() == false, false);

    zMeshPosition bestDestination;
    destination.GetClosestPosition(bestDestination);

    xVec2 direction2D = GetMeshDirection(start, bestDestination, radius);

    direction.assign(direction2D.x, 0.0f, direction2D.y);
    return true;
}

// UNUSED (code from RotU GC)
bool zMeshNavigationFindRandomPosition(xNavigationMeshAsset* mesh, const xVec3& shellCenter, F32 innerRadius, F32 outerRadius, xVec3& pointOnMesh, U16 entFilter)
{
    xFAIL_RETURN_VALUE_IF(mesh == NULL, false);

    zMeshPosition centerMeshPosition;
    centerMeshPosition.FindAnyValidAutoY(shellCenter, entFilter, true);

    for (S32 i = 0; i < 10; i++) {
        F32 angle = 2.0f * M_PI * xurand();
        F32 rad = innerRadius + (outerRadius - innerRadius) * xurand();
        xVec3 testPoint;
        testPoint.x = shellCenter.x + rad * icos(angle);
        testPoint.y = shellCenter.y;
        testPoint.z = shellCenter.z + rad * isin(angle);
        if (centerMeshPosition.QuickCanMoveToPoint(testPoint) == true) {
            pointOnMesh = testPoint;
            return true;
        }
    }

    return true;
}

#if DEBUG || RELEASE
void zMeshNavigationAddTweaks()
{
    xTWEAK_BOOL("Object Avoidance|Debug Render", &STEERING_DEBUG_RENDER, NULL, NULL, 0);
    xTWEAK("Object Avoidance|Velocity", &STEERING_FAKE_VELOCITY, 0.0f, 100.0f, NULL, NULL, 0);
    xTWEAK("Object Avoidance|PushVec Scale", &STEERING_PUSHVEC_SCALE, 0.0f, 100.0f, NULL, NULL, 0);
}
#endif

void zMeshNavigationCommon::DetermineSteeringDirection(xEnt* entity, const zMeshCircle& entCircle, const xVec2& entDir, zMeshCircle& threatCircle, xVec2& resultDir, U32& threatClusterSize)
{
    xVec3 threatPos = threatCircle.GetCenter();
    xVec3 entPos = entCircle.GetCenter();

    zMeshCircle* danglingList = threatCircle.GetMesh()->GetNearbyCircles(threatPos, threatCircle.GetRadius(), STEERING_FAKE_VELOCITY, threatCircle.ownerEntity, entity, 0xF);
    zMeshCircle* clusterList = &threatCircle;
    clusterList->nextNearbyCircle = NULL;
    zMeshCircle* endOfClusterList = clusterList;
    zMeshCircle* circleToCheck = clusterList;
    while (circleToCheck) {
        zMeshCircle* currentDanglingCircle = danglingList;
        zMeshCircle* prevDanglingCircle = NULL;
        while (currentDanglingCircle) {
            zMeshCircle* nextDanglingCircle = currentDanglingCircle->nextNearbyCircle;
            xVec3 pos1 = circleToCheck->GetCenter();
            xVec3 pos2 = currentDanglingCircle->GetCenter();
            xVec3 diff;
            diff.Sub(pos1, pos2);
            F32 noIntersectDist2 = entCircle.GetRadius() + currentDanglingCircle->GetRadius() + circleToCheck->GetRadius();
            noIntersectDist2 *= noIntersectDist2;
            if (diff.length2() < noIntersectDist2) {
                if (prevDanglingCircle)
                    prevDanglingCircle->nextNearbyCircle = nextDanglingCircle;
                else
                    danglingList = nextDanglingCircle;

                endOfClusterList->nextNearbyCircle = currentDanglingCircle;
                endOfClusterList = currentDanglingCircle;
                endOfClusterList->nextNearbyCircle = NULL;
            } else {
                prevDanglingCircle = currentDanglingCircle;
            }
            currentDanglingCircle = nextDanglingCircle;
        }
        circleToCheck = circleToCheck->nextNearbyCircle;
    }

#if DEBUG || RELEASE
    if (STEERING_DEBUG_RENDER) {
        zMeshCircle* curr = clusterList;
        xDrawSetColor(g_BLUE);
        while (curr) {
            xDrawCircle(&curr->center, curr->GetRadius() + 0.1f, 12);
            curr = curr->nextNearbyCircle;
        }
    }
#endif

    xVec2 normalDir = { entDir.y, -entDir.x };
    xVec2 entPos2D = entCircle.GetCenter2();

    threatClusterSize = 1; zMeshCircle* curr = clusterList;
    S32 weight = 0;
    while (curr) {
        xVec2 currPos2D = curr->GetCenter2();
        xVec2 toCurr = currPos2D - entPos2D;

        if (toCurr.dot(normalDir) >= 0.0f)
            weight++;
        else
            weight--;

        threatClusterSize++;
        curr = curr->nextNearbyCircle;
    }

    if (weight < 0)
        xVec2Copy(&resultDir, &normalDir);
    else
        xVec2Inv(&resultDir, &normalDir);
}

zMeshCircle* zMeshNavigationCommon::AvoidCircles(xEnt* entity, const zMeshPosition* meshPosition, const zMeshCircle& my_circle, const xVec2& dir, xVec2& newDir)
{
    xVec2 resultDir;
    xASSERT_L(323, meshPosition && meshPosition->Valid());
    if (!meshPosition || !meshPosition->Valid()) {
        xVec2Copy(&newDir, &dir);
        return NULL;
    }

    xVec3 myPos3D = meshPosition->GetPoint();
    xVec2 myPos2D;
    meshPosition->GetPoint2D(myPos2D);

    zMeshCircle* threatCircle = NULL;
    F32 threatCheckDist;
    xVec2 threatPerpVec, threatParalVec;
    zMeshCircle* nearbyCircles = meshPosition->GetMesh()->GetNearbyCircles(entity->frame->mat.pos, my_circle.radius, STEERING_FAKE_VELOCITY, entity, entity, 0xF);

    F32 minDist2 = HUGE;
    for (zMeshCircle* currentCircle = nearbyCircles; currentCircle; currentCircle = currentCircle->nextNearbyCircle) {
#if DEBUG || RELEASE
        if (STEERING_DEBUG_RENDER) {
            xVec3 hisCenter = currentCircle->GetCenter();
            xDrawSetColor(g_GREEN);
            xDrawCircle(&hisCenter, currentCircle->GetRadius(), 16);
        }
#endif

        xVec2 targetPos = currentCircle->GetCenter2();
        xVec2 toTarget;
        xVec2Sub(&toTarget, &targetPos, &myPos2D);
        F32 theDot = toTarget.dot(dir);
        if (theDot < 1e-38f) {
            continue;
        }
        xVec2 closestPt, perpVec;
        closestPt = dir * theDot + myPos2D;
        perpVec = closestPt - targetPos;

#if DEBUG || RELEASE
        if (STEERING_DEBUG_RENDER) {
            xDrawSetColor(g_PINK);
            xDrawLine(targetPos.x, myPos3D.y, targetPos.y, closestPt.x, myPos3D.y, closestPt.y);
        }
#endif

        F32 checkLength = currentCircle->GetRadius() + my_circle.GetRadius();
        if (perpVec.length2() > xsqr(checkLength)) {
            continue;
        }

        F32 targetDist = toTarget.length2();
        if (targetDist < minDist2) {
            minDist2 = targetDist;
            threatCircle = currentCircle;
            xVec2Copy(&threatPerpVec, &perpVec);
            threatParalVec = dir * theDot;
            threatCheckDist = checkLength;
        }
    }

#if DEBUG || RELEASE
    if (STEERING_DEBUG_RENDER) {
        xVec3 myCenter = my_circle.GetCenter();
        xDrawSetColor(g_YELLOW);
        xDrawCircle(&myCenter, my_circle.GetRadius(), 16);
        xDrawSetColor(g_BLUE);
        xDrawLine(myCenter.x, myCenter.y, myCenter.z, myCenter.x + 10.0f * dir.x, myCenter.y, myCenter.z + 10.0f * dir.y);
    }
#endif
    if (threatCircle) {
#if DEBUG || RELEASE
        if (STEERING_DEBUG_RENDER) {
            xVec3 tcenter = threatCircle->GetCenter();
            xDrawSetColor(g_RED);
            xDrawCircle(&tcenter, threatCircle->GetRadius(), 16);
        }
#endif

        if (entity->baseType == eBaseTypeNPC) {
            if (threatCircle->ownerEntity->miscflags & 0x80) {
                if (threatCircle->center.Distance2(my_circle.GetCenter()) <= xsqr(5.0f)) {
                    zEntEvent(NULL, 0, entity, eEventNPCAttackWidgetSmashMe, NULL, threatCircle->ownerEntity, threatCircle->ownerEntity->id);
                }

                xVec2Copy(&newDir, &dir);
                return threatCircle;
            }
        }

        xVec2 pushVec2D, pushDir2D;
        F32 length = threatPerpVec.length();
        F32 scale = ((threatCheckDist - length) + 0.1f) * (10.0f - MIN(10.0f, threatParalVec.length())) / 10.0f;

        U32 threatClusterSize;
        DetermineSteeringDirection(entity, my_circle, dir, *threatCircle, pushDir2D, threatClusterSize);
        scale *= STEERING_PUSHVEC_SCALE * threatClusterSize;

        if (entity->baseType == eBaseTypePlayer) {
            scale *= 0.4f;
        }
#if DEBUG || RELEASE
        if (STEERING_DEBUG_RENDER) {
            xVec3 myCenter = my_circle.GetCenter();
            xVec3 pushDir3D = { pushDir2D.x, 0.0f, pushDir2D.y };
            xDrawSetColor(g_RED);
            xDrawArrow(&myCenter, &pushDir3D, false, 5.0f);
        }
#endif

        pushVec2D = pushDir2D * scale;
        resultDir = dir + pushVec2D;
        resultDir.safe_normalize(dir);
        xVec2Copy(&newDir, &resultDir);
    } else {
        xVec2Copy(&newDir, &dir);
    }
    return threatCircle;
}

F32 zMeshNavigationCommon::Normalize(xVec3& v)
{
    F32 len2 = v.length2();

    if (len2 < 0.000001f) {
        return 0.0f;
    }

    F32 length = xsqrt(len2);

    xVec3ScaleC(v, 1.0f / length);

    return length;
}

bool zMeshNavigationCommon::CombineTwoNormals(const xVec3& n1, const xVec3& n2, const xVec3& orig, xVec3& result)
{
    xVec3 cross;
    cross.cross(n1, n2);

    if (Normalize(cross) == 0.0f) {
        xVec3Init(result, 0.0f, 0.0f, 0.0f);
        return false;
    }

    xVec3SMul(result, cross, cross.dot(orig));
    return true;
}

bool zMeshNavigationCommon::CheckNaiveResponseWorks(S32 stuckCollisions, SphereCollisionResults* sceneCollide, S32 depth, const xVec3& naiveResponse)
{
    for (S32 i = 1; i < stuckCollisions; i++) {
        if (naiveResponse.dot(sceneCollide[depth - i].normal) < 0.0f) {
            return false;
        }
    }

    return true;
}

bool zMeshNavigationCommon::CheckCombinationResponseWorks(S32 stuckCollisions, SphereCollisionResults* sceneCollide, S32 depth, S32 partner_offset, const xVec3& combinedResponse)
{
    S32 i;
    for (i = 1; i < partner_offset; i++) {
        if (combinedResponse.dot(sceneCollide[depth - i].normal) < 0.0f) {
            return false;
        }
    }

    for (i = partner_offset + 1; i < stuckCollisions; i++) {
        if (combinedResponse.dot(sceneCollide[depth - i].normal) < 0.0f) {
            return false;
        }
    }

    return true;
}

bool zMeshNavigationCommon::CollisionResponse(const xVec3&, const SphereCollisionResults& sceneCollide, xVec3& responseDPos)
{
    responseDPos.AddScale(sceneCollide.normal, -responseDPos.dot(sceneCollide.normal));
    return true;
}

void zMeshNavigationCommon::SweptSphereCollideComputeResponse(S32 stuckCollisions, SphereCollisionResults* sceneCollide, S32 depth, const xVec3& currentDir, xVec3& remainingDPos)
{
    xVec3 naiveResponse = remainingDPos;
    if (!CollisionResponse(currentDir, sceneCollide[depth], naiveResponse)) {
        return;
    }

    if (stuckCollisions == 1) {
        remainingDPos = naiveResponse;
        return;
    }

    if (CheckNaiveResponseWorks(stuckCollisions, sceneCollide, depth, naiveResponse) == true) {
        remainingDPos = naiveResponse;
        return;
    }

    if (stuckCollisions == 2) {
        CombineTwoNormals(sceneCollide[depth].normal, sceneCollide[depth - 1].normal, remainingDPos, remainingDPos);
        return;
    }

    for (S32 partner_offset = 1; partner_offset < stuckCollisions; partner_offset++) {
        xVec3 combination;
        if (CombineTwoNormals(sceneCollide[depth].normal, sceneCollide[depth - partner_offset].normal, remainingDPos, combination))
            if (CheckCombinationResponseWorks(stuckCollisions, sceneCollide, depth, partner_offset, combination) == true) {
                remainingDPos = combination;
                return;
            }
    }

    xVec3Init(remainingDPos, 0.0f, 0.0f, 0.0f);
}

bool zMeshNavigationCommon::FindShortestCollision(xEnt& ent, xSweptSphere& sws, S32 penby)
{
    bool hit = false;
    F32 lastHitDist = sws.curdist;
    bool hitSomething;
    U8 collisionType = k_XENT_COLLTYPE_NPC;
    hitSomething = false;

    if (ent.baseType == eBaseTypePlayer) {
        collisionType |= k_XENT_COLLTYPE_INHIBIT;
        hitSomething = xSweptSphereToStatDyn(&sws, xglobals->sceneCur, &ent, collisionType, penby) != 0;
    }
    else if (ent.baseType == eBaseTypeNPC) {
        zNPC::zNPCCommon& npc = (zNPC::zNPCCommon&)ent;
        bool checkGoo = npc.inSlowEnemyCollisionVolume && globals.sceneCur->sceneID == IDTAG('M','T','0','1');
        hitSomething = xNPCSweptSphereToStatDyn(&sws, xglobals->sceneCur, &ent, collisionType, penby, checkGoo) != 0;
    }

    if (lastHitDist > EPSILON && hitSomething) {
        hit = true;
        if (sws.curdist < 0.0f) {
            sws.curdist = 0.0f;
        }
        lastHitDist = sws.curdist;
    }

    if (lastHitDist > EPSILON && xSweptSphereToEnv(&sws, xglobals->sceneCur->env)) {
        hit = true;
        if (sws.curdist < lastHitDist) {
            lastHitDist = sws.curdist;
        }
    }

    if (ent.baseType == eBaseTypePlayer) {
        if (lastHitDist > EPSILON && xSweptSphereToPlayer(&sws, xglobals->sceneCur, &ent, k_XENT_COLLTYPE_NPC, penby)) {
            hit = true;
            if (sws.curdist < 0.0f) {
                sws.curdist = 0.0f;
            }
            if (sws.curdist < lastHitDist) {
                lastHitDist = sws.curdist;
            }
        }
    }

    return hit;
}

bool zMeshNavigationCommon::FindShortestCollision(xEnt& ent, const xSphere& sphere, const xVec3& initialDisp, const xVec3& dir, F32 dist, SphereCollisionResults& results)
{
    results.tested_dir = dir;

    results.collisionFlags = 0;
    if (dist < 0.000001f) {
        return false;
    }

    xVec3 start;
    xVec3Add(start, sphere.center, initialDisp);

    xSweptSphere bestSweptSphere;
    xSweptSpherePrepare(bestSweptSphere, start, dir, dist, sphere.r, 0);

    U8 penby = k_XENT_COLLTYPE_PC | k_XENT_COLLTYPE_DYN;
    if (ent.baseType == eBaseTypePlayer) {
        penby |= k_XENT_COLLTYPE_INHIBIT;
    }

    if (FindShortestCollision(ent, bestSweptSphere, penby)) {
        results.sphereIndex = 0;

        results.collidingSphereRadius = sphere.r;
        dist = bestSweptSphere.curdist;
        results.collisionFlags = 0;
        results.dist = dist;
        results.jsp = bestSweptSphere.jsp;
        results.bspTriangle = bestSweptSphere.bspTriangle;
        results.hitTriangleType = bestSweptSphere.type;
        results.triPlane = bestSweptSphere.tri_plane;

        results.collidingSphereRadius = sphere.r;

        xSweptSphereGetResults(&bestSweptSphere);

        results.contact = bestSweptSphere.worldContact;

        results.normal = bestSweptSphere.worldNormal;

        results.oid = bestSweptSphere.oid;
        results.optr = bestSweptSphere.optr;
        results.mptr = bestSweptSphere.mptr;

        return true;
    }

    return false;
}

void zMeshNavigationCommon::SimpleSweptSphereCollide(xEnt& ent, const xSphere& sphere, const xVec3& initialDisp, xVec3& dpos)
{
    xVec3 validDPos = { 0.0f, 0.0f, 0.0f };

    xVec3 fullInitialDisp = initialDisp;

    xVec3 originalDesiredDir = dpos;
    F32 remainingDist = Normalize(originalDesiredDir);

    xVec3 currentDir = originalDesiredDir;
    F32 currentDist = remainingDist;

    SphereCollisionResults sceneCollide[MAX_COLLISION_DEPTH];

    S32 stuckCollisions = 0;

    S32 depth = 0;
    for (; currentDist > 0.0001f && FindShortestCollision(ent, sphere, fullInitialDisp, currentDir, currentDist, sceneCollide[depth]) == true;) {
        if (sceneCollide[depth].dist < 0.0f) sceneCollide[depth].dist = 0.0f; else if (sceneCollide[depth].dist > currentDist) sceneCollide[depth].dist = currentDist;

        validDPos.AddScale(currentDir, sceneCollide[depth].dist);

        if (depth >= MAX_COLLISION_DEPTH - 1) {
            dpos = validDPos;
            return;
        }

        remainingDist *= 1.0f - sceneCollide[depth].dist / currentDist;

        xVec3 remainingDPos;
        xVec3SMul(remainingDPos, originalDesiredDir, remainingDist);

        if (sceneCollide[depth].dist > 0.0001f) {
            stuckCollisions = 1;
        } else {
            stuckCollisions++;
        }

        SweptSphereCollideComputeResponse(stuckCollisions, sceneCollide, depth, currentDir,
                                          remainingDPos);

        currentDir = remainingDPos;
        currentDist = Normalize(currentDir);
        xASSERT_FMT_L(994, currentDist < 1000.0f, "currentDist is too large. This probably means there has been an error. Possibly an unnormalized normal caused this");

        xVec3Add(fullInitialDisp, initialDisp, validDPos);
        depth++;
    }

    dpos.AddScale(validDPos, currentDir, currentDist);
}
