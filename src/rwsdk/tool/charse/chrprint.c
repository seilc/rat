#include "chrprint.h"
#include "rpdbgerr.h"

_RtCharsetBuffer _rtgBuffer = { FALSE, NULL, 0, NULL, NULL };

static RwInt32 CharsetProcessString(const RwChar* string, RwUInt32 length, RtCharset* charSet, RwInt32 x, RwInt32 y, RwIm2DVertex* vertices, RwImVertexIndex* indices, RwInt32 firstVertex, RwBool hideSpaces)
{
    static RwChar space[] = " ";
    RtCharsetDesc desc;
    RwCamera* camera;
    RwRaster* dest;
    RwInt32 rasterWidth, rasterHeight;
    RwInt32 width, height;
    RwReal scaleU, scaleV;
    RwReal offsetU, offsetV;
    RwReal nearScreenZ, recipCameraZ;
    RwInt32 numChars;
    RwUInt32 i;

    RWFUNCTION("CharsetProcessString");
    RWASSERT(NULL != string);
    RWASSERT(length > 0);
    RWASSERT(NULL != charSet);
    RWASSERT(NULL != vertices);
    RWASSERT(NULL != indices);

    _rtCharsetAtariFontGet(&desc, &height);

    rasterHeight = RwRasterGetHeight(charSet);
    rasterWidth = RwRasterGetWidth(charSet);
    scaleV = ((RwReal)1) / (RwReal)rasterHeight;
    scaleU = ((RwReal)1) / (RwReal)rasterWidth;
    offsetU = ((RwReal)0.5) / (RwReal)rasterWidth;
    offsetV = ((RwReal)0.5) / (RwReal)rasterHeight;

    camera = RwCameraGetCurrentCamera();
    RWASSERT(NULL != camera);
    dest = RwCameraGetRaster(camera);
    RWASSERT(NULL != dest);

    height = RwRasterGetHeight(dest);
    width = RwRasterGetWidth(dest);
    nearScreenZ = RwIm2DGetNearScreenZ();
    recipCameraZ = ((RwReal)1) / RwCameraGetNearClipPlane(camera);

    if (!hideSpaces)
    {
        // BUG: never restored for later calls
        space[0] = '\0';
    }

    numChars = 0;
    for (i = 0; i < length; i++)
    {
        if (string[i] != space[0])
        {
            RwRect destRect;
            RwRect srcRect;

            destRect.x = x + (RwInt32)i * desc.width;
            destRect.y = y;
            destRect.w = destRect.x + desc.width;
            destRect.h = destRect.y + desc.height;

            if ((destRect.y < height) && (destRect.h > 0) && (destRect.x < width) && (destRect.w > 0))
            {
                const RwUInt32 glyph = string[i] - ' ';
                RwInt32 j;

                srcRect.y = glyph / (RwUInt32)desc.tilewidth;
                srcRect.x = glyph - srcRect.y * desc.tilewidth;
                srcRect.x *= desc.width_internal;
                srcRect.y *= desc.height_internal;
                srcRect.w = srcRect.x + desc.width;
                srcRect.h = srcRect.y + desc.height;

                if (destRect.y < 0)
                {
                    srcRect.y -= destRect.y;
                    destRect.y = 0;
                }

                if (destRect.h > height - 1)
                {
                    srcRect.h = srcRect.y + (height - 1) - destRect.y;
                    destRect.h = height - 1;
                }

                if (destRect.x < 0)
                {
                    srcRect.x -= destRect.x;
                    destRect.x = 0;
                }

                if (destRect.w > width - 1)
                {
                    srcRect.w = srcRect.x + (width - 1) - destRect.x;
                    destRect.w = width - 1;
                }

                RwIm2DVertexSetU(&vertices[numChars * rtCHARSETVERTSPERCHAR + 0], (RwReal)srcRect.x * scaleU + offsetU, recipCameraZ);
                RwIm2DVertexSetV(&vertices[numChars * rtCHARSETVERTSPERCHAR + 0], (RwReal)srcRect.y * scaleV + offsetV, recipCameraZ);
                RwIm2DVertexSetU(&vertices[numChars * rtCHARSETVERTSPERCHAR + 1], (RwReal)srcRect.x * scaleU + offsetU, recipCameraZ);
                RwIm2DVertexSetV(&vertices[numChars * rtCHARSETVERTSPERCHAR + 1], (RwReal)srcRect.h * scaleV + offsetV, recipCameraZ);
                RwIm2DVertexSetU(&vertices[numChars * rtCHARSETVERTSPERCHAR + 2], (RwReal)srcRect.w * scaleU + offsetU, recipCameraZ);
                RwIm2DVertexSetV(&vertices[numChars * rtCHARSETVERTSPERCHAR + 2], (RwReal)srcRect.h * scaleV + offsetV, recipCameraZ);
                RwIm2DVertexSetU(&vertices[numChars * rtCHARSETVERTSPERCHAR + 3], (RwReal)srcRect.w * scaleU + offsetU, recipCameraZ);
                RwIm2DVertexSetV(&vertices[numChars * rtCHARSETVERTSPERCHAR + 3], (RwReal)srcRect.y * scaleV + offsetV, recipCameraZ);

                RwIm2DVertexSetScreenX(&vertices[numChars * rtCHARSETVERTSPERCHAR + 0], (RwReal)destRect.x);
                RwIm2DVertexSetScreenY(&vertices[numChars * rtCHARSETVERTSPERCHAR + 0], (RwReal)destRect.y);
                RwIm2DVertexSetScreenX(&vertices[numChars * rtCHARSETVERTSPERCHAR + 1], (RwReal)destRect.x);
                RwIm2DVertexSetScreenY(&vertices[numChars * rtCHARSETVERTSPERCHAR + 1], (RwReal)destRect.h);
                RwIm2DVertexSetScreenX(&vertices[numChars * rtCHARSETVERTSPERCHAR + 2], (RwReal)destRect.w);
                RwIm2DVertexSetScreenY(&vertices[numChars * rtCHARSETVERTSPERCHAR + 2], (RwReal)destRect.h);
                RwIm2DVertexSetScreenX(&vertices[numChars * rtCHARSETVERTSPERCHAR + 3], (RwReal)destRect.w);
                RwIm2DVertexSetScreenY(&vertices[numChars * rtCHARSETVERTSPERCHAR + 3], (RwReal)destRect.y);

                for (j = 0; j < rtCHARSETVERTSPERCHAR; j++)
                {
                    RwIm2DVertexSetRecipCameraZ(&vertices[numChars * rtCHARSETVERTSPERCHAR + j], recipCameraZ);
                    RwIm2DVertexSetScreenZ(&vertices[numChars * rtCHARSETVERTSPERCHAR + j], nearScreenZ);
                    RwIm2DVertexSetIntRGBA(&vertices[numChars * rtCHARSETVERTSPERCHAR + j], 255, 255, 255, 255);
                }

                indices[numChars * rtCHARSETINDICESPERCHAR + 0] = (RwImVertexIndex)(firstVertex + numChars * rtCHARSETVERTSPERCHAR + 0);
                indices[numChars * rtCHARSETINDICESPERCHAR + 1] = (RwImVertexIndex)(firstVertex + numChars * rtCHARSETVERTSPERCHAR + 1);
                indices[numChars * rtCHARSETINDICESPERCHAR + 2] = (RwImVertexIndex)(firstVertex + numChars * rtCHARSETVERTSPERCHAR + 2);
                indices[numChars * rtCHARSETINDICESPERCHAR + 3] = (RwImVertexIndex)(firstVertex + numChars * rtCHARSETVERTSPERCHAR + 0);
                indices[numChars * rtCHARSETINDICESPERCHAR + 4] = (RwImVertexIndex)(firstVertex + numChars * rtCHARSETVERTSPERCHAR + 2);
                indices[numChars * rtCHARSETINDICESPERCHAR + 5] = (RwImVertexIndex)(firstVertex + numChars * rtCHARSETVERTSPERCHAR + 3);

                numChars++;
            }
        }
    }

    RWRETURN(numChars);
}

static RtCharset* CharsetPrintNoSubRaster(RtCharset* charSet, const RwChar* string, RwInt32 x, RwInt32 y)
{
    RwIm2DVertex* vertices;
    RwImVertexIndex* indices;
    RwInt32 length;
    RwInt32 numChars;
    RwBool zTest, zWrite;
    RwBlendFunction srcBlend, destBlend;
    RwRaster* raster;
    RwTextureFilterMode filter;
    RwCullMode cullMode;

    RWFUNCTION("CharsetPrintNoSubRaster");

    length = strlen(string);
    if (length == 0)
    {
        RWRETURN(charSet);
    }

    vertices = (RwIm2DVertex*)RwMalloc(length * rtCHARSETVERTSPERCHAR * sizeof(RwIm2DVertex), rwMEMHINTDUR_FUNCTION | rwPLUGIN_ID);
    indices = (RwImVertexIndex*)RwMalloc(length * rtCHARSETINDICESPERCHAR * sizeof(RwImVertexIndex), rwMEMHINTDUR_FUNCTION | rwPLUGIN_ID);

    if (vertices && indices)
    {
        numChars = CharsetProcessString(string, length, charSet, x, y, vertices, indices, 0, FALSE);
        if (numChars <= 0)
        {
            RwFree(indices);
            RwFree(vertices);

            RWRETURN((RtCharset*)NULL);
        }

        RwRenderStateGet(rwRENDERSTATEZTESTENABLE, (void*)&zTest);
        RwRenderStateGet(rwRENDERSTATEZWRITEENABLE, (void*)&zWrite);
        RwRenderStateGet(rwRENDERSTATESRCBLEND, (void*)&srcBlend);
        RwRenderStateGet(rwRENDERSTATEDESTBLEND, (void*)&destBlend);
        RwRenderStateGet(rwRENDERSTATETEXTURERASTER, (void*)&raster);
        RwRenderStateGet(rwRENDERSTATETEXTUREFILTER, (void*)&filter);
        RwRenderStateGet(rwRENDERSTATECULLMODE, (void*)&cullMode);

        RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void*)FALSE);
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)FALSE);
        RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, (void*)rwFILTERNEAREST);
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, (void*)charSet);
        RwRenderStateSet(rwRENDERSTATESRCBLEND, (void*)rwBLENDSRCALPHA);
        RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDINVSRCALPHA);
        RwRenderStateSet(rwRENDERSTATECULLMODE, (void*)rwCULLMODECULLNONE);

        RwIm2DRenderIndexedPrimitive(rwPRIMTYPETRILIST, vertices, numChars * rtCHARSETVERTSPERCHAR, indices, numChars * rtCHARSETINDICESPERCHAR);

        RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void*)zTest);
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)zWrite);
        RwRenderStateSet(rwRENDERSTATESRCBLEND, (void*)srcBlend);
        RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)destBlend);
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, (void*)raster);
        RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, (void*)filter);
        RwRenderStateSet(rwRENDERSTATECULLMODE, (void*)cullMode);

        RwFree(indices);
        RwFree(vertices);

        RWRETURN(charSet);
    }
    else
    {
        if (vertices)
        {
            RwFree(vertices);
        }
        else if (indices)
        {
            RwFree(indices);
        }

        RWERROR((E_RW_NOMEM, length * (rtCHARSETVERTSPERCHAR * sizeof(RwIm2DVertex) + rtCHARSETINDICESPERCHAR * sizeof(RwImVertexIndex))));
        RWRETURN((RtCharset*)NULL);
    }
}

RwBool RtCharsetBufferFlush(void)
{
    RWFUNCTION("RtCharsetBufferFlush");
    RWASSERT(_rtgBuffer.initialised != FALSE);

    if (_rtgBuffer.numChars > 0)
    {
        RwBool zTest, zWrite;
        RwBlendFunction srcBlend, destBlend;
        RwRaster* raster;
        RwTextureFilterMode filter;
        RwCullMode cullMode;

        RWASSERT(NULL != _rtgBuffer.charSet);

        RwRenderStateGet(rwRENDERSTATEZTESTENABLE, (void*)&zTest);
        RwRenderStateGet(rwRENDERSTATEZWRITEENABLE, (void*)&zWrite);
        RwRenderStateGet(rwRENDERSTATESRCBLEND, (void*)&srcBlend);
        RwRenderStateGet(rwRENDERSTATEDESTBLEND, (void*)&destBlend);
        RwRenderStateGet(rwRENDERSTATETEXTURERASTER, (void*)&raster);
        RwRenderStateGet(rwRENDERSTATETEXTUREFILTER, (void*)&filter);
        RwRenderStateGet(rwRENDERSTATECULLMODE, (void*)&cullMode);

        RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void*)FALSE);
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)FALSE);
        RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, (void*)rwFILTERNEAREST);
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, (void*)_rtgBuffer.charSet);
        RwRenderStateSet(rwRENDERSTATESRCBLEND, (void*)rwBLENDSRCALPHA);
        RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDINVSRCALPHA);
        RwRenderStateSet(rwRENDERSTATECULLMODE, (void*)rwCULLMODECULLNONE);

        RwIm2DRenderIndexedPrimitive(rwPRIMTYPETRILIST, _rtgBuffer.vertices, _rtgBuffer.numChars * rtCHARSETVERTSPERCHAR, _rtgBuffer.indices, _rtgBuffer.numChars * rtCHARSETINDICESPERCHAR);

        RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void*)zTest);
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)zWrite);
        RwRenderStateSet(rwRENDERSTATESRCBLEND, (void*)srcBlend);
        RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)destBlend);
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, (void*)raster);
        RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, (void*)filter);
        RwRenderStateSet(rwRENDERSTATECULLMODE, (void*)cullMode);
    }

    _rtgBuffer.numChars = 0;
    _rtgBuffer.charSet = (RwRaster*)NULL;

    RWRETURN(TRUE);
}

RtCharset* RtCharsetPrintBuffered(RtCharset* charSet, const RwChar* string, RwInt32 x, RwInt32 y, RwBool hideSpaces)
{
    RtCharset* result = (RtCharset*)NULL;
    RwUInt32 length = rwstrlen(string);

    RWFUNCTION("RtCharsetPrintBuffered");
    RWASSERT(charSet);
    RWASSERT(string);
    RWASSERT(_rtgBuffer.initialised != FALSE);

    if (length)
    {
        RtCharsetDesc desc;
        RwInt32 rasSize;

        _rtCharsetAtariFontGet(&desc, &rasSize);

        if ((_rtgBuffer.charSet != NULL) && (charSet != _rtgBuffer.charSet))
        {
            RtCharsetBufferFlush();
        }

        _rtgBuffer.charSet = charSet;

        while ((length = strlen(string)) != 0)
        {
            const RwUInt32 numFree = rtCHARSETBUFFERSIZE - _rtgBuffer.numChars;

            if (length >= numFree)
            {
                _rtgBuffer.numChars += CharsetProcessString(string, numFree, charSet, x, y, &_rtgBuffer.vertices[_rtgBuffer.numChars * rtCHARSETVERTSPERCHAR], &_rtgBuffer.indices[_rtgBuffer.numChars * rtCHARSETINDICESPERCHAR], _rtgBuffer.numChars * rtCHARSETVERTSPERCHAR, hideSpaces);
                RtCharsetBufferFlush();

                _rtgBuffer.charSet = charSet;
                string += numFree;
                x += numFree * desc.width;
            }
            else
            {
                _rtgBuffer.numChars += CharsetProcessString(string, length, charSet, x, y, &_rtgBuffer.vertices[_rtgBuffer.numChars * rtCHARSETVERTSPERCHAR], &_rtgBuffer.indices[_rtgBuffer.numChars * rtCHARSETINDICESPERCHAR], _rtgBuffer.numChars * rtCHARSETVERTSPERCHAR, hideSpaces);
                break;
            }
        }

        if (_rtgBuffer.numChars <= 0)
        {
            _rtgBuffer.charSet = (RwRaster*)NULL;
        }

        result = charSet;
    }

    RWRETURN(result);
}

RtCharset* RtCharsetPrint(RtCharset* charSet, const RwChar* string, RwInt32 x, RwInt32 y)
{
    RtCharset* result;

    RWFUNCTION("RtCharsetPrint");
    RWASSERT(charSet);
    RWASSERT(string);

    result = CharsetPrintNoSubRaster(charSet, string, x, y);

    RWRETURN(result);
}
