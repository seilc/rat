#ifndef ZENTSIMPLEOBJ_H
#define ZENTSIMPLEOBJ_H

#include "xSimpleObjAsset.h"
#include "zEnt.h"

struct zDestructible;
struct zEntSimpleObj;

// zSimpleMgr::flags
// GUESSED NAMES
#define k_ZSIMPLEMGR_VISIBLE 0x1
#define k_ZSIMPLEMGR_USE_BUCKET 0x2
#define k_ZSIMPLEMGR_CLONE_PIPE 0x4

struct zSimpleMgr
{
    xSphere worldBound;
    F32 noRenderDist;
    F32 lodDist0;
    F32 fadeDist;
    U32 flags;
    xModelBucket** lodBucket[2];
    RpAtomic* lodAtomic[2];
    RwMatrix* mat;
    xModelInstance* model;
    zEntSimpleObj* ent;
};

// zEntSimpleObj::sflags
// GUESSED NAMES
#define k_ZENTSIMPLEOBJ_TURRET 0x4
#define k_ZENTSIMPLEOBJ_CUSTOM 0x8
#define k_ZENTSIMPLEOBJ_UNMANAGED 0x10
#define k_ZENTSIMPLEOBJ_FACE_CAMERA 0x20
#define k_ZENTSIMPLEOBJ_FACE_PLAYER 0x40
#define k_ZENTSIMPLEOBJ_WORLD_UP 0x100
#define k_ZENTSIMPLEOBJ_REACTIVE 0x200
#define k_ZENTSIMPLEOBJ_RUBBLE 0x800

struct zEntSimpleObj : zEnt, zEntAnimData
{
    xSimpleObjAsset* sasset;
    U32 sflags;
    zDestructible* destructible;
    zSimpleMgr* smgr;
    xEntOpacity opacity;
};

void zEntSimpleObj_MgrInit(zEntSimpleObj** entList, U32 entCount);
void zEntSimpleObj_MgrUpdateRender(RpWorld*, F32 dt);
void zEntSimpleObj_MgrCustomUpdate(zScene* s, F32 dt);
void zEntSimpleObj_MgrCustomRender();
void zEntTrackPhysics_Init(void* ent, void* asset);
void zEntSimpleObj_Init(void* ent, void* asset);
void zEntSimpleObj_Init(zEntSimpleObj* ent, xEntAsset* asset, bool physparams, bool candestroy);
void zEntSimpleObj_CustomMove(xEnt* ent, xScene*, F32, xEntFrame* frame);
void zEntSimpleObj_Update(zEntSimpleObj* ent, xScene* sc, F32 dt);
void zEntSimpleObj_Setup(zEntSimpleObj* ent);
void zEntSimpleObj_Save(zEntSimpleObj* ent, xSerial* s);
void zEntSimpleObj_Load(zEntSimpleObj* ent, xSerial* s);
void zEntSimpleObj_ReReset(zEntSimpleObj* ent, xScene*);
void zEntSimpleObj_Reset(zEntSimpleObj* ent, xScene*);
void zEntSimpleObjEventCB(xBase* from, xBase* to, U32 toEvent, const F32* toParam, xBase* toParamWidget,
                          U32 toParamWidgetID);
void zEntSimpleObj_MoveUpdate(zEntSimpleObj* object);

#endif
