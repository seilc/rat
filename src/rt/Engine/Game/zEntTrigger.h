#ifndef ZENTTRIGGER_H
#define ZENTTRIGGER_H

#include "zEnt.h"
#include "xEntDrive.h"
#include "xSpacePartitionTree.h"
#include "xTriggerAsset.h"

class xCamTransition;

#define MAX_FACES 4

enum
{
    eEntTriggerTypeBox,
    // GUESSED NAMES
    eEntTriggerTypeSphere,
    eEntTriggerTypeCylinder,
    eEntTriggerTypeCircle,
    eEntTriggerTypeQuad,
    eEntTriggerTypeRect
};

// zEntTrigger::entered
// GUESSED NAMES
#define k_ZENTTRIGGER_ENTERED_ANY 0x1
#define k_ZENTTRIGGER_ENTERED_CAMERA 0x4
#define k_ZENTTRIGGER_ENTERED_MRI 0x8
#define k_ZENTTRIGGER_ENTERED_FROZONE 0x10
#define k_ZENTTRIGGER_ENTERED_CAMERATARGET 0x20

struct zEntTrigger : zEnt
{
    struct JumpTriggerExtra
    {
        xPlane faces[MAX_FACES];
        S32 jumpFaces[MAX_FACES];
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

void zEntTriggerSceneEnter();
void zEntTriggerSceneExit();
void zEntTriggerInit(void* ent, void* asset);
void zEntTriggerInit(zEntTrigger* ent, xEntAsset* asset);
void zEntTriggerUpdate(zEntTrigger* trig, xScene* sc, F32 dt);
void zEntTriggerEventCB(xBase* from, xBase* to, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32 toParamWidgetID);
void zEntTriggerSave(zEntTrigger* ent, xSerial* s);
void zEntTriggerLoad(zEntTrigger* ent, xSerial* s);
void zEntTriggerReset(zEntTrigger* ent);
bool zEntTriggerHitsSphere(const zEntTrigger& trig, const xSphere& o, const xVec3& dir);
#if DEBUG || RELEASE
void zEntTriggerDMDrawthem();
void zEntTriggerDebugModeCB();
void zEntTriggerDebugDraw(xBase* btrig);
#endif
bool xRayHitsTrigger(const xVec3& start, const xVec3& end, const xBox& b, bool& end_inside);
bool xRayHitsTrigger(const xVec3& start, const xVec3& end, const xVec3& dir, F32, const xSphere& s, bool& end_inside);

class zSpecialTriggersTree
{
public:
    static xSpacePartitionTree2D SpecialTriggersTree;

    static void UpdateMinMax(zEntTrigger* trigger, F32& min, F32& max);
    static void SceneEnter();
    static S32 IntersectingSphere(const xVec3& pos, F32 radius, U16 triggerFilter, U16 entFilter, S32 maxTriggers, zEntTrigger** triggerList);
    static zEntTrigger* IntersectingSphere(const xVec3& pos, F32 radius, U16 triggerFilter, U16 entFilter);
    static bool xEntIntersectsJumpTrigger(const xEnt& ent, const zEntTrigger& trigger, xVec3& desiredMoveUnitDirection, xVec3& landingPos, const xEnt* humanPlayer, xVec3* jumpDirection);
    static void CheckAgainstEnt(const zEntTrigger& trigger, const xEnt& humanPlayer, S32 closeFace, xVec3& landingPos, xVec3* jumpDirection);
    static void GetTolerance(zEntTrigger* trigger, F32& toleranceLow, F32& toleranceHigh);
};

#endif
