#ifndef ZRUBBLEGENERATOR_H
#define ZRUBBLEGENERATOR_H

#include "zRubbleGeneratorAsset.h"
#include "zDestructible.h"
#include "zEntSimpleObj.h"
#include "xCollide.h"

#include <string.h>

struct xDestructibleAsset;
struct xModelBucket;
struct zScene;
class zMeshCircle;

struct zRubbleMarker
{
    xVec3 pos;

    zRubbleMarker() {}
};

class zRubbleGenerator : public xBase
{
public:
    struct ModelData
    {
        RpAtomic* file;
        xModelBucket** bucket;
        xDestructibleAsset* destructibleAsset;
    };

    static void InitDynamic(xBase& data, xDynAsset& asset, size_t asset_size);
    void DestroyAllRubbles();

    zRubbleGenerator(zRubbleGeneratorAsset* asset, U32);

    void Update(F32 dt);
    void HandleEvent(xBase*, U32 toEvent, const F32*, xBase*, U32);
    void Reset();
    void Spawn();
    void Spawn(U32 marker); // UNUSED
    void Spawn(const zRubbleMarker& from);

    bool IsOn() const { return on; }
    bool IsFrozenObjectFountain() const { return frozenObjectFountain; }
    U32 GetSpawnLimit() const { return asset->spawnLimit == 0 ? spawnToCount : asset->spawnLimit; }
    U32 GetFirstModel() const;

#if DEBUG || RELEASE
    void DebugRender();
#endif

    void SignalActivated(const void*) { spawnCount++; }
    void SignalDeactivated(const void* object);

private:
    void SetupMarkers(U32 baseID, zRubbleMarker*& marker, U32& count);
    bool CheckSpawnStatus(RpAtomic* file, U32 which) const;

    const zRubbleGeneratorAsset* asset;
    ModelData* models;
    U32 spawnFromCount;
    zRubbleMarker* spawnFrom;
    U32 spawnToCount;
    zRubbleMarker* spawnTo;
    void** spawnToOccupied;
    F32 nextSpawnTime;
    S32 spawnCount;
    bool on;
    bool frozenObjectFountain;
    bool hitByFreezeRay;
    F32 timeToFreeze;
    bool initialGeneration;
    U8 modelUsedSetBits;
    U32 modelUsedMask;
};

#define zRubble_MAX_DESTRUCT_STATES 3

class zRubble : public zEntSimpleObj
{
public:
    enum MotionState
    {
        MS_INFLIGHT,
        MS_BOUNCING,
        MS_SETTLING,
        MS_SETTLED
    };

    zRubble() {}

    bool IsActive() const { return active; }

    bool TestSimulationParameters(const xVec3* source, const xVec3* target, F32 minLaunchAngle, F32 maxLaunchAngle,
                                  F32 gravity, F32 rotations, F32 minTotalBouncesDistRatio,
                                  F32 maxTotalBouncesDistRatio);
    void Init(U32 index, U32 randomModelID);
    bool HitPlayer();
    void Destroy();
    bool Activate(const xVec3& source, const xVec3& target, F32 launchAngle, F32 rotations, F32 totalBouncesDistRatio,
                  const zRubbleGenerator::ModelData& data, U32 modelID, zRubbleGenerator* par,
                  zRubbleLandType landEffect, xSndGroupHandle theLandSoundGroup, bool isSpherical);
    void SetSmashMePlease(bool smashMe);
    void ReleaseCircle();
    void Update(F32 dt);
    void Reset();

    zRubbleGenerator* GetParent() { return parent; }
    void SetTimeToDestroy(F32 timeToDestroy) { this->timeToDestroy = timeToDestroy; }
    void SetPickedup(bool pickedup) { this->pickedup = pickedup; }
    void SetNPCCollision(bool collide) { NPCCollision = collide; }

private:
    static void StaticBoundsUpdate(xEnt* ent, xVec3* pos);

    bool CalculateSimulationParameters(const xVec3* source, const xVec3* target, F32 launchAngle, F32 gravity,
                                       F32 rotations, F32 totalBouncesDistRatio, bool isSpherical = false);
    void BoundsUpdate(const xVec3& pos);
    void DeallocateDestructible();
    bool DestructibleInit(xDestructibleAsset* d_asset);
    void HandleGroundHit(F32 dt, U32 hitNum, bool lastHit);
    void UpdateRubbleModel();
    void SetupMeshCircle();

    bool active;
    bool NPCCollision;
    zRubbleGenerator* parent;
    zRubbleLandType landEffectType;
    struct
    {
        F32 emitRemaining;
    } dustEffect;
    xSndGroupHandle landSoundGroup;
    struct
    {
        zDestructible destructible;
        zDestructibleState states[zRubble_MAX_DESTRUCT_STATES];
    } destructData;
    MotionState motionState;
    xVec3 modelCenterOffset;
    xVec3 source;
    xVec3 target;
    F32 time;
    F32 inFlightTime;
    F32 totalBounceTime;
    F32 oneBounceTimeCoef;
    F32 dustVelocity;
    F32 dustSize;
    U32 currentBounceNum;
    xVec3 mPos;
    xVec3 initVelXZ;
    F32 initVelY;
    F32 bounceCoef;
    F32 inAirEndVelY;
    xVec3 rotationAxis;
    F32 rotationalVelocity;
    F32 rotationalAcceleration;
    F32 mCurAngle;
    F32 mInitialAngle;
    bool sphericalRubbleRotation;
    F32 timeToDestroy;
    bool pickedup;
    zMeshCircle* circle;
    xModelInstance* allocModel;
    bool linearSolution;
    bool melting;
    F32 meltingTime;
};

class zRubbleHitCallback
{
public:
    zRubbleHitCallback(const xSphere* sphere, bool* hit) : sphere(sphere), hit(hit) {}

    bool operator()(const xEnt& ent)
    {
        if (xSphereHitsBound(*sphere, ent.bound)) {
            if (ent.collLev == k_XENT_COLLLEV_MODEL) {
                xCollis collis;
                memset(&collis, 0, sizeof(collis));
                if (xSphereHitsEntModel(sphere, &ent, &collis)) {
                    *hit = true;
                    return false;
                }
                return true;
            }
            *hit = true;
            return false;
        }
        return true;
    }

private:
    const xSphere* sphere;
    bool* hit;
};

U32 DestroyCB(xEnt* object, void*, bool);
void EventHandler(xBase* from, xBase* to, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32 toParamWidgetID);
void RubbleEventWrapper(xBase* from, xBase* to, U32 toEvent, const F32* toParam, xBase* toParamWidget,
                        U32 toParamWidgetID);
void zRubbleGeneratorSceneSetup(zScene* scene);
void zRubbleGeneratorUpdate(zScene* scene, F32 dt);
void zRubbleGeneratorRender();
void zRubbleGeneratorReset(zScene* scene);

#endif
