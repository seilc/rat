#include "xCommon.h"
#include "zUIBox.h"

#include "containers.h"
#include "iDraw.h"
#include "xCam.h"
#include "xFont.h"
#include "xRenderState.h"
#include "zEvent.h"
#include "zGlobals.h"
#include "zScene.h"

#if DEBUG || RELEASE
namespace
{
    void OnUpdateTexture(const tweak_info& info)
    {
        zUIBox* ui = (zUIBox*)info.context;
        ui->RefreshTextures();
    }

    void AddBoxPartTweaks(const char* baseName, const char* thisName, zUIBoxAsset::Part* asset)
    {
        char buffer[128];
        sprintf(buffer, "%s|%s|U1", baseName, thisName);
        xTWEAK(buffer, &asset->u1, -15.0f, 15.0f, NULL, NULL, DTF_BUFFER);
        sprintf(buffer, "%s|%s|V1", baseName, thisName);
        xTWEAK(buffer, &asset->v1, -15.0f, 15.0f, NULL, NULL, DTF_BUFFER);
        sprintf(buffer, "%s|%s|U2", baseName, thisName);
        xTWEAK(buffer, &asset->u2, -15.0f, 15.0f, NULL, NULL, DTF_BUFFER);
        sprintf(buffer, "%s|%s|V2", baseName, thisName);
        xTWEAK(buffer, &asset->v2, -15.0f, 15.0f, NULL, NULL, DTF_BUFFER);
        sprintf(buffer, "%s|%s|U3", baseName, thisName);
        xTWEAK(buffer, &asset->u3, -15.0f, 15.0f, NULL, NULL, DTF_BUFFER);
        sprintf(buffer, "%s|%s|V3", baseName, thisName);
        xTWEAK(buffer, &asset->v3, -15.0f, 15.0f, NULL, NULL, DTF_BUFFER);
        sprintf(buffer, "%s|%s|U4", baseName, thisName);
        xTWEAK(buffer, &asset->u4, -15.0f, 15.0f, NULL, NULL, DTF_BUFFER);
        sprintf(buffer, "%s|%s|V4", baseName, thisName);
        xTWEAK(buffer, &asset->v4, -15.0f, 15.0f, NULL, NULL, DTF_BUFFER);
        sprintf(buffer, "%s|%s|Color", baseName, thisName);
        xTWEAK_COLOR(buffer, &asset->color, NULL, NULL, DTF_BUFFER);
        sprintf(buffer, "%s|%s|Enabled", baseName, thisName);
        xTWEAK_BOOL(buffer, &asset->enabled, NULL, NULL, DTF_BUFFER);

        sprintf(buffer, "%s|%s|Texture", baseName, thisName);
        static tweak_callback textureCB = tweak_callback::create_update(OnUpdateTexture);
        xTWEAK_SELECT(buffer, &asset->image, all_texture_labels, all_texture_ids, all_texture_count, NULL, NULL, DTF_BUFFER);
    }
} // namespace
#endif

void zUIBox::DoInit()
{
    zUI::DoInit();
    if (linkCount > 0)
        link = (const xLinkAsset*)(GetAsset() + 1);
    curRotation = 0.0f;
}

void zUIBox::DoReset()
{
    zUI::DoReset();
    RefreshTextures();
}

void zUIBox::DoResetMotion()
{
    zUI::DoResetMotion();
    curRotation = 0.0f;
}

void zUIBox::DoHandleEvent(xBase* from, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32 toParamWidgetID)
{
    switch (toEvent) {
    case eEventUIChangeTexture:
    {
        RwTexture* pTexture = (RwTexture*)toParamWidget;
        S32 which = toParam[0];
        if (which != 0) {
            if (pTexture)
                textures[which - 1].Reference(pTexture);
            else
                textures[which - 1].Reference(toParamWidgetID, toParam[0] != 0.0f);
        } else {
            for (S32 i = 0; i < 9; i++)
                if (pTexture)
                    textures[i].Reference(pTexture);
                else
                    textures[i].Reference(toParamWidgetID, toParam[0] != 0.0f);
        }
        break;
    }

    default:
        zUI::DoHandleEvent(from, toEvent, toParam, toParamWidget, toParamWidgetID);
        break;
    }
}

void zUIBox::DoApplyMotionFrame(const zUIMotionFrame* frame)
{
    zUI::DoApplyMotionFrame(frame);
    curRotation = frame->rotation;
}

void zUIBox::DoRender() const
{
    const zUIBoxAsset* asset = GetAsset();

    F32 x1 = current.x, y1 = current.y, x2 = x1 + current.width, y2 = y1 + current.height;

    F32 curBorderWidth = asset->borderWidth * current.width / asset->width;
    F32 curBorderHeight = asset->borderHeight * current.height / asset->height;

    F32 x1i = x1 + curBorderWidth;
    F32 y1i = y1 + curBorderHeight;
    F32 x2i = x2 - curBorderWidth;
    F32 y2i = y2 - curBorderHeight;
    F32 xCenter = 0.0f;
    F32 yCenter = 0.0f;
    if (curRotation != 0.0f) {
        xCenter = (x1 + x2) / 2.0f;
        yCenter = (y1 + y2) / 2.0f;
    }
    xRenderStateBlendModesSet(rwBLENDSRCALPHA, rwBLENDINVSRCALPHA);
    RwRenderStateSet(rwRENDERSTATESHADEMODE, (void*)rwSHADEMODEFLAT);
    RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, (void*)rwFILTERLINEAR);
    RenderPart(0, x1, y1, x1i, y1i, 1.0f, 1.0f, curRotation, xCenter, yCenter);
    RenderPart(1, x2i, y1, x2, y1i, 1.0f, 1.0f, curRotation, xCenter, yCenter);
    RenderPart(2, x1, y2i, x1i, y2, 1.0f, 1.0f, curRotation, xCenter, yCenter);
    RenderPart(3, x2i, y2i, x2, y2, 1.0f, 1.0f, curRotation, xCenter, yCenter);

    F32 yScale = (asset->stretchUVsOnMotionScale ? asset->height - 2.0f * asset->borderHeight : y2i - y1i) / asset->heightPerUV;
    RenderPart(4, x1, y1i, x1i, y2i, 1.0f, asset->scaleVSide ? yScale : 1.0f, curRotation, xCenter, yCenter);
    RenderPart(5, x2i, y1i, x2, y2i, 1.0f, asset->scaleVSide ? yScale : 1.0f, curRotation, xCenter, yCenter);

    F32 xScale = (asset->stretchUVsOnMotionScale ? asset->width - 2.0f * asset->borderWidth : x2i - x1i) / asset->widthPerUV;
    RenderPart(6, x1i, y1, x2i, y1i, asset->scaleHSide ? xScale : 1.0f, 1.0f, curRotation, xCenter, yCenter);
    RenderPart(7, x1i, y2i, x2i, y2, asset->scaleHSide ? xScale : 1.0f, 1.0f, curRotation, xCenter, yCenter);

    if (asset->scaleCenter) {
        yScale = (asset->stretchUVsOnMotionScale ? asset->height - 2.0f * asset->borderHeight : y2i - y1i) / asset->centerHeightPerUV;
        xScale = (asset->stretchUVsOnMotionScale ? asset->width - 2.0f * asset->borderWidth : x2i - x1i) / asset->centerWidthPerUV;
    } else {
        yScale = 1.0f;
        xScale = 1.0f;
    }
    RenderPart(8, x1i, y1i, x2i, y2i, xScale, yScale, curRotation, xCenter, yCenter);
}

#if DEBUG || RELEASE
void zUIBox::DoAddTweaks(const char* baseName)
{
    zUI::DoAddTweaks(baseName);

    zUIBoxAsset* asset = GetAsset();
    char buffer[128];
    AddBoxPartTweaks(baseName, "Upper Left", &asset->parts[0]);
    AddBoxPartTweaks(baseName, "Upper Right", &asset->parts[1]);
    AddBoxPartTweaks(baseName, "Lower Left", &asset->parts[2]);
    AddBoxPartTweaks(baseName, "Lower Right", &asset->parts[3]);
    AddBoxPartTweaks(baseName, "Left Side", &asset->parts[4]);
    AddBoxPartTweaks(baseName, "Right Side", &asset->parts[5]);
    AddBoxPartTweaks(baseName, "Top Side", &asset->parts[6]);
    AddBoxPartTweaks(baseName, "Bottom Side", &asset->parts[7]);
    AddBoxPartTweaks(baseName, "Center", &asset->parts[8]);

    sprintf(buffer, "%s|BorderWidth", baseName);
    xTWEAK(buffer, &asset->borderWidth, -1000.0f, 1000.0f, NULL, NULL, DTF_BUFFER);
    sprintf(buffer, "%s|BorderHeight", baseName);
    xTWEAK(buffer, &asset->borderHeight, -1000.0f, 1000.0f, NULL, NULL, DTF_BUFFER);

    sprintf(buffer, "%s|widthPerUV", baseName);
    xTWEAK(buffer, &asset->widthPerUV, 0.1f, 1000.0f, NULL, NULL, DTF_BUFFER);
    sprintf(buffer, "%s|heightPerUV", baseName);
    xTWEAK(buffer, &asset->heightPerUV, 0.1f, 1000.0f, NULL, NULL, DTF_BUFFER);
    sprintf(buffer, "%s|CenterWidthPerUV", baseName);
    xTWEAK(buffer, &asset->centerWidthPerUV, 0.1f, 1000.0f, NULL, NULL, DTF_BUFFER);
    sprintf(buffer, "%s|CenterHeightPerUV", baseName);
    xTWEAK(buffer, &asset->centerHeightPerUV, 0.1f, 1000.0f, NULL, NULL, DTF_BUFFER);
    sprintf(buffer, "%s|ScaleHSide", baseName);
    xTWEAK_BOOL(buffer, &asset->scaleHSide, NULL, NULL, DTF_BUFFER);
    sprintf(buffer, "%s|ScaleVSide", baseName);
    xTWEAK_BOOL(buffer, &asset->scaleVSide, NULL, NULL, DTF_BUFFER);
    sprintf(buffer, "%s|ScaleCenter", baseName);
    xTWEAK_BOOL(buffer, &asset->scaleCenter, NULL, NULL, DTF_BUFFER);
    sprintf(buffer, "%s|StretchUVsOnMotionScale", baseName);
    xTWEAK_BOOL(buffer, &asset->stretchUVsOnMotionScale, NULL, NULL, DTF_BUFFER);
}
#endif

void zUIBox::RenderPart(S32 p, F32 x1, F32 y1, F32 x2, F32 y2, F32 uScale, F32 vScale, F32 rotation, F32 xPivot, F32 yPivot) const
{
    const zUIBoxAsset::Part& part = GetAsset()->parts[p];
    if (part.enabled) {
        F32 ulx, uly, urx, ury, llx, lly, lrx, lry;

        if (rotation != 0.0f) {
            if (rotation > 0.0f)
                rotation -= (S32)rotation / 360 * 360;
            else
                rotation = 360.0f + (rotation - (S32)rotation / 360 * 360);
            rotation = DEG2RAD(360.0f - rotation);

            x1 -= xPivot;
            x2 -= xPivot;
            y1 -= yPivot;
            y2 -= yPivot;

            F32 sinA = isin(rotation);
            F32 cosA = icos(rotation);

            ulx = xPivot + (x1 * cosA + y1 * sinA);
            uly = yPivot + (-x1 * sinA + y1 * cosA);

            urx = xPivot + (x2 * cosA + y1 * sinA);
            ury = yPivot + (-x2 * sinA + y1 * cosA);

            llx = xPivot + (x1 * cosA + y2 * sinA);
            lly = yPivot + (-x1 * sinA + y2 * cosA);

            lrx = xPivot + (x2 * cosA + y2 * sinA);
            lry = yPivot + (-x2 * sinA + y2 * cosA);
        } else {
            ulx = x1;
            uly = y1;
            urx = x2;
            ury = y1;

            llx = x1;
            lly = y2;

            lrx = x2;
            lry = y2;
        }

        ulx = ulx * FB_XRES * (1.0f / SCREEN_WIDTH);
        uly = uly * FB_YRES * (1.0f / SCREEN_HEIGHT);
        urx = urx * FB_XRES * (1.0f / SCREEN_WIDTH);
        ury = ury * FB_YRES * (1.0f / SCREEN_HEIGHT);
        llx = llx * FB_XRES * (1.0f / SCREEN_WIDTH);
        lly = lly * FB_YRES * (1.0f / SCREEN_HEIGHT);
        lrx = lrx * FB_XRES * (1.0f / SCREEN_WIDTH);
        lry = lry * FB_YRES * (1.0f / SCREEN_HEIGHT);

        if (part.rotation == 90 || part.rotation == 270) {
            F32 tempScale = uScale;
            uScale = vScale;
            vScale = tempScale;
        }

        RwTexture* pTexture = textures[p].GetTexture();
        if (pTexture) {
            static RwIm2DVertex vertex[4];
            RwRaster* raster = RwTextureGetRaster(pTexture);
            RwRenderStateSet(rwRENDERSTATETEXTURERASTER, (void*)raster);
            RwRenderStateSet(rwRENDERSTATETEXTUREADDRESSU, (void*)(uScale == 1.0f ? rwTEXTUREADDRESSCLAMP : rwTEXTUREADDRESSWRAP));
            RwRenderStateSet(rwRENDERSTATETEXTUREADDRESSV, (void*)(vScale == 1.0f ? rwTEXTUREADDRESSCLAMP : rwTEXTUREADDRESSWRAP));

            const xColor* color = &current.color;

            RwReal z = RwIm2DGetNearScreenZ();
            if (xabs(z) <= EPSILON)
                z = z >= 0.0f ? EPSILON : -EPSILON;

            RwCamera* camera = globals.screen == NULL ? RwCameraGetCurrentCamera() : globals.screen->icam;
            RwReal cz = camera ? RwCameraGetNearClipPlane(camera) : 0.01f;
            RwReal cooz = 1.0f / z;
            F32 offset_x = 0.0f;
            F32 offset_y = 0.0f;
            F32 offset_px = 0.0f;
            F32 offset_py = 0.0f;
            F32 offset_cx = 0.0f;
            F32 offset_cy = 0.0f;
            F32 x_sign = 1.0f;
            F32 y_sign = 1.0f;
            F32 g_center_x = 1000.0f;
            F32 g_center_y = 1000.0f;

            RwIm2DVertexSetScreenX(&vertex[0], ulx + offset_x + offset_px + x_sign * offset_cx);
            RwIm2DVertexSetScreenY(&vertex[0], uly + offset_y + offset_py + y_sign * offset_cy);
            RwIm2DVertexSetScreenZ(&vertex[0], z);
            RwIm2DVertexSetRecipCameraZ(&vertex[0], cooz);
            RwIm2DVertexSetU(&vertex[0], part.u1 * uScale, cooz);
            RwIm2DVertexSetV(&vertex[0], part.v1 * vScale, cooz);
            RwIm2DVertexSetIntRGBA(&vertex[0], part.color.r, part.color.g, part.color.b, current.color.a);

            x_sign = urx < g_center_x ? 1.0f : -1.0f;
            y_sign = ury < g_center_y ? 1.0f : -1.0f;
            RwIm2DVertexSetScreenX(&vertex[1], urx - offset_x + offset_px + x_sign * offset_cx);
            RwIm2DVertexSetScreenY(&vertex[1], ury + offset_y + offset_py + y_sign * offset_cy);
            RwIm2DVertexSetScreenZ(&vertex[1], z);
            RwIm2DVertexSetRecipCameraZ(&vertex[1], cooz);
            RwIm2DVertexSetU(&vertex[1], part.u2 * uScale, cooz);
            RwIm2DVertexSetV(&vertex[1], part.v2 * vScale, cooz);
            RwIm2DVertexSetIntRGBA(&vertex[1], part.color.r, part.color.g, part.color.b, current.color.a);

            x_sign = llx < g_center_x ? 1.0f : -1.0f;
            y_sign = lly < g_center_y ? 1.0f : -1.0f;
            RwIm2DVertexSetScreenX(&vertex[2], llx + offset_x + offset_px + x_sign * offset_cx);
            RwIm2DVertexSetScreenY(&vertex[2], lly - offset_y + offset_py + y_sign * offset_cy);
            RwIm2DVertexSetScreenZ(&vertex[2], z);
            RwIm2DVertexSetRecipCameraZ(&vertex[2], cooz);
            RwIm2DVertexSetU(&vertex[2], part.u3 * uScale, cooz);
            RwIm2DVertexSetV(&vertex[2], part.v3 * vScale, cooz);
            RwIm2DVertexSetIntRGBA(&vertex[2], part.color.r, part.color.g, part.color.b, current.color.a);

            x_sign = lrx < g_center_x ? 1.0f : -1.0f;
            y_sign = lry < g_center_y ? 1.0f : -1.0f;
            RwIm2DVertexSetScreenX(&vertex[3], lrx - offset_x + offset_px + x_sign * offset_cx);
            RwIm2DVertexSetScreenY(&vertex[3], lry - offset_y + offset_py + y_sign * offset_cy);
            RwIm2DVertexSetScreenZ(&vertex[3], z);
            RwIm2DVertexSetRecipCameraZ(&vertex[3], cooz);
            RwIm2DVertexSetU(&vertex[3], part.u4 * uScale, cooz);
            RwIm2DVertexSetV(&vertex[3], part.v4 * vScale, cooz);
            RwIm2DVertexSetIntRGBA(&vertex[3], part.color.r, part.color.g, part.color.b, current.color.a);

            RwImVertexIndex indexes[4] = { 0, 2, 1, 3 };

            const zUIBoxAsset* asset = GetAsset();
            U32 enableMask = iDrawGetFBMSK();
            RwBlendFunction srcblend, dstblend;
            if (asset->forceAlphaWrite) {
                iDrawSetFBMSK(0xFF000000);
                xRenderStateBlendModesGet(&srcblend, &dstblend);
            }

            RwIm2DRenderIndexedPrimitive(rwPRIMTYPETRISTRIP, vertex, 4, indexes, 4);

            if (asset->forceAlphaWrite) {
                iDrawSetFBMSK(0xFFFFFF);
                RwIm2DRenderIndexedPrimitive(rwPRIMTYPETRISTRIP, vertex, 4, indexes, 4);
                xRenderStateBlendModesSet(rwBLENDINVSRCALPHA, rwBLENDZERO);
                RwIm2DRenderIndexedPrimitive(rwPRIMTYPETRISTRIP, vertex, 4, indexes, 4);
            }

            if (asset->forceAlphaWrite) {
                iDrawSetFBMSK(enableMask);
                xRenderStateBlendModesSet(srcblend, dstblend);
            }
        }
    }
}

void zUIBox::RefreshTextures()
{
    for (S32 i = 0; i < 9; i++)
        SetTexture(i, GetAsset()->parts[i].image);
}

void zUIBox_Init(xBase& data, xDynAsset& asset, size_t)
{
    zUIBox_Init((zUIBox*)&data, (zUIBoxAsset*)&asset);
}

void zUIBox_Init(zUIBox* uibox, zUIBoxAsset* asset)
{
    new (uibox) zUIBox();
    zUI_Init(uibox, asset);
}
