#ifndef ZMESHNAVIGATION_H
#define ZMESHNAVIGATION_H

#include "xMath2.h"

struct xEnt;
struct xSphere;
struct xSweptSphere;
struct SphereCollisionResults;
class xNavigationMeshAsset;
class zMeshCircle;
class zMeshPosition;

class zMeshNavigationCommon
{
public:
    static void DetermineSteeringDirection(xEnt* entity, const zMeshCircle& entCircle, const xVec2& entDir, zMeshCircle& threatCircle, xVec2& resultDir, U32& threatClusterSize);
    static zMeshCircle* AvoidCircles(xEnt* entity, const zMeshPosition* meshPosition, const zMeshCircle& my_circle, const xVec2& dir, xVec2& newDir);
    static F32 Normalize(xVec3& v);
    static bool CombineTwoNormals(const xVec3& n1, const xVec3& n2, const xVec3& orig, xVec3& result);
    static bool CheckNaiveResponseWorks(S32 stuckCollisions, SphereCollisionResults* sceneCollide, S32 depth, const xVec3& naiveResponse);
    static bool CheckCombinationResponseWorks(S32 stuckCollisions, SphereCollisionResults* sceneCollide, S32 depth, S32 partner_offset, const xVec3& combinedResponse);
    static bool CollisionResponse(const xVec3&, const SphereCollisionResults& sceneCollide, xVec3& responseDPos);
    static void SweptSphereCollideComputeResponse(S32 stuckCollisions, SphereCollisionResults* sceneCollide, S32 depth, const xVec3& currentDir, xVec3& remainingDPos);
    static bool FindShortestCollision(xEnt& ent, xSweptSphere& sws, S32 penby);
    static bool FindShortestCollision(xEnt& ent, const xSphere& sphere, const xVec3& initialDisp, const xVec3& dir, F32 dist, SphereCollisionResults& results);
    static void SimpleSweptSphereCollide(xEnt& ent, const xSphere& sphere, const xVec3& initialDisp, xVec3& dpos);
};

bool zMeshNavigationFindRandomPosition(xNavigationMeshAsset* mesh, const xVec3& shellCenter, F32 innerRadius, F32 outerRadius, xVec3& pointOnMesh, U16 entFilter); // UNUSED
bool zMeshNavigationGetDirection(const zMeshPosition& start, const zMeshPosition& destination, F32 radius, xVec3& direction);

#if DEBUG || RELEASE
void zMeshNavigationAddTweaks();
#endif

#endif
