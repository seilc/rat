#ifndef CHRPRINT_H
#define CHRPRINT_H

#include "rtcharse.h"

typedef struct _RtCharsetBuffer _RtCharsetBuffer;

struct _RtCharsetBuffer
{
    RwBool initialised;
    RwRaster* charSet;
    RwUInt32 numChars;
    RwIm2DVertex* vertices;
    RwImVertexIndex* indices;
};

// GUESSED NAMES
#define rtCHARSETBUFFERSIZE 1024
#define rtCHARSETVERTSPERCHAR 4
#define rtCHARSETINDICESPERCHAR 6

#ifdef __cplusplus
extern "C" {
#endif

extern _RtCharsetBuffer _rtgBuffer;

RwUInt8* _rtCharsetAtariFontGet(RtCharsetDesc* desc, RwInt32* rasSize);

#ifdef __cplusplus
}
#endif

#endif
