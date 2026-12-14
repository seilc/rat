#include "xCommon.h"
#include "zFXGoo.h"

#include "xDebugTweak.h"
#include "xDraw.h"
#include "xEnt.h"
#include "xFX.h"
#include "xGlobals.h"
#include "xModel.h"
#include "xRenderBuffer.h"
#include "xRenderState.h"
#include "zEnv.h"
#include "zGoo.h"
#include "zPlayer.h"
#include "zScene.h"

#include <rpworld.h>
#include <stdio.h>
#include <string.h>

#define MAX_GOO_INSTANCES 24 // GUESSED NAME

enum zFXGooState
{
    zFXGooStateNormal,
    zFXGooStateFreezing,
    zFXGooStateFrozen,
    zFXGooStateMelting,
    zFXGooStateInactive = 0xDEADBEEF,
    zFXGooStateForce32Bit = 0xFFFFFFFF
};

struct zFXGooInstance
{
    RpAtomic* atomic;
    S32 freezeGroup;
    xVec3* orig_verts;
    RwRGBA* orig_colors;
    RwTexCoords* orig_uvs;
    F32 time;
    F32 timer;
    F32 w0;
    F32 w2;
    F32 warbc[4];
    F32 state_time[4];
    xVec3 center;
    zFXGooState state;
    F32 warb_time;
    F32 alpha;
    F32 min;
    F32 max;
    xVec3* ref_parentPos;
    xVec3 pos_parentOnFreeze;
    U32 pipeFlags;
    RpGeometry* geom2;
};

static xTWEAKABLE F32 defaultGooTimes[4] = { EPSILON, 2.0f, 15.0f, 2.0f };
static xTWEAKABLE F32 defaultGooWarbc[4] = { 0.25f, 2.0f, 0.25f, 1.2f };

zFXGooInstance zFXGooInstances[MAX_GOO_INSTANCES];

xTWEAKABLE F32 min2 = 3.0f;
xTWEAKABLE F32 max2 = xsqr(2.0f);
xTWEAKABLE F32 goo_freeze_coeff = 1.1f;
xTWEAKABLE F32 goo_melt_coeff = 1.0f / 1.1f;
xTWEAKABLE F32 wpow = 1.5f;

static RwTexture* g_txtr_gooFrozen;

void zFXGooEnable(xModelInstance* gooModel, S32 freezeGroup)
{
    S32 i;
    RpAtomic* atomic = gooModel->Data;
    zFXGooInstance* goo = zFXGooInstances;
    RpGeometry* geom;
    RwInt32 numverts, numtris;

    g_txtr_gooFrozen = NULL;

    for (i = 0; i < MAX_GOO_INSTANCES; i++, goo++) {
        if (goo->state == zFXGooStateInactive) break;

        if (goo->atomic == atomic) return;
    }
    if (i == MAX_GOO_INSTANCES) {
        xFAIL_MSG_L(225, "Too many goo instances.  Consult your local programmer.");
        return;
    }

    goo->freezeGroup = freezeGroup;

    xASSERT_L(231, atomic);
    geom = RpAtomicGetGeometry(atomic);
    xASSERT_L(233, geom);
    numverts = RpGeometryGetNumVertices(geom);
    numtris = RpGeometryGetNumTriangles(geom);

    if (!RpGeometryGetPreLightColors(geom)) {
        goo->geom2 = RpGeometryCreate(numverts, numtris,
                                      rpGEOMETRYPOSITIONS | rpGEOMETRYTEXTURED | rpGEOMETRYPRELIT | rpGEOMETRYNORMALS | rpGEOMETRYLIGHT | rpGEOMETRYMODULATEMATERIALCOLOR);

        RpMorphTarget* mtp2 = RpGeometryGetMorphTarget(goo->geom2, 0);

        RwV3d* ov = RpMorphTargetGetVertices(RpGeometryGetMorphTarget(geom, 0));
        RwV3d* nv = RpMorphTargetGetVertices(mtp2);
        RwV3d* on = RpMorphTargetGetVertexNormals(RpGeometryGetMorphTarget(geom, 0));
        RwV3d* nn = RpMorphTargetGetVertexNormals(mtp2);
        RwRGBA* nc = RpGeometryGetPreLightColors(goo->geom2);
        RwTexCoords* ouv = RpGeometryGetVertexTexCoords(geom, rwTEXTURECOORDINATEINDEX0);
        RwTexCoords* nuv = RpGeometryGetVertexTexCoords(goo->geom2, rwTEXTURECOORDINATEINDEX0);
        for (i = 0; i < numverts; i++, ov++, nv++, on++, nn++, nc++, ouv++, nuv++) {
            *nv = *ov;
            *nn = *on;
            nc->red = 255;
            nc->green = 255;
            nc->blue = 255;
            nc->alpha = 255;
            *nuv = *ouv;
        }

        RpTriangle* ot = RpGeometryGetTriangles(geom);
        RpTriangle* nt = RpGeometryGetTriangles(goo->geom2);
        for (i = 0; i < numtris; i++, ot++, nt++) {
            RwUInt16 v1, v2, v3;
            RpGeometryTriangleGetVertexIndices(geom, ot, &v1, &v2, &v3);
            RpGeometryTriangleSetVertexIndices(goo->geom2, nt, v1, v2, v3);

            RpMaterial* mp = RpGeometryTriangleGetMaterial(geom, ot);
            RpGeometryTriangleSetMaterial(goo->geom2, nt, mp);
        }

        RwSphere boundingSphere;
        RpMorphTargetCalcBoundingSphere(mtp2, &boundingSphere);
        RpMorphTargetSetBoundingSphere(mtp2, &boundingSphere);

        RpGeometryUnlock(goo->geom2);

        RpAtomicSetGeometry(atomic, goo->geom2, 0);

        geom = goo->geom2;
    }

    xVec3* orig_verts = (xVec3*)xMEMALLOC_L(numverts * 12, 0, eMemMgrTag_ScreenFX, 0xFEC50000, 300);
    RwRGBA* orig_colors = (RwRGBA*)xMEMALLOC_L(numverts * 4, 0, eMemMgrTag_ScreenFX, 0xFEC50000, 301);
    F32* orig_uvs = (F32*)xMEMALLOC_L(numverts * 8, 0, eMemMgrTag_ScreenFX, 0xFEC50000, 305);

    memcpy(orig_verts, RpMorphTargetGetVertices(RpGeometryGetMorphTarget(geom, 0)), numverts * sizeof(xVec3));
    memcpy(orig_colors, RpGeometryGetPreLightColors(geom), numverts * sizeof(RwRGBA));

    memcpy(orig_uvs, RpGeometryGetVertexTexCoords(geom, rwTEXTURECOORDINATEINDEX0),
           numverts * sizeof(RwTexCoords));

    RpAtomicSetRenderCallBack(atomic, zFXGooRenderAtomic);

    goo->atomic = atomic;
    goo->orig_verts = orig_verts;
    goo->orig_colors = orig_colors;
    goo->pipeFlags = gooModel->Pipe.Flags;
    goo->orig_uvs = (RwTexCoords*)orig_uvs;

    memcpy(goo->warbc, defaultGooWarbc, sizeof(goo->warbc));

    goo->w0 = goo->warbc[0];
    goo->w2 = goo->warbc[2];

    memcpy(goo->state_time, defaultGooTimes, sizeof(goo->state_time));

    goo->state = zFXGooStateNormal;
    goo->time = 0.0f;
    goo->min = min2;
    goo->max = max2;
    goo->ref_parentPos = NULL;

    if (gCurEnv) {
        gCurEnv->easset->climateFlags = 2;
        gCurEnv->easset->climateStrengthMin = 0.0f;
        gCurEnv->easset->climateStrengthMax = 0.0f;
    }
}

void zFXGoo_SceneEnter()
{
    S32 i;
    zFXGooInstance* goo = zFXGooInstances;

    for (i = 0; i < MAX_GOO_INSTANCES; i++, goo++) {
        memset(goo, 0, sizeof(zFXGooInstance));
        goo->state = zFXGooStateInactive;
    }
}

void zFXGoo_SceneReset()
{
    S32 i;
    zFXGooInstance* goo = zFXGooInstances;
    for (i = 0; i < MAX_GOO_INSTANCES; i++, goo++) {
        if (goo->state != zFXGooStateInactive) {
            goo->state = zFXGooStateNormal;
        }
    }
}

void zFXGoo_SceneExit()
{
    S32 i;
    zFXGooInstance* goo = zFXGooInstances;

    for (i = 0; i < MAX_GOO_INSTANCES; i++, goo++) {
        if (goo->state != zFXGooStateInactive) {
            if (goo->geom2) {
                RpGeometryDestroy(goo->geom2);
            }
        }
        memset(goo, 0, sizeof(zFXGooInstance));
        goo->state = zFXGooStateInactive;
    }
}

xTWEAKABLE U32 no_modify_goo = 0;

void zFXGooUpdateInstance(zFXGooInstance* goo, F32 dt)
{
    F32 tmp;

    xASSERT_L(497, goo);

    xASSERT_L(500, goo->state != zFXGooStateInactive);

    zFXGooState old_state = goo->state;
    if (goo->state != zFXGooStateNormal) {
        goo->time += dt;

        if (goo->time >= goo->timer) {
            goo->state = (zFXGooState)((goo->state + 1) & 3);
            goo->timer = goo->time + goo->state_time[goo->state] - (goo->time - goo->timer);
        }
    }

    // BUG: Should be xabs(goo->state_time[goo->state]) < EPSILON
    if (xabs(goo->state_time[goo->state] < EPSILON)) {
        goo->state_time[goo->state] = EPSILON;
    }

    goo->alpha = 1.0f - (goo->timer - goo->time) / goo->state_time[goo->state];
    goo->alpha = CLAMP(goo->alpha, 0.0f, 1.0f);

    switch (goo->state) {
    case zFXGooStateNormal:
        if (old_state == zFXGooStateMelting) {
            zGooMeltFinished(goo->atomic);
        }
        goo->alpha = 0.0f;
        break;
    case zFXGooStateFreezing:
        tmp = xpow(goo_freeze_coeff, 60.0f * dt);
        goo->min *= tmp;
        goo->max *= tmp;
        break;
    case zFXGooStateFrozen:
        goo->alpha = 1.0f;
        break;
    case zFXGooStateMelting:
        goo->alpha = 1.0f - goo->alpha;
        tmp = xpow(goo_melt_coeff, 60.0f * dt);
        goo->min *= tmp;
        goo->max *= tmp;
        break;
    }

    goo->warbc[0] = goo->w0 * (1.0f - goo->alpha);
    goo->warbc[2] = goo->w2 * (1.0f - goo->alpha);

    tmp = xpow(1.0f - goo->alpha, wpow);
    goo->warb_time += tmp * dt;

    if (goo->alpha < 1.0f) {
        S32 i;

        if (goo->atomic && !no_modify_goo) {
            RpGeometry* geom = RpAtomicGetGeometry(goo->atomic);

            RwInt32 lockMode = rpGEOMETRYLOCKVERTICES;

            if (geom && RpGeometryLock(geom, lockMode)) {
                F32 t = goo->warb_time;
                F32* warbc = goo->warbc;
                xVec3* ov = goo->orig_verts;
                xVec3* nv = (xVec3*)RpMorphTargetGetVertices(RpGeometryGetMorphTarget(geom, 0));
                for (i = 0; i < geom->numVertices; i++, ov++, nv++) {
                    F32 a = xfmod(warbc[1] * (ov->x + t), 2.0f * M_PI);
                    F32 b = xfmod(warbc[3] * (ov->z + t), 2.0f * M_PI);
                    nv->y = warbc[0] * isin(a) + ov->y + warbc[2] * isin(b);
                }

                RpGeometryUnlock(geom);
            }
        }
    }
}

void zFXGooUpdate(F32 dt)
{
    S32 i;
    zFXGooInstance* goo = zFXGooInstances;

    for (i = 0; i < MAX_GOO_INSTANCES; i++, goo++) {
        if (goo->state != zFXGooStateInactive)
            zFXGooUpdateInstance(goo, dt);
    }
}

RpAtomic* zFXGooRenderAtomic(RpAtomic* atomic)
{
    S32 i, j;
    zFXGooInstance* goo;
    xVec3 vec_parMotion;

    gAtomicRenderCallBack(atomic);

    goo = zFXGooInstances;
    for (i = 0; i < MAX_GOO_INSTANCES; i++, goo++) {
        if (goo->state != zFXGooStateInactive && goo->atomic == atomic) break;
    }

    xDrawSetColor(255, 128, 0);

    static xTWEAKABLE S32 doDebugDraw = 0;
    if (doDebugDraw) {
        xDrawSphere2(&goo->center, 0.2f, 12);
    }

    static xTWEAKABLE F32 tad = 0.02f;
    static xTWEAKABLE S32 addWorldOffset = 0;
    static xTWEAKABLE S32 addParentOffset = 1;

    if (addParentOffset && goo->ref_parentPos) {
        vec_parMotion = *goo->ref_parentPos;
    } else {
        vec_parMotion = g_O3;
    }

    if (i != MAX_GOO_INSTANCES && goo->state != zFXGooStateInactive && goo->state != zFXGooStateNormal) {
        RwIm3DVertex* Im3DBuffer = gRenderBuffer.m_vertex;
        U32 Im3DBufferPos = 0;
        RwIm3DVertex* imv;

        if (g_txtr_gooFrozen) {
            RwRaster* rast = RwTextureGetRaster(g_txtr_gooFrozen);
            RwRenderStateSet(rwRENDERSTATETEXTURERASTER, (void*)rast);
        } else
            RwRenderStateSet(rwRENDERSTATETEXTURERASTER, NULL);
        RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)TRUE);

        RpGeometry* geom = RpAtomicGetGeometry(atomic);
        xVec3* vert = (xVec3*)RpMorphTargetGetVertices(RpGeometryGetMorphTarget(geom, 0));
        xVec3* normals = (xVec3*)RpMorphTargetGetVertexNormals(RpGeometryGetMorphTarget(geom, 0));
        RwRGBA* color = RpGeometryGetPreLightColors(geom);

        if (xabs(goo->max - goo->min) < EPSILON) goo->max += EPSILON;
        F32 A = -255.0f * goo->alpha / (goo->max - goo->min);
        F32 B = 255.0f * goo->alpha * goo->min / (goo->max - goo->min);
        U8* alpha = (U8*)xMEMPUSHTEMP_L(geom->numVertices, 0, 853);
        xASSERT_L(854, alpha != NULL);
        for (j = 0; j < geom->numVertices; j++) {
            xVec3 vec;
            xVec3Sub(&vec, &vert[j], &goo->center);
            F32 d2 = xVec3Length2(&vec);
            d2 = A * d2 + B;
            d2 = CLAMP(d2, 0.0f, 255.0f);
            alpha[j] = d2;
        }

        xDrawSetColor(255, 128, 0);
        RpTriangle* tri = geom->triangles;
        for (j = 0; j < geom->numTriangles; j++, tri++) {
            if (Im3DBufferPos > 477) {
                if (RwIm3DTransform(Im3DBuffer, Im3DBufferPos, NULL, rwIM3D_VERTEXUV | rwIM3D_VERTEXXYZ | rwIM3D_VERTEXRGBA)) {
                    RwIm3DRenderPrimitive(rwPRIMTYPETRILIST);
                    RwIm3DEnd();
                }
                Im3DBufferPos = 0;
            }

            imv = &Im3DBuffer[Im3DBufferPos];

            xVec3 v0 = vert[tri->vertIndex[0]];
            xVec3 v1 = vert[tri->vertIndex[1]];
            xVec3 v2 = vert[tri->vertIndex[2]];
            if (addWorldOffset) {
                v0 += goo->center;
                v1 += goo->center;
                v2 += goo->center;
            }
            if (addParentOffset) {
                v0 += vec_parMotion;
                v1 += vec_parMotion;
                v2 += vec_parMotion;
            }

            xVec3 n0, n1, n2;
            n0 = normals[tri->vertIndex[0]];
            n1 = normals[tri->vertIndex[1]];
            n2 = normals[tri->vertIndex[2]];

            xVec3 resultV0, resultV1, resultV2;
            resultV0.AddScale(v0, n0, tad);
            resultV1.AddScale(v1, n1, tad);
            resultV2.AddScale(v2, n2, tad);

            RwIm3DVertexSetPos(&imv[0], resultV0.x, resultV0.y, resultV0.z);
            RwIm3DVertexSetPos(&imv[1], resultV1.x, resultV1.y, resultV1.z);
            RwIm3DVertexSetPos(&imv[2], resultV2.x, resultV2.y, resultV2.z);

            if (doDebugDraw) {
                xDrawLine(&v0, &v1);
            }

            RwIm3DVertexSetRGBA(&imv[0], color[tri->vertIndex[0]].red,
                                color[tri->vertIndex[0]].green, color[tri->vertIndex[0]].blue, alpha[tri->vertIndex[0]]);
            RwIm3DVertexSetRGBA(&imv[1], color[tri->vertIndex[1]].red,
                                color[tri->vertIndex[1]].green, color[tri->vertIndex[1]].blue, alpha[tri->vertIndex[1]]);
            RwIm3DVertexSetRGBA(&imv[2], color[tri->vertIndex[2]].red,
                                color[tri->vertIndex[2]].green, color[tri->vertIndex[2]].blue, alpha[tri->vertIndex[2]]);

            RwIm3DVertexSetU(&imv[0], goo->orig_uvs[tri->vertIndex[0]].u);
            RwIm3DVertexSetU(&imv[1], goo->orig_uvs[tri->vertIndex[1]].u);
            RwIm3DVertexSetU(&imv[2], goo->orig_uvs[tri->vertIndex[2]].u);
            RwIm3DVertexSetV(&imv[0], goo->orig_uvs[tri->vertIndex[0]].v);
            RwIm3DVertexSetV(&imv[1], goo->orig_uvs[tri->vertIndex[1]].v);
            RwIm3DVertexSetV(&imv[2], goo->orig_uvs[tri->vertIndex[2]].v);

            Im3DBufferPos += 3;
        }

        if (RwIm3DTransform(Im3DBuffer, Im3DBufferPos, NULL, rwIM3D_VERTEXUV | rwIM3D_VERTEXXYZ | rwIM3D_VERTEXRGBA)) {
            RwIm3DRenderPrimitive(rwPRIMTYPETRILIST);
            RwIm3DEnd();
        }

        xMEMPOPTEMP(alpha);
    }

#if DEBUG || RELEASE
    static S32 initTweaks = 1;
    if (initTweaks) {
        initTweaks = 0;

        xTWEAK("Goo|Enable Debug Draw", &doDebugDraw, 0, 1, NULL, NULL, 0);

        xTWEAK("Goo|State Time|Freezing", &defaultGooTimes[1], EPSILON, 100000.0f, NULL, NULL, 0);
        xTWEAK("Goo|State Time|Frozen", &defaultGooTimes[2], EPSILON, 100000.0f, NULL, NULL, 0);
        xTWEAK("Goo|State Time|Melt", &defaultGooTimes[3], EPSILON, 100000.0f, NULL, NULL, 0);

        char str_buf[128];
        zFXGooInstance* goo = zFXGooInstances;
        for (S32 a = 0; a < MAX_GOO_INSTANCES; a++, goo++) {
            if (goo->atomic) {
                sprintf(str_buf, "%sGoo #%d Center", "Goo|", a);
                xTWEAK_VEC3(str_buf, &goo->center, NULL, NULL, 3);

                sprintf(str_buf, "%sGoo #%d Alpha", "Goo|", a);
                xTWEAK(str_buf, &goo->alpha, 0.0f, 1.0f, NULL, NULL, 3);
            }
        }

        xTWEAK("Goo|Frozen|Add World Offset", &addWorldOffset, 0, 1, NULL, NULL, 0);
        xTWEAK("Goo|Frozen|Add Parent Offset", &addParentOffset, 0, 1, NULL, NULL, 0);
        xTWEAK("Goo|Frozen|Bias Amount (Y)", &tad, -100000.0f, 100000.0f, NULL, NULL, 0);
    }
#endif

    return atomic;
}

S32 zFXGooIs(xEnt* obj, F32& depth, U32 playerCheck)
{
    S32 i;
    zFXGooInstance* goo = zFXGooInstances;

    xASSERT_L(1116, obj);
    xASSERT_L(1117, obj->model);

    for (i = 0; i < MAX_GOO_INSTANCES; i++, goo++) {
        if (goo->state != zFXGooStateInactive && goo->atomic == obj->model->Data) break;
    }
    if (i == MAX_GOO_INSTANCES) {
        return TRUE;
    }
    if (goo->state == zFXGooStateNormal) {
        return TRUE;
    }
    xVec3* pos = (xVec3*)&CURPLAYERS[0]->model->Mat->pos;
    xVec3 delta;
    xVec3Sub(&delta, pos, &goo->center);
    F32 dist2 = xVec3Dot(&delta, &delta);
    if (dist2 > goo->max) {
        return TRUE;
    }

    depth = 0.0f;

    if (playerCheck) {
    }

    return FALSE;
}

void zFXGooEventSetWarb(xEnt* ent, const F32* warb)
{
    S32 i;
    zFXGooInstance* goo = zFXGooInstances;

    xASSERT_L(1165, ent);
    xASSERT_L(1166, ent->model);

    for (i = 0; i < MAX_GOO_INSTANCES; i++, goo++) {
        if (goo->state != zFXGooStateInactive && goo->atomic == ent->model->Data) break;
    }
    if (i != MAX_GOO_INSTANCES) {
        memcpy(goo->warbc, warb, sizeof(goo->warbc));

        goo->w0 = goo->warbc[0];
        goo->w2 = goo->warbc[2];
    }
}

void zFXGooEventSetFreezeDuration(xEnt* ent, F32 duration)
{
    S32 i;
    zFXGooInstance* goo = zFXGooInstances;
    S32 freezeGroup = -1;

    xASSERT_L(1188, ent);
    xASSERT_L(1189, ent->model);

    for (i = 0; i < MAX_GOO_INSTANCES; i++, goo++) {
        if (goo->state != zFXGooStateInactive && goo->atomic == ent->model->Data) {
            freezeGroup = goo->freezeGroup;
            break;
        }
    }
    if (freezeGroup == -1) {
        return;
    }

    goo = zFXGooInstances;
    for (i = 0; i < MAX_GOO_INSTANCES; i++, goo++) {
        if (goo->freezeGroup == freezeGroup) {
            goo->state_time[zFXGooStateFrozen] = duration;
        }
    }
}

void zFXGooEventMelt(xEnt* ent)
{
    S32 i;
    zFXGooInstance* goo = zFXGooInstances;
    S32 freezeGroup = -1;

    xASSERT_L(1215, ent);
    xASSERT_L(1216, ent->model);

    for (i = 0; i < MAX_GOO_INSTANCES; i++, goo++) {
        if (goo->state == zFXGooStateFrozen && goo->atomic == ent->model->Data) {
            freezeGroup = goo->freezeGroup;
            break;
        }
    }
    if (freezeGroup == -1) {
        return;
    }
    goo = zFXGooInstances;
    for (i = 0; i < MAX_GOO_INSTANCES; i++, goo++) {
        if (goo->freezeGroup == freezeGroup) {
            goo->timer = 0.0f;
        }
    }
}
