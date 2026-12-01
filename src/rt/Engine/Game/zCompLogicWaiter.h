#ifndef ZCOMPLOGICWAITER_H
#define ZCOMPLOGICWAITER_H

#include "zICompLogic.h"
#include "xBound.h"
#include "xCollide.h"

struct xMovePoint;
struct xEntFrame;
class zICompNPCEntity;

class zCompLogicWaiter : public zICompLogic
{
public:
    zCompLogicWaiter() {}

#if DEBUG || RELEASE
    static void AddStaticTweaks();
#endif

    virtual bool SystemEvent(xBase*, xBase*, U32 to_event, const F32* to_param, xBase* to_param_widget, U32 to_param_widget_id);

    static void CreateAnimTable(xAnimTable* table);

    bool MoveStartCheck(zICompNPCEntity* compNPCEntity);
    bool MoveStopCheck(zICompNPCEntity* compNPCEntity);
    bool HitReactStartCheck(zICompNPCEntity* compNPCEntity);
    bool HitReactStopCheck(zICompNPCEntity* compNPCEntity);
    void CalcAnimSpeed(zICompNPCEntity* compNPCEntity, F32 mag, F32* animspeeds); // UNUSED

    virtual void Attached();
    virtual void Detached() {}
#if RT_FIRST_PLAYABLE
    virtual void Reset() {}
#endif
    virtual void AllAttached();

    void knockback(xVec3* knockback);

    virtual void Update(xScene*, F32 dt);

    bool operator()(xEnt& ent);

    void SphereCollision(const xVec3* pNewPosition, const xVec3* pVelocity);
    void ApplyCollisionRebounds(xVec3* pVelocity, xEntFrame* frame);
    void DepenetrateCollisionList(xVec3* pPosition, F32);
    void PreventPoppingThroughWorld(const xVec3* pStartPosition, xVec3* pEndPosition, xVec3* pVelocity); // UNUSED

    bool isAnimStopped() const;

private:
    static const U32 MAX_JSP_COLLISIONS = 6;
    static const U32 MAX_OBJECT_COLLISIONS = 6;
    static const U32 MAX_COLLISIONS = MAX_JSP_COLLISIONS + MAX_OBJECT_COLLISIONS;
    static const S32 NUM_BOUNDS = 1;

    // collisionUserFlags
    static const U32 zCOLLISION_NEEDS_REFLECTION = 0x1;
    static const U32 zCOLLISION_NEEDS_DEPEN_OUTER_BOUND = 0x2;
    static const U32 zCOLLISION_NEEDS_DEPEN_INNER_BOUND = 0x4;
    static const U32 zCOLLISION_NPC = 0x8;

    xVec3 vel;
    xVec3 oldPos;
    xVec3 preKnockbackVel;
    F32 knockbackTimer;
    bool activated;
    bool playingSpecialAnim;
    F32 scalarVel;
    bool hitReactPending;
    S32 numCollisions;
    xCollis collisions[MAX_COLLISIONS];
    U32 collisionUserFlags[MAX_COLLISIONS];
    xBound bound[NUM_BOUNDS];
    S32 currBound;
    xMovePoint* curPatrolPoint;
    bool arrived;
    F32 timer;
    bool init;
    F32 animWalk[3];
};

bool zCompLogicWaiterTurnToFace(xEntFrame* frame, const xVec3* target, F32 speedLimit, F32 dt);

#endif
