#include "xCommon.h"
#include "zMenu.h"

#include "i2dQuadBuffer.h"
#include "iCamera.h"
#include "iDebug.h"
#include "iFile.h"
#include "iPad.h"
#include "iTime.h"
#include "iTRC.h"
#include "screenshot.h"
#include "xAnim.h"
#include "xColor.h"
#include "xDebugTweak.h"
#include "xDraw.h"
#include "xEntMotion.h"
#include "xEvent.h"
#include "xFile.h"
#include "xHud.h"
#include "xOutputMgr.h"
#include "xPad.h"
#include "xRand.h"
#include "xRenderState.h"
#include "xRumbleManager.h"
#include "xScrFx.h"
#include "xSkyDome.h"
#include "xSndMgr.h"
#include "xstransvc.h"
#include "xTRC.h"
#include "xUpdateCull.h"
#include "xutil.h"
#include "zCam.h"
#include "zCommonPlayer.h"
#include "zEnt.h"
#include "zEvent.h"
#include "zFMV.h"
#include "zGame.h"
#include "zGameExtras.h"
#include "zGameState.h"
#include "zGlobals.h"
#include "zMain.h"
#include "zMusic.h"
#include "zPad.h"
#include "zPlayerContainer.h"
#include "zSaveLoad.h"
#include "zScene.h"
#include "zUITextAsset.h"

#include "decomp.h"

#include <rwcore.h>
#include <stdlib.h>
#include <string.h>

#if DEBUG || RELEASE
#define ZMENU_PRINT DBprintf
#else
#define ZMENU_PRINT
#endif

#if DEBUG
#define ATTRACTMODE_WAITTIME 5.0f
#else
#define ATTRACTMODE_WAITTIME 45.0f
#endif

S32 sFirstBoot = TRUE;
static F32 time_elapsed = 0.01f;
static F32 time_last;
static F32 time_current;
static F32 sAttractMode_timer;
static F32 sOneLiner_timer;
static xSndHandle frozone_speaks = XSNDMGR_INVALID_SND_HANDLE;
static S32 card;
static S32 sInMenu;
static F32 ONELINER_WAITTIME = 10.0f;
static F32 holdTmr = 10.0f;
static bool sAllowAttract;
eFMVFile attractMovies[] = {
    eFMVFile_AttractMode1, eFMVFile_AttractMode1, eFMVFile_AttractMode1, eFMVFile_AttractMode1, eFMVFile_AttractMode1
};

static S32 zMenuLoopContinue();
static U32 zMenuUpdateMode();

static void zMenuDecrementIdleTimer()
{
    sAttractMode_timer -= time_elapsed;
    sOneLiner_timer -= time_elapsed;
}

static void zMenuResetIdleTimer()
{
    sAttractMode_timer = ATTRACTMODE_WAITTIME;
    sOneLiner_timer = ONELINER_WAITTIME;
}

S32 zMenuRunning()
{
    return sInMenu;
}

void zMenuInitLoad(U32 theSceneID)
{
    xTRACE_FUNCTION_TIME_L(161, __FILE__);
    sInMenu = TRUE;
    ZMENU_PRINT(DBML_DBG, "zMenuInit: xTimeGet() returns %d.\n", iTimeGet());
    ZMENU_PRINT(DBML_DBG, "zMenuInit: first random number is %d.\n", xrand_RandomInt32());

    zSceneInit(theSceneID, 0);
}

void zMenuInitSetMode(U32)
{
    zCamSceneEnter(*globals.sceneCur);
    zMusicInit();

    if (sFirstBoot) {
        zGameModeSwitch(eGameMode_Intro);
        zGameStateSwitch(eIntroState_Sony);
    } else {
        zGameModeSwitch(eGameMode_Title);
        zGameStateSwitch(eTitleState_Start);
    }
}

void zMenuExit()
{
    xTRACE_FUNCTION_TIME_L(200, __FILE__);

    for (S32 i = 0; i < CURPLAYERS.size(); i++) {
        zEntEvent(CURPLAYERS[i], eEventVisible, 0.0f, 0.0f, 0.0f, 0.0f);
    }

    zMusicKill();
    xSndMgrStopSounds(xSndCat_ALL, false, false);

    zCamSceneExit();

    zSceneExit(0);
    sInMenu = FALSE;
}

void zMenuSetup()
{
    xTRACE_FUNCTION_TIME_L(225, __FILE__);
    S32 i;

    zMenuResetIdleTimer();

    sAllowAttract = false;

    zGameInitPlayer(0);
    zSceneSetup();
    zGameSetupPlayer();

    for (i = 0; i < CURPLAYERS.size(); i++) {
        xAnimPlaySetState(CURPLAYERS[i]->model->Anim->Single,
                          xAnimTableGetState(CURPLAYERS[i]->model->Anim->Table, "Menu01"), 0.0f);
        zEntEvent(CURPLAYERS[i], eEventInvisible, 0.0f, 0.0f, 0.0f, 0.0f);
    }

    xASSERT_L(248, gCurEnv);
    zEnvStartingCamera(gCurEnv);

    xSkyDome_Setup();

    zEntEventAll(NULL, 0, eEventSceneBegin, NULL);

    zEntEventAll(NULL, 0, eEventRoomBegin, NULL);

    if (globals.updateMgr) {
        xUpdateCull_Update(globals.updateMgr, 100);
    }

    for (i = 0; i < CURPLAYERS.size(); i++) {
        zEntEvent(CURPLAYERS[i], eEventControlOff);
        ((zCommonPlayer*)CURPLAYERS[i])->DisableGravity(true);
    }

    if (xSTGetLocalizationEnum() == eRegionKR) {
        zUITextAsset* asset = (zUITextAsset*)xSTFindAsset(xStrHash("UI CREATESAVE TEXT"), NULL);
        if (asset && asset->fontSizeW == 16) {
            asset->fontSizeW = 21;
            asset->fontSizeH = 21;
            asset->fontSpacingX = 21;
            asset->fontSpacingY = 21;
        }
    }
}

U32 zMenuLoop(S32 force_draw_black)
{
    if (IsPS2Demo()) {
        xglobals->PS2demo->inactive_timer = xglobals->PS2demo->inactive_timeout;
        xglobals->PS2demo->gameplay_timer = xglobals->PS2demo->gameplay_timeout;
    }

    xTRACE_FUNCTION_TIME_L(298, __FILE__);

    time_last = (1.0f / OS_TIMER_CLOCK) * iTimeGet() - SECS_PER_VBLANK;

    zGameExtras_NewGameReset();

    xScrFxFade(&g_BLACK, &g_CLEAR, 0.0f, 1);

    S32 ostrich_delay = 10;
    U32 nextSceneID = 0;
    iprintf("========= BEGIN MENU LOOP (zMenuLoop) ==========\n");

    U32 attractsPlayed = 0, FMVreturn;

    do {
        zPad::CheckPadTriggers();

        S32 draw_black = FALSE;
        if (force_draw_black) {
            force_draw_black = FALSE;
            draw_black = TRUE;
        }

        if (zGameModeGet() == eGameMode_Intro) {
            S32 ss = zGameStateGet();
            switch (ss) {
            case eIntroState_Sony:
                draw_black = TRUE;
                zGameStateSwitch(eIntroState_License);
                xScrFxFade(&g_CLEAR, &g_BLACK, 0.0f, 1);
                break;
            case eIntroState_License:
                if (IsPS2Demo()) {
                    draw_black = TRUE;
                    zFMVPlay(zFMVFileGetName(eFMVFile_PixarLOGO), k_XPAD_A | k_XPAD_START, 0.1f, 0, true, false, false);
                    zFMVPlay(zFMVFileGetName(eFMVFile_DisneyLOGO), k_XPAD_A | k_XPAD_START, 0.1f, 0, true, false, false);
                    zFMVPlay(zFMVFileGetName(eFMVFile_THQLOGO), k_XPAD_A | k_XPAD_START, 0.1f, 0, true, false, false);
                    zFMVPlay(zFMVFileGetName(eFMVFile_HeavyIronLOGO), k_XPAD_A | k_XPAD_START, 0.1f, 0, true, false, false);
                    zFMVPlay(zFMVFileGetName(eFMVFile_Title), k_XPAD_A | k_XPAD_START, 0.1f, 0, true, false, false);
                    xglobals->PS2demo->inactive_timer = xglobals->PS2demo->inactive_timeout;
                    xglobals->PS2demo->gameplay_timer = xglobals->PS2demo->gameplay_timeout;
                } else {
                    draw_black = TRUE;
                    zFMVPlay(zFMVFileGetName(eFMVFile_PixarLOGO), k_XPAD_A | k_XPAD_START, 0.0f, 0, true, false, false);
                    zFMVPlay(zFMVFileGetName(eFMVFile_DisneyLOGO), k_XPAD_A | k_XPAD_START, 0.0f, 0, true, false, false);
                    if (xSTGetLocalizationEnum() == eRegionJP)
                        zFMVPlay(zFMVFileGetName(eFMVFile_D3), k_XPAD_A | k_XPAD_START, 0.0f, 0, true, false, false);
                    zFMVPlay(zFMVFileGetName(eFMVFile_THQLOGO), k_XPAD_A | k_XPAD_START, 0.0f, 0, true, false, false);
                    zFMVPlay(zFMVFileGetName(eFMVFile_HeavyIronLOGO), k_XPAD_A | k_XPAD_START, 0.0f, 0, true, false, false);
                    zFMVPlay(zFMVFileGetName(eFMVFile_Title), k_XPAD_A | k_XPAD_START, 0.0f, 0, true, false, false);
                }
                holdTmr = 10.0f;
                zGameModeSwitch(eGameMode_Title);
                zGameStateSwitch(eTitleState_Attract);
                xScrFxFade(&g_BLACK, &g_CLEAR, 0.1f, 1);
                break;
            }
        }

#if DEBUG || RELEASE
        gStats = gPendingStats;
        memset(&gPendingStats, 0, sizeof(gPendingStats));
#endif

        time_current = (1.0f / OS_TIMER_CLOCK) * iTimeGet();
        time_elapsed = time_current - time_last;

        if (time_elapsed < 0.0f) {
            time_elapsed = SECS_PER_VBLANK;
            DBprintf(DBML_DBG, "zGameLoop: WAY jacked up time_elapsed! (%f)\n", time_elapsed);
        }
        else if (time_elapsed > 0.1f) {
            DBprintf(DBML_DBG, "zGameLoop: jacked up time_elapsed (%f) ... DMA? IRQ?\n", time_elapsed);
        }

        if (zGameModeGet() == eGameMode_Title) {
            zMenuDecrementIdleTimer();
            if (sAllowAttract && !globals.noMovies && sAttractMode_timer < 0.0f) {
                xSndMgrStop(frozone_speaks);
                zGameStateSwitch(eTitleState_Attract);
                zMenuResetIdleTimer();
            }

            if (sOneLiner_timer < 0.0f) {
                frozone_speaks = xSndMgrPlay(xSndMgrGetSoundGroup("FROZONE_START_MENU_IDLE_GRP"), 0, NULL, NULL, NULL,
                                             NULL, NULL);
                sOneLiner_timer = ONELINER_WAITTIME;
                ONELINER_WAITTIME = xrand_RandomFloatRange(ATTRACTMODE_WAITTIME * 0.5f, ATTRACTMODE_WAITTIME - 12.0f);
                ONELINER_WAITTIME = CLAMP(ONELINER_WAITTIME, 10.0f, ATTRACTMODE_WAITTIME);
            }

            if (zGameStateGet() == eTitleState_Attract && !globals.firstStartPressed) {
                if (sFirstBoot) {
                    zMenuFirstBootSet(FALSE);
                } else {
                    const char* fname = zFMVFileGetName(attractMovies[attractsPlayed]);
                    FMVreturn = zMenuFMVPlay(fname, k_XPAD_ANY, 0.1f, 0, true, globals.firstStartPressed, true);
                    attractsPlayed++;
                }

                if (attractsPlayed >= ARRAY_LENGTH(attractMovies)) {
                    attractsPlayed = 0;
                    zGameStateSwitch(eTitleState_Start);
                } else {
                    zGameStateSwitch(eTitleState_Start);
                }

                sAttractMode_timer = ATTRACTMODE_WAITTIME;
            } else {
                zMusicUpdate(time_elapsed);
                for (U32 i = 0; i < 4; i++) {
                }
            }

            S32 startidx = 0;
            while (xTRCPadFindFirst(startidx, TRC_PadActive)) {
                S32 port = xTRCPadGetPadPort(startidx);
                if (mPad[port].pressed) {
                    zMenuResetIdleTimer();
                    break;
                }
                startidx++;
            }
        }

        time_last = time_current;

#if DEBUG || RELEASE
        gPendingStats.cpu = iTimeGet();
#endif
        xPadUpdateAllPads(time_elapsed);
        xTRCUpdate(0);

#if DEBUG || RELEASE
        if (xDebugModeGet() == 2)
            xDebugTweakUpdate(time_elapsed);
#endif
        xDrawBegin();

        S32 isPaused = zGameIsPaused();
        zSceneUpdate(time_elapsed);

        xSndMgrUpdate(0.0f);
        for (U32 i = 0; i < 4; i++) {
            for (S32 i = 0; i < k_XPAD_MAX; i++) {
                if (xTRCPadIsPort(i, TRC_PadActive))
                    xRumble::Manager::Get().Update(&mPad[i], CURPLAYERS[0]->frame->mat.pos, time_elapsed, false);
            }
        }

        iTRC_CHECK_L(581);

        if (!isPaused) {
            zCamUpdate(time_elapsed);
        }

        zCamPrepareRender();
        zCamBeginRender();

        zSceneRender();

        xDebugUpdate();

#if DEBUG || RELEASE
        if (xDebugModeGet() == 2) {
            xDebugTweakRender();
        }
#endif

        if (draw_black) {
            xRenderStateBlendAndZModesSet(rwBLENDZERO, rwBLENDZERO, FALSE, FALSE);
            xScrFxDrawScreenSizeRectangle();
        }

#if DEBUG || RELEASE
        gPendingStats.cpu = iTimeGet() - gPendingStats.cpu;
#endif
        xDrawEnd();

        if (IsPS2Demo() && xglobals->PS2demo->quit) {
            zMusicKill();
            xSndMgrStopSounds(xSndCat_ALL, false, false);
            xSndMgrUpdate(0.0f);
            for (S32 j = 0; j < k_XPAD_MAX; j++) {
                if (xTRCPadIsPort(j, TRC_PadActive))
                    iPadStopRumble(&mPad[j]);
            }
        }

        zCamEndRender();

#if DEBUG || RELEASE
        void* disp, *copy;
        RwGameCubeGetXFBs(&disp, &copy);
        SCREENSHOTService(disp, malloc, free);

        if (gScreenDump == exSD_NATIVE) {
            iDebugScreenDump(globals.screen->icam);
        }
#endif

        iCameraShowRaster(globals.screen->icam);

        nextSceneID = zMenuUpdateMode();

        if (globals.sceneCur->pendingPortal) {
            if (gGameMode != eGameMode_Game)
                zGameModeSwitch(eGameMode_Game);
            zGameStateSwitch(eGameState_FirstTime);
            nextSceneID = globals.sceneCur->pendingPortal->passet->sceneID;
        }

        gFrameCount++;

        if (ostrich_delay > 0)
            ostrich_delay--;
        else
            zGameSetOstrich(eGameOstrich_InScene);

        iFileAsyncService();
    } while (zMenuLoopContinue());

    zGameExtras_NewGameReset();

    xASSERT_L(702, nextSceneID);
    if (nextSceneID == IDTAG('U','T','0','1')) {
        F32 fmvTime = 0.0f;
        if (IsPS2Demo()) {
            fmvTime = 0.1f;
        }

        U32 retval = zFMVPlay(zFMVFileGetName(eFMVFile_IntroText), k_XPAD_A | k_XPAD_START, fmvTime, 0, true, false, false);
        if (!retval) {
            zFMVPlay(zFMVFileGetName(eFMVFile_Intro), k_XPAD_A | k_XPAD_START, fmvTime, 0, true, false, false);
        }
    }

    iprintf("========= END MENU LOOP (zMenuLoop) ==========\n");

    return nextSceneID;
}

static S32 zMenuLoopContinue()
{
    if (IsPS2Demo() && xglobals->PS2demo->quit)
        return FALSE;
    return gGameMode != eGameMode_Game;
}

static U32 zMenuUpdateMode()
{
    U32 retVal = 0;

    if (gGameMode == eGameMode_Load) {
        F32 elapsed1 = iTimeGet() - time_last;
        sTimeLast = iTimeGet();

        if (gGameMode == eGameMode_Load) {
            retVal = zSaveLoad_LoadLoop();
            if (retVal == IDTAG('0','0','0','0')) {
                retVal = 0;
            }
            else if (retVal == SCENE_ID_MNU_START) {
                retVal = IDTAG(
                    globals.sceneStart[0], globals.sceneStart[1], globals.sceneStart[2], globals.sceneStart[3]);
            }
        }

        time_last = elapsed1 + iTimeGet();
    }
    else if (gGameMode == eGameMode_Save) {
        sTimeLast = iTimeGet();
        retVal = zSaveLoad_SaveLoop();
        if (retVal) {
            globals.autoSaveFeature = true;
            retVal = IDTAG(
                globals.sceneStart[0], globals.sceneStart[1], globals.sceneStart[2], globals.sceneStart[3]);
        }
    } else {
        retVal = IDTAG(globals.sceneStart[0], globals.sceneStart[1], globals.sceneStart[2], globals.sceneStart[3]);
    }

    return retVal;
}

#if DEBUG
DECOMP_FORCEACTIVE("%s(%d) : (ldinst) in '%s'\n", "%s(%d) : (rc) in '%s'\n", "*always*")
#elif RELEASE
DECOMP_FORCEACTIVE("*always*")
#endif

U32 zMenuGetBadCard()
{
    return card + 1;
}

U32 zMenuFMVPlay(const char* filename, U32 buttons, F32 time, U32 uSubtitlesAID, bool skippable,
                 bool lockController, bool displayDemoBlink)
{
    if (!filename) {
        return 1;
    }

    U32 rval = zFMVPlay(filename, buttons, time, uSubtitlesAID, skippable, lockController, displayDemoBlink);
    if (rval == 1) {
        iprintf("ERROR: zFMVPlay error playing %s\n", filename);
    }

    time_last = iTimeGet();
    time_current = time_last;
    sAttractMode_timer = ATTRACTMODE_WAITTIME;

    return rval;
}

S32 zMenuIsFirstBoot()
{
    return sFirstBoot;
}

void zMenuFirstBootSet(S32 val)
{
    sFirstBoot = val;
}

void zMenuPause(bool bPause)
{
    if (!bPause) {
        time_last = (1.0f / OS_TIMER_CLOCK) * iTimeGet() - SECS_PER_VBLANK;
        sTimeLast = iTimeGet();
    }
}

void zMenuAllowAtract(bool allowAttract)
{
    sAllowAttract = allowAttract;
}
