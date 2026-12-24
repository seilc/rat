#ifndef XSCRPULSEGLARE_H
#define XSCRPULSEGLARE_H

#include "xMath3.h"

// xPulseGlare::flags
// GUESSED NAMES
#define k_XPULSEGLARE_ON 0x1
#define k_XPULSEGLARE_TIMED 0x2
#define k_XPULSEGLARE_FIXED_SIZE 0x4
#define k_XPULSEGLARE_ROTATE 0x8
#define k_XPULSEGLARE_INVERT 0x10
#define k_XPULSEGLARE_OFFSET 0x20
#define k_XPULSEGLARE_FACE_CAMERA 0x40
#define k_XPULSEGLARE_NOISE 0x80
#define k_XPULSEGLARE_RESERVED 0x100

S32 xScrFX_PulseGlaresAdd(RwRaster* raster); // UNUSED
S32 xScrFX_PulseGlaresAdd(U32 glareID); // UNUSED
void xScrFX_PulseGlaresRender(const xMat4x3& mat);
void xScrFX_PulseGlaresUpdate(F32 dt);
void xScrFX_PulseGlaresReset();
void xScrFX_PulseGlaresUpdatePos(S32 idx, xVec3* pos); // UNUSED
void xScrFX_PulseGlaresUpdateDir(S32 idx, xVec3* dir); // UNUSED
void xScrFX_PulseGlaresUpdateSize(S32 idx, F32 size); // UNUSED
void xScrFX_PulseGlaresSetScale(S32 idx, F32 scale); // UNUSED
void xScrFX_PulseGlaresSetLifetime(S32 idx, F32 lifetime); // UNUSED
void xScrFX_PulseGlaresSetFlag(S32 idx, S32 flag, bool reverse); // UNUSED
bool xScrFX_PulseGlaresCheckFlag(S32 idx, S32 flag); // UNUSED

#endif
