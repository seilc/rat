#ifndef ZSURFACE_H
#define ZSURFACE_H

#include "xVec3.h"
#include "zSurfAsset.h"

struct xBase;
struct xCollis;
struct xModelInstance;
struct RwTexture;
struct xSurface;
struct xSweptSphere;
struct xSerial;
struct xScene;

struct zSurfacePropTexAnim
{
    U16 mode;
    F32 speed;
    F32 frame;
    U32 group;
    U32 group_idx;
    xBase* group_ptr;
    RwTexture** txtr_animList;
};

struct zSurfacePropUVFX
{
    S32 mode;
    F32 rot;
    F32 rot_spd;
    F32 minmax_timer[2];
    xVec3 trans;
    xVec3 trans_spd;
    xVec3 scale;
    xVec3 scale_spd;
    xVec3 min;
    xVec3 max;
    xVec3 minmax_spd;
};

// zSurfaceProps::texanim_flags
#define SURF_TEXANIM_ON 0x1
#define SURF_TEXANIM_ON2 0x2

// zSurfaceProps::uvfx_flags
#define UVANIM_FLAG_ON 0x1
#define UVANIM_FLAG_ON2 0x2

struct zSurfaceProps
{
    zSurfAssetIN* asset;
    U32 texanim_flags;
    zSurfacePropTexAnim texanim[2];
    U32 uvfx_flags;
    zSurfacePropUVFX uvfx[2];
    RwTexture* txtr_matFXDualMap;
};

void zSurfaceInit();
void zSurfaceRegisterMapper(U32 assetId);
void zSurfaceExit();
void zSurfaceResetSurface(xSurface* surf);
xSurface* zSurfaceGetSurface(U32 mat_id);
xSurface* zSurfaceGetSurface(U32 oid, void* optr, xModelInstance* mptr);
xSurface* zSurfaceGetSurface(const xSweptSphere* sphere);
xSurface* zSurfaceGetSurface(const xCollis* coll);
U32 zSurfaceGetSlide(const xSurface* surf); // UNUSED
U32 zSurfaceGetStep(const xSurface* surf); // UNUSED
bool zSurfaceOutOfBounds(const xSurface& s);
F32 zSurfaceGetSlideStartAngle(const xSurface* surf); // UNUSED
F32 zSurfaceGetSlideStopAngle(const xSurface* surf); // UNUSED
U32 zSurfaceGetMatchOrient(const xSurface* surf); // UNUSED
S32 zSurfaceGetDamageType(const xSurface* surf);
U32 zSurfaceGetDamagePassthrough(const xSurface* surf); // UNUSED
U32 zSurfaceGetSticky(const xSurface* surf); // UNUSED
U32 zSurfaceGetStandOn(const xSurface* surf);
F32 zSurfaceGetFriction(const xSurface* surf); // UNUSED
F32 zSurfaceGetOutOfBoundsDelay(const xSurface& s); // UNUSED
S32 zSurfaceGetSlickness(const xSurface* surf); // UNUSED
F32 zSurfaceGetDamping(const xSurface* surf, F32 min_vel); // UNUSED
F32 zSurfaceGetDampingByDT(const xSurface* surf, F32 min_vel, F32 dt); // UNUSED
void zSurfaceSlicken(xSurface* surf, S32 dslick); // UNUSED
void zSurfaceSave(xSurface* ent, xSerial* s);
void zSurfaceLoad(xSurface* ent, xSerial* s);
void zSurfaceSetup(xSurface* s);
void zSurfaceUpdate(xBase* to, xScene* sc, F32 dt);
void zSurfaceGetName(S32 type, char* buffer); // UNUSED
void zSurfaceDebugModeCB(); // UNUSED
xSurface& zSurfaceGetDefault();
inline void zSurfaceUpdateTextureAnim(F32 dt, xSurface*, zSurfaceProps* moprops);

#endif
