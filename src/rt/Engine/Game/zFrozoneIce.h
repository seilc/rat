#ifndef ZFROZONEICE_H
#define ZFROZONEICE_H

#include "xVec3.h"

#include <rwcore.h>

struct zCutsceneMgr;
struct NCINEntry;
struct RpAtomic;

enum MeltType
{
    MeltType_INSTANT,
    MeltType_DISTANCE,
    MeltType_NONE,
    MeltType_COUNT
};

struct zFrozoneIceConfig
{
    F32 spike_emit;
    F32 spike_width;
    F32 path_width;
    F32 parabola_dist_min;
    F32 parabola_dist_max;
    F32 parabola_height_min;
    F32 parabola_height_max;
    F32 min_height;
    F32 rand_height;
    MeltType melt_type;

    void AddTweaks(const char* prefix); // UNUSED
};

struct zFrozoneIceRecordEntry
{
    F32 time;
    xVec3 loc;
};

// cinfx_frobridge_context::flags
#define CINFX_FROBRIDGE_KEEP_ACTIVE (1<<0) // GUESSED NAME

struct cinfx_frobridge_context
{
    S32 flags;
    const zFrozoneIceRecordEntry* record;
    S32 record_size;
};

void zFrozoneIceSceneEnter();
void zFrozoneIceSceneReset(); // UNUSED
void zFrozoneIceSceneExit();
void zFrozoneIceSetConfig(const zFrozoneIceConfig* config); // UNUSED
const zFrozoneIceConfig* zFrozoneIceGetDefaultConfig(); // UNUSED
void zFrozoneIceBridgeMelt(); // UNUSED
void zFrozoneIceUpdate(F32 dt);
void zFrozoneIceRender();
void zFrozoneIceBridgeStart(bool force_gap);
void zFrozoneIceBridgeMove(const xVec3& lead_loc, const xVec3& foot_loc, bool gap);
void zFrozoneIceBridgeStop();
bool zFrozoneIceEvalRecord(xVec3& v0, xVec3& v1, F32 t0, F32 t1, const zFrozoneIceRecordEntry* record,
                           S32 record_size);

void cinfx_frobridge_update(const zCutsceneMgr*, NCINEntry* fxrec, S32 killit);
void cinfx_frobridge_animate(const zCutsceneMgr*, NCINEntry* fxrec, RpAtomic*, RwMatrix* animMat, U32 animIndex, U32,
                             U32&);
void cinfx_frobridge_render(const zCutsceneMgr*, NCINEntry*);
void cinfx_frobridge_add_tweaks(const char*, NCINEntry*);

#endif
