#ifndef ZSPLASH_H
#define ZSPLASH_H

#include "xMath3.h"

struct SwimEmitter;

void zEmitSwimRings(F32& emitted, xVec3& pos, const xVec3& velocity, F32 speed, F32 dt); // UNUSED
void zEmitSwimRings(F32& emitted, const xVec3& pos, const xVec3& velocity, F32 dt, F32 rate); // UNUSED
void zEmitSwimSplashes(SwimEmitter& emitter, F32& emitted, xVec3& pos, F32 dt, F32); // UNUSED
void zEmitSwimDrips(SwimEmitter& emitter, F32& emitted, xVec3& pos, F32 dt, F32); // UNUSED
void zSplashStartup();
void zSplashSceneEnter();
void zSplashSceneExit();
void zSplashUpdate(F32 dt);
void zSplashRender();
S32 zSplashFindType(const char* name);
void zSplashEmit(S32 type, const xVec3& loc);

#endif
