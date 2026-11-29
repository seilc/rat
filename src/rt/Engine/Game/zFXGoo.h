#ifndef ZFXGOO_H
#define ZFXGOO_H

#include "types.h"

struct RpAtomic;
struct xModelInstance;
struct xEnt;
struct xVec3;
struct zFXGooInstance;

void zFXGooEnable(xModelInstance* gooModel, S32 freezeGroup);
void zFXGooDisable(RpAtomic* atomic); // UNUSED
void zFXGoo_SceneEnter();
void zFXGoo_SceneReset();
void zFXGoo_SceneExit();
void zFXGooUpdateInstance(zFXGooInstance* goo, F32 dt);
void zFXGooUpdate(F32 dt);
RpAtomic* zFXGooRenderAtomic(RpAtomic* atomic);
void zFXGooFreeze(RpAtomic* atomic, const xVec3* center, xVec3* ref_parPosVec); // UNUSED
S32 zFXGooIs(xEnt* obj, F32& depth, U32 playerCheck);
void zFXGooEventSetWarb(xEnt* ent, const F32* warb);
void zFXGooEventSetFreezeDuration(xEnt* ent, F32 duration);
void zFXGooEventMelt(xEnt* ent);
F32 zFXGooFreezeTimeLeft(); // UNUSED

#endif
