#ifndef ZENTTRIGGER_H
#define ZENTTRIGGER_H

#include "zEnt.h"
#include "xEntDrive.h"
#include "xTriggerAsset.h"

class xCamTransition;

enum
{
    eEntTriggerTypeBox,
    eEntTriggerTypeSphere
};

struct zEntTrigger : zEnt
{
    struct JumpTriggerExtra
    {
        xPlane faces[4];
        S32 jumpFaces[4];
    };

    xBox triggerBox;
    U32 entered;
    union
    {
        xEntDrive drive;
        JumpTriggerExtra jumpTriggerExtra;
        xCamTransition* camTransition;
    };

    bool PointIntersects(const xVec3& chkPos) const;

    xTriggerAsset& Asset() const { return *(xTriggerAsset*)(asset + 1); }
};

inline xTriggerAsset& zEntTriggerAsset(const zEntTrigger& trig) { return trig.Asset(); }

bool zEntTriggerHitsSphere(const zEntTrigger& trig, const xSphere& o, const xVec3& dir);
bool xRayHitsTrigger(const xVec3& start, const xVec3& end, const xBox& b, bool& end_inside);
bool xRayHitsTrigger(const xVec3& start, const xVec3& end, const xVec3& dir, F32 dist, const xSphere& s, bool& end_inside);

class zSpecialTriggersTree
{
public:
    static S32 IntersectingSphere(const xVec3& pos, F32 radius, U16 triggerFilter, U16 entFilter, S32 maxTriggers, zEntTrigger** triggerList);
    static zEntTrigger* IntersectingSphere(const xVec3& pos, F32 radius, U16 triggerFilter, U16 entFilter);
    static bool xEntIntersectsJumpTrigger(const xEnt& ent, const zEntTrigger& trigger, xVec3& desiredMoveUnitDirection, xVec3& landingPos, const xEnt* humanPlayer, xVec3* jumpDirection);
    static void GetTolerance(zEntTrigger* trigger, F32& toleranceLow, F32& toleranceHigh);
};

#if DEBUG || RELEASE
void zEntTriggerDebugDraw(xBase* btrig);
void zEntTriggerDebugModeCB();
#endif

#endif
