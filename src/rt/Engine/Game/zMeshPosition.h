#ifndef ZMESHPOSITION_H
#define ZMESHPOSITION_H

#include "xMath2.h"
#include "xVec3.h"

struct xEnt;
class xNavigationMeshAsset;

class zMeshPosition
{
    xNavigationMeshAsset* mesh;
    S32 currentSubMesh;
    S32 currentTriangle;
    xVec3 currentPosition;

public:
    zMeshPosition();
    zMeshPosition(xNavigationMeshAsset* mesh, S32 subMeshIndex, S32 triangleIndex, const xVec3& position); // UNUSED

    void Invalidate();
    const xVec3& GetVertex(S32 side) const; // UNUSED
    xVec2 GetVertex2D(S32 side) const; // UNUSED
    bool CheckIntegrity() const;
    bool Valid() const;
    bool IsMeshEnabled() const;
    S32 GetPortal(const zMeshPosition& destination, xVec2* portal, F32 radius) const;
    S32 GetPortal(const zMeshPosition& destination, xVec3* portal, F32 radius) const;
    void SetPoint(const xVec3& newPoint); // UNUSED
    static void GetClosestPosition(const xVec3& pos, zMeshPosition& result);
    void GetClosestPosition(zMeshPosition& result) const;
    void CorrectHeight();
    void AdvanceThroughPortal(S32 side);
    void AdvanceThroughPortal(S32 side, const xVec3& newPos); // UNUSED
    U32 GetEdgeID(S32 side) const; // UNUSED
    bool UpdatePositionAutoY(const xVec3& newPos, U16 entFilter = 0x400);
    bool UpdatePositionAutoY(const xVec3& newPos, const xEnt& ent);
    bool SwitchNavMesh(F32 triggerSearchRadius, U16 triggerEntFilter, bool findClosestValid); // UNUSED
    bool UpdatePosition(const xVec3& newPos, const F32* overrideYLow, const F32* overrideYHigh);
    bool CheckInTriangle(const xVec3& position, S32 subMesh, S32 triangle, const F32* overrideYLow, const F32* overrideYHigh);
    bool FindAnyValid(const xVec3& position, const F32* yLow, const F32* yHigh, bool findClosestValid);
    bool FindAnyValidAutoY(const xVec3& position, U16 entFilter, bool findClosestValid);
    bool FindAnyValid(const xVec3& position, const F32* overrideYLow, const F32* overrideYHigh);
    bool CheckCrossEdge(const xVec3* v0, const xVec3* v1, const xVec3& startPos, const xVec3& endPos);
    bool FindNeighborOnPath(const xVec3& startPos, const xVec3& endPos, S32 subMeshIndex, S32 triangle, S32& neighborTriangle);
    bool QuickCanMoveToPoint(const xVec3& position); // UNUSED

    bool InSameTriangle(const zMeshPosition& meshPos) const
    {
        return mesh == meshPos.mesh && currentSubMesh == meshPos.currentSubMesh && currentTriangle == meshPos.currentTriangle;
    }

    xNavigationMeshAsset* GetMesh() const { return mesh; }

    S32 GetTriangleIndex() const { return currentTriangle; }

    S32 GetSubMeshIndex() const { return currentSubMesh; }

    const xVec3& GetPoint() const { return currentPosition; }

    void GetPoint2D(xVec2& position) const
    {
        position.x = currentPosition.x;
        position.y = currentPosition.z;
    }
};

#endif
