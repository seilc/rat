#include "rttilerd.h"
#include "rpdbgerr.h"

// GUESSED NAMES
#define rwSUNRASTERMAGICSWAPPED 0x956AA659
#define rtTILEIMAGEDEPTH 32
#define rtTILEFILEDEPTH 24

typedef struct RwSunRasterHeader RwSunRasterHeader;
typedef struct RtTileGlobalVars RtTileGlobalVars;

// GUESSED NAMES
enum RtTileRenderType
{
    rtTILERENDERTYPENONE,
    rtTILERENDERTYPECAMERA,
    rtTILERENDERTYPESCENE,
};

// GUESSED NAMES
enum RwSunRasterType
{
    rwSUNRASTERTYPESTANDARD = 1,
};

// GUESSED NAMES
enum RwSunRasterMapType
{
    rwSUNRASTERMAPTYPERGB = 1,
};

struct RwSunRasterHeader
{
    RwInt32 magic;
    RwInt32 width;
    RwInt32 height;
    RwInt32 bitsPerPixel;
    RwInt32 imageLength;
    RwInt32 type;
    RwInt32 mapType;
    RwInt32 mapLength;
};

struct RtTileGlobalVars
{
    RwInt32 tileRenderType;
    RwChar* imageFilename;
    RwStream* imageStream;
    RwInt32 imageWidth;
    RwInt32 imageHeight;
    RwInt32 tileWidth;
    RwInt32 tileHeight;
    RwInt32 imageTileX;
    RwInt32 imageTileY;
    RwInt32 imageBufferSize;
    RwInt32 scaleOldWidth;
    RwInt32 scaleOldHeight;
    RwInt32* imageBuffer;
};

// GUESSED NAME
#define rtTILESWAPLONG(_long, _bytes, _tmp)  \
    MACRO_START                              \
    {                                        \
        *(RwInt32*)&(_bytes)[0] = *(_long);  \
        (_tmp) = (_bytes)[0];                \
        (_bytes)[0] = (_bytes)[3];           \
        (_bytes)[3] = (_tmp);                \
        (_tmp) = (_bytes)[1];                \
        (_bytes)[1] = (_bytes)[2];           \
        (_bytes)[2] = (_tmp);                \
        *(_long) = *(RwInt32*)&(_bytes)[0];  \
    }                                        \
    MACRO_STOP

static RtTileGlobalVars* _tkImageTileSetUpGlobals(RtTileGlobalVars* tkGlobals, RwInt32 iWidth, RwInt32 iHeight, RwInt32 tWidth, RwInt32 tHeight, void* pData)
{
    RtTileGlobalVars* results;
    RwSunRasterHeader srHeader;
    RwInt32 i, stride, *npData;
    RwUInt8 caTmp[sizeof(RwInt32)], cTmp;
    RWFUNCTION("_tkImageTileSetUpGlobals");

    results = tkGlobals;

    srHeader.bitsPerPixel = rtTILEFILEDEPTH;
    srHeader.mapLength = 0;
    srHeader.width = iWidth;
    srHeader.height = iHeight;
    srHeader.type = rwSUNRASTERTYPESTANDARD;
    srHeader.mapType = rwSUNRASTERMAPTYPERGB;

    stride = (srHeader.width * srHeader.bitsPerPixel + 7) / 8;
    stride = (stride + 1) & ~1;

    srHeader.imageLength = stride * iHeight;

    npData = (RwInt32*)&srHeader;

    for (i = sizeof(RwSunRasterHeader) / sizeof(RwInt32); i; i--)
    {
        rtTILESWAPLONG(npData, caTmp, cTmp);

        npData++;
    }

    srHeader.magic = rwSUNRASTERMAGICSWAPPED;

    tkGlobals->imageWidth = iWidth;
    tkGlobals->imageHeight = iHeight;
    tkGlobals->tileWidth = tWidth;
    tkGlobals->tileHeight = tHeight;
    tkGlobals->imageTileX = iWidth / tWidth;
    tkGlobals->imageTileY = iHeight / tHeight;

    tkGlobals->imageFilename = (RwChar*)pData;

    tkGlobals->imageStream = RwStreamOpen(rwSTREAMFILENAME, rwSTREAMWRITE, tkGlobals->imageFilename);

    if (tkGlobals->imageStream)
    {
        RwStreamWrite(tkGlobals->imageStream, &srHeader, sizeof(RwSunRasterHeader));

        tkGlobals->imageBufferSize = tkGlobals->imageTileX * tWidth * tHeight * 3;

        tkGlobals->imageBuffer = (RwInt32*)RwMalloc_L(tkGlobals->imageBufferSize, rwMEMHINTDUR_EVENT | rwPLUGIN_ID, 262);

        // BUG: imageBuffer can be NULL
        memset(tkGlobals->imageBuffer, 0, tkGlobals->imageBufferSize);
    }
    else
    {
        tkGlobals->imageBuffer = NULL;
    }

    RWRETURN(results);
}

static RwCamera* _tkTileRender(RwCamera* camera, RwInt32 iWidth, RwInt32 iHeight, RwInt32 tWidth, RwInt32 tHeight, RtTileRenderCallBack renderCallBack, RtTileArchiveCallBack archiveCallBack, void* pData, RwInt32 tileRenderType)
{
    RwCamera *result, *tileCamera;
    RwImage* imageTile;
    RwRaster *camRaster, *camZRaster, *subRaster, *subZRaster;
    RwCameraProjection rwProjection;
    RwFrame *newFrame, *oldFrame;
    RwMatrix *oldLTM, *newMatrix;
    RwV2d newOffset, oldOffset;
    RwV2d oldWindow, newWindow, tmpWindow;
    RwRect tileRect;
    RwInt32 nX, nY, tileScaleX, tileScaleY;
    RwReal imageScaleX, imageScaleY, invTileScaleX, invTileScaleY;
    RwReal imageXProgress, imageYProgress;
    RwReal oldRatio, newRatio;
    const RwV2d* oldView;
    RwInt32 rasWidth, rasHeight;
    RtTileGlobalVars tkGlobals;
    void* usePData;

    RWFUNCTION("_tkTileRender");

    if (iWidth < 1 || iHeight < 1 || tWidth < 1 || tHeight < 1 || iWidth < tWidth || iHeight < tHeight || camera == NULL)
    {
        RWRETURN((RwCamera*)NULL);
    }
    if ((iWidth % tWidth) > 0 || (iHeight % tHeight) > 0)
        RWRETURN((RwCamera*)NULL);

    result = camera;

    imageTile = (RwImage*)NULL;
    subRaster = (RwRaster*)NULL;
    subZRaster = (RwRaster*)NULL;
    newFrame = (RwFrame*)NULL;
    newMatrix = (RwMatrix*)NULL;

    tkGlobals.tileRenderType = tileRenderType;

    tkGlobals.imageStream = (RwStream*)NULL;
    tkGlobals.imageBuffer = (RwInt32*)NULL;

    tileCamera = RwCameraCreate();

    rwProjection = RwCameraGetProjection(camera);

    camRaster = RwCameraGetRaster(camera);
    camZRaster = RwCameraGetZRaster(camera);

    oldFrame = RwCameraGetFrame(camera);
    oldLTM = RwFrameGetLTM(oldFrame);

    oldView = RwCameraGetViewOffset(camera);
    oldOffset.x = oldView->x;
    oldOffset.y = oldView->y;

    oldView = RwCameraGetViewWindow(camera);
    oldWindow.x = oldView->x;
    oldWindow.y = oldView->y;

    if (result)
    {
        tileCamera->beginUpdate = camera->beginUpdate;
        tileCamera->endUpdate = camera->endUpdate;

        RwCameraSetNearClipPlane(tileCamera, RwCameraGetNearClipPlane(camera));
        RwCameraSetFarClipPlane(tileCamera, RwCameraGetFarClipPlane(camera));

        RwCameraSetProjection(tileCamera, rwProjection);

        rasWidth = RwRasterGetWidth(camRaster);
        rasHeight = RwRasterGetHeight(camRaster);

        imageScaleX = (RwReal)iWidth / (RwReal)rasWidth;
        imageScaleY = (RwReal)iHeight / (RwReal)rasHeight;

        if (rasWidth >= tWidth && rasHeight >= tHeight)
        {
            tileRect.x = 0;
            tileRect.y = 0;
            tileRect.w = tWidth;
            tileRect.h = tHeight;

            subRaster = RwRasterCreate(0, 0, 0, rwRASTERTYPECAMERA);

            if (subRaster)
            {
                RwRasterSubRaster(subRaster, camRaster, &tileRect);
                RwCameraSetRaster(tileCamera, subRaster);
            }
            else
                result = (RwCamera*)NULL;

            subZRaster = RwRasterCreate(0, 0, 0, rwRASTERTYPEZBUFFER);

            // BUG: tests subRaster, not subZRaster
            if (subRaster)
            {
                RwRasterSubRaster(subZRaster, camZRaster, &tileRect);
                RwCameraSetZRaster(tileCamera, subZRaster);
            }
            else
                result = (RwCamera*)NULL;
        }
        else
            result = (RwCamera*)NULL;
    }

    if (result)
    {
        imageTile = RwImageCreate(tWidth, tHeight, rtTILEIMAGEDEPTH);

        if (imageTile == (RwImage*)NULL)
            result = (RwCamera*)NULL;
        else
        {
            if (!RwImageAllocatePixels(imageTile))
                result = (RwCamera*)NULL;
        }
    }

    if (result)
    {
        newFrame = RwFrameCreate();

        if (newFrame)
        {
            RwMatrixCopy(RwFrameGetMatrix(newFrame), oldLTM);
            newMatrix = RwFrameGetMatrix(newFrame);
            RwCameraSetFrame(tileCamera, newFrame);
        }
        else
            result = (RwCamera*)NULL;
    }

    if (result)
    {
        tileScaleX = iWidth / tWidth;
        tileScaleY = iHeight / tHeight;

        invTileScaleX = 1.0f / (RwReal)tileScaleX;
        invTileScaleY = 1.0f / (RwReal)tileScaleY;

        if (tileRenderType == rtTILERENDERTYPESCENE)
        {
            tmpWindow.x = (iWidth >= iHeight) ? 1.0f : (RwReal)iWidth / (RwReal)iHeight;

            tmpWindow.y = (iWidth <= iHeight) ? 1.0f : (RwReal)iHeight / (RwReal)iWidth;

            newWindow.x = tmpWindow.x * invTileScaleX;
            newWindow.y = tmpWindow.y * invTileScaleY;
        }
        else
        {
            if (iWidth > iHeight)
            {
                newWindow.y = oldWindow.y / (RwReal)tileScaleY;
                newWindow.x = newWindow.y * (RwReal)tWidth / (RwReal)tHeight;
            }
            else
            {
                newWindow.x = oldWindow.x / (RwReal)tileScaleX;
                newWindow.y = newWindow.x * (RwReal)tHeight / (RwReal)tWidth;
            }
        }

        oldRatio = oldWindow.y / oldWindow.x;
        newRatio = (RwReal)iHeight / (RwReal)iWidth;

        if (oldRatio > newRatio)
        {
            tkGlobals.scaleOldHeight = iHeight;
            tkGlobals.scaleOldWidth = RwInt32FromRealMacro((RwReal)iWidth * (newRatio / oldRatio));
        }
        else
        {
            tkGlobals.scaleOldWidth = iWidth;
            tkGlobals.scaleOldHeight = RwInt32FromRealMacro((RwReal)iHeight * (oldRatio / newRatio));
        }

        RwCameraSetViewWindow(tileCamera, &newWindow);

        tmpWindow.x = newWindow.x;
        tmpWindow.y = newWindow.y;

        newWindow.x *= 2.0f;
        newWindow.y *= 2.0f;

        if (archiveCallBack == RtTileDefaultArchive && pData != NULL)
        {
            _tkImageTileSetUpGlobals(&tkGlobals, iWidth, iHeight, tWidth, tHeight, pData);

            usePData = (void*)&tkGlobals;
        }
        else
        {
            usePData = pData;
        }

        imageYProgress = oldWindow.y;

        newOffset.y = -(oldWindow.y - 0.5f * newWindow.y);

        for (nY = 0; nY < tileScaleY; nY++)
        {
            tmpWindow.x = 0.5f * newWindow.x;
            imageXProgress = oldWindow.x;

            newOffset.x = oldWindow.x - 0.5f * newWindow.x;

            for (nX = 0; nX < tileScaleX; nX++)
            {
                if (tmpWindow.x > 0.0f && tmpWindow.y > 0.0f)
                {
                    RwV2d tmpV2d;
                    RwV3d tmpV3d;

                    RwV3dScale(&tmpV3d, &oldLTM->right, newOffset.x);
                    RwV3dAdd(&newMatrix->pos, &tmpV3d, &oldLTM->pos);

                    RwV3dScale(&tmpV3d, &oldLTM->up, -newOffset.y);
                    RwV3dAdd(&newMatrix->pos, &tmpV3d, &newMatrix->pos);

                    RwMatrixOptimize(newMatrix, (RwMatrixTolerance*)NULL);

                    if (rwProjection == rwPERSPECTIVE)
                    {
                        tmpV2d.x = newOffset.x + oldOffset.x;
                        tmpV2d.y = newOffset.y + oldOffset.y;

                        RwCameraSetViewOffset(tileCamera, &tmpV2d);
                    }

                    RwFrameUpdateObjects(newFrame);

                    if (renderCallBack(tileCamera, nX, nY, pData) != tileCamera)
                    {
                        result = (RwCamera*)NULL;
                    }
                }
                else
                    nX = tileScaleX;

                if (result)
                {
                    RwImageSetFromRaster(imageTile, subRaster);

                    if (archiveCallBack(imageTile, nX, nY, usePData) == (RwImage*)NULL)
                    {
                        result = (RwCamera*)NULL;
                    }
                }

                if (!result)
                    break;

                imageXProgress -= 0.5f * newWindow.x;

                if (tileRenderType == rtTILERENDERTYPECAMERA)
                {
                    if (imageXProgress > 0.5f * newWindow.x)
                        tmpWindow.x = 0.5f * newWindow.x;
                    else
                        tmpWindow.x = imageXProgress;
                }

                newOffset.x -= newWindow.x;
            }

            if (!result)
                break;

            imageYProgress -= 0.5f * newWindow.y;

            if (tileRenderType == rtTILERENDERTYPECAMERA)
            {
                if (imageYProgress > 0.5f * newWindow.y)
                    tmpWindow.y = 0.5f * newWindow.y;
                else
                    tmpWindow.y = imageYProgress;
            }

            newOffset.y += newWindow.y;
        }
    }

    if (newFrame)
        RwFrameDestroy(newFrame);
    if (imageTile)
        RwImageDestroy(imageTile);
    if (subRaster)
        RwRasterDestroy(subRaster);
    if (subZRaster)
        RwRasterDestroy(subZRaster);

    if (tileCamera)
        RwCameraDestroy(tileCamera);

    if (tkGlobals.imageStream)
        RwStreamClose(tkGlobals.imageStream, NULL);
    if (tkGlobals.imageBuffer)
        RwFree(tkGlobals.imageBuffer);

    RWRETURN(result);
}

RwCamera* RtTileRender(RwCamera* camera, RwInt32 iWidth, RwInt32 iHeight, RwInt32 tWidth, RwInt32 tHeight, RtTileRenderCallBack renderCallBack, RtTileArchiveCallBack archiveCallBack, void* pData)
{
    RwCamera* result;

    RWFUNCTION("RtTileRender");

    RWASSERT_L(763, renderCallBack);
    RWASSERT_L(764, archiveCallBack);

    result = _tkTileRender(camera, iWidth, iHeight, tWidth, tHeight, renderCallBack, archiveCallBack, pData, rtTILERENDERTYPECAMERA);

    RWRETURN(result);
}

RwImage* RtTileDefaultArchive(RwImage* image, RwInt32 x, RwInt32 y, void* pData)
{
    RWFUNCTION("RtTileDefaultArchive");

    if (pData)
    {
        RwInt32 i, j, iX, iY;
        RwInt32 inStride, outStride;
        RwChar *in, *out, *outPix;
        RwRGBA* inPix;
        RtTileGlobalVars* tkGlobals;

        tkGlobals = (RtTileGlobalVars*)pData;

        if (x < tkGlobals->imageTileX)
        {
            iY = y * tkGlobals->tileHeight;

            in = (RwChar*)RwImageGetPixels(image);
            inStride = RwImageGetStride(image);

            out = (RwChar*)tkGlobals->imageBuffer;
            out += x * tkGlobals->tileWidth * 3;

            outStride = tkGlobals->imageWidth * 3;

            for (j = 0; j < tkGlobals->tileHeight; j++, iY++)
            {
                iX = x * tkGlobals->tileWidth;

                inPix = (RwRGBA*)in;
                outPix = out;

                for (i = 0; i < tkGlobals->tileWidth; i++, iX++)
                {
                    *outPix++ = (RwChar)inPix->blue;
                    *outPix++ = (RwChar)inPix->green;
                    *outPix++ = (RwChar)inPix->red;

                    inPix++;

                    if (tkGlobals->tileRenderType == rtTILERENDERTYPECAMERA)
                        if (iX > tkGlobals->scaleOldWidth)
                            break;
                }

                out += outStride;
                in += inStride;

                if (tkGlobals->tileRenderType == rtTILERENDERTYPECAMERA)
                    if (iY > tkGlobals->scaleOldHeight)
                        break;
            }
        }

        if (x >= tkGlobals->imageTileX - 1)
        {
            RwStreamWrite(tkGlobals->imageStream, tkGlobals->imageBuffer, tkGlobals->imageBufferSize);

            memset(tkGlobals->imageBuffer, 0, tkGlobals->imageBufferSize);
        }
    }

    RWRETURN(image);
}
