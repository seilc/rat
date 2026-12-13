#include "xCommon.h"
#include "zCompSteeringBasic.h"

#include "xDebugTweak.h"
#include "xDraw.h"
#include "xGrid.h"
#include "xRand.h"
#include "zBase.h"
#include "zEvent.h"
#include "zGlobals.h"
#include "zGrid.h"
#include "zICompNPCEntity.h"
#include "zNPCWalls.h"
#include "zScene.h"

#include "decomp.h"

#include <stdio.h>

#define NUM_FEELERS 3 // GUESSED NAME

static xVec3 LocalFeeler[NUM_FEELERS] = {
    { 0.0f, 0.0f, 1.0f },
    { 0.707106f, 0.0f, 0.707106f },
    { -0.707106f, 0.0f, 0.707106f },
};

static zCompSteeringBasicParams gDefaultSteeringBasicParams;

#if RT_FIRST_PLAYABLE
// UNUSED: needed to match (speculative code)
void zCompSteeringBasicParams::AddTweaks(const char* parentName, const char* branchName)
{
    char prefix[256];
    sprintf(prefix, "%s|%s|", parentName, branchName);

    xAUTOTWEAK(prefix, "__Max Force", &maxForce, 0.0f, 100.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "__Max Speed", &maxSpeed, 0.0f, 100.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "__Mass", &mass, 0.00001f, 1000.0f, NULL, NULL, 0, false);

    xAUTOTWEAK_BOOL(prefix, "_WallAvoidence On", &wallAvoidenceOn, NULL, NULL, 0, false);
    xAUTOTWEAK_BOOL(prefix, "_SphereAvoidence On", &sphereAvoidenceOn, NULL, NULL, 0, false);
    xAUTOTWEAK_BOOL(prefix, "_Wander On", &wanderOn, NULL, NULL, 0, false);
    xAUTOTWEAK_BOOL(prefix, "_Attractor On", &seekOn, NULL, NULL, 0, false);
    xAUTOTWEAK_BOOL(prefix, "_Repeller On", &fleeOn, NULL, NULL, 0, false);
    xAUTOTWEAK_BOOL(prefix, "_Arrive On", &arriveOn, NULL, NULL, 0, false);
    xAUTOTWEAK_BOOL(prefix, "_Gravity On", &gravityOn, NULL, NULL, 0, false);

    xAUTOTWEAK(prefix, "WallAvoidence Multiplier", &wallAvoidenceMultiplier, 0.0f, 100.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "WallAvoidence Max Force", &wallAvoidenceForceMax, 0.0f, 100.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "WallAvoidence Feeler Length", &wallFeelerLength, 0.0f, 100.0f, NULL, NULL, 0, false);

    xAUTOTWEAK(prefix, "SphereAvoidence Multiplier", &sphereAvoidenceMultiplier, 0.0f, 100.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "SphereAvoidence Range", &sphereAvoidenceRange, 0.0f, 100.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "SphereAvoidence Break Ratio", &sphereAvoidenceBreakRatio, 0.0f, 1.0f, NULL, NULL, 0, false);

    xAUTOTWEAK(prefix, "Wander Multiplier", &wanderMultiplier, 0.0f, 100.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "Wander Jitter per Sec", &wanderJitterPerSec, 0.0f, 1000.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "Wander Jitter Circle Radius", &wanderRadius, 0.0f, 100.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "Wander Jitter Circle Dist.", &wanderDist, 0.0f, 100.0f, NULL, NULL, 0, false);

    xAUTOTWEAK(prefix, "Attractor Multiplier", &seekMultiplier, 0.0f, 100.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "Attractor Radius", &seekRadius, 0.0f, 1000.0f, NULL, NULL, 0, false);
    xAUTOTWEAK_BOOL(prefix, "Attractor Check Object Usage", &seekCheckObjectUsage, NULL, NULL, 0, false);

    xAUTOTWEAK(prefix, "Repeller Multiplier", &fleeMultiplier, 0.0f, 100.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "Repeller Radius", &fleeRadius, 0.0f, 1000.0f, NULL, NULL, 0, false);
    xAUTOTWEAK_BOOL(prefix, "Repeller Check Object Usage", &fleeCheckObjectUsage, NULL, NULL, 0, false);

    xAUTOTWEAK(prefix, "Arrive Multiplier", &arriveMultiplier, 0.0f, 100.0f, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "Arrive Radius", &arriveRadius, 0.0f, 1000.0f, NULL, NULL, 0, false);
    xAUTOTWEAK_BOOL(prefix, "Arrive Check Object Usage", &arriveCheckObjectUsage, NULL, NULL, 0, false);
}
#elif DEBUG || RELEASE
void zCompSteeringBasicParams::AddTweaks(const char* name)
{
    AddTweak(name, "Steering", "__Max Force", &maxForce, 0.0f, 100.0f);
    AddTweak(name, "Steering", "__Max Speed", &maxSpeed, 0.0f, 100.0f);
    AddTweak(name, "Steering", "__Mass", &mass, 0.00001f, 1000.0f);

    AddTweak(name, "Steering", "_WallAvoidence On", &wallAvoidenceOn);
    AddTweak(name, "Steering", "_SphereAvoidence On", &sphereAvoidenceOn);
    AddTweak(name, "Steering", "_Wander On", &wanderOn);
    AddTweak(name, "Steering", "_Attractor On", &seekOn);
    AddTweak(name, "Steering", "_Repeller On", &fleeOn);
    AddTweak(name, "Steering", "_Arrive On", &arriveOn);
    AddTweak(name, "Steering", "_Gravity On", &gravityOn);

    AddTweak(name, "Steering", "WallAvoidence Multiplier", &wallAvoidenceMultiplier, 0.0f, 100.0f);
    AddTweak(name, "Steering", "WallAvoidence Max Force", &wallAvoidenceForceMax, 0.0f, 100.0f);
    AddTweak(name, "Steering", "WallAvoidence Feeler Length", &wallFeelerLength, 0.0f, 100.0f);

    AddTweak(name, "Steering", "SphereAvoidence Multiplier", &sphereAvoidenceMultiplier, 0.0f, 100.0f);
    AddTweak(name, "Steering", "SphereAvoidence Range", &sphereAvoidenceRange, 0.0f, 100.0f);
    AddTweak(name, "Steering", "SphereAvoidence Break Ratio", &sphereAvoidenceBreakRatio, 0.0f, 10.0f);

    AddTweak(name, "Steering", "Wander Multiplier", &wanderMultiplier, 0.0f, 100.0f);
    AddTweak(name, "Steering", "Wander Jitter per Sec", &wanderJitterPerSec, 0.0f, 1000.0f);
    AddTweak(name, "Steering", "Wander Jitter Circle Radius", &wanderRadius, 0.0f, 100.0f);
    AddTweak(name, "Steering", "Wander Jitter Circle Dist.", &wanderDist, 0.0f, 100.0f);

    AddTweak(name, "Steering", "Attractor Multiplier", &seekMultiplier, 0.0f, 100.0f);
    AddTweak(name, "Steering", "Attractor Radius", &seekRadius, 0.0f, 1000.0f);
    AddTweak(name, "Steering", "Attractor Check Object Usage", &seekCheckObjectUsage);

    AddTweak(name, "Steering", "Repeller Multiplier", &fleeMultiplier, 0.0f, 100.0f);
    AddTweak(name, "Steering", "Repeller Radius", &fleeRadius, 0.0f, 1000.0f);
    AddTweak(name, "Steering", "Repeller Check Object Usage", &fleeCheckObjectUsage);

    AddTweak(name, "Steering", "Arrive Multiplier", &arriveMultiplier, 0.0f, 100.0f);
    AddTweak(name, "Steering", "Arrive Radius", &arriveRadius, 0.0f, 1000.0f);
    AddTweak(name, "Steering", "Arrive Check Object Usage", &arriveCheckObjectUsage);
}
#endif

void zSteeringBasicDynamics::Initialize(zICompNPCEntity* npcEnt)
{
    oldPos = npcEnt->GetOldPosition();
    pos = npcEnt->GetPosition();
    oldVel = npcEnt->GetOldVelocity();
    vel = npcEnt->GetVelocity();

    heading = npcEnt->GetHeading();

    boundRadius = npcEnt->bound.sph.r;
}

zCompSteeringBasic::zCompSteeringBasic()
{
}

void zCompSteeringBasic::Attached()
{
    zNPCBase* ownerNPC = owner;

    const zNPCAssetRATS* npcAsset = ownerNPC->GetNPCAsset();

    if (steeringParameters == NULL) {
        steeringParameters = &gDefaultSteeringBasicParams;
    }

    m_vWanderTarget = xVec3::m_UnitAxisZ;
    m_vWanderTarget.Scale(Params()->wanderRadius);

    Attractor = NULL;
    AttractorV = NULL;
    Repeller = NULL;
    RepellerV = NULL;
    Arriver = NULL;
    ArriverV = NULL;

    if (npcAsset->npcWalls) {
        xBase* b = zSceneFindObject(npcAsset->npcWalls);
        if (!b || b->baseType != eBaseTypeNPCWalls) {
            xFAIL_MSG_L(RT_FIRST_PLAYABLE ? 150 : 147, "The widget attached to the NPC for NPCwalls is not a type eBaseTypeNPCWalls!");
            return;
        }

        npcWalls = (zNPCWalls*)b;
    } else {
        npcWalls = NULL;
    }
}

void zCompSteeringBasic::Detached()
{
}

#if RT_FIRST_PLAYABLE
void zCompSteeringBasic::Reset()
{
}
#endif

void zCompSteeringBasic::Update(xScene* xscn, F32 dt)
{
}

bool zCompSteeringBasic::SystemEvent(xBase* from, xBase* to, U32 to_event, const F32* to_param, xBase* to_param_widget, U32 to_param_widget_id)
{
    switch (to_event) {
    case eEventSwitchNPCWalls:
        if (!to_param_widget || to_param_widget->baseType != eBaseTypeNPCWalls) {
            xFAIL_MSG_L(RT_FIRST_PLAYABLE ? 182 : 175, "Switch NPC Walls event sent with a wrong to_param_widget parameter");
            return true;
        }

        npcWalls = (zNPCWalls*)to_param_widget;
        return true;
    }

    return false;
}

#if DEBUG || RELEASE
namespace
{
bool renderWallAvoidenceForce;
bool renderSphereAvoidenceForce;
bool renderWanderForce;
bool renderSeekForce;
bool renderFleeForce;
bool renderArriveForce;
} // namespace

void zCompSteeringBasic::AddStaticTweaks()
{
    const char* prefix = "Components|Steering Basic|";

    xAUTOTWEAK_BOOL_VAR(prefix, renderWallAvoidenceForce, NULL, NULL, 0, true);
    xAUTOTWEAK_BOOL_VAR(prefix, renderSphereAvoidenceForce, NULL, NULL, 0, true);
    xAUTOTWEAK_BOOL_VAR(prefix, renderWanderForce, NULL, NULL, 0, true);
    xAUTOTWEAK_BOOL_VAR(prefix, renderSeekForce, NULL, NULL, 0, true);
    xAUTOTWEAK_BOOL_VAR(prefix, renderFleeForce, NULL, NULL, 0, true);
    xAUTOTWEAK_BOOL_VAR(prefix, renderArriveForce, NULL, NULL, 0, true);
}

void zCompSteeringBasic::DebugRenderForce(const xVec3* entPos, xVec3* Force, bool render, F32 multiplier, xColor color)
{
    if (!render) {
        return;
    }

    static xVec3 ArrowDrawOffset = { 0.0f, 0.2f, 0.0f };

    xVec3 HeadingArrowStart;
    HeadingArrowStart.Add(*entPos, ArrowDrawOffset);
    xDrawSetColor(color);

    xVec3 ForceMult;
    ForceMult.Scale(*Force, multiplier);
    xDrawArrow(&HeadingArrowStart, &ForceMult, false, 1.0f);
}
#endif

void zCompSteeringBasic::ApplySteering(zICompNPCEntity* npcEnt, F32 dt)
{
    xASSERT_L(RT_FIRST_PLAYABLE ? 237 : 230, npcEnt);

    zSteeringBasicDynamics steeringDynamics;

    steeringDynamics.Initialize(npcEnt);

    xVec3 Force;
    CalculateForce(Force, steeringDynamics, dt);

    xVec3 dAcc;
    dAcc.Scale(Force, 1.0f / Params()->mass);
    npcEnt->ApplyAcc(dAcc);

    npcEnt->UpdateVelocity(Params()->maxSpeed, dt);

    xVec3 dVel;
    CalculateVelConstraints(dVel, steeringDynamics, dt);

    npcEnt->ApplyVelConstraints(dVel);

    npcEnt->UpdatePosition(dt);

    xVec3 dPos;
    CalculatePosConstraints(dPos, steeringDynamics, dt);
#if RT_FIRST_PLAYABLE
    npcEnt->ApplyPosConstraints(dPos, 1.0f);
#else
    npcEnt->ApplyPosConstraints(dPos);
#endif

    if (Params()->lookAtPosition && Params()->lookPosition) {
        xVec3 dirW;
        dirW.Sub(*Params()->lookPosition, *steeringDynamics.pos);

        npcEnt->TurnToFaceXZ(&dirW, dt, Params()->turnSpringK);
    }
    else if (Params()->lookAtDirection && Params()->lookDirection) {
        npcEnt->TurnToFaceXZ(Params()->lookDirection, dt, Params()->turnSpringK);
    } else {
        npcEnt->TurnToVelocityXZ(dt, Params()->turnSpringK);
    }
}

void zCompSteeringBasic::CalculateForce(xVec3& force, zSteeringBasicDynamics& steeringDynamics, F32 dt)
{
    force = xVec3::m_Null;

    const zCompSteeringBasicParams* params = Params();

    if (params->wallAvoidenceOn) {
        xVec3 WallAvoidenceForce;
        GetWallAvoidenceForce(WallAvoidenceForce, steeringDynamics, dt);

#if DEBUG || RELEASE
        DebugRenderForce(steeringDynamics.pos, &WallAvoidenceForce, renderWallAvoidenceForce, params->wallAvoidenceMultiplier, g_WHITE);
#endif

        if (!AccumulateForce(force, WallAvoidenceForce, params->wallAvoidenceMultiplier, false)) {
            return;
        }
    }

    if (params->sphereAvoidenceOn) {
        xVec3 SphereAvoidenceForce;
        GetSphereAvoidenceForce(SphereAvoidenceForce, steeringDynamics, dt);

#if DEBUG || RELEASE
        DebugRenderForce(steeringDynamics.pos, &SphereAvoidenceForce, renderSphereAvoidenceForce, params->sphereAvoidenceMultiplier, g_YELLOW);
#endif

        if (!AccumulateForce(force, SphereAvoidenceForce, params->sphereAvoidenceMultiplier, false)) {
            return;
        }
    }

    if (params->wanderOn && Arriver == NULL && ArriverV == NULL) {
        xVec3 WanderForce;
        GetWanderForce(WanderForce, steeringDynamics, dt);

#if DEBUG || RELEASE
        DebugRenderForce(steeringDynamics.pos, &WanderForce, renderWanderForce, params->wanderMultiplier, g_GREEN);
#endif

        if (!AccumulateForce(force, WanderForce, params->wanderMultiplier, true)) {
            return;
        }
    }

    if (params->seekOn) {
        xVec3 SeekForce;
        GetSeekForce(SeekForce, steeringDynamics, dt);

#if DEBUG || RELEASE
        DebugRenderForce(steeringDynamics.pos, &SeekForce, renderSeekForce, params->seekMultiplier, g_BLUE);
#endif

        if (!AccumulateForce(force, SeekForce, params->seekMultiplier, true)) {
            return;
        }
    }

    if (params->fleeOn) {
        xVec3 FleeForce;
        GetFleeForce(FleeForce, steeringDynamics, dt);

#if DEBUG || RELEASE
        DebugRenderForce(steeringDynamics.pos, &FleeForce, renderFleeForce, params->fleeMultiplier, g_RED);
#endif

        if (!AccumulateForce(force, FleeForce, params->fleeMultiplier, true)) {
            return;
        }
    }

    if (params->arriveOn) {
        xVec3 ArriveForce;
        GetArriveForce(ArriveForce, steeringDynamics, dt);

#if DEBUG || RELEASE
        DebugRenderForce(steeringDynamics.pos, &ArriveForce, renderArriveForce, params->arriveMultiplier, g_YELLOW);
#endif

        if (!AccumulateForce(force, ArriveForce, params->arriveMultiplier, true))
            return;
    }
}

void zCompSteeringBasic::CalculateVelConstraints(xVec3& dVel, zSteeringBasicDynamics& steeringDynamics, F32 dt)
{
    dVel = xVec3::m_Null;

    const zCompSteeringBasicParams* params = Params();

    if (params->gravityOn) {
        if (globals.sceneCur->flags & 0x1) {
            dVel.y -= 0.05f * dt;
        }
    }

    if (params->frictionOn) {
        xVec3 oldVelXZ;
        oldVelXZ.x = steeringDynamics.oldVel->x;
        oldVelXZ.y = 0.0f;
        oldVelXZ.z = steeringDynamics.oldVel->z;

        F32 oldSpeed2 = oldVelXZ.length2();
        if (oldSpeed2 != 0.0f) {
            F32 accMag = params->frictionK;
            F32 oldSpeed = xsqrt(oldSpeed2);

            if (dt > oldSpeed / accMag) {
                dVel.x = -oldVelXZ.x;
                dVel.z = -oldVelXZ.z;
            } else {
                oldVelXZ.Scale(1.0f / oldSpeed);
                dVel.Scale(oldVelXZ, -accMag);
                dVel.Scale(dVel, dt);
            }
        }
    }
}

void zCompSteeringBasic::CalculatePosConstraints(xVec3& dPos, zSteeringBasicDynamics& steeringDynamics, F32 dt)
{
    dPos = xVec3::m_Null;

    GetSweptSphereCollDPos(dPos, steeringDynamics, dt);
}

bool zCompSteeringBasic::AccumulateForce(xVec3& CurTotal, xVec3& ForceToAdd, F32 Scale, bool truncateIfTooBig)
{
    ForceToAdd.Scale(Scale);
    CurTotal.Add(ForceToAdd);
    F32 ForceLength2 = CurTotal.length2();
    F32 maxForce = Params()->maxForce;

    if (ForceLength2 > xsqr(maxForce)) {
        if (truncateIfTooBig) {
            F32 ForceLength = xsqrt(ForceLength2);
            CurTotal.Scale(maxForce / ForceLength);
        }
        return false;
    } else {
        return true;
    }
}

void ConvertLocalVectorToWorldVector(xVec3& oWorld, const xVec3& iLocal, const xVec3& iEntityHeading)
{
    oWorld.x = iEntityHeading.z * iLocal.x + iEntityHeading.x * iLocal.z;
    oWorld.y = iLocal.y;
    oWorld.z = iEntityHeading.z * iLocal.z - iEntityHeading.x * iLocal.x;
}

void ConvertWorldVectorToLocalVector(xVec3& oLocal, const xVec3& iWorld, const xVec3& iEntityHeading)
{
    oLocal.x = iEntityHeading.z * iWorld.x - iEntityHeading.x * iWorld.z;
    oLocal.y = iWorld.y;
    oLocal.z = iEntityHeading.x * iWorld.x + iEntityHeading.z * iWorld.z;
}

void zCompSteeringBasic::GetWanderForce(xVec3& wanderForce, zSteeringBasicDynamics& steeringDynamics, F32 dt)
{
    const zCompSteeringBasicParams* params = Params();

    wanderForce = xVec3::m_Null;

    F32 JitterThisTimeSlice = params->wanderJitterPerSec * dt;

    xVec3 RandomVector;
    RandomVector.x = xrand_RandomFloatRange(-1.0f, 1.0f);
    RandomVector.y = 0.0f;
    RandomVector.z = xrand_RandomFloatRange(-1.0f, 1.0f);
    RandomVector.Scale(JitterThisTimeSlice);

    m_vWanderTarget += RandomVector;

    m_vWanderTarget.normalize();

    m_vWanderTarget *= params->wanderRadius;

    xVec3 wanderForceLocal = m_vWanderTarget;
    wanderForceLocal.z += params->wanderDist;

    ConvertLocalVectorToWorldVector(wanderForce, wanderForceLocal, *steeringDynamics.heading);
}

void zCompSteeringBasic::GetWallAvoidenceForce(xVec3& avoidenceForce, zSteeringBasicDynamics& steeringDynamics, F32)
{
    xVec3 curForce;

    avoidenceForce = xVec3::m_Null;

    if (!npcWalls) {
        return;
    }

    const zCompSteeringBasicParams* params = Params();

    xVec3 WorldFeeler[NUM_FEELERS];
    ConvertLocalVectorToWorldVector(WorldFeeler[0], LocalFeeler[0], *steeringDynamics.heading);
    ConvertLocalVectorToWorldVector(WorldFeeler[1], LocalFeeler[1], *steeringDynamics.heading);
    ConvertLocalVectorToWorldVector(WorldFeeler[2], LocalFeeler[2], *steeringDynamics.heading);
    WorldFeeler[0].Scale(params->wallFeelerLength);
    WorldFeeler[1].Scale(params->wallFeelerLength);
    WorldFeeler[2].Scale(params->wallFeelerLength);

    F32 ratioToThisWall = 0.0f;
    xVec3 collPoint, collNormal;

    S32 NumberOfForcesApplied = 0;

    for (S32 feelerNum = 0; feelerNum < NUM_FEELERS; feelerNum++) {
#if RT_FIRST_PLAYABLE
        if (npcWalls->IntersectsRayXZ(*steeringDynamics.pos, WorldFeeler[feelerNum], ratioToThisWall, collPoint, collNormal)) {
#else
        if (npcWalls->Intersects(*steeringDynamics.pos, WorldFeeler[feelerNum], ratioToThisWall, collPoint, collNormal)) {
#endif
            curForce.Scale(collNormal, (1.0f - ratioToThisWall) * params->wallAvoidenceForceMax);
            avoidenceForce.Add(curForce);
            NumberOfForcesApplied++;
        }
    }

    if (NumberOfForcesApplied > 0) {
        avoidenceForce.Scale(1.0f / NumberOfForcesApplied);
    }
}

class zSphereAvoidenceSearchCB
{
public:
    zSphereAvoidenceSearchCB(zSteeringBasicDynamics* steeringDynamics, const zCompSteeringBasicParams* params, xVec3* totalForce)
    {
        this->steeringDynamics = steeringDynamics;
        this->params = params;
        this->totalForce = totalForce;
    }

    bool operator()(const xEnt& ent)
    {
        if (!(ent.flags & k_XENT_IS_OBSTACLE)) {
            return true;
        }

        xSphere sphBound;
        xBoundGetSphere(sphBound, ent.bound);

        if (ent.frame)
            sphBound.r = ent.frame->mat.at.length() * ent.model->Data->boundingSphere.radius;
        else
            sphBound.r = ent.model->Data->boundingSphere.radius;

        xVec3 worldDif;
        worldDif.Sub(sphBound.center, *steeringDynamics->pos);
        xVec3 localPos;
        ConvertWorldVectorToLocalVector(localPos, worldDif, *steeringDynamics->heading);

        F32 PosRange = params->sphereAvoidenceRange + sphBound.r;
        F32 NegRange = -sphBound.r;

        if (localPos.z < NegRange || localPos.z > PosRange) {
            return true;
        }

        F32 expandedRadius = steeringDynamics->boundRadius + sphBound.r;

        F32 absY = localPos.y; if (absY < 0.0f) absY = -absY;
        if (absY > expandedRadius) {
            return true;
        }

        F32 absX = localPos.x; if (absX < 0.0f) absX = -absX;
        if (absX > expandedRadius) {
            return true;
        }

        xVec3 curForce;
        curForce.y = 0.0f;
        if (localPos.x < 0.0f) {
            curForce.x = expandedRadius - absX;
        } else {
            curForce.x = absX - expandedRadius;
        }

        F32 ForceMultiplier;
        if (localPos.z < 0.0f) {
            ForceMultiplier = 1.0f + (NegRange - localPos.z) / NegRange;
            curForce.z = params->sphereAvoidenceBreakRatio;
        } else {
            ForceMultiplier = 1.0f + (PosRange - localPos.z) / PosRange;
            curForce.z = -params->sphereAvoidenceBreakRatio;
        }

        curForce *= ForceMultiplier;

        xVec3 curWorldForce;
        ConvertLocalVectorToWorldVector(curWorldForce, curForce, *steeringDynamics->heading);

        totalForce->Add(curWorldForce);

        return true;
    }

private:
    zSteeringBasicDynamics* steeringDynamics;
    const zCompSteeringBasicParams* params;
    xVec3* totalForce;
};

void zCompSteeringBasic::GetSphereAvoidenceForce(xVec3& avoidenceForce, zSteeringBasicDynamics& steeringDynamics, F32)
{
    const zCompSteeringBasicParams* params = Params();

    avoidenceForce = xVec3::m_Null;

    xSphere sphere;
    sphere.center = *steeringDynamics.pos;
    sphere.r = params->sphereAvoidenceRange;

    xBound bound;
    xBoundFromSphere(bound, sphere);

    zSphereAvoidenceSearchCB cb(&steeringDynamics, params, &avoidenceForce);
    xGridCheckBound(colls_grid, bound, bound.qcd, cb);
    xGridCheckBound(colls_oso_grid, bound, bound.qcd, cb);
}

void zCompSteeringBasic::GetSeekForce(xVec3& seekForce, zSteeringBasicDynamics& steeringDynamics, F32)
{
    const zCompSteeringBasicParams* params = Params();

    seekForce = xVec3::m_Null;
    if (Attractor || AttractorV) {
        if (Attractor) {
            if (params->seekCheckObjectUsage && !xEntIsMagnetic(Attractor)) {
                return;
            }

            AttractorV = &Attractor->frame->mat.pos;
        }

        xVec3 desiredVelocity;
        desiredVelocity.Sub(*AttractorV, *steeringDynamics.pos);

        if (desiredVelocity.length2() >= xsqr(params->seekRadius)) {
            return;
        }

        desiredVelocity.normalize();
        desiredVelocity.Scale(Params()->maxSpeed);

        seekForce.Sub(desiredVelocity, *steeringDynamics.vel);
        seekForce.y = 0.0f;
    }
}

void zCompSteeringBasic::GetFleeForce(xVec3& fleeForce, zSteeringBasicDynamics& steeringDynamics, F32)
{
    const zCompSteeringBasicParams* params = Params();

    fleeForce = xVec3::m_Null;
    if (Repeller || RepellerV) {
        if (Repeller) {
            if (params->fleeCheckObjectUsage && !xEntIsMagnetic(Repeller)) {
                return;
            }

            RepellerV = &Repeller->frame->mat.pos;
        }

        xVec3 desiredVelocity;
        desiredVelocity.Sub(*steeringDynamics.pos, *RepellerV);

        if (desiredVelocity.length2() >= xsqr(params->fleeRadius)) {
            return;
        }

        desiredVelocity.normalize();
        desiredVelocity.Scale(Params()->maxSpeed);

        fleeForce.Sub(desiredVelocity, *steeringDynamics.vel);
        fleeForce.y = 0.0f;
    }
}

void zCompSteeringBasic::GetArriveForce(xVec3& arriveForce, zSteeringBasicDynamics& steeringDynamics, F32)
{
    const zCompSteeringBasicParams* params = Params();

    arriveForce = xVec3::m_Null;
    if (Arriver || ArriverV) {
        if (Arriver) {
            if (params->arriveCheckObjectUsage && !xEntIsMagnetic(Arriver)) {
                return;
            }

            ArriverV = &Arriver->frame->mat.pos;
        }

        xVec3 desiredVelocity;
        desiredVelocity.Sub(*ArriverV, *steeringDynamics.pos);
        desiredVelocity.y = 0.0f;

        if (desiredVelocity.length2() >= xsqr(params->arriveRadius)) {
            return;
        }

        if (desiredVelocity.length2() <= xsqr(steeringDynamics.boundRadius)) {
            Arriver = NULL;
            ArriverV = NULL;
            return;
        }

        arriveForce.Sub(desiredVelocity, *steeringDynamics.vel);
        arriveForce.y = 0.0f;
    }
}

void zCompSteeringBasic::GetSweptSphereCollDPos(xVec3& collDPos, zSteeringBasicDynamics& steeringDynamics, F32)
{
    collDPos = xVec3::m_Null;

    if (!npcWalls) {
        return;
    }

    const zCompSteeringBasicParams* params = Params();

    F32 boundR = steeringDynamics.boundRadius;
    if (boundR < EPSILON) {
        DECOMP_FORCEVREGS(0);
    }

    F32 ratioToThisWall = 0.0f;
    xVec3 collPoint, collNormal;

    xVec3 dPos;
    dPos.Sub(*steeringDynamics.pos, *steeringDynamics.oldPos);

#if RT_FIRST_PLAYABLE
    if (npcWalls->IntersectsRayXZ(*steeringDynamics.oldPos, dPos, ratioToThisWall, collPoint, collNormal)) {
#else
    if (npcWalls->Intersects(*steeringDynamics.oldPos, dPos, ratioToThisWall, collPoint, collNormal)) {
#endif
        if (collNormal.x * dPos.x + collNormal.z * dPos.z <= 0.0f) {
            ratioToThisWall = 0.2f + (1.0f - ratioToThisWall);
            if (ratioToThisWall > 1.0f) ratioToThisWall = 1.0f;

            collDPos.Scale(dPos, -ratioToThisWall);
        }
    }
}
