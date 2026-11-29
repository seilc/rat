#ifndef ZMESHCOLLISION_H
#define ZMESHCOLLISION_H

#include "xMath2.h"

struct xEntCollis;
class zMeshCircle;
class zMeshPosition;
#if RT_FIRST_PLAYABLE
class zMeshSweptCircle;
#else
class zSweptCircle;
#endif

#if RT_FIRST_PLAYABLE
bool zMeshCollisionSweptCircleToMesh(zMeshSweptCircle& sweptCircle, zMeshPosition& meshPosition);
bool zMeshCollisionSweptCircleToCircles(zMeshSweptCircle& sweptCircle, zMeshCircle* nearbyCircles);
#else
bool zMeshCollisionSweptCircleToMesh(zSweptCircle& sweptCircle, zMeshPosition& meshPosition);
bool zMeshCollisionSweptCircleToCircles(zSweptCircle& sweptCircle, zMeshCircle* nearbyCircles);
#endif
bool zMeshCollisionSweptCircleEnemies(zMeshPosition& meshPosition, F32 radius, const xVec2& desiredDpos, zMeshCircle* nearbyCircles);
bool zMeshCollisionDepenetrateEnemies(zMeshPosition& meshPosition, F32 radius, zMeshCircle* nearbyCircles, U32 filterBaseType);
void zMeshCollisionFindEdgePenetrations(const zMeshPosition& meshPosition, F32 radius, xEntCollis* collis); // UNUSED

#endif
