#ifndef ILIGHT_H
#define ILIGHT_H

#include "xMath3.h"
#include "xColor.h"

#include <rpworld.h>

// iLight::type
// GUESSED NAMES
#define k_ILIGHT_TYPE_NONE 0
#define k_ILIGHT_TYPE_POINT 1
#define k_ILIGHT_TYPE_SPOT 2
#define k_ILIGHT_TYPE_SPOTSOFT 3

struct iLight
{
    U32 type;
    RpLight* hw;
    RpLightTie lightTie;
    xSphere sph;
    F32 radius_sq;
    xFColor color;
    xVec3 dir;
    F32 coneangle;
};

struct xModelInstance;
struct xEnv;

void iLightInit();
void iLightDeinit();
iLight* iLightCreate(iLight* light, U32 type);
void iLightSetColor(iLight* light, const xFColor& col);
void iLightGetColor(iLight* light, xFColor& col);
void iLightSetPos(iLight* light, const xVec3& pos);
void iLightGetPos(iLight* light, xVec3& pos);
void iLightSetRadius(iLight* light, F32 radius);
void iLightSetConeAngle(iLight* light, F32 coneAngle); // UNUSED
xSphere* iLightGetBoundingSphere(iLight* light);
void iLightDestroy(iLight* light);
void iLightAddForModel(xModelInstance* minst, iLight** lights, S32 numLights);
void iLightRemoveFromModel(xModelInstance* minst, iLight** lights, S32 numLights);
void iLightEnv(iLight* light, S32 env);
F32 iLightGetLuminance(iLight* light); // UNUSED
void iLightJSPPreRender(xEnv* env, iLight* light);
void iLightJSPPostRender(xEnv* env);
#if DEBUG || RELEASE
void iLightAddTweak(iLight* light, const char* name);
#endif

#endif
