#ifndef ZSPARKEMITTER_H
#define ZSPARKEMITTER_H

#include "xBase.h"
#include "xSnd.h"
#include "xVec3.h"
#include "zSparkEmitterAsset.h"

struct tweak_info;
struct xDynAsset;
struct xEnt;

class zSparkEmitter : public xBase
{
public:
    static void Load(xBase& data, xDynAsset& asset, size_t asset_size);
    void Load(zSparkEmitterAsset* asset);
    void EmitOnce(const xVec3& pos, const xVec3& dir);
    void EmitOnce(xEnt* ent);
    void Update(F32 dt);
    static bool EmitSparksLine(const zSparkEmitterAsset& emitData, const xVec3& startpos, const xVec3& endpos,
                               const xVec3& dir, F32 begindt, F32 enddt, S32 sparkSystemId, S32 glintSystemId,
                               xSndGroupHandle sound); // UNUSED
    static bool EmitSparks(const zSparkEmitterAsset& emitData, const xVec3& pos, const xVec3& dir, F32 dt,
                           S32 sparkSystemId, S32 glintSystemId, xSndGroupHandle sound);
    void Reset();
    static void Event(xBase* from, xBase* to, U32 toEvent, const F32* toParam, xBase* toParamWidget,
                      U32 toParamWidgetID);
    void Event(xBase*, U32 toEvent, const F32*, xBase*, U32);
#if DEBUG || RELEASE
    static void updateEmitDir(const tweak_info& info);
    static void AddTweaks(const tweak_info& info);
    void AddTweaks(const char* prefix);
#endif

#if DEBUG || RELEASE
    bool mRenderLastEmitPoint;
    xVec3 mLastPos;
    xVec3 mLastDir;
#endif

private:
    zSparkEmitterAsset* asset;
    xEnt* track_entity;
    xVec3 emit_dir;
    F32 time_until_emit;
    bool is_on;
    bool is_active;
    bool should_look_for_track;
    xSndGroupHandle sparkSound;
    S32 mSparkSystemId;
    S32 mGlintSystemId;
    F32 last_dt;
};

void zSparkSceneEnter();
void zSparkSceneExit();

#endif
