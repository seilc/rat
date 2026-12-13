#ifndef XFMV_H
#define XFMV_H

#include "iFMV.h"

typedef void(*xFMVPauseSoundCallback)(bool doPause); // GUESSED NAME

void xFMVPauseSound(bool doPause);
xFMVPauseSoundCallback xFMVSetPauseSoundCB(xFMVPauseSoundCallback pauseSoundCB); // UNUSED
F32 xFMVSetVolumeScale(F32 FMVVolumeScale); // UNUSED
S32 xFMVGetBinkCompliantVolume();
RwTexture* xFMVGetTexture(MOVIE* pMovie, U16 looping, U16 freezeframed, U32 startframe, U32 endframe, U32);

#endif
