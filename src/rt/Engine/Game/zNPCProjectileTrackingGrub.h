#ifndef ZNPCPROJECTILETRACKINGGRUB_H
#define ZNPCPROJECTILETRACKINGGRUB_H

#include "xDecal.h"
#include "xMath.h"
#include "xShadowSimple.h"
#include "xSnd.h"
#include "zNPCProjectile.h"

struct xEnt;
struct xModelInstance;
struct zShrapnelAsset;

#define TGRUB_MAX_PROJECTILES 40 // GUESSED NAME

class zNPCProjectileTrackingGrub
    : public zNPCProjectileBase<zNPCProjectileTrackingGrub, eProjectileTrackingGrub, TGRUB_MAX_PROJECTILES>
{
public:
    virtual void Reset();
    virtual F32 GetRadius();
    virtual void Freeze();
    static void StaticSetup();
    virtual void Update(F32 dt);
    virtual void Render();
    virtual void Destroy();
    virtual bool Setup(void* configData);
    void Collide(const xVec3& dpos, F32);
    virtual void Explode(bool doDamage, const xEnt* ent);
    virtual bool LaunchFromEnt(xEnt* ent, const xVec3* localOffset, F32 target, xEnt* refObj);
#if DEBUG || RELEASE
    static void AddStaticTweaks();
#endif

private:
    static xSndGroupHandle launchSoundGroup;
    static xSndGroupHandle flyingSoundGroup;
    static xSndGroupHandle splatSoundGroup;

    xEnt* owner;
    xEnt* target;
    xModelInstance* bugModel;
    xModelInstance* wingModel;
    xVec3 dir;
    F32 turnSpeed;
    S32 damage;
    F32 lifetime;
    xVec3 startPos;
    F32 emit_remaining;
    F32 spark_emit_remaining;
    F32 arc_emit_remaining;
    zShrapnelAsset* launchGoo;
    zShrapnelAsset* hitGoo;
    xDecal::emit_context decalContext;
    xResponseCurve decalResponseCurve;
    xSndHandle flyingSound;
    xShadowSimpleCache simpShadow;
};

#endif
