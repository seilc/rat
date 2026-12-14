#include "xCommon.h"
#include "zEntTrigger.h"

#include "iDraw.h"
#include "iMath3.h"
#include "xCamTransition.h"
#include "xCollide.h"
#include "xDraw.h"
#include "xEvent.h"
#include "xstransvc.h"
#include "xutil.h"
#include "zAutoTweak.h"
#include "zEvent.h"
#include "zGlobals.h"
#include "zINPC.h"
#include "zPad.h"
#include "zScene.h"

#include "decomp.h"

#include <stdio.h>
#include <string.h>

#define MAX_NEARBY_TRIGGERS 48
#define MAX_SPECIAL_TRIGGERS 448 // GUESSED NAME

#if DEBUG || RELEASE
bool gDrawAllTriggers;
bool gDrawNoEnterVolumes;
bool gDrawJumpVolumes;
bool gDrawHeightVolumes;
bool gDrawSlowCollisionVolumes;
bool gDrawAllTheRest;
bool gDrawNPCDeathVolumes;
#endif

void zEntTriggerSceneEnter()
{
#if DEBUG || RELEASE
    char prefix[256] = "Triggers|";
    zAUTOTWEAK(prefix, "Draw all", &gDrawAllTriggers, 0, 0, NULL, NULL, 2);
    zAUTOTWEAK(prefix, "Draw No Enter Volumes", &gDrawNoEnterVolumes, 0, 0, NULL, NULL, 2);
    zAUTOTWEAK(prefix, "Draw Jump Volumes", &gDrawJumpVolumes, 0, 0, NULL, NULL, 2);
    zAUTOTWEAK(prefix, "Draw Height Volumes", &gDrawHeightVolumes, 0, 0, NULL, NULL, 2);
    zAUTOTWEAK(prefix, "Draw Slow Collision Volumes", &gDrawSlowCollisionVolumes, 0, 0, NULL, NULL, 2);
    zAUTOTWEAK(prefix, "Draw all the rest", &gDrawAllTheRest, 0, 0, NULL, NULL, 2);
    zAUTOTWEAK(prefix, "Draw NPC Death Volumes", &gDrawNPCDeathVolumes, 0, 0, NULL, NULL, 2);
#endif
}

void zEntTriggerSceneExit()
{
#if DEBUG || RELEASE
    xTWEAK_REMOVE("Triggers");
#endif
}

void zEntTriggerInit(void* ent, void* asset)
{
    zEntTriggerInit((zEntTrigger*)ent, (xEntAsset*)asset);
}

void zEntTriggerInit(zEntTrigger* ent, xEntAsset* asset)
{
    zEntInit(ent, asset, 'TRIG');

    ent->frame = (xEntFrame*)xMEMALLOC_L(sizeof(xEntFrame), 0, eMemMgrTag_Trigger, 0, 79);
    memset(ent->frame, 0, sizeof(xEntFrame));

    const xTriggerAsset* tasset = &ent->Asset();
    if (ent->subType == eEntTriggerTypeBox) {
        xVec3 boxUpper, boxLower, center;

        xMat3x3Euler(&ent->frame->mat, &asset->ang);

        boxUpper = tasset->p[1];
        boxLower = tasset->p[0];
        xVec3Sub(&boxUpper, &boxUpper, &asset->pos);
        xVec3Sub(&boxLower, &boxLower, &asset->pos);

        xVec3Lerp(&center, &boxLower, &boxUpper, 0.5f);
        xMat3x3RMulVec(&center, &ent->frame->mat, &center);
        xVec3Add(&ent->frame->mat.pos, &center, &asset->pos);

        ent->triggerBox.lower.x = -0.5f * (boxUpper.x - boxLower.x);
        ent->triggerBox.lower.y = -0.5f * (boxUpper.y - boxLower.y);
        ent->triggerBox.lower.z = -0.5f * (boxUpper.z - boxLower.z);
        ent->triggerBox.upper.x = -ent->triggerBox.lower.x;
        ent->triggerBox.upper.y = -ent->triggerBox.lower.y;
        ent->triggerBox.upper.z = -ent->triggerBox.lower.z;

        if (tasset->flags & eJumpVolume) {
            xVec3 v1, pointOnPlane, normal;

            normal = ent->frame->mat.right;
            xMat4x3ToWorld(&pointOnPlane, &ent->frame->mat, &ent->triggerBox.upper);
            ent->jumpTriggerExtra.faces[0].Init(normal, pointOnPlane);

            v1.x = ent->triggerBox.upper.x;
            v1.y = ent->triggerBox.upper.y;
            v1.z = -ent->triggerBox.upper.z;
            normal.Negate(ent->frame->mat.at);
            xMat4x3ToWorld(&pointOnPlane, &ent->frame->mat, &v1);
            ent->jumpTriggerExtra.faces[1].Init(normal, pointOnPlane);

            v1.x = -ent->triggerBox.upper.x;
            v1.y = ent->triggerBox.upper.y;
            v1.z = -ent->triggerBox.upper.z;
            normal.Negate(ent->frame->mat.right);
            xMat4x3ToWorld(&pointOnPlane, &ent->frame->mat, &v1);
            ent->jumpTriggerExtra.faces[2].Init(normal, pointOnPlane);

            v1.x = -ent->triggerBox.upper.x;
            v1.y = ent->triggerBox.upper.y;
            v1.z = ent->triggerBox.upper.z;
            normal = ent->frame->mat.at;
            xMat4x3ToWorld(&pointOnPlane, &ent->frame->mat, &v1);
            ent->jumpTriggerExtra.faces[3].Init(normal, pointOnPlane);

            for (S32 i = 0; i < MAX_FACES; i++) {
                ent->jumpTriggerExtra.jumpFaces[i] = -1;
            }

            if (!(tasset->flags & eJumpFaceBlocked0)) {
                ent->jumpTriggerExtra.jumpFaces[0] = 0;
            }

            if (!(tasset->flags & eJumpFaceBlocked1)) {
                ent->jumpTriggerExtra.jumpFaces[1] = 1;
            }

            if (!(tasset->flags & eJumpFaceBlocked2)) {
                ent->jumpTriggerExtra.jumpFaces[2] = 2;
            }

            if (!(tasset->flags & eJumpFaceBlocked3)) {
                ent->jumpTriggerExtra.jumpFaces[3] = 3;
            }
        }
    }

    ent->move = NULL;
    ent->update = (xEntUpdateCallback)zEntTriggerUpdate;
    ent->eventFunc = zEntTriggerEventCB;

    if (ent->linkCount)
        ent->link = (xLinkAsset*)(&ent->Asset() + 1);
    else
        ent->link = NULL;

    ent->entered = 0;

    if (!(tasset->flags & (eSpecialVolumesMask | eInteractionVolume))) {
        xEntDriveInit(&ent->drive, ent);
        ent->drive.flags = 1;
    }
    if (tasset->flags & eCameraTransitionVolume) {
        xCamTransition::AddTriggerTransition(*ent);
    }
}

void zEntTriggerUpdate(zEntTrigger* trig, xScene* sc, F32 dt)
{
    if (!xBaseIsEnabled(trig)) {
        return;
    }
    xTriggerAsset* tasset = &trig->Asset();
    if (!(tasset->flags & (eSpecialVolumesMask | eInteractionVolume))) {
        xEntDriveUpdate(&trig->drive, sc, dt);
    }

    U32 i;
    const xLinkAsset* link = trig->link;
    for (i = 0; i < trig->linkCount; i++) {
        if (link->chkAssetID && link->srcEvent >= eEventEnterEntity && link->srcEvent <= eEventExitEntityFLAG) {
            bool collide = false;
            if (link->chkAssetID) {
                xEnt* chkEnt = NULL;
                xBase* chkBase = zSceneFindObject(link->chkAssetID);
                xASSERT_FMT_L(247, chkBase,
                              "Unable to find entity with ID 0x%X. Make sure it is in the scene %s by searching the LIP/LOP.", link->chkAssetID, xUtil_idtag2string(globals.sceneCur->sceneID));

                if (zINPC::IsNPCBase(chkBase)) {
                    zNPCBase* npcBase = (zNPCBase*)chkBase;
                    if (zINPC::IsNPCActive(npcBase))
                        chkEnt = zINPC::GetNPCEnt(npcBase);
                } else {
                    chkEnt = (xEnt*)chkBase;
                }

                if (chkEnt) {
                    xVec3* chkPos;
                    if (chkEnt->bound.type == k_XBOUNDTYPE_SPHERE) {
                        chkPos = &chkEnt->bound.sph.center;
                    } else {
                        chkPos = (xVec3*)&chkEnt->model->Mat->pos;
                    }
                    collide = trig->PointIntersects(*chkPos);
                }
            }

            xLinkAsset* linkNC = (xLinkAsset*)link;
            if (collide) {
                if (link->srcEvent == eEventEnterEntity) {
                    linkNC->srcEvent = eEventEnterEntityFLAG;
                    zEntEvent(trig, eEventEnterEntity, zSceneFindObject(link->dstAssetID),
                              link->dstEvent, link->param, zSceneFindObject(link->paramWidgetAssetID), link->paramWidgetAssetID);
                }

                if (link->srcEvent == eEventExitEntity) {
                    linkNC->srcEvent = eEventExitEntityFLAG;
                }
            } else {
                if (link->srcEvent == eEventExitEntityFLAG) {
                    linkNC->srcEvent = eEventExitEntity;
                    zEntEvent(trig, eEventExitEntity, zSceneFindObject(link->dstAssetID),
                              link->dstEvent, link->param, zSceneFindObject(link->paramWidgetAssetID), link->paramWidgetAssetID);
                }

                if (link->srcEvent == eEventEnterEntityFLAG) {
                    linkNC->srcEvent = eEventEnterEntity;
                }
            }
        }
        link++;
    }
}

bool zEntTrigger::PointIntersects(const xVec3& chkPos) const
{
    switch (subType) {
    case eEntTriggerTypeBox:
    {
        xVec3 xformVec;
        xIsect isect;
        xMat4x3ToLocal(&xformVec, &frame->mat, &chkPos);
        iBoxIsectVec(&triggerBox, &xformVec, &isect);
        return isect.penned <= 0.0f;
    }
    case eEntTriggerTypeSphere:
    {
        xSphere sphere;
        xIsect isect;
        xTriggerAsset* tasset = &Asset();
        sphere.center = tasset->p[0];
        sphere.r = tasset->p[1].x;
        iSphereIsectVec(&sphere, &chkPos, &isect);
        return isect.penned <= 0.0f;
    }
    case eEntTriggerTypeCylinder:
    {
        xCylinder cylinder;
        xIsect isect;
        xTriggerAsset* tasset = &Asset();
        cylinder.center = tasset->p[0];
        cylinder.r = tasset->p[1].x;
        cylinder.h = tasset->p[1].y;
        iCylinderIsectVec(&cylinder, &chkPos, &isect);
        return isect.penned <= 0.0f;
    }
    case eEntTriggerTypeCircle:
    {
        xSphere sphere;
        xIsect isect;
        xTriggerAsset* tasset = &Asset();
        sphere.center = tasset->p[0];
        sphere.r = tasset->p[1].x;
        iSphereIsectVec(&sphere, &chkPos, &isect);
        return isect.penned <= 0.0f;
    }
    case eEntTriggerTypeQuad:
        DECOMP_FORCEVREGS(0);
        break;
    case eEntTriggerTypeRect:
        break;
    }

    return false;
}

void zEntTriggerEventCB(xBase*, xBase* to, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32)
{
    xASSERT_L(401, to);
    zEntTrigger* trig = (zEntTrigger*)to;
    xTriggerAsset* tasset = &trig->Asset();
    switch (toEvent) {
    case eEventReset:
    case eEventDebugReset:
        zEntTriggerReset(trig);
        break;
    case eEventMount:
        if (!(tasset->flags & (eSpecialVolumesMask | eInteractionVolume))) {
            if (toParamWidget) {
                F32 mt = EPSILON;
                if (toParam[0]) {
                    mt = toParam[0];
                }
                xEntDriveMount(&trig->drive, (xEnt*)toParamWidget, mt, NULL);
            }
        }
        break;
    case eEventDismount:
        if (!(tasset->flags & (eSpecialVolumesMask | eInteractionVolume))) {
            if (toParamWidget) {
                F32 mt = EPSILON;
                if (toParam[0]) {
                    mt = toParam[0];
                }
                xEntDriveDismount(&trig->drive, mt);
            }
        }
        break;
    }
}

void zEntTriggerSave(zEntTrigger* ent, xSerial* s)
{
    zEntSave(ent, s);
    xASSERT_L(458, ent);
    xASSERT_L(459, s);
}

void zEntTriggerLoad(zEntTrigger* ent, xSerial* s)
{
    zEntLoad(ent, s);
    xASSERT_L(477, ent);
    xASSERT_L(478, s);
}

void zEntTriggerReset(zEntTrigger* ent)
{
    ent->entered = 0;
    xASSERT_L(486, ent);
    zEntReset(ent);

    switch (ent->subType) {
    case eEntTriggerTypeBox:
    {
        xTriggerAsset* tasset;
        xVec3 boxUpper, boxLower, center;
        xMat3x3Euler(&ent->frame->mat, &ent->asset->ang);

        tasset = &ent->Asset();
        boxUpper = tasset->p[1];
        boxLower = tasset->p[0];
        xVec3Sub(&boxUpper, &boxUpper, &ent->asset->pos);
        xVec3Sub(&boxLower, &boxLower, &ent->asset->pos);

        xVec3Lerp(&center, &boxLower, &boxUpper, 0.5f);
        xMat3x3RMulVec(&center, &ent->frame->mat, &center);
        xVec3Add(&ent->frame->mat.pos, &center, &ent->asset->pos);
        break;
    }
    }
#if DEBUG || RELEASE
    if ((ent->Asset().flags & eCameraTransitionVolume) && ent->camTransition) {
        ent->camTransition->Reset();
    }
#endif
}

bool zEntTriggerHitsSphere(const zEntTrigger& trig, const xSphere& o, const xVec3& dir)
{
    if (!xBaseIsEnabled(&trig)) {
        return false;
    }
    const xTriggerAsset& asset = zEntTriggerAsset(trig);
    if ((asset.flags & eDirectionalTrigger) && !(asset.flags & eSpecialVolumesMask) && dir.dot(asset.direction) <= 0.0f) {
        return false;
    }

    switch (trig.subType) {
    case eEntTriggerTypeBox:
        return xSphereHitsOBB(o, trig.triggerBox, trig.frame->mat);
    case eEntTriggerTypeSphere:
        return xSphereHitsSphere(o.center, o.r, asset.p[0], asset.p[1].x);
    case eEntTriggerTypeCylinder:
        return xSphereHitsVCylinder(o.center, o.r, asset.p[0], asset.p[1].x, asset.p[1].y);
    case eEntTriggerTypeCircle:
        return xSphereHitsVCircle(o, asset.p[0], asset.p[1].x);
    }

    return false;
}

#if DEBUG || RELEASE
static S32 sDebugTriggerIdx = -1;
static S32 g_dblog_showusage;
static S32 g_dblog_listtrig;
static S32 g_dblog_solidtrig;

static void zEntTriggerDMUsage()
{
    if (g_dblog_showusage) {
        DBprintf(DBML_DISP, "# [down] - Toggle usage info\n");
        DBprintf(DBML_DISP, "#   [up] - Solid trigger toggle\n");
        DBprintf(DBML_DISP, "# [left] - [unused]\n");
        DBprintf(DBML_DISP, "#[right] - [unused]\n");
        DBprintf(DBML_DISP, "#     L2 - [unused]\n");
        DBprintf(DBML_DISP, "#     R2 - [unused]\n");

        DBprintf(DBML_DISP, "#      X - Draw Triggers - Red=On; Yellow=Off\n");
        DBprintf(DBML_DISP, "#      O - Next Trigger\n");
        DBprintf(DBML_DISP, "#    Tri - List Triggers - text\n");
        DBprintf(DBML_DISP, "#     SQ - Prev Trigger\n");
    } else {
        DBprintf(DBML_DISP, "# [down] - Toggle usage info\n");
    }
}

static void zEntTriggerDMKeystroke()
{
    if (zPad::GetDebugPad()->Pressed(k_XPAD_UP)) {
        g_dblog_solidtrig = (g_dblog_solidtrig + 1) % 3;
    }
    else if (zPad::GetDebugPad()->Pressed(k_XPAD_DOWN)) {
        g_dblog_showusage = !g_dblog_showusage;
    }
    else if (zPad::GetDebugPad()->Pressed(k_XPAD_LEFT)) {
    } else if (zPad::GetDebugPad()->Pressed(k_XPAD_RIGHT)) {
    }
    if (zPad::GetDebugPad()->Pressed(k_XPAD_A)) {
        gDrawAllTriggers = !gDrawAllTriggers;
    }
    else if (zPad::GetDebugPad()->Pressed(k_XPAD_B)) sDebugTriggerIdx++;
    else if (zPad::GetDebugPad()->Pressed(k_XPAD_C)) {
        g_dblog_listtrig = !g_dblog_listtrig;
    }
    else if (zPad::GetDebugPad()->Pressed(k_XPAD_D)) sDebugTriggerIdx--;

    if (sDebugTriggerIdx >= globals.sceneCur->numTrigs) {
        sDebugTriggerIdx = -1;
    }
    else if (sDebugTriggerIdx < -1) {
        sDebugTriggerIdx = globals.sceneCur->numTrigs - 1;
    }
}

static void zEntTriggerDMMessage()
{
    S32 i = 0;
    zEnt* trig = NULL;

    DBprintf(DBML_DISP, "Draw: %-3s Text: %-3s\n", gDrawAllTriggers ? "Yes" : "No",
             g_dblog_listtrig ? "Yes" : "No");

    if (sDebugTriggerIdx == -1) {
        DBprintf(DBML_DISP, "Selected[---]: All\n");
    } else {
        trig = (zEnt*)globals.sceneCur->trigs[sDebugTriggerIdx];
        xVALIDATE_L(662, trig);
        if (trig) {
            DBprintf(DBML_DISP, "Selected[%3d]: 0x%08X %s\n", sDebugTriggerIdx, trig->id,
                     xSTAssetName(trig));
        } else {
            DBprintf(DBML_DISP, "Selected[%3d]: 0x%08X %s\n", sDebugTriggerIdx, 0, "----");
        }
    }

    DBprintf(DBML_DISP, "\n");

    if (g_dblog_listtrig) {
        for (i = 0; i < globals.sceneCur->numTrigs; i++) {
            trig = (zEnt*)globals.sceneCur->trigs[i];
            if (!trig) {
                DBprintf(DBML_DISP, "%s%2d: 0x%08X %-8s %s\n", i == sDebugTriggerIdx ? "* " : "- ",
                         i, 0, "------->", "Missing trigger");
            } else {
                DBprintf(DBML_DISP, "%s%2d: 0x%08X %-8s %s\n", i == sDebugTriggerIdx ? "* " : "- ",
                         i, trig->id, xEntIsEnabled(trig) ? "Enabled" : "Disabled", xSTAssetName(trig));
            }
        }
    }
}

void zEntTriggerDMDrawthem()
{
    if (!(gDrawAllTriggers || gDrawNoEnterVolumes || gDrawJumpVolumes || gDrawHeightVolumes || gDrawSlowCollisionVolumes || gDrawAllTheRest || gDrawNPCDeathVolumes)) {
        return;
    }

    S32 i;
    zEnt* trig;

    for (i = 0; i < globals.sceneCur->numTrigs; i++) {
        trig = (zEnt*)globals.sceneCur->trigs[i];
        if (trig) {
            if (sDebugTriggerIdx == -1 || sDebugTriggerIdx == i) {
                if (xEntIsEnabled(trig)) {
                    xDrawSetColor(g_NEON_RED);
                } else {
                    xDrawSetColor(g_LIGHT_PIMP_GOLD);
                }
                zEntTriggerDebugDraw(trig);
            }
        }
    }

    for (i = 0; i < globals.sceneCur->numSpecialTriggers; i++) {
        trig = (zEnt*)globals.sceneCur->specialTriggers[i];
        if (trig) {
            if (sDebugTriggerIdx == -1 || sDebugTriggerIdx == i) {
                if (xEntIsEnabled(trig)) {
                    xDrawSetColor(g_BLUE);
                } else {
                    xDrawSetColor(g_GRAY40);
                }
                zEntTriggerDebugDraw(trig);
            }
        }
    }
}

void zEntTriggerDebugModeCB()
{
    if (globals.sceneCur) {
        zEntTriggerDMUsage();
        zEntTriggerDMMessage();
        zEntTriggerDMKeystroke();
    }
}

void zEntTriggerDebugDraw(xBase* btrig)
{
    xASSERT_L(798, btrig);
    xASSERT_L(799, btrig->baseType == eBaseTypeTrigger);

    zEntTrigger* trig = (zEntTrigger*)btrig;

    xTriggerAsset* tasset = &trig->Asset();

    switch (trig->subType) {
    case eEntTriggerTypeBox:
        if (!(g_dblog_solidtrig & 1)) {
            if (tasset->flags == 0 && (gDrawAllTriggers || gDrawAllTheRest)) {
                xDrawOBB(&trig->triggerBox, &trig->frame->mat);
            }

            if (tasset->flags & (eHeightVolume | eSlowEnemyCollisionVolume)) {
                if (gDrawAllTriggers || gDrawSlowCollisionVolumes || gDrawHeightVolumes) {
                    xDrawOBB(&trig->triggerBox, &trig->frame->mat);
                }

                xVec3 v[8];
                S32 i, cullmode;

                for (i = 0; i < 4; i++) {
                    v[i] = trig->triggerBox.lower;
                }
                for (i = 4; i < 8; i++) {
                    v[i] = trig->triggerBox.upper;
                }

                v[1].x = trig->triggerBox.upper.x;
                v[2].x = trig->triggerBox.upper.x;
                v[2].y = trig->triggerBox.upper.y;
                v[3].y = trig->triggerBox.upper.y;
                v[4].x = trig->triggerBox.lower.x;
                v[4].y = trig->triggerBox.lower.y;
                v[5].y = trig->triggerBox.lower.y;
                v[7].x = trig->triggerBox.lower.x;

                xColor color = xEntIsEnabled(trig) ? g_DIRTY_BLUE : g_GRAY40;

                if ((tasset->flags & eHeightVolume) && (gDrawAllTriggers || gDrawHeightVolumes)) {
                    color = xEntIsEnabled(trig) ? g_LIGHT_PIMP_GOLD : g_GRAY40;
                    for (cullmode = IDRAW_CULL_FRONT; cullmode >= IDRAW_CULL_BACK; cullmode--) {
                        iDrawShadedQuad(color, (RwMatrix*)trig->frame, &v[0], &v[1], &v[5], &v[4], cullmode);
                        iDrawShadedQuad(color, (RwMatrix*)trig->frame, &v[2], &v[3], &v[7], &v[6], cullmode);
                        iDrawShadedQuad(color, (RwMatrix*)trig->frame, &v[1], &v[2], &v[6], &v[5], cullmode);
                        iDrawShadedQuad(color, (RwMatrix*)trig->frame, &v[3], &v[2], &v[1], &v[0], cullmode);
                        iDrawShadedQuad(color, (RwMatrix*)trig->frame, &v[3], &v[0], &v[4], &v[7], cullmode);
                        iDrawShadedQuad(color, (RwMatrix*)trig->frame, &v[4], &v[5], &v[6], &v[7], cullmode);
                    }
                }
                else if ((tasset->flags & eSlowEnemyCollisionVolume) && (gDrawAllTriggers || gDrawSlowCollisionVolumes)) {
                    for (cullmode = IDRAW_CULL_FRONT; cullmode >= IDRAW_CULL_BACK; cullmode--) {
                        iDrawShadedQuad(color, (RwMatrix*)trig->frame, &v[0], &v[1], &v[5], &v[4], cullmode);
                        iDrawShadedQuad(color, (RwMatrix*)trig->frame, &v[2], &v[3], &v[7], &v[6], cullmode);
                        iDrawShadedQuad(color, (RwMatrix*)trig->frame, &v[1], &v[2], &v[6], &v[5], cullmode);
                        iDrawShadedQuad(color, (RwMatrix*)trig->frame, &v[3], &v[2], &v[1], &v[0], cullmode);
                        iDrawShadedQuad(color, (RwMatrix*)trig->frame, &v[3], &v[0], &v[4], &v[7], cullmode);
                        iDrawShadedQuad(color, (RwMatrix*)trig->frame, &v[4], &v[5], &v[6], &v[7], cullmode);
                    }
                }
            } else {
                if ((tasset->flags & eNoEnterVolume) && (gDrawAllTriggers || gDrawJumpVolumes)) {
                    xDrawSetColor(xEntIsEnabled(trig) ? g_BLUE : g_GRAY40);
                    xDrawOBB(&trig->triggerBox, &trig->frame->mat);
                }

                if ((tasset->flags & eNPCDeathVolume) && (gDrawAllTriggers || gDrawNPCDeathVolumes)) {
                    xDrawSetColor(xEntIsEnabled(trig) ? g_BLUE : g_RED);
                    xDrawOBB(&trig->triggerBox, &trig->frame->mat);
                }

                if ((tasset->flags & eNoEnterVolume) && (gDrawAllTriggers || gDrawNoEnterVolumes)) {
                    xDrawSetColor(xEntIsEnabled(trig) ? g_CYAN : g_GRAY40);
                    xDrawOBB(&trig->triggerBox, &trig->frame->mat);

                    xVec3 dir;
                    dir.Sub(tasset->safeAreaCenter, trig->frame->mat.pos);

                    xDrawArrow(&trig->frame->mat.pos, &dir, false, 1.0f);
                    xDrawCircle(&tasset->safeAreaCenter, (F32)tasset->safeAreaRadius / 100.0f, 32);
                }

                if ((tasset->flags & eDirectionalTrigger) && (gDrawAllTriggers || gDrawAllTheRest)) {
                    xDrawSetColor(xEntIsEnabled(trig) ? g_RED : g_GRAY40);
                    xVec3 dir;
                    dir = tasset->direction;

                    xDrawArrow(&trig->frame->mat.pos, &dir, true, 3.0f);
                }

                if ((tasset->flags & eJumpFaceBlockedMask) && (gDrawAllTriggers || gDrawJumpVolumes)) {
                    xDrawOBB(&trig->triggerBox, &trig->frame->mat);

                    xVec3 v[8];
                    S32 i, cullmode;

                    for (i = 0; i < 4; i++) {
                        v[i] = trig->triggerBox.lower;
                    }
                    for (i = 4; i < 8; i++) {
                        v[i] = trig->triggerBox.upper;
                    }

                    v[1].x = trig->triggerBox.upper.x;
                    v[2].x = trig->triggerBox.upper.x;
                    v[2].y = trig->triggerBox.upper.y;
                    v[3].y = trig->triggerBox.upper.y;
                    v[4].x = trig->triggerBox.lower.x;
                    v[4].y = trig->triggerBox.lower.y;
                    v[5].y = trig->triggerBox.lower.y;
                    v[7].x = trig->triggerBox.lower.x;

                    for (cullmode = IDRAW_CULL_FRONT; cullmode >= IDRAW_CULL_BACK; cullmode--) {
                        if (tasset->flags & eJumpFaceBlocked0) {
                            iDrawShadedQuad(g_LIGHT_RED, (RwMatrix*)trig->frame, &v[1], &v[2],
                                            &v[6], &v[5], cullmode);
                        }

                        if (tasset->flags & eJumpFaceBlocked1) {
                            iDrawShadedQuad(g_LIGHT_RED, (RwMatrix*)trig->frame, &v[3], &v[2], &v[1], &v[0], cullmode);
                        }

                        if (tasset->flags & eJumpFaceBlocked2) {
                            iDrawShadedQuad(g_LIGHT_RED, (RwMatrix*)trig->frame, &v[3], &v[0], &v[4], &v[7], cullmode);
                        }

                        if (tasset->flags & eJumpFaceBlocked3) {
                            iDrawShadedQuad(g_LIGHT_RED, (RwMatrix*)trig->frame, &v[4], &v[5], &v[6], &v[7], cullmode);
                        }
                    }
                }
            }
        }

        if (g_dblog_solidtrig) {
            xColor tmpC = g_CYAN;
            tmpC.a = 60;
            xDrawSetColor(tmpC);
            xDrawOBBShaded(&trig->triggerBox, &trig->frame->mat);
        }
        break;
    case eEntTriggerTypeSphere:
        if (gDrawAllTriggers || gDrawAllTheRest) {
            xDrawSphere(&tasset->p[0], tasset->p[1].x);
        }
        break;
    case eEntTriggerTypeQuad:
        xDrawLine(&tasset->p[0], &tasset->p[1]);
        xDrawLine(&tasset->p[1], &tasset->p[2]);
        xDrawLine(&tasset->p[2], &tasset->p[3]);
        xDrawLine(&tasset->p[3], &tasset->p[0]);
        break;
    case eEntTriggerTypeRect:
        xBox box;
        box.upper = tasset->p[1];
        box.lower = tasset->p[0];
        box.lower.y = box.upper.y;
        xDrawBox(&box);
        break;
    }
}
#endif

inline bool xRayHitsPlaneX(const xVec3& start, const xVec3& end, F32 plane, F32& y, F32& z)
{
    F32 x_total = end.x - start.x;
    if (x_total < EPSILON && x_total > -EPSILON) {
        return false;
    }

    F32 percent = (plane - start.x) / x_total;
    y = percent * (end.y - start.y) + start.y;
    z = percent * (end.z - start.z) + start.z;
    return true;
}

inline bool xRayHitsPlaneY(const xVec3& start, const xVec3& end, F32 plane, F32& x, F32& z)
{
    F32 y_total = end.y - start.y;
    if (y_total < EPSILON && y_total > -EPSILON) {
        return false;
    }

    F32 percent = (plane - start.y) / y_total;
    x = percent * (end.x - start.x) + start.x;
    z = percent * (end.z - start.z) + start.z;
    return true;
}

inline bool xRayHitsPlaneZ(const xVec3& start, const xVec3& end, F32 plane, F32& x, F32& y)
{
    F32 z_total = end.z - start.z;
    if (z_total < EPSILON && z_total > -EPSILON) {
        return false;
    }

    F32 percent = (plane - start.z) / z_total;
    x = percent * (end.x - start.x) + start.x;
    y = percent * (end.y - start.y) + start.y;
    return true;
}

bool xRayHitsTrigger(const xVec3& start, const xVec3& end, const xBox& b, bool& end_inside)
{
    end_inside = end.x <= b.upper.x && end.x >= b.lower.x && end.y <= b.upper.y && end.y >= b.lower.y && end.z <= b.upper.z && end.z >= b.lower.z;

    if (end_inside == true) {
        return true;
    }

    if (start.x <= b.upper.x && start.x >= b.lower.x && start.y <= b.upper.y && start.y >= b.lower.y && start.z <= b.upper.z && start.z >= b.lower.z) {
        return true;
    }

    if ((start.x < b.lower.x && end.x < b.lower.x) || (start.x > b.upper.x && end.x > b.upper.x) ||
        (start.y < b.lower.y && end.y < b.lower.y) || (start.y > b.upper.y && end.y > b.upper.y) ||
        (start.z < b.lower.z && end.z < b.lower.z) || (start.z > b.upper.z && end.z > b.upper.z)) {
        return false;
    }

    F32 hit_x, hit_y, hit_z;

    if (start.x < b.lower.x && xRayHitsPlaneX(start, end, b.lower.x, hit_y, hit_z) && hit_y >= b.lower.y && hit_y <= b.upper.y && hit_z >= b.lower.z && hit_z <= b.upper.z) {
        return true;
    }

    if (start.x > b.upper.x && xRayHitsPlaneX(start, end, b.upper.x, hit_y, hit_z) && hit_y >= b.lower.y && hit_y <= b.upper.y && hit_z >= b.lower.z && hit_z <= b.upper.z) {
        return true;
    }

    if (start.y < b.lower.y && xRayHitsPlaneY(start, end, b.lower.y, hit_x, hit_z) && hit_x >= b.lower.x && hit_x <= b.upper.x && hit_z >= b.lower.z && hit_z <= b.upper.z) {
        return true;
    }

    if (start.y > b.upper.y && xRayHitsPlaneY(start, end, b.upper.y, hit_x, hit_z) && hit_x >= b.lower.x && hit_x <= b.upper.x && hit_z >= b.lower.z && hit_z <= b.upper.z) {
        return true;
    }

    if (start.z < b.lower.z && xRayHitsPlaneZ(start, end, b.lower.z, hit_x, hit_y) && hit_x >= b.lower.x && hit_x <= b.upper.x && hit_y >= b.lower.y && hit_y <= b.upper.y) {
        return true;
    }

    if (start.z > b.upper.z && xRayHitsPlaneZ(start, end, b.upper.z, hit_x, hit_y) && hit_x >= b.lower.x && hit_x <= b.upper.x && hit_y >= b.lower.y && hit_y <= b.upper.y) {
        return true;
    }

    return false;
}

bool xRayHitsTrigger(const xVec3& start, const xVec3& end, const xVec3& dir, F32, const xSphere& s, bool& end_inside)
{
    F32 radius_squ = s.r * s.r;

    xVec3 end_to_sphere;
    xVec3Sub(end_to_sphere, s.center, end);

    end_inside = end_to_sphere.length2() <= radius_squ;

    if (end_inside == true) {
        return true;
    }

    xVec3 start_to_sphere;
    xVec3Sub(start_to_sphere, s.center, start);

    if (start_to_sphere.length2() <= radius_squ) {
        return true;
    }

    if (start_to_sphere.dot(dir) < 0.0f || end_to_sphere.dot(dir) > 0.0f) {
        return false;
    }

    xVec3 out_vec;
    out_vec.AddScale(start_to_sphere, dir, -start_to_sphere.dot(dir));

    return out_vec.length2() <= radius_squ;
}

xSpacePartitionTree2D zSpecialTriggersTree::SpecialTriggersTree;

void zSpecialTriggersTree::UpdateMinMax(zEntTrigger* trigger, F32& min, F32& max)
{
    xBox box;
    xBoxInitBoundOBB(&box, &trigger->triggerBox, &trigger->frame->mat);
    xVec3 span;
    xVec3Sub(span, box.upper, box.lower);

    if (span.x > max) {
        max = span.x;
    }
    if (span.y > max) {
        max = span.y;
    }
    if (span.z > max) {
        max = span.z;
    }

    if (span.x < min) {
        min = span.x;
    }
    if (span.y < min) {
        min = span.y;
    }
    if (span.z < min) {
        min = span.z;
    }
}

void zSpecialTriggersTree::SceneEnter()
{
    xBox worldBox;
    S32 i;
    zEntTrigger* trigger;
    xBox box;

    worldBox = *xEntGetAllEntsBox();
    for (i = 0; i < globals.sceneCur->numSpecialTriggers; i++) {
        trigger = (zEntTrigger*)globals.sceneCur->specialTriggers[i];
        xBoxUnion(worldBox, worldBox, trigger->triggerBox);
    }

    const xBox* jspbox = globals.sceneCur->env->geom->jsp_bound;
    const xBox* endJspBox = jspbox + globals.sceneCur->env->geom->jsp_count;
    while (jspbox != endJspBox) {
        xBoxUnion(worldBox, worldBox, *jspbox);
        jspbox++;
    }

#if DEBUG || RELEASE
    if (globals.sceneCur->numSpecialTriggers > MAX_SPECIAL_TRIGGERS) {
        char assertString[256];
        sprintf(assertString,
                "There are too many Special Triggers triggers. Current maximum is %d. Only the first %d triggers will be used.", MAX_SPECIAL_TRIGGERS, MAX_SPECIAL_TRIGGERS);
        xFAIL_MSG_L(1356, assertString);
    }
#endif

    F32 maxVolWidth = 1.0f, minVolWidth = 1.0f;

    for (i = 0; i < globals.sceneCur->numSpecialTriggers && i < MAX_SPECIAL_TRIGGERS; i++) {
        UpdateMinMax((zEntTrigger*)globals.sceneCur->specialTriggers[i], minVolWidth, maxVolWidth);
    }

    SpecialTriggersTree.create(worldBox.lower.x - maxVolWidth, worldBox.lower.z - maxVolWidth,
                               worldBox.upper.x + maxVolWidth, worldBox.upper.z + maxVolWidth, minVolWidth, maxVolWidth, globals.sceneCur->numSpecialTriggers + 40);

    for (i = 0; i < globals.sceneCur->numSpecialTriggers && i < MAX_SPECIAL_TRIGGERS; i++) {
        trigger = (zEntTrigger*)globals.sceneCur->specialTriggers[i];
        xBoxInitBoundOBB(&box, &trigger->triggerBox, &trigger->frame->mat);
        SpecialTriggersTree.insert(trigger, eSpecialVolumesMask, box.lower.x, box.lower.z, box.upper.x, box.upper.z);
    }
}

S32 zSpecialTriggersTree::IntersectingSphere(const xVec3& pos, F32 radius, U16 triggerFilter, U16 entFilter, S32 maxTriggers, zEntTrigger** triggerList)
{
    S32 i;
    xSpacePartitionTree2D::entry_data* nearByTriggers[MAX_NEARBY_TRIGGERS];
    S32 numNearByTriggers, numFoundTriggers;
    xASSERT_ONCE_L(1391, maxTriggers <= MAX_NEARBY_TRIGGERS);
    maxTriggers = MIN(maxTriggers, MAX_NEARBY_TRIGGERS);

    xFAIL_RETURN_VALUE_IF_L(1395, !(triggerFilter & eSpecialVolumesMask), 0);

    numNearByTriggers = SpecialTriggersTree.intersect_circle(nearByTriggers, MAX_NEARBY_TRIGGERS,
                                                             pos.x, pos.z, radius);
    numNearByTriggers = MIN(MAX_NEARBY_TRIGGERS, numNearByTriggers);

    numFoundTriggers = 0;
    for (i = 0; i < numNearByTriggers && numFoundTriggers < maxTriggers; i++) {
        zEntTrigger* trigger = (zEntTrigger*)nearByTriggers[i]->value;

        if (!xBaseIsEnabled(trigger)) {
            continue;
        }

        xTriggerAsset triggerAsset = zEntTriggerAsset(*trigger);
        U16 triggerFlags = triggerAsset.flags & eSpecialVolumesMask;
        U16 entFlags = triggerAsset.flags & (ePlayerJumpVolume | eNPCJumpVolume);

        if (triggerFlags & eSlowEnemyCollisionVolume) {
            triggerFlags |= eHeightVolume;
        }

        if (!(triggerFilter & triggerFlags)) {
            continue;
        }

        if ((entFilter & entFlags) != entFilter) {
            continue;
        }

        xSphere bound;
        xMat4x3ToLocal(&bound.center, &trigger->frame->mat, &pos);
        bound.r = radius;

        xASSERT_FMT_L(1441, trigger->subType == eEntTriggerTypeBox, "Special Triggers have to be boxes");
        xIsect isx;
        iBoxIsectSphere(&trigger->triggerBox, &bound, &isx);
        if (isx.penned <= 0.0f) {
            triggerList[numFoundTriggers++] = trigger;
        }
    }
    return numFoundTriggers;
}

zEntTrigger* zSpecialTriggersTree::IntersectingSphere(const xVec3& pos, F32 radius, U16 triggerFilter, U16 entFilter)
{
    zEntTrigger* triggers[1];
    triggers[0] = NULL;
    IntersectingSphere(pos, radius, triggerFilter, entFilter, 1, triggers);
    return triggers[0];
}

bool zSpecialTriggersTree::xEntIntersectsJumpTrigger(const xEnt& ent, const zEntTrigger& trigger, xVec3& desiredMoveUnitDirection, xVec3& landingPos, const xEnt* humanPlayer, xVec3* jumpDirection)
{
    if (jumpDirection) {
        jumpDirection->assign(0.0f, 0.0f, 0.0f);
    }
    if (!ent.frame) {
        char errMessage[256];
        sprintf(errMessage, "Ent (0x%X) needs to have frame to use zEntIntersectsTrigger function!", ent.id);
        xFAIL_ONCE_L(1470, "%s", errMessage);
        return false;
    }

    if (!(zEntTriggerAsset(trigger).flags & eJumpVolume)) {
        xFAIL_ONCE_L(1476, "%s",
                     "zEntIntersectsJumpTrigger should only be called for Jump Triggers!!");
        return false;
    }

    if (ent.baseType != eBaseTypeNPC && ent.baseType != eBaseTypePlayer) {
        xFAIL_ONCE_L(1482, "%s",
                     "zEntIntersectsJumpTrigger should only be called for NPCs and the Player!!");
        return false;
    }

    xTriggerAsset triggerAsset = zEntTriggerAsset(trigger);

    if (!(triggerAsset.flags & eNPCJumpVolume) && ent.baseType == eBaseTypeNPC) {
        return false;
    }
    if (!(triggerAsset.flags & ePlayerJumpVolume) && ent.baseType == eBaseTypePlayer) {
        return false;
    }

    F32 facingDotProduct, planeDist[MAX_FACES]; // FAKEMATCH: declaration order
    S32 i, closeFace;
    F32 jumpDistance;
    bool closeFaceFound;
    F32 distanceToCheck = 1.5f * ent.bound.sph.r;

    xVec3 entPos = ent.frame->mat.pos;

    closeFace = -1;
    for (i = 0; i < MAX_FACES; i++) {
        planeDist[i] = trigger.jumpTriggerExtra.faces[i].Dist(entPos);
        if (planeDist[i] >= 0.0f) {
            closeFace = i;
        }
    }

    if (closeFace != -1) {
        xASSERT_L(1520, planeDist[closeFace] >= 0);
        xASSERT_L(1521, planeDist[(closeFace + 2) % MAX_FACES] <= 0);
    } else {
        xRay3 ray;
        ray.dir = desiredMoveUnitDirection;
        ray.origin = entPos;

        for (i = 0; i < MAX_FACES; i++) {
            if (trigger.jumpTriggerExtra.faces[i].RayHitsPlane(ray, distanceToCheck)) {
                closeFace = i;
                break;
            }
        }
    }

    if (closeFace == -1) {
        return false;
    }
    closeFaceFound = false;
    if (triggerAsset.flags & eJumpFaceBlockedMask) {
        for (i = 0; i < MAX_FACES; i++) {
            if (closeFace == trigger.jumpTriggerExtra.jumpFaces[i]) {
                closeFaceFound = true;
                break;
            }
        }

        if (!closeFaceFound) {
            return false;
        }
    }

    if (planeDist[0] < 0.0f && planeDist[1] < 0.0f && planeDist[2] < 0.0f && planeDist[3] < 0.0f) {
        jumpDistance = 2.0f * distanceToCheck - planeDist[closeFace];
        facingDotProduct = xVec3Dot(&desiredMoveUnitDirection,
                                    &trigger.jumpTriggerExtra.faces[closeFace].norm);

        if (facingDotProduct >= 0.0f) {
            landingPos.AddScale(ent.frame->mat.pos, trigger.jumpTriggerExtra.faces[closeFace].norm,
                                jumpDistance);
            if (humanPlayer) {
                CheckAgainstEnt(trigger, *humanPlayer, closeFace, landingPos, jumpDirection);
            }
        } else {
            landingPos.assign(0.0f, 0.0f, 0.0f);
            return false;
        }
    } else {
        jumpDistance = 2.0f * distanceToCheck - planeDist[(closeFace + 2) % MAX_FACES];
        facingDotProduct = xVec3Dot(&desiredMoveUnitDirection, &trigger.jumpTriggerExtra.faces[closeFace].norm);

        if (facingDotProduct < 0.0f) {
            landingPos.AddScale(ent.frame->mat.pos,
                                trigger.jumpTriggerExtra.faces[(closeFace + 2) % MAX_FACES].norm, jumpDistance);
            if (humanPlayer) {
                CheckAgainstEnt(trigger, *humanPlayer, (closeFace + 2) % MAX_FACES, landingPos, jumpDirection);
            }
        } else {
            landingPos.assign(0.0f, 0.0f, 0.0f);
            return false;
        }
    }

    return true;
}

void zSpecialTriggersTree::CheckAgainstEnt(const zEntTrigger& trigger, const xEnt& humanPlayer, S32 closeFace, xVec3& landingPos, xVec3* jumpDirection)
{
    xVec3 oldLandingPos;
    oldLandingPos.assign(0.0f, 0.0f, 0.0f);

    oldLandingPos = landingPos;

    xVec3 collideEntPos = humanPlayer.frame->mat.pos;

    if (landingPos.DistanceXZ(collideEntPos) <= 1.75f) {
        S32 newCloseFace = (closeFace + 1) % MAX_FACES;

        iprintf("Helper AI will collide with human player at landing pos. Trying in the direction of face: %d\n", newCloseFace);
        landingPos.AddScale(trigger.jumpTriggerExtra.faces[newCloseFace].norm, 1.75f);

        if (jumpDirection) {
            jumpDirection->assign(trigger.jumpTriggerExtra.faces[newCloseFace].norm.x,
                                  trigger.jumpTriggerExtra.faces[newCloseFace].norm.y, trigger.jumpTriggerExtra.faces[newCloseFace].norm.z);
        }

        if (landingPos.DistanceXZ(collideEntPos) <= 1.75f) {
            newCloseFace = closeFace - 1;
            newCloseFace = (newCloseFace < 0) ? MAX_FACES - 1 : newCloseFace;

            iprintf(
                "Helper AI will collide with human player at landing pos. Trying in the direction of face: %d\n", newCloseFace);
            landingPos = oldLandingPos;
            landingPos.AddScale(trigger.jumpTriggerExtra.faces[newCloseFace].norm, 1.75f);

            if (jumpDirection) {
                jumpDirection->assign(trigger.jumpTriggerExtra.faces[newCloseFace].norm.x, trigger.jumpTriggerExtra.faces[newCloseFace].norm.y, trigger.jumpTriggerExtra.faces[newCloseFace].norm.z);
            }
            F32 dist = landingPos.DistanceXZ(collideEntPos);
            if (dist <= 1.75f) {
                iprintf("Helper AI will collide with player. Distance: %7.2f\n", dist);
                landingPos = oldLandingPos;

                if (jumpDirection) {
                    jumpDirection->assign(trigger.jumpTriggerExtra.faces[closeFace].norm.x,
                                          trigger.jumpTriggerExtra.faces[closeFace].norm.y, trigger.jumpTriggerExtra.faces[closeFace].norm.z);
                }
            }
        }
    }
    else if (jumpDirection) {
        jumpDirection->assign(trigger.jumpTriggerExtra.faces[closeFace].norm.x,
                              trigger.jumpTriggerExtra.faces[closeFace].norm.y, trigger.jumpTriggerExtra.faces[closeFace].norm.z);
    }
}

void zSpecialTriggersTree::GetTolerance(zEntTrigger* trigger, F32& toleranceLow, F32& toleranceHigh)
{
    xASSERT_FMT_L(1704,
                  (zEntTriggerAsset( *trigger ).flags & eHeightVolume) || (zEntTriggerAsset( *trigger ).flags & eSlowEnemyCollisionVolume), "Trying to get the tolerances on trigger %s, but it is not a height volume, so this check makes no sense", xSceneID2Name(xglobals->sceneCur, trigger->id));

    xVec3 boxUpperVert, boxLowerVert;
    xMat4x3ToWorld(&boxUpperVert, &trigger->frame->mat, &trigger->triggerBox.upper);
    xMat4x3ToWorld(&boxLowerVert, &trigger->frame->mat, &trigger->triggerBox.lower);

    if (boxUpperVert.y > boxLowerVert.y) {
        toleranceLow = boxLowerVert.y;
        toleranceHigh = boxUpperVert.y;
    } else {
        toleranceLow = boxUpperVert.y;
        toleranceHigh = boxLowerVert.y;
    }
}
