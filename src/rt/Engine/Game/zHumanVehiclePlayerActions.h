#ifndef ZHUMANVEHICLEPLAYERACTIONS_H
#define ZHUMANVEHICLEPLAYERACTIONS_H

#include "zHumanVehiclePlayer.h"

static const U32 MAX_JSP_COLLISIONS = 6;
static const U32 MAX_OBJECT_COLLISIONS = 12;
static const U32 MAX_COLLISIONS = MAX_JSP_COLLISIONS + MAX_OBJECT_COLLISIONS;
static const S32 NUM_BOUNDS = 5;

#define NUM_DRIVE_SURFACES ((U32)4) // GUESSED NAME

// zHumanVehiclePlayerDrive::collisionUserFlags
static const U32 zCOLLISION_NEEDS_REFLECTION = 0x1;
static const U32 zCOLLISION_NEEDS_DEPEN_OUTER_BOUND = 0x2;
static const U32 zCOLLISION_NEEDS_DEPEN_INNER_BOUND = 0x4;
static const U32 zCOLLISION_NPC = 0x8;
static const U32 zCOLLISION_DST = 0x10;
static const U32 zCOLLISION_REFLECT_Y = 0x20;

enum eCollisionType
{
    eCollisionTypeHeadOn,
    eCollisionTypeSideKnock,
    eCollisionTypeDamage
};

class zHumanVehiclePlayerDrive : public zPlayerAction
{
public:
    virtual void AddTransitionsFrom(xAnimTable* table, const char* fromStates, U16 priority, F32 blend, U32 flags, U32 userFlags);
    virtual U32 GetID() { return 0; }
    virtual void AddStates(xAnimTable* table);
    virtual void AddInternalTransitions(xAnimTable* table);
    virtual void AddActionTransitions(xAnimTable* table);
    virtual void Reset();
    virtual void Move(xScene* s, F32 dt, xEntFrame* frame);
    virtual void Setup();
    virtual void Begin();
    virtual void End();
#if DEBUG || RELEASE
    virtual void AddTweaks();
#endif

    static void CameraRestartHack();

    bool isAnimStateStopped(U32 stateID) const;
    void ForceCameraOrientation();
    void Physics(F32 dt, F32 steer, F32 accel, xEntFrame* frame);
    void CalculateIdealOrientation(F32 yaw, xMat3x3* pIdealOrientation);
    bool operator()(xEnt& ent);
    void SphereCollision(const xVec3* pNewPosition, const xVec3* pVelocity, bool* pInGroundContact, xVec3* pGroundNormal);
    void CollisionFX(eCollisionType type, F32);
    void ApplyCollisionRebounds(xVec3* pVelocity, xEntFrame* frame);
    void DepenetrateCollisionList(xVec3* pPosition, F32);
    void PreventPoppingThroughWorld(const xVec3* pStartPosition, xVec3* pEndPosition, xVec3* pVelocity);

protected:
    struct driveSurfaceDescriptor
    {
        F32 staticTraction;
        F32 slidingTraction;
        F32 slideThreshold;
        F32 topSpeedFactor;
    };

    F32 steeringPosition;
    bool initCameraPending;
    bool isSliding;
    F32 scalarVel;
    bool started;
    bool smHitReactPending;
    bool lgHitReactPending;
    driveSurfaceDescriptor* pCurrentSurface;
    S32 numCollisions;
    xCollis collisions[MAX_COLLISIONS];
    U32 collisionUserFlags[MAX_COLLISIONS];
    xBound bound[NUM_BOUNDS];
    S32 currBound;
    bool inGroundContact;
    U8 collisionTypes[NUM_DRIVE_SURFACES];
    bool controllerInput;

    PLAYER_ACTION_CHECK_L(zHumanVehiclePlayerDrive, MoveStartCheck, 122)
    PLAYER_ACTION_CHECK_L(zHumanVehiclePlayerDrive, MoveStopCheck, 123)
    PLAYER_ACTION_CHECK_L(zHumanVehiclePlayerDrive, RunStartCheck, 124)
    PLAYER_ACTION_CHECK_L(zHumanVehiclePlayerDrive, RunStopCheck, 125)
    PLAYER_ACTION_CHECK_L(zHumanVehiclePlayerDrive, SmHitReactStartCheck, 126)
    PLAYER_ACTION_CHECK_L(zHumanVehiclePlayerDrive, LgHitReactStartCheck, 127)
    PLAYER_ACTION_CHECK_L(zHumanVehiclePlayerDrive, HitReactToWalkCheck, 128)
    PLAYER_ACTION_CHECK_L(zHumanVehiclePlayerDrive, HitReactToRunCheck, 129)
};

#endif
