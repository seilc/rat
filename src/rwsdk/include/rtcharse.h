#ifndef RTCHARSE_H
#define RTCHARSE_H

#include "rwcore.h"

typedef struct RtCharsetDesc RtCharsetDesc;

typedef RwRaster RtCharset;

struct RtCharsetDesc
{
    RwInt32 width;
    RwInt32 height;
    RwInt32 width_internal;
    RwInt32 height_internal;
    RwInt32 count;
    RwInt32 tilewidth;
    RwInt32 tileheight;
};

#ifdef __cplusplus
extern "C" {
#endif

RwBool RtCharsetBufferFlush(void);
void RtCharsetClose(void);
RtCharset* RtCharsetCreate(const RwRGBA* foreGround, const RwRGBA* backGround);
RwBool RtCharsetDestroy(RtCharset* charSet);
RtCharset* RtCharsetGetDesc(RtCharset* charset, RtCharsetDesc* desc);
RwBool RtCharsetOpen(void);
RtCharset* RtCharsetPrint(RtCharset* charSet, const RwChar* string, RwInt32 x, RwInt32 y);
RtCharset* RtCharsetPrintBuffered(RtCharset* charSet, const RwChar* string, RwInt32 x, RwInt32 y, RwBool hideSpaces);
RtCharset* RtCharsetSetColors(RtCharset* charSet, const RwRGBA* foreGround, const RwRGBA* backGround);

#ifdef __cplusplus
}
#endif

#endif
