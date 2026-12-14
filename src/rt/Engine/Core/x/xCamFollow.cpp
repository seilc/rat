#include "xCommon.h"
#include "xCamFollow.h"

#include "containers.h"
#include "xCollideFast.h"
#include "xCollideSweptSphere.h"
#include "xEnt.h"
#include "xPtankPool.h"
#include "xScene.h"
#include "zPlayerContainer.h"

#include "decomp.h"

extern xGrid colls_grid;
extern xGrid colls_oso_grid;

static void SweptSphereHitsCamFollowEnt(xScene*, xRay3* ray, xQCData* qcd, xEnt* ent, void* data); // UNUSED

DECOMP_FORCEBLOCK((xVec3& loc, const xCamCoordCylinder& c) {
    xCam::coord_to_world(loc, c);
})

DECOMP_FORCEFLOAT(0.0f)
DECOMP_FORCEBLOCK((xVec2* v, const xVec3* t) {
    v->assign(t->x, t->z);
})

DECOMP_FORCEBLOCK((xVec3* v, F32 f) {
    *v /= xsqrt(f);
    v->negate();
    xatan2(v->x, v->z);
})

DECOMP_FORCEBLOCK((xCamConfigFollow::zone_data& o, const xCamConfigFollow::zone_data& i, F32 s) {
    xCam::blend3(o, i, i, i, s);
})

DECOMP_FORCEBLOCK((F32& s, F32& v, F32 dt, F32 k) {
    F32 e = xDampSpringCoeff(dt, k);
    xCam::spring_interp(s, v, s, s, dt, k, e);
    xCam::spring_interp(s, v, s, s, dt, k);
    xDampSpring(s, v, dt, k);
})

DECOMP_FORCEBLOCK((xVec3* v, xVec2* o) {
    xSweptSphere sws;
    xVec3Length(v);
    o->length();
})

DECOMP_FORCEBLOCK((xVec2* a, const xVec2& b, F32 f) {
    *a = b;
    *a /= f;
    *a *= f;
    *a -= b;
    a->dot(b);
})

DECOMP_FORCEBLOCK((xEnt* ent) {
    xEntIsVisible(ent);
})
