#ifndef XSURFACE_H
#define XSURFACE_H

#include "xBase.h"

struct xEnt;

// xSurface::type
// GUESSED NAMES
#define k_XSURFACE_TYPE_ENT 1
#define k_XSURFACE_TYPE_OBJ 2
#define k_XSURFACE_TYPE_UI 3

// xSurface::state
// GUESSED NAMES
#define k_XSURFACE_STATE_ON 0
#define k_XSURFACE_STATE_OFF 1

struct xSurface : xBase
{
    U32 idx;
    U32 type;
    union
    {
        U32 mat_idx;
        xEnt* ent;
        void* obj;
    };
    F32 friction;
    U8 state;
    U8 pad[3];
    void* moprops;
};

void xSurfaceInit(U16 num_surfs);
void xSurfaceInit(U16 num_surfs, const xSurface* dflt); // UNUSED
void xSurfaceExit();
void xSurfaceSave(xSurface* ent, xSerial* s);
void xSurfaceLoad(xSurface* ent, xSerial* s);
void xSurfaceReset(xSurface*);
U16 xSurfaceGetNumSurfaces();
xSurface* xSurfaceGetByIdx(U16 n);
xSurface* xSurfaceGetByName(const char* name); // UNUSED

#endif
