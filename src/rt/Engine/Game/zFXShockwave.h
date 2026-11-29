#ifndef ZFXSHOCKWAVE_H
#define ZFXSHOCKWAVE_H

#include "xVec3.h"

struct RpAtomic;
struct xSurface;

class zFXShockwaveConfig
{
public:
#if DEBUG || RELEASE
    void AddTweaks(const char* prefix);
#endif

    F32 maxTime;
    xVec3 maxScale;
    RpAtomic* modelFile;
    xSurface* surface;
};

void zFXShockwaveSceneEnter(S32 maxInScene);
void zFXShockwaveSceneReset();
void zFXShockwaveUpdate(F32 dt);
void zFXShockwaveRender();
void zFXShockwaveSceneExit();
bool zFXShockwaveStart(zFXShockwaveConfig* config, const xVec3& pos, F32 scale, bool killproj = false);

#endif
