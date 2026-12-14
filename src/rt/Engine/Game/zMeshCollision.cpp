#include "xCommon.h"
#include "zMeshCollision.h"

#include "xEnt.h"
#include "xNavigationMeshAsset.h"
#include "zMeshCircle.h"
#include "zMeshPosition.h"
#include "iDebug.h"

#include <string.h>

#define MAX_SUB_MESH_COUNT 3
// GUESSED NAMES
#define MAX_SUB_MESH_TRIANGLES 256
#define MAX_RECURSIVE_CALLS 64
#define MAX_SCENE_COLLISIONS 8
#define MAX_PENETRATIONS 5

static const F32 NO_MOVEMENT = 0.0001f;

struct CircleCollisionResults
{
    xVec2 testedDir;
    F32 dist;
    xVec2 contact;
    xVec2 normal;
};

#if RT_FIRST_PLAYABLE
class zMeshSweptCircle
#else
class zSweptCircle
#endif
{
public:
    xVec2 start;
    F32 radius;
    F32 dist;
    xVec2 dir;
    xVec2 end;
    xVec2 left;
    F32 curDist;
    bool hitSomething;
    U32 hitEdge;
    zMeshCircle* hitCircle;
    xVec2 contactPoint;
    xVec2 finalPosition;
    xVec2 hitNormal;

    void Prepare(const xVec2& start, F32 radius, const xVec2& dir, F32 dist);
    void Prepare(const xVec3& start, F32 radius, const xVec3& dir, F32 dist); // UNUSED
    void GetResults();
};

#if RT_FIRST_PLAYABLE
typedef zMeshSweptCircle zSweptCircle;
#endif

struct zMeshCollisionRecord
{
    xVec2 depenDir;
    F32 depenDist;
    zMeshCircle* penetratedCircle;
    U32 penetratedEdgeID;
};

static U32 gTriangleFlags[MAX_SUB_MESH_COUNT][MAX_SUB_MESH_TRIANGLES];
static U32 gCurrentFlagValue;
static S32 gRecursiveCallCount;

static void zMeshCollisionClearFlags()
{
    if (gCurrentFlagValue == 0xFFFFFFFF) {
        memset(gTriangleFlags, 0, sizeof(gTriangleFlags));
        gCurrentFlagValue = 1;
        return;
    }

    gCurrentFlagValue++;
}

static bool zMeshCollisionSweptCircleToPoint(zSweptCircle& sweptCircle, const xVec3& point, const xVec2& toStart, const xVec2& fallbackHitNormal)
{
    F32 startAlong = -sweptCircle.dir.dot(toStart);

    if (startAlong <= 0.0f) {
        return false;
    }

    F32 distAway = sweptCircle.left.dot(toStart);

    if (distAway <= -sweptCircle.radius || distAway >= sweptCircle.radius) {
        return false;
    }

    F32 distToStart2 = toStart.length2();

    if (distToStart2 <= xsqr(sweptCircle.radius)) {
        sweptCircle.hitSomething = true;
        sweptCircle.curDist = 0.0f;

        if (distToStart2 < 0.000001f) {
            sweptCircle.contactPoint.AddScale(point, fallbackHitNormal, 0.5f * -sweptCircle.radius);
        } else {
            sweptCircle.contactPoint.assign(point.x, point.z);
        }

        return true;
    }

    F32 backDist = sweptCircle.radius - xsqrt(xsqr(sweptCircle.radius) - xsqr(distAway) + EPSILON);

    if (startAlong < sweptCircle.curDist + sweptCircle.radius - backDist) {
        sweptCircle.curDist = startAlong + backDist - sweptCircle.radius;
        sweptCircle.hitSomething = true;

        sweptCircle.contactPoint.assign(point.x, point.z);

        return true;
    }

    return false;
}

static bool zMeshCollisionSweptCircleToMeshRecurse(zSweptCircle& sweptCircle, xNavigationMeshAsset* mesh, S32 subMeshIndex, S32 triangleIndex)
{
    gRecursiveCallCount++;

    if (gTriangleFlags[subMeshIndex][triangleIndex] == gCurrentFlagValue) {
        gRecursiveCallCount--;
        return false;
    }

    if (gRecursiveCallCount > MAX_RECURSIVE_CALLS) {
        iprintf("The function %s has be called more than %d times. This is bad as it will cause a Stack Overflow later on. We are totally screwed!\n", __FUNCTION__, MAX_RECURSIVE_CALLS);
        gRecursiveCallCount--;
        return false;
    }

    gTriangleFlags[subMeshIndex][triangleIndex] = gCurrentFlagValue;

    xNavigationMeshAssetSubMesh& subMesh = mesh->subMeshes[subMeshIndex];

    xNavigationMeshAssetSubMesh::Triangle& tri = subMesh.triangles[triangleIndex];

    xVec3* vertices[3];
    vertices[0] = &subMesh.vertices[tri.a];
    vertices[1] = &subMesh.vertices[tri.b];
    vertices[2] = &subMesh.vertices[tri.c];

    for (S32 v0 = 2, v1 = 0; v1 < 3; v0 = v1++) {
        S32 neighborTriangle = subMesh.GetNeighbor(triangleIndex, v0);

        if (neighborTriangle != NO_TRIANGLE) {
            if (gTriangleFlags[subMeshIndex][neighborTriangle] == gCurrentFlagValue) {
                continue;
            }
        }

        F32 edgeLength = vertices[v1]->DistanceXZ(*vertices[v0]);

        xVec2 edgeDir;
        edgeDir.ScaleDiff(*vertices[v1], *vertices[v0], 1.0f / edgeLength);

        xVec2 edgeNorm = { edgeDir.y, -edgeDir.x };

        xVec2 v0ToStart, v0ToEnd;
        v0ToStart.Sub(sweptCircle.start, *vertices[v0]);
        v0ToEnd.Sub(sweptCircle.end, *vertices[v0]);

        F32 startAbove = v0ToStart.dot(edgeNorm);
        F32 endAbove = v0ToEnd.dot(edgeNorm);

        if (startAbove + 0.0001f >= sweptCircle.radius && endAbove + 0.0001f >= sweptCircle.radius) {
            continue;
        }

        if (neighborTriangle != NO_TRIANGLE) {
            S32 neighborSubMesh = subMeshIndex;
            mesh->CheckSubMeshExits(neighborSubMesh, neighborTriangle);

            zMeshCollisionSweptCircleToMeshRecurse(sweptCircle, mesh, neighborSubMesh,
                                                   neighborTriangle);

            if (sweptCircle.curDist <= EPSILON) {
                gRecursiveCallCount--;
                return sweptCircle.hitSomething;
            }

            if (startAbove <= -sweptCircle.radius && endAbove <= -sweptCircle.radius) {
                gRecursiveCallCount--;
                return sweptCircle.hitSomething;
            }

            continue;
        }

        if (endAbove + 0.0001f >= startAbove) {
            continue;
        }

        if (startAbove < 0.0f) {
            continue;
        }

        F32 startAlong = v0ToStart.dot(edgeDir);
        F32 endAlong = v0ToEnd.dot(edgeDir);

        if (startAlong >= edgeLength + sweptCircle.radius && endAlong >= edgeLength + sweptCircle.radius) {
            continue;
        }

        if (startAlong <= -sweptCircle.radius && endAlong <= -sweptCircle.radius) {
            continue;
        }

        xVec2 v1ToStart;

        if (startAbove > sweptCircle.radius) {
            F32 percentDistTillTouchEdge = (startAbove - sweptCircle.radius) / (startAbove - endAbove + EPSILON);

            F32 touchAlong = percentDistTillTouchEdge * (endAlong - startAlong) + startAlong;

            if (touchAlong >= 0.0f && touchAlong <= edgeLength) {
                sweptCircle.curDist *= percentDistTillTouchEdge;

                sweptCircle.contactPoint.AddScale(*vertices[v0], edgeDir, touchAlong);

                sweptCircle.hitEdge = tri.vertex(v0) < tri.vertex(v1) ? (subMeshIndex << 16) | (tri.vertex(v0) << 8) | tri.vertex(v1) : (subMeshIndex << 16) | (tri.vertex(v1) << 8) | tri.vertex(v0);
                sweptCircle.hitCircle = NULL;

                sweptCircle.hitSomething = true;
            } else {
                if (touchAlong < 0.0f) {
                    zMeshCollisionSweptCircleToPoint(sweptCircle, *vertices[v0], v0ToStart, edgeNorm);
                } else {
                    v1ToStart.Sub(sweptCircle.start, *vertices[v1]);
                    zMeshCollisionSweptCircleToPoint(sweptCircle, *vertices[v1], v1ToStart,
                                                     edgeNorm);
                }

                if (sweptCircle.curDist <= 0.0f) {
                    gRecursiveCallCount--;
                    return sweptCircle.hitSomething;
                }
            }

            continue;
        }

        if (startAlong >= 0.0f && startAlong <= edgeLength) {
            sweptCircle.curDist = 0.0f;
            sweptCircle.hitSomething = true;

            sweptCircle.contactPoint.AddScale(*vertices[v0], edgeDir, startAlong);

            sweptCircle.hitEdge = tri.vertex(v0) < tri.vertex(v1) ? (subMeshIndex << 16) | (tri.vertex(v0) << 8) | tri.vertex(v1) : (subMeshIndex << 16) | (tri.vertex(v1) << 8) | tri.vertex(v0);
            sweptCircle.hitCircle = NULL;

            gRecursiveCallCount--;
            return true;
        }

        if (startAlong < 0.0f) {
            zMeshCollisionSweptCircleToPoint(sweptCircle, *vertices[v0], v0ToStart, edgeNorm);
        } else {
            v1ToStart.Sub(sweptCircle.start, *vertices[v1]);
            zMeshCollisionSweptCircleToPoint(sweptCircle, *vertices[v1], v1ToStart, edgeNorm);
        }

        if (sweptCircle.curDist <= 0.0f) {
            gRecursiveCallCount--;
            return sweptCircle.hitSomething;
        }
    }
    gRecursiveCallCount--;
    return sweptCircle.hitSomething;
}

bool zMeshCollisionSweptCircleToMesh(zSweptCircle& sweptCircle, zMeshPosition& meshPosition)
{
    xFAIL_RETURN_VALUE_IF_L(431, meshPosition.Valid() == false, false);

#if DEBUG
    xFAIL_RETURN_VALUE_IF_L(437, meshPosition.GetMesh()->numSubMeshes > MAX_SUB_MESH_COUNT, false);
#endif

    zMeshCollisionClearFlags();

    gRecursiveCallCount = 0;

    return zMeshCollisionSweptCircleToMeshRecurse(sweptCircle, meshPosition.GetMesh(), meshPosition.GetSubMeshIndex(), meshPosition.GetTriangleIndex());
}

bool zMeshCollisionSweptCircleToCircles(zSweptCircle& sweptCircle, zMeshCircle* nearbyCircles)
{
    xVec2 movementNormal = { -sweptCircle.dir.y, sweptCircle.dir.x };

    bool hitSomething = false;

    for (zMeshCircle* circle = nearbyCircles; circle != NULL; circle = circle->nextNearbyCircle) {
        xVec2 startToCenter;
        startToCenter.Sub(circle->GetCenter2(), sweptCircle.start);

        F32 distAway = xabs(movementNormal.dot(startToCenter));

        F32 combinedRadius = sweptCircle.radius + circle->GetRadius();

        if (distAway >= combinedRadius) {
            continue;
        }

        F32 distAlong = sweptCircle.dir.dot(startToCenter);

        if (distAlong <= 0.0001f) {
            continue;
        }

        F32 firstContactDist = xsqrt(xsqr(combinedRadius) - xsqr(distAway));

        if (firstContactDist >= distAlong) {
            sweptCircle.hitSomething = true;
            sweptCircle.hitCircle = circle;
            sweptCircle.hitEdge = 0;
            sweptCircle.curDist = 0.0f;

            sweptCircle.contactPoint.AddScale(sweptCircle.start, startToCenter,
                                              sweptCircle.radius / combinedRadius);

            return true;
        }

        if (sweptCircle.curDist < distAlong - firstContactDist) {
            continue;
        }

        sweptCircle.curDist = distAlong - firstContactDist;
        hitSomething = true;

        xVec2 end;
        end.AddScale(sweptCircle.start, sweptCircle.dir, sweptCircle.curDist);

        sweptCircle.contactPoint.Lerp(end, circle->GetCenter2(),
                                      sweptCircle.radius / combinedRadius);

        sweptCircle.hitCircle = circle;
        sweptCircle.hitEdge = 0;
    }

    if (hitSomething == true) {
        sweptCircle.hitSomething = true;

        return true;
    }

    return false;
}

static bool zMeshCollisionCheckNaiveResponseWorks(S32 stuckCollisions, CircleCollisionResults* sceneCollide, S32 depth, const xVec2& naiveResponse)
{
    for (S32 i = 1; i < stuckCollisions; i++) {
        if (naiveResponse.dot(sceneCollide[depth - i].normal) < 0.0f) {
            return false;
        }
    }

    return true;
}

static void zMeshCollisionComputeResponse(S32 stuckCollisions, CircleCollisionResults* sceneCollide, S32 depth, xVec2&, xVec2& remainingDpos)
{
    xVec2 naiveResponse;
    naiveResponse.AddScale(remainingDpos, sceneCollide[depth].normal,
                           -remainingDpos.dot(sceneCollide[depth].normal));

    if (stuckCollisions == 1) {
        remainingDpos = naiveResponse;
        return;
    }

    if (zMeshCollisionCheckNaiveResponseWorks(stuckCollisions, sceneCollide, depth, naiveResponse) == true) {
        remainingDpos = naiveResponse;
        return;
    }

    remainingDpos.assign(0.0f, 0.0f);
}

static bool zMeshCollisionFindShortestCollision(const xVec2& center, F32 radius, const xVec2& validDpos, const xVec2& dir, F32 dist, CircleCollisionResults& results, zMeshPosition& meshPosition, zMeshCircle* nearbyCircles)
{
    results.testedDir = dir;

    if (dist <= 0.000001f) {
        return false;
    }

    xVec2 start;
    start.Add(center, validDpos);

    zSweptCircle sweptCircle;
    sweptCircle.Prepare(start, radius, dir, dist);

    zMeshCollisionSweptCircleToCircles(sweptCircle, nearbyCircles);

    if (sweptCircle.curDist > 0.000001f) {
        zMeshCollisionSweptCircleToMesh(sweptCircle, meshPosition);
    }

    if (sweptCircle.hitSomething == false) {
        return false;
    }

    sweptCircle.GetResults();

    results.dist = sweptCircle.curDist;

    results.contact = sweptCircle.contactPoint;

    results.normal = sweptCircle.hitNormal;

    return true;
}

bool zMeshCollisionSweptCircleEnemies(zMeshPosition& meshPosition, F32 radius, const xVec2& desiredDpos, zMeshCircle* nearbyCircles)
{
    xFAIL_RETURN_VALUE_IF_L(688, meshPosition.Valid() == false, false);

    xVec2 validDpos = { 0.0f, 0.0f };

    xVec2 originalDesiredDir = desiredDpos;
    F32 remainingDist = originalDesiredDir.SafeNormalize();

    xVec2 currentDir = originalDesiredDir;
    F32 currentDist = remainingDist;

    xVec2 circleStart;
    meshPosition.GetPoint2D(circleStart);

    CircleCollisionResults sceneCollide[MAX_SCENE_COLLISIONS];

    S32 stuckCollisions = 0;

    S32 depth = 0;

    while (currentDist > NO_MOVEMENT && zMeshCollisionFindShortestCollision(circleStart, radius, validDpos, currentDir, currentDist, sceneCollide[depth], meshPosition, nearbyCircles) == true) {
        if (sceneCollide[depth].dist < 0.0f) sceneCollide[depth].dist = 0.0f; else if (sceneCollide[depth].dist > currentDist) sceneCollide[depth].dist = currentDist;

        validDpos.AddScale(currentDir, sceneCollide[depth].dist);

        if (depth >= MAX_SCENE_COLLISIONS - 1) {
            currentDist = 0.0f;

            break;
        }

        remainingDist *= 1.0f - sceneCollide[depth].dist / currentDist;

        xVec2 remainingDpos;
        remainingDpos.Scale(originalDesiredDir, remainingDist);

        if (sceneCollide[depth].dist > NO_MOVEMENT) {
            stuckCollisions = 1;
        } else {
            stuckCollisions++;
        }

        zMeshCollisionComputeResponse(stuckCollisions, sceneCollide, depth, currentDir,
                                      remainingDpos);

        currentDir = remainingDpos;
        currentDist = currentDir.SafeNormalize();

        xASSERT_L(768, currentDist <= remainingDist + NO_MOVEMENT);

        depth++;
    }

    validDpos.AddScale(currentDir, currentDist);

    xVec3 newPos = meshPosition.GetPoint();
    newPos.x += validDpos.x;
    newPos.z += validDpos.y;

    meshPosition.UpdatePositionAutoY(newPos);

    return meshPosition.Valid();
}

static bool zMeshCollisionSeenBefore(S32 subMeshIndex, S32 vert0Index, S32 vert1Index, zMeshCollisionRecord* previousCollisions, S32 numCollisions)
{
    U32 edgeID = vert0Index < vert1Index ? (subMeshIndex << 16) | (vert0Index << 8) | vert1Index : (subMeshIndex << 16) | (vert1Index << 8) | vert0Index;

    for (S32 i = 0; i < numCollisions; i++) {
        if (edgeID == previousCollisions[i].penetratedEdgeID) {
            return true;
        }
    }

    return false;
}

static void zMeshCollisionFillRecord(S32 subMeshIndex, S32 vert0Index, S32 vert1Index, const xVec2& depenDir, F32 depenDist, zMeshCollisionRecord& collision)
{
    collision.depenDir = depenDir;
    collision.depenDist = depenDist;

    collision.penetratedEdgeID = vert0Index < vert1Index ? (subMeshIndex << 16) | (vert0Index << 8) | vert1Index : (subMeshIndex << 16) | (vert1Index << 8) | vert0Index;

    collision.penetratedCircle = NULL;
}

static bool zMeshCollisionFindMeshPenetrationRecurse(const xVec3& center, F32 radius, xNavigationMeshAsset* mesh, S32 subMeshIndex, S32 triangleIndex, zMeshCollisionRecord* allCollisions, S32& collisionCount)
{
    if (gTriangleFlags[subMeshIndex][triangleIndex] == gCurrentFlagValue) {
        return false;
    }

    gTriangleFlags[subMeshIndex][triangleIndex] = gCurrentFlagValue;

    xNavigationMeshAssetSubMesh& subMesh = mesh->subMeshes[subMeshIndex];

    xNavigationMeshAssetSubMesh::Triangle& tri = subMesh.triangles[triangleIndex];

    xVec3* vertices[3];
    vertices[0] = &subMesh.vertices[tri.a];
    vertices[1] = &subMesh.vertices[tri.b];
    vertices[2] = &subMesh.vertices[tri.c];

    for (S32 v0 = 2, v1 = 0; v1 < 3; v0 = v1++) {
        S32 neighborTriangle = subMesh.GetNeighbor(triangleIndex, v0);

        if (neighborTriangle != NO_TRIANGLE) {
            if (gTriangleFlags[subMeshIndex][neighborTriangle] == gCurrentFlagValue) {
                continue;
            }
        } else {
            if (zMeshCollisionSeenBefore(subMeshIndex, tri.vertex(v0), tri.vertex(v1), allCollisions, collisionCount) == true) {
                continue;
            }
        }

        F32 edgeLength = vertices[v1]->DistanceXZ(*vertices[v0]);

        xVec2 edgeDir;
        edgeDir.ScaleDiff(*vertices[v1], *vertices[v0], 1.0f / edgeLength);

        xVec2 edgeNorm = { edgeDir.y, -edgeDir.x };

        xVec2 v0ToCenter;
        v0ToCenter.Sub(center, *vertices[v0]);

        F32 distAwayEdge = v0ToCenter.dot(edgeNorm);

        if (distAwayEdge + 0.004f >= radius) {
            continue;
        }

        if (neighborTriangle != NO_TRIANGLE) {
            S32 neighborSubMesh = subMeshIndex;
            mesh->CheckSubMeshExits(neighborSubMesh, neighborTriangle);

            if (zMeshCollisionFindMeshPenetrationRecurse(center, radius, mesh, neighborSubMesh, neighborTriangle, allCollisions, collisionCount) == true) {
                return true;
            }

            continue;
        }

        if (distAwayEdge < 0.0f) {
            return false;
        }

        F32 distAlongEdge = v0ToCenter.dot(edgeDir);

        if (distAlongEdge >= -0.005f && distAlongEdge <= edgeLength + 0.005f) {
            zMeshCollisionFillRecord(subMeshIndex, tri.vertex(v0), tri.vertex(v1), edgeNorm,
                                     radius - distAwayEdge, allCollisions[collisionCount]);

            collisionCount++;

            return true;
        }

        if (distAlongEdge < -radius || distAlongEdge > edgeLength + radius) {
            continue;
        }

        if (distAlongEdge < 0.0f) {
            F32 dist2 = v0ToCenter.length2();

            if (dist2 + 0.000016000002f < xsqr(radius)) {
                F32 dist = xsqrt(dist2);

                v0ToCenter.Scale(1.0f / dist);

                zMeshCollisionFillRecord(subMeshIndex, tri.vertex(v0), tri.vertex(v1), v0ToCenter,
                                         radius - dist, allCollisions[collisionCount]);

                collisionCount++;

                return true;
            }
        } else {
            xVec2 v1ToCenter;
            v1ToCenter.Sub(center, *vertices[v1]);

            F32 dist2 = v1ToCenter.length2();

            if (dist2 + 0.000016000002f < xsqr(radius)) {
                F32 dist = xsqrt(dist2);

                v1ToCenter.Scale(1.0f / dist);

                zMeshCollisionFillRecord(subMeshIndex, tri.vertex(v0), tri.vertex(v1), v1ToCenter,
                                         radius - dist, allCollisions[collisionCount]);

                collisionCount++;

                return true;
            }
        }
    }

    return false;
}

static bool zMeshCollisionFindMeshPenetration(const zMeshPosition& meshPosition, F32 radius, zMeshCollisionRecord* allCollisions, S32& collisionCount)
{
    xFAIL_RETURN_VALUE_IF_L(1041, meshPosition.Valid() == false, false);

#if DEBUG
    xFAIL_RETURN_VALUE_IF_L(1047, meshPosition.GetMesh()->numSubMeshes > MAX_SUB_MESH_COUNT, false);
#endif

    zMeshCollisionClearFlags();

    return zMeshCollisionFindMeshPenetrationRecurse(meshPosition.GetPoint(), radius, meshPosition.GetMesh(), meshPosition.GetSubMeshIndex(), meshPosition.GetTriangleIndex(), allCollisions, collisionCount);
}

static bool zMeshCollisionCirclesIntersecting(const xVec3& center1, F32 radius1, const xVec3& center2, F32 radius2)
{
    F32 distBetween2 = center1.Distance2(center2);

    F32 combinedRadius2 = radius1 + radius2;
    combinedRadius2 *= combinedRadius2;

    if (distBetween2 < combinedRadius2) {
        return true;
    }

    return false;
}

static bool zMeshCollisionSeenBefore(zMeshCircle* circle, zMeshCollisionRecord* previousCollisions, S32 numCollisions)
{
    for (S32 i = 0; i < numCollisions; i++) {
        if (circle == previousCollisions[i].penetratedCircle) {
            return true;
        }
    }

    return false;
}

static void zMeshCollisionFillRecord(const xVec3& center, F32 radius, zMeshCircle* hitCircle, zMeshCollisionRecord& record)
{
    xVec3 toCircle;
    toCircle.Sub(center, hitCircle->GetCenter());

    toCircle.y = 0.0f;

    F32 currentSeparation = xVec3NormalizeSafe(toCircle);

    if (currentSeparation == 0.0f) {
        toCircle.assign(1.0f, 0.0f, 0.0f);
    }

    record.depenDir.assign(toCircle.x, toCircle.z);

    record.depenDist = radius + hitCircle->GetRadius() - currentSeparation;
    record.penetratedCircle = hitCircle;
    record.penetratedEdgeID = 0;
}

static bool zMeshCollisionFindCirclePenetration(const xVec3& center, F32 radius, zMeshCircle* nearbyCircles, zMeshCollisionRecord* previousCollisions, S32& collisionCount, U32 filterBaseType)
{
    for (zMeshCircle* circle = nearbyCircles; circle != NULL; circle = circle->nextNearbyCircle) {
        if (circle->ownerEntity->baseType == filterBaseType) {
            continue;
        }

        if (zMeshCollisionCirclesIntersecting(center, radius, circle->GetCenter(), circle->GetRadius()) == false) {
            continue;
        }

        if (zMeshCollisionSeenBefore(circle, previousCollisions, collisionCount) == true) {
            continue;
        }

        zMeshCollisionFillRecord(center, radius, circle, previousCollisions[collisionCount]);

        collisionCount++;

        return true;
    }

    return false;
}

bool zMeshCollisionDepenetrateEnemies(zMeshPosition& meshPosition, F32 radius, zMeshCircle* nearbyCircles, U32 filterBaseType)
{
    xFAIL_RETURN_VALUE_IF_L(1174, meshPosition.Valid() == false, false);

    zMeshCollisionRecord allCollisions[MAX_PENETRATIONS];
    S32 collisionCount = 0;

    while (collisionCount < MAX_PENETRATIONS) {
        if (zMeshCollisionFindCirclePenetration(meshPosition.GetPoint(), radius, nearbyCircles, allCollisions, collisionCount, filterBaseType) || zMeshCollisionFindMeshPenetration(meshPosition, radius, allCollisions, collisionCount)) {
            xVec2 depenetration;
            depenetration.Scale(allCollisions[collisionCount - 1].depenDir,
                                allCollisions[collisionCount - 1].depenDist);

            zMeshCollisionSweptCircleEnemies(meshPosition, radius, depenetration, nearbyCircles);
        } else {
            return true;
        }
    }

    return true;
}

void zSweptCircle::Prepare(const xVec2& start, F32 radius, const xVec2& dir, F32 dist)
{
    this->start = start;
    this->radius = radius;
    this->dir = dir;
    this->dist = dist;

    left.assign(-this->dir.y, this->dir.x);

    end.AddScale(start, dir, dist);

    curDist = dist;

    hitSomething = false;
    hitEdge = 0;
    hitCircle = NULL;
}

void zSweptCircle::GetResults()
{
    finalPosition.AddScale(start, dir, curDist);

    if (hitSomething == true) {
        hitNormal.Sub(finalPosition, contactPoint);
        hitNormal.SafeNormalize();
    }
}
