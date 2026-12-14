#include "xCommon.h"
#include "zCutsceneMgr.h"

#include "xCutscene.h"
#include "xEvent.h"
#include "xFX.h"
#include "xPad.h"
#include "xScrFx.h"
#include "xserializer.h"
#include "xSndMgr.h"
#include "xString.h"
#include "xTRC.h"
#include "xutil.h"
#include "iCamera.h"
#include "iCutscene.h"
#include "iFile.h"
#include "iSystem.h"
#include "iTime.h"
#include "iTRC.h"
#include "zCineFX.h"
#include "zEvent.h"
#include "zGame.h"
#include "zGameState.h"
#include "zGlobals.h"
#include "zMain.h"
#include "zMusic.h"
#include "zParEmitter.h"
#include "zPlayer.h"
#include "zPlayerContainer.h"
#include "zScene.h"

U32 demoDisableHackTable[] = { 0 };

zCutsceneHack cutsceneHackTable[] = {
    { "UT_E", "UnderMiner_Group.dff", k_ZCUTSCENEHACK_ATOMICS, 1, NULL,
      { { (ePIPEBLEND_ONE << eSRCBLEND_SHIFT) | (ePIPEBLEND_ZERO << eDESTBLEND_SHIFT), 21, 0, 0 } },
      { 0.0f, 0.0f, 0.0f }, NULL, 2, {}, {}, { 0, 1, 2, 3, 4, 5, 6, 7 } },
    { "UT_E", "wall02.dff", k_ZCUTSCENEHACK_ATOMICS, 1, NULL,
      { { (ePIPEBLEND_ONE << eSRCBLEND_SHIFT) | (ePIPEBLEND_ZERO << eDESTBLEND_SHIFT), 21, 0, 0 } },
      { 0.0f, 0.0f, 0.0f }, NULL, 2, {}, {}, { 0, 1, 2, 3, 4, 5, 6, 7 } },
    { "UT_O", "IncBall_skel.dff", k_ZCUTSCENEHACK_ATOMICS, 1, NULL,
      { { (ePIPEBLEND_SRCALPHA << eSRCBLEND_SHIFT) | (ePIPEBLEND_INVSRCALPHA << eDESTBLEND_SHIFT), 25, 0, 0 } },
      { 0.0f, 0.0f, 0.0f }, NULL, 1, {}, {}, { 0, 1, 2, 3, 4, 5, 6, 7 } },
    { "UT_O", "UT_Setpiece_groupskel.dff", k_ZCUTSCENEHACK_ATOMICS, 1, NULL,
      { { (ePIPEBLEND_SRCALPHA << eSRCBLEND_SHIFT) | (ePIPEBLEND_INVSRCALPHA << eDESTBLEND_SHIFT), 21, 250, 0 } },
      { 0.0f, 0.0f, 0.0f }, NULL, 3, {}, {}, { 0, 1, 2, 3, 4, 5, 6, 7 } },
    { "UT_O", "violet_super_skel.dff", k_ZCUTSCENEHACK_ATOMICS, 1, NULL,
      { { (ePIPEBLEND_SRCALPHA << eSRCBLEND_SHIFT) | (ePIPEBLEND_INVSRCALPHA << eDESTBLEND_SHIFT), 24, 0, 0 } },
      { 0.0f, 0.0f, 0.0f }, NULL, 3, {}, {}, { 0, 1, 2, 3, 4, 5, 6, 7 } },
    { "UT_O", "dash_super_blend_skel.dff", k_ZCUTSCENEHACK_ATOMICS, 1, NULL,
      { { (ePIPEBLEND_SRCALPHA << eSRCBLEND_SHIFT) | (ePIPEBLEND_INVSRCALPHA << eDESTBLEND_SHIFT), 24, 0, 0 } },
      { 0.0f, 0.0f, 0.0f }, NULL, 3, {}, {}, { 0, 1, 2, 3, 4, 5, 6, 7 } },
    { "UT_O", "elastigirl_super_skel.dff", k_ZCUTSCENEHACK_ATOMICS, 1, NULL,
      { { (ePIPEBLEND_ONE << eSRCBLEND_SHIFT) | (ePIPEBLEND_ZERO << eDESTBLEND_SHIFT), 24, 250, 0 } },
      { 0.0f, 0.0f, 0.0f }, NULL, 7, {}, {}, { 0, 1, 2, 3, 4, 5, 6, 7 } },
    { "UT_O", "UM_Mic_group.dff", k_ZCUTSCENEHACK_ATOMICS, 1, NULL,
      { { (ePIPEBLEND_SRCALPHA << eSRCBLEND_SHIFT) | (ePIPEBLEND_INVSRCALPHA << eDESTBLEND_SHIFT), 24, 0, 0 } },
      { 0.0f, 0.0f, 0.0f }, NULL, 1, {}, {}, { 0, 1, 2, 3, 4, 5, 6, 7 } },
    { "CCO_010", "REF_Uminer_skeleton.dff", k_ZCUTSCENEHACK_SCALE, 0, NULL, {}, { 0.1f, 1.0f, 1.0f }, NULL, 1, {}, {}, { 0, 1, 2, 3, 4, 5, 6, 7 } },
    { "CCO_030", "REF_Uminer_skeleton.dff", k_ZCUTSCENEHACK_SCALE, 0, NULL, {}, { 0.1f, 1.0f, 1.0f }, NULL, 1, {}, {}, { 0, 1, 2, 3, 4, 5, 6, 7 } },
    { "RFO_010", "REF_Uminer_skeleton.dff", k_ZCUTSCENEHACK_SCALE, 0, NULL, {}, { 1.0f, 1.0f, 0.1f }, NULL, 1, {}, {}, { 0, 1, 2, 3, 4, 5, 6, 7 } },
    { "RFO_020", "REF_Uminer_skeleton.dff", k_ZCUTSCENEHACK_SCALE, 0, NULL, {}, { 1.0f, 1.0f, 0.1f }, NULL, 1, {}, {}, { 0, 1, 2, 3, 4, 5, 6, 7 } },
    { "RFO_030", "REF_Uminer_skeleton.dff", k_ZCUTSCENEHACK_SCALE, 0, NULL, {}, { 1.0f, 1.0f, 0.1f }, NULL, 1, {}, {}, { 0, 1, 2, 3, 4, 5, 6, 7 } },
    { "RFO_050", "REF_Uminer_skeleton.dff", k_ZCUTSCENEHACK_SCALE, 0, NULL, {}, { 1.0f, 1.0f, 0.1f }, NULL, 1, {}, {}, { 0, 1, 2, 3, 4, 5, 6, 7 } },
    { "RFO_060", "REF_Uminer_skeleton.dff", k_ZCUTSCENEHACK_SCALE, 0, NULL, {}, { 1.0f, 1.0f, 0.1f }, NULL, 1, {}, {}, { 0, 1, 2, 3, 4, 5, 6, 7 } },
};

static S32 gCutsceneSkipOK;
static bool ents_hidden;

static void zCutsceneMgrKillFX(zCutsceneMgr* t);
static void zCutsceneMgrUpdateFX(zCutsceneMgr* t, F32);
static void check_hide_entities();

S32 zCutsceneMgrGetHackTableSize()
{
    return ARRAY_LENGTH(cutsceneHackTable);
}

zCutsceneHack& zCutsceneMgrGetHackTableDataByIdx(S32 idx)
{
    return cutsceneHackTable[idx];
}

void zCutsceneMgrInit(void* b, void* tasset)
{
    zCutsceneMgrInit((xBase*)b, (xCutsceneMgrAsset*)tasset);
}

void zCutsceneMgrInit(xBase* b, xCutsceneMgrAsset* tasset)
{
    xBaseInit(b, tasset);

    zCutsceneMgr* t = (zCutsceneMgr*)b;
    t->eventFunc = zCutsceneMgrEventCB;
    t->tasset = tasset;
    t->csn = NULL;
    t->sendDoneForDisabledCutscene = false;
    t->pausedMusic = false;

    if (t->linkCount)
        t->link = (xLinkAsset*)(t->tasset + 1);
    else
        t->link = NULL;

    ents_hidden = false;
}

void zCutsceneMgrReset(zCutsceneMgr* t)
{
    xASSERT_L(261, t);
    xASSERT_L(262, t->tasset);

    xBaseReset(t, t->tasset);

    if (t->csn) {
        xCutscene_Destroy(t->csn);
    }
    t->csn = NULL;

    ents_hidden = false;
}

void zCutsceneMgrSave(zCutsceneMgr*, xSerial* s)
{
    xASSERT_L(288, s);
}

void zCutsceneMgrLoad(zCutsceneMgr*, xSerial* s)
{
    xASSERT_L(305, s);
}

static RpAtomic* NextAtomicCallback(RpAtomic* atomic, void* data)
{
    RpAtomic** nextModel = (RpAtomic**)data;

    if (*nextModel == atomic)
        *nextModel = NULL;
    else if (*nextModel == NULL)
        *nextModel = atomic;

    return atomic;
}

static void zCutsceneMgrPlayStart(zCutsceneMgr* t)
{
    U32 i, j, hackTableElements, cinid, hackid;
    bool hacked;
    U32 counter;
    RpAtomic* tmpModel;
    xCutsceneData* mphdata;
    U32 mphIndex;
    RpClump* clump;
    RpAtomic* nextModel;
    gCutsceneSkipOK = TRUE;

    xScrFxStopFade();

    hackTableElements = ARRAY_LENGTH(cutsceneHackTable);
    for (i = 0; i < hackTableElements; i++) {
        cutsceneHackTable[i].cinnameID = xStrHash(cutsceneHackTable[i].cinname);
        cutsceneHackTable[i].modelnameID = xStrHash(cutsceneHackTable[i].modelname);

        cinid = cutsceneHackTable[i].cinnameID;
        if (t->tasset->cutsceneAssetID != cinid) {
            continue;
        }

        hackid = cutsceneHackTable[i].modelnameID;
        hacked = false;
        for (j = 0; j < t->csn->Info->NumData; j++) {
            if (hackid == t->csn->Data[j].AssetID) {
                if ((cutsceneHackTable[i].flags & k_ZCUTSCENEHACK_ATOMICS) && cutsceneHackTable[i].numAtomics && t->csn->Data[j].DataPtr && !hacked) {
                    cutsceneHackTable[i].dataPtr = t->csn->Data[j].DataPtr;
                    counter = 0;
                    tmpModel = (RpAtomic*)t->csn->Data[j].DataPtr;
                    while (tmpModel) {
                        cutsceneHackTable[i].atomic_dataPtr[counter++] = tmpModel;

                        mphIndex = 0;
                        mphdata = (xCutsceneData*)(t->csn->Play + 1);
                        if (mphIndex < t->csn->Play->NumData)
                            cutsceneHackTable[i].morph_dataPtr[counter - 1] = mphdata;
                        else
                            cutsceneHackTable[i].morph_dataPtr[counter - 1] = NULL;

                        while (mphIndex < t->csn->Play->NumData) {
                            mphdata = (xCutsceneData*)((U8*)mphdata + sizeof(xCutsceneData) + ((mphdata->ChunkSize + 15) & ~15));
                            mphIndex++;
                        }

                        clump = RpAtomicGetClump(tmpModel);
                        nextModel = tmpModel;
                        RpClumpForAllAtomics(clump, NextAtomicCallback, &nextModel);
                        tmpModel = nextModel;
                    }

                    xASSERT_L(385, counter == cutsceneHackTable[i].numAtomics);
                    hacked = true;
                }
            }

            if (hackid == t->csn->Data[j].AssetID && (t->csn->Data[j].DataType & k_XCUTSCENEDATA_TYPE_MASK) == 1) {
                if (t->csn->Data[j].DataPtr) {
                    if (cutsceneHackTable[i].flags & k_ZCUTSCENEHACK_NOSHADOW) {
                        t->csn->Data[j].DataType |= k_XCUTSCENEDATA_NOSHADOW;
                    }

                    if (cutsceneHackTable[i].renderCB) {
                        RpAtomicSetRenderCallBack((RpAtomic*)t->csn->Data[j].DataPtr,
                                                  cutsceneHackTable[i].renderCB);
                    }

                    if (cutsceneHackTable[i].numPipes) {
                        t->csn->ModelHack[j].pipe = cutsceneHackTable[i].pipe;
                    }
                }
            }
        }
    }
}

void zCutsceneMgrEventCB(xBase*, xBase* to, U32 toEvent, const F32* toParam, xBase*, U32)
{
    zCutsceneMgr* t = (zCutsceneMgr*)to;
    bool disableCutscene = globals.NoCutscenes;

    if (globals.demoType == zDT_PUBLICITY || (globals.demoType == zDT_E3 && !disableCutscene)) {
        disableCutscene = true;
        for (U32 i = 0; i < ARRAY_LENGTH(demoDisableHackTable); i++)
            if (t->tasset->cutsceneAssetID == demoDisableHackTable[i]) {
                disableCutscene = false;
                break;
            }
    }
    if (disableCutscene) {
        if (toEvent == eEventPreload) {
            globals.DisabledCutsceneDoneMgr = t;
            zEntEvent(to, to, eEventPlay);
            zEntEvent(to, to, eEventDone);
        }
        return;
    }

    xASSERT_L(459, to);
    xASSERT_L(460, to->baseType == eBaseTypeCutsceneMgr);

#if DEBUG || RELEASE
    if (globals.PlaybackMode) {
        if (toEvent == eEventPreload) {
            zEntEvent(to, to, eEventPlay);
            zEntEvent(to, to, eEventStop);
        }
        return;
    }
#endif

    switch (toEvent) {
    case eEventPlay:
        return;

    case eEventStop:
        t->stop = TRUE;
        break;
    case eEventPreload:
        t->pausedMusic = true;
        zMusicPause();

        xSndMgrCutscenePause(xSndCat_MUSIC, true, true);

        xVALIDATE_L(519, globals.cmgr == 0);
        if (globals.cmgr == 0) {
            t->stop = FALSE;
            t->csn = xCutscene_Create(t->tasset->cutsceneAssetID, t->tasset->uSubtitlesID);
            xVALIDATE_L(523, t->csn);
            if (t->csn) {
                S32 rc = xCutscene_LoadStart(t->csn);
                xASSERT_FMT_L(527, rc, "CSN: 0x08X Failed to start", t->csn->Info->AssetID);
                globals.cmgr = t;

                t->oldfov = globals.screen->fov;

                if ((!toParam || toParam[1] != 0.0f) && zGameStateGet() == eGameState_Play) {
                    for (; !t->csn->started;) {
                        iFileAsyncService();
                        xSndMgrUpdate(0.0f);
                        zCutsceneMgrUpdate(t, globals.sceneCur, sTimeElapsed);

                        sTimeCurrent = iTimeGet();
                        sTimeElapsed = iTimeDiffSec(sTimeLast, sTimeCurrent);
                        sTimeLast = sTimeCurrent;
                    }
                }
            }
        }
        break;
    case eEventReset:
    case eEventDebugReset:
        zCutsceneMgrReset(t);
        break;
    }
}

#if DEBUG || RELEASE
F32 csDebug_Speed = -1.0f;
S32 csDebug_KeepSpeed;
#endif
bool thisShouldAlwaysBeFalseItsJustToFoolTheStupidCompiler;

#pragma optimization_level 0

void zCutsceneMgrFinishLoad(xBase* to)
{
    xASSERT_L(590, to);
    xASSERT_L(591, to->baseType == eBaseTypeCutsceneMgr);

    zCutsceneMgr* t = (zCutsceneMgr*)to;
    if (thisShouldAlwaysBeFalseItsJustToFoolTheStupidCompiler) {
        zCutsceneMgrFinishLoad(to);
    }
    for (;;) {
        iFileAsyncService();
        xSndMgrUpdate(0.0f);
        iCSLoadStep(t->csn);
        if (t->csn->Ready) {
            zCutsceneMgrPlayStart(t);
            return;
        }

        iTRC_CHECK_L(607);
    }
}

void zCutsceneMgrFinishExit(xBase* to)
{
    xASSERT_L(621, to);
    xASSERT_L(622, to->baseType == eBaseTypeCutsceneMgr);
    zCutsceneMgr* t = (zCutsceneMgr*)to;

    while (true) {
        iprintf("FINISH EXIT...\n");

        iFileAsyncService();
        xSndMgrUpdate(0.0f);
        if (!t->csn->Waiting) {
            if (xCutscene_Destroy(t->csn)) {
                for (S32 i = 0; i < CURPLAYERS.size(); i++) {
                    zEntEvent(CURPLAYERS[i], eEventControlOn);
                    zEntEvent(CURPLAYERS[i], eEventVisible);
                }

                zCutsceneMgrKillFX(t);
                t->csn = NULL;
                globals.cmgr = NULL;
            }
            return;
        }
        iVSync();
    }
}

#pragma optimization_level 4

static void zCutsceneMgrKillFX(zCutsceneMgr* t)
{
    xASSERT_L(680, t);
    xCutsceneMgrAsset* a = t->tasset;
    xASSERT_L(682, a);

    for (S32 i = 0; i < XCUTSCENEMGR_MAX_EMITTERS; i++) {
        if (a->emitID[i]) {
            zParEmitter* e = zParEmitterFind(a->emitID[i]);
            if (e) {
                e->emit_flags &= ~k_XPAREMITTER_ACTIVE;
            }
        }
    }
}

static void zCutsceneMgrUpdateFX(zCutsceneMgr* t, F32)
{
    xASSERT_L(710, t);
    xCutsceneMgrAsset* a = t->tasset;
    xASSERT_L(712, a);
    xCutscene* csn = t->csn;
    xASSERT_L(715, csn);

    for (S32 i = 0; i < XCUTSCENEMGR_MAX_EMITTERS; i++) {
        if (a->emitID[i]) {
            zParEmitter* e = zParEmitterFind(a->emitID[i]);
            if (e) {
                if (e->emit_flags & k_XPAREMITTER_ACTIVE) {
                    if (csn->Time > a->endTime[i]) {
                        e->emit_flags &= ~k_XPAREMITTER_ACTIVE;
                    }
                } else {
                    if (csn->Time >= a->startTime[i] && csn->Time <= a->endTime[i]) {
                        e->emit_flags |= k_XPAREMITTER_ACTIVE;
                    }
                }
            }
        }
    }
}

void zCutsceneMgrUpdate(xBase* to, xScene* sc, F32 dt)
{
    static S32 doCineFX = FALSE;
    zCutsceneMgr* t = (zCutsceneMgr*)to;
    xASSERT_L(765, to);
    xASSERT_L(766, to->baseType == eBaseTypeCutsceneMgr);
    xASSERT_L(767, sc);

    if (zGameIsPaused()) {
        return;
    }

    if (t->sendDoneForDisabledCutscene) {
        zEntEvent(to, to, eEventDone);
        t->sendDoneForDisabledCutscene = false;
        globals.cmgr = NULL;
        return;
    }

    xASSERT_L(783, t->csn != NULL);

    if (t->csn->ShutDownWait) {
        if (xCutscene_Destroy(t->csn)) {
            if (doCineFX)
                zCineFXCutsceneDone(sc, dt, t);
            doCineFX = FALSE;

            zCutsceneMgrKillFX(t);

            t->csn = NULL;
            globals.cmgr = NULL;

            globals.screen->set_fov(t->oldfov);
        }
    } else if (t->csn->Ready) {
        if (!doCineFX)
            doCineFX = zCineFXCutscenePrep(sc, dt, t);
        if (doCineFX) {
            zCineFXCutscene(sc, dt, t);
        }

        zCutsceneMgrUpdateFX(t, dt);

#if DEBUG || RELEASE
        S32 listenIfHeld = FALSE;
        static S32 roller = 30;
        static S32 inker = 1;

        {
            S32 i = -1; xTRCPadGetPadPort(i, TRC_PadActive);

            if ((mPad[i].on & k_XPAD_L2) || (mPad[i].on & k_XPAD_R2)) {
                roller -= inker;
                if (roller < 0) {
                    listenIfHeld = TRUE;
                    inker++;
                    roller -= inker;
                }
            } else {
                roller = 30;
                inker = 1;
            }
        }

        {
            S32 i = -1; xTRCPadGetPadPort(i, TRC_PadActive);

            if (mPad[i].pressed & k_XPAD_D) {
                csDebug_KeepSpeed = !csDebug_KeepSpeed;
            }
            if (!csDebug_KeepSpeed) {
                F32 y = 0.0f;
                if (mPad[i].analog1.y > 50 || mPad[i].analog1.y < -50) {
                    y = ((F32)mPad[i].analog1.y > 0.0f) ? 1.0f : -1.0f;

                    if (mPad[i].analog1.y < 127 && mPad[i].analog1.y > 0) {
                        y = (mPad[i].analog1.y - 50) / 77.0f;
                    } else if (mPad[i].analog1.y > -127 && mPad[i].analog1.y < 0) {
                        y = (mPad[i].analog1.y + 50) / 77.0f;
                    }
                }

                static F32 scl_fasterMin = 0.0f;
                static F32 scl_fasterMax = 10.0f;
                static F32 scl_faster = 1.0f;
                static F32 makeFastFaster = 0.1f;

                {
                    S32 i = -1; xTRCPadGetPadPort(i, TRC_PadActive);

                    if ((mPad[i].pressed & k_XPAD_R2) || (listenIfHeld && (mPad[i].on & k_XPAD_R2))) {
                        scl_faster = MIN(scl_faster + makeFastFaster, scl_fasterMax);
                    }
                    else if ((mPad[i].pressed & k_XPAD_L2) || (listenIfHeld && (mPad[i].on & k_XPAD_L2))) {
                        scl_faster = MAX(scl_faster - makeFastFaster, scl_fasterMin);
                    }
                }

                csDebug_Speed = (1.0f - y) * scl_faster;

                xprintf("CSN SPEED : %.2f Magnify: %.2f\n", csDebug_Speed, scl_faster);
            }
        }

        xCutscene_SetSpeed(t->csn, csDebug_Speed);
#endif

        if (t->stop || !xCutscene_Update(t->csn, dt)) {
            if (doCineFX)
                zCineFXCutsceneDone(sc, dt, t);
            doCineFX = FALSE;

            if (xCutscene_Destroy(t->csn)) {
                zCutsceneMgrKillFX(t);

                t->csn = NULL;
                globals.cmgr = NULL;

                globals.screen->set_fov(t->oldfov);
            }
            if (t->pausedMusic) {
                zMusicUnpause();
            }

            for (S32 i = 0; i < CURPLAYERS.size(); i++) {
                zEntEvent(CURPLAYERS[i], eEventControlOn);
                zEntEvent(CURPLAYERS[i], eEventVisible);
            }

            zEntEvent(to, to, eEventDone);

            iCameraSetNearFarClip(0.0f, 0.0f);
        } else {
            S32 i = -1; xTRCPadGetPadPort(i, TRC_PadActive);
#if DEBUG || RELEASE
            if (t->csn->Time > 0.1f && (mPad[i].pressed & (k_XPAD_A | k_XPAD_C))) {
                t->stop = TRUE;
            }

            if (!globals.PlaybackMode) {
                U32 frames = 30.0f * t->csn->Time;
                // BUG: hours are frames / 108000, not 72000
                xprintf(
                    "CSN = %.1f (%02d:%02d:%02d:%02d)\n", 0.5f * VBLANKS_PER_SEC * t->csn->Time, frames / 72000,
                    (frames / 1800) % 60, (frames / 30) % 60, frames % 30);
            }
#endif
        }
    } else {
        iCSLoadStep(t->csn);
        if (t->csn->Ready) {
            zCutsceneMgrPlayStart(t);

            doCineFX = zCineFXCutscenePrep(sc, dt, t);
        }
    }

    check_hide_entities();
}

void zCutsceneMgr_Started()
{
    xSndMgrCutscenePause(xSndCat_ALL, true, true);

    zEntEvent(globals.cmgr, globals.cmgr, eEventPlay);

    for (S32 i = 0; i < CURPLAYERS.size(); i++) {
        zEntEvent(CURPLAYERS[i], eEventControlOff);
    }

    xColor color = { 0 };
    xScrFxFade(&color, &color, 0.0f, 0);
}

static void check_hide_entities()
{
    bool hide = globals.cmgr != NULL;
    if (hide == ents_hidden) return;
    ents_hidden = hide;

    zScene& scene = *globals.sceneCur;
    zEnt** it = (zEnt**)scene.base;
    zEnt** end = it + scene.num_base;
    if (hide) {
        for (; it != end; it++) {
            zEnt* ent = *it;
            if (!(ent->baseFlags & k_XBASE_IS_VISIBLE_IN_CUTSCENES) && (ent->baseFlags & k_XBASE_IS_ENTITY)) {
                ent->flags |= k_XENT_IS_HIDDEN;
                if (ent->visUpdate)
                    ent->visUpdate(ent);
            }
        }
    } else {
        for (; it != end; it++) {
            zEnt* ent = *it;
            if (ent->baseFlags & k_XBASE_IS_ENTITY) {
                ent->flags &= ~k_XENT_IS_HIDDEN;
                if (ent->visUpdate)
                    ent->visUpdate(ent);
            }
        }
    }
}
