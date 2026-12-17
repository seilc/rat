#ifndef XENV_H
#define XENV_H

#include "iEnv.h"
#include "xLightKit.h"

struct xEnv
{
    iEnv* geom;
    iEnv ienv;
    xLightKit* lightKit;
};

extern xEnv* gCurXEnv;

#if DEBUG || RELEASE
extern bool debugNoJspsRendering;
#endif

void xEnvLoadJSPList(xEnv* env, S32 dataType);
void xEnvSetup(xEnv* env);
void xEnvChkMemLvl(xEnv* env); // UNUSED
void xEnvFree(xEnv* env);
void xEnvRender(xEnv* env, bool alpha);
void xEnvResetJSPVisibilities(xEnv* env);
void xEnvRenderFX(xEnv* env); // UNUSED

inline bool xEnvIsJSPActive(const xEnv* env, S32 which)
{
    return iEnvIsJSPActive(env->geom, which);
}

inline xBox* const xEnvGetBBox(xEnv* env); // UNUSED

#endif
