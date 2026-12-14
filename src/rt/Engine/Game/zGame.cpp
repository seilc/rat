#include "xCommon.h"
#include "zGame.h"

#include "i2dQuadBuffer.h"
#include "iAsync.h"
#include "iCamera.h"
#include "iDebug.h"
#include "iEnv.h"
#include "iFile.h"
#include "iMemMgr.h"
#include "iPad.h"
#include "iTime.h"
#include "iTRC.h"
#include "screenshot.h"
#include "xCM.h"
#include "xColor.h"
#include "xCutsceneMgr.h"
#include "xDebugGraph.h"
#include "xDebugLink.h"
#include "xDebugTweak.h"
#include "xDraw.h"
#include "xEntMotion.h"
#include "xFont.h"
#include "xHud.h"
#include "xMarkerAsset.h"
#include "xModel.h"
#include "xModelBlur.h"
#include "xNavigationMeshAsset.h"
#include "xOutputMgr.h"
#include "xPad.h"
#include "xRand.h"
#include "xParticleBatch.h"
#include "xPlaybackStruct.h"
#include "xRenderState.h"
#include "xRumbleManager.h"
#include "xScreenWarp.h"
#include "xScrFx.h"
#include "xSkyDome.h"
#include "xSndMgr.h"
#include "xstransvc.h"
#include "xString.h"
#include "xTextAsset.h"
#include "xTextureManager.h"
#include "xTRC.h"
#include "xUpdateCull.h"
#include "xutil.h"
#include "zAsync.h"
#include "zCam.h"
#include "zCamPreset.h"
#include "zCombatSystem.h"
#include "zConfiguration.h"
#include "zCutsceneMgr.h"
#include "zEnt.h"
#include "zEnv.h"
#include "zEvent.h"
#include "zExplosion.h"
#include "zFire.h"
#include "zFMV.h"
#include "zFX.h"
#include "zGameExtras.h"
#include "zGameState.h"
#include "zGlobals.h"
#include "zGrass.h"
#include "zHashes.h"
#include "zHud.h"
#include "zJSPExtraData.h"
#include "zLoadingScreen.h"
#include "zLOD.h"
#include "zMain.h"
#include "zMenu.h"
#include "zMusic.h"
#include "zNPCCommon.h"
#include "zNPCDodgeList.h"
#include "zOtherAsset.h"
#include "zPad.h"
#include "zParticleGenerator.h"
#include "zPlayer.h"
#include "zPlayerBase.h"
#include "zPlayerContainer.h"
#include "zPlayerLocationPlatform.h"
#include "zPortal.h"
#include "zRenderState.h"
#include "zReticle.h"
#include "zSaveLoad.h"
#include "zScript.h"
#include "zScene.h"
#include "zThrowableSystem.h"
#include "zUI.h"
#include "zUICustomJoinScreenManager.h"
#include "zUICustomLevelManager.h"
#include "zUICustomMissionCompleteManager.h"
#include "zUICustomWireframe.h"
#include "zUIIncredibles.h"
#include "zUIMgr.h"
#include "zVolume.h"

#include "decomp.h"

#include <rwcore.h>
#include <stdio.h>
#include <string.h>

U32 gzAsyncRenderDisable;
static U32 sPlayerMarkerStartID;
static F32 sGameOverTimer;
F32 sTimeElapsed;
F32 gRealTimeElapsed;
S64 sTimeLast;
S64 sTimeCurrent;
U32 gLevelChanged;
bool gExitAfterPause;
#if DEBUG || RELEASE
static S32 sPlaybackForceDump;
#endif
static S32 g_hiphopReloadHIP;
static S32 g_hiphopForcePortal;
static S32 g_hiphopResetOnly;
static xTWEAKABLE bool g_renderPreEffects = true;
U32 gzAsyncSceneID;
#if DEBUG
static S32 g_inited;
#endif
U32 gSoak;
F32 s_dbloop_elapsec;
static U32 s_dbloop_elaptick;
static F32 s_dbloop_fps;
static F32 s_curFPSCounterTime;
static F32 s_curFPSFrames;
static F32 s_curFPS;
static char switchSceneDest[4];
static bool switchScene;

#if DEBUG || RELEASE
static void* ssMalloc(size_t size)
{
    return RwMallocL(size, rwMEMHINTDUR_NADURATION, 272);
}

static void ssFree(void* block)
{
    RwFree(block);
}

static void zGame_Loop_DBLogMsg()
{
    DBprintf(DBML_DISP, "Elapsed: %d Ticks %8.6f Sec [%6.2f fps]\n", s_dbloop_elaptick, s_dbloop_elapsec, s_dbloop_fps);
}

static void zGame_Loop_DBLogInit()
{
    static S32 init = FALSE;
    if (init) return;
    xDebugModeAdd("DM_MAINLOOP_TIMING", zGame_Loop_DBLogMsg);
    init = TRUE;
}
#endif

char** soaklevels;
static F32 SOAK_DELAY = 2.0f;
static F32 SOAK_DELAYRAND = 4.0f;
static F32 soaktime = 4.0f;
S32 enableMenuMasher;
S32 enableAudioAnnihilator;
S32 enableSuperSoaker;
static S32 superSoak_simulatePlayerAction = TRUE;
static U32 superSoakExtraPadOnInput;
static U32 superSoakExtraPadPressInput;
static PadAnalog savedAnalog1;
static PadAnalog savedAnalog2;
xPortalAsset dummyPortalAsset;
zPortal dummyPortal;
static U32 loadMeter;
#if DEBUG || RELEASE
static S32 sForceUpdateRate;
#endif

enum en_SOAK_DIR
{
    SOAK_FOR,
    SOAK_BACK,
    SOAK_RAND,
    SOAK_NOMORE,
    SOAK_FORCE = FORCEENUMSIZEINT
};

enum
{
    kAssetTypePlayer = 'PLYR'
};

static void zGameInit_Guts(U32 theSceneID);
#if DEBUG
static void zGame_DM_reloadCB();
#endif
static void zGameSndInitListener();
static void MoveThePlayerAround();
static void zGameResetPlayerToSceneStart();
static S32 zGameLoopContinue();
static void zGameUpdateMode();
static void SpamTheFaceButtons();
static void DoTheMenuMasher();
static void DoTheAudioAnnihilator(F32 dt);
static void zGameSndListenerUpdate(F32 dt);

static U32 PickNextSoak()
{
    static S32 soakidx = 0;
    static S32 soakcnt = 0;
    static en_SOAK_DIR soakdir = SOAK_FOR;
    static S32 justwrap = 0;
    U32 nextsoak = 0;
    const char* name = NULL;
    const char* spiral = "RANDOM";

    if (soakcnt <= 0) {
        while (soaklevels[soakcnt])
            soakcnt++;
    }
    if (soakcnt == 0) {
        return nextsoak;
    }

    switch (soakdir) {
    case SOAK_FOR:
        spiral = "FORWARD";
        soakidx++;
        if (soakidx >= soakcnt) {
            if (justwrap) soakidx = 0;
            else {
                soakidx = soakcnt - 2;
                soakdir = SOAK_BACK;
                spiral = "BACKWARD";
            }
        }
        name = soaklevels[soakidx];
        break;
    case SOAK_BACK:
        spiral = "BACKWARD";
        soakidx--;
        if (soakidx < 0) {
            if (justwrap) soakidx = soakcnt - 1;
            else {
                soakidx = 0;
                soakdir = SOAK_RAND;
                spiral = "RANDOM";
            }
        }
        name = soaklevels[soakidx];
        break;
    case SOAK_RAND:
    default:
        spiral = "RANDOM";
        U32 tag = globals.sceneCur ? globals.sceneCur->sceneID : 0;
        S32 num_search = 0;
        while (tag == globals.sceneCur->sceneID && num_search < soakcnt) {
            num_search++;
            name = xUtil_select(soaklevels, soakcnt, NULL);
            tag = IDTAG(name[0], name[1], name[2], name[3]);
        }
        break;
    }

    xASSERT_L(438, name&&name[0]);

    char useme[5] = "";
    if (useme[0]) name = useme;

    nextsoak = IDTAG(name[0], name[1], name[2], name[3]);

    static U32 sumtotal = 0;
    sumtotal++;
    iprintf("SOAKTEST: Portal -> Next scene: %s  Total switches: %d (%s)\n", name, sumtotal,
            spiral);
    printf("SOAKTEST: Portal -> Next scene: %s  Total switches: %d (%s)\n", name, sumtotal, spiral);

    return nextsoak;
}

static void* asyncLoadSubthread(void*)
{
    zGameInit_Guts(gzAsyncSceneID);
    iAsyncTerminate();
    return NULL;
}

static void zGameInit_Guts(U32 theSceneID)
{
    xRumble::Manager::Get().Reset();

    xCameraFXKill();

    if (g_hiphopReloadHIP)
        zSceneInit(theSceneID, 1);
    else
        zSceneInit(theSceneID, 0);

    g_hiphopReloadHIP = FALSE;
    g_hiphopForcePortal = FALSE;
    zCamSceneEnter(*globals.sceneCur);

    zMusicInit();

    zNPC::init_system();

    zGameInitPlayer(theSceneID);
    zCamReset();

    for (S32 i = 0; i < CURPLAYERS.size(); i++) {
        CURPLAYERS[i]->SceneEnter(globals.sceneCur);
    }
}

void zGameInit(U32 theSceneID)
{
    xTRACE_FUNCTION_TIME_L(526, __FILE__);

    for (S32 i = 0; i < CURPLAYERS.size(); i++) {
        if (CURPLAYERS[i])
            CURPLAYERS[i]->ResetStats();
    }

#if DEBUG
    if (!g_inited) {
        xDebugModeAdd("DM_HIPHOP_RELOAD", zGame_DM_reloadCB);
        g_inited = TRUE;
    }
#endif

#if DEBUG || RELEASE
    zGame_Loop_DBLogInit();
#endif

    globals.LoadingScene = true;
    if (globals.asyncLoadingScreen) {
        gzAsyncSceneID = theSceneID;
        loadSceneID = theSceneID;
        zLoadingScreen screen;
        globals.InitializingLoadingScreen = true;
        zAsync::Init(&screen);
        zAsync::Allocate();
        globals.InitializingLoadingScreen = false;
        iAsyncStart(zAsync::RenderThread);
        asyncLoadSubthread(NULL);
        zAsync::Free();
    } else {
        zGameInit_Guts(theSceneID);
    }
    globals.LoadingScene = false;
}

void zGameExit()
{
    xTRACE_FUNCTION_TIME_L(612, __FILE__);

    zGameExtras_SceneExit();

    xRumble::Manager::Get().Reset();
    zHud::hud_system::instance().destroy();
    zMusicKill();
    xSndMgrStopSounds(xSndCat_ALL, false);
    xSndMgrUpdate(0.0f);

    zCamSceneExit();

    if (g_hiphopReloadHIP)
        zSceneExit(1);
    else
        zSceneExit(0);
}

namespace
{
void on_change(const tweak_info& info); // UNUSED
} // namespace

// GUESSED NAMES
#define FORCE_UPDATE_COUNT 13
#define FPS_MONITOR_COUNT 6

S32 sFrameRateMonitorDesiredFPS;

void zGameSetup()
{
#if DEBUG || RELEASE
    static const char* FORCE_UPDATE_LABELS[FORCE_UPDATE_COUNT] = { "Off", "4Hz", "8Hz", "10Hz", "12Hz", "15Hz", "20Hz", "25Hz", "30Hz", "50Hz", "60Hz", "120Hz", "240Hz" }; static S32 FORCE_UPDATE_VALUES[FORCE_UPDATE_COUNT] = { 0, 4, 8, 10, 12, 15, 20, 25, 30, 50, 60, 120, 240 };
    static const char* FPS_MONITOR_LABELS[FPS_MONITOR_COUNT] = { "Off", "20 FPS", "25 FPS", "30 FPS", "50 FPS", "60 FPS" }; static S32 FPS_MONITOR_VALUES[FPS_MONITOR_COUNT] = { 0, 20, 25, 30, 50, 60 };
#endif
    xTRACE_FUNCTION_TIME_L(671, __FILE__);

    globals.beforeFirstFrame = true;

    zSceneSetup();

    zJSPExtraData::ShowAllAssociatedGroups(false);

    RpWorld* world = globals.sceneCur->env->geom->world;
    xModel_SceneEnter(world);
    zFX_SceneEnter(world);

    xASSERT_L(687, gCurEnv);
    zEnvStartingCamera(gCurEnv);

    xScrFxReset();

    zSceneLoad(globals.sceneCur);

#if DEBUG || RELEASE
    if (globals.PlaybackMode || xglobals->dumpCutscene) {
        globals.minVSyncCnt = 2;
        sForceUpdateRate = VBLANKS_PER_SEC * 0.5f + 0.49f;
    } else {
        xTWEAK("Debugging Options|Min VSync Count", &globals.minVSyncCnt, 0, 60, NULL, NULL, 0);

        xTWEAK_SELECT("Debugging Options|Force Update Time", &sForceUpdateRate, FORCE_UPDATE_LABELS,
                      FORCE_UPDATE_VALUES, FORCE_UPDATE_COUNT, NULL, NULL, 0);
    }
    xTWEAK_BOOL("Debugging Options|Performance|Render Pre Effects", &g_renderPreEffects, NULL, NULL, 0);

    xTWEAK("Debugging Options|Enable Audio Masher", &enableAudioAnnihilator, 0, 1, NULL, NULL, 0);

    xTWEAK_SELECT("Debugging Options|Frame Rate Monitor Desired FPS", &sFrameRateMonitorDesiredFPS,
                  FPS_MONITOR_LABELS, FPS_MONITOR_VALUES, FPS_MONITOR_COUNT, NULL, NULL, 0);
#endif

    if (globals.ForceCutscene > 0) {
        S32 csncount = xSTAssetCountByType('CSNM');
        if (globals.ForceCutscene <= csncount) {
            for (S32 cnum = 0; cnum < csncount; cnum++) {
                if (cnum == globals.ForceCutscene - 1) {
                    zEntEvent(
                        zSceneFindObject(((xCutsceneMgrAsset*)xSTFindAssetByType('CSNM', cnum, NULL))->id), eEventPreload);
                } else {
                    zEntEvent(
                        zSceneFindObject(((xCutsceneMgrAsset*)xSTFindAssetByType('CSNM', cnum, NULL))->id), eEventDisable);
                }
            }
        } else {
            globals.ForceCutscene = 0;
        }
    }
    else if (globals.ForceCutscene == -1) {
        globals.ForceCutscene = 1;
    }

    xSkyDome_Setup();

    zGameSetupPlayer();

    zSceneStoreCheckPoint(0);

    zGameSndInitListener();

    xSndMgrUpdatePreScene();

    zEntEventAll(NULL, 0, eEventSceneBegin);

    zEntEventAll(NULL, 0, eEventRoomBegin);

    zEntEventAll(NULL, 0, eEventSceneEnter);

    if (gLevelChanged) {
        zEntEventAll(NULL, 0, eEventLevelBegin);
    }

    if (globals.updateMgr) {
        xUpdateCull_Update(globals.updateMgr);
    }

    zLOD_Update(100);

    zGameExtras_SceneInit();

    zGameSetupPlayer();

    zCamSceneSetup();

    zSceneStoreCheckPoint(0);

    zCamPreset::apply_on_scene_prepare();

    globals.beforeFirstFrame = false;
}

void zGamePreRender()
{
    if (!g_renderPreEffects || !globals.sceneCur->enableDrawing)
        return;

    zGrass::pre_render();
    zExplosion::pre_render();
    zFire::pre_render();
    zParticlePreRender();
    xParticleBatchPreRender();
    xScreenWarp::pre_render();
}

static S64 t0, t1, w0, w1, gloop_time, gwait_time;
static S32 gloop_ct;
static F32 gloop_time_secs, gwait_time_secs, gloop_net_time_secs;
U32 gLastProfileDump;
void zGameLoop()
{
    xTRACE_FUNCTION_TIME_L(893, __FILE__);

    S32 ostrich_delay = 10;

    xASSERT_L(897, zGameModeGet() == eGameMode_Game);
    zGameStateSwitch(eGameState_Play);

    if (globals.cmgr) {
        zCutsceneMgrFinishLoad(globals.cmgr);
    } else {
        zHud::hud_system::instance().show();
    }

#if DEBUG || RELEASE
    xDebugTextureReport();
#endif

    sTimeLast = iTimeGet() - (U64)(OS_TIMER_CLOCK / VBLANKS_PER_SEC);

    iprintf("========= BEGIN GAME LOOP (zGameLoop) ==========\n");

    xModelPoolStressTestEnable(eModelPoolStressor_MainLoop);
    gSceneFrameCount = 0;
    globals.fmvJustFinished = false;

    do {
        zPad::CheckPadTriggers();

        OSCheckActiveThreads();

        switchScene = false;

#if DEBUG || RELEASE
        gStats = gPendingStats;
        memset(&gPendingStats, 0, sizeof(xStats));
#endif

        sTimeCurrent = iTimeGet();
        sTimeElapsed = iTimeDiffSec(sTimeLast, sTimeCurrent);

        if (gWasDiskError) {
            sTimeElapsed = 1.0f / 30.0f;
            gWasDiskError = FALSE;
        }

        static xTWEAKABLE F32 gc_max_dt = 1.0f / 6.0f;
        if (sTimeElapsed > gc_max_dt) {
            sTimeElapsed = gc_max_dt;
        }

        gRealTimeElapsed = sTimeElapsed;

#if DEBUG || RELEASE
        static xSndHandle hSound = XSNDMGR_INVALID_SND_HANDLE;
        if (sFrameRateMonitorDesiredFPS) {
            static xSndGroupHandle hSndGroup = xSndMgrGetSoundGroup("FPS_MONITOR");

            if (gRealTimeElapsed > 1.0f / (sFrameRateMonitorDesiredFPS - 0.001f)) {
                if (hSound == XSNDMGR_INVALID_SND_HANDLE || !xSndMgrIsPlaying(hSound)) {
                    hSound = xSndMgrPlay(hSndGroup, 0, NULL);
                }
            }
            else if (hSound != XSNDMGR_INVALID_SND_HANDLE && xSndMgrIsPlaying(hSound)) {
                xSndMgrStop(hSound);
                hSound = XSNDMGR_INVALID_SND_HANDLE;
            }
        }
        else if (hSound != XSNDMGR_INVALID_SND_HANDLE && xSndMgrIsPlaying(hSound)) {
            xSndMgrStop(hSound);
            hSound = XSNDMGR_INVALID_SND_HANDLE;
        }
#endif

        sTimeElapsed = CLAMP(sTimeElapsed, EPSILON, 0.1f);

        if (globals.fmvJustFinished) {
            globals.fmvJustFinished = false;
            sTimeElapsed = 1.0f / 60.0f;
        }

#if DEBUG || RELEASE
        if (sForceUpdateRate) {
            sTimeElapsed = 1.0f / sForceUpdateRate;
        }
        else if (globals.minVSyncCnt <= 2) {
            if (sTimeElapsed <= 0.0f) {
                sTimeElapsed = SECS_PER_VBLANK;
            }
            else if (sTimeElapsed > 0.1f) {
                sTimeElapsed = 0.1f;
            }
        }
#endif

        if (!globals.cmgr || !globals.cmgr->csn->Ready) {
            if (globals.timeMultiplier < globals.timeMultiplierTarget) {
                globals.timeMultiplier += 0.5f * sTimeElapsed;
                if (globals.timeMultiplier > globals.timeMultiplierTarget)
                    globals.timeMultiplier = globals.timeMultiplierTarget;
            }
            else if (globals.timeMultiplier > globals.timeMultiplierTarget) {
                globals.timeMultiplier -= 0.5f * sTimeElapsed;
                if (globals.timeMultiplier < globals.timeMultiplierTarget)
                    globals.timeMultiplier = globals.timeMultiplierTarget;
            }

            sTimeElapsed *= globals.timeMultiplier;
        }

        s_dbloop_elaptick = t1 - t0;
        s_dbloop_elapsec = gRealTimeElapsed;
        s_dbloop_fps = gRealTimeElapsed != 0.0f ? 1.0f / gRealTimeElapsed : 0.0f;

        s_curFPSCounterTime += gRealTimeElapsed;
        s_curFPSFrames += 1.0f;
        if (s_curFPSCounterTime > 0.5f) {
            if (s_curFPSFrames == 0.0f) {
                s_curFPS = 0.0f;
            } else {
                s_curFPS = s_curFPSFrames / s_curFPSCounterTime;
            }
            s_curFPSCounterTime = 0.0f;
            s_curFPSFrames = 0.0f;
        }

#if DEBUG || RELEASE
        S64 diff = (U64)(OS_TIMER_CLOCK / VBLANKS_PER_SEC) - gStats.cpu;
        if (!globals.PlaybackMode && xDebugModeGet() == 11) {
            F32 ratio = 100.0f * (diff / (OS_TIMER_CLOCK / VBLANKS_PER_SEC));
            DECOMP_FORCEVREGS(ratio);
            DBprintf(DBML_DISP, "CPUMax %d Used %d free %d PctFree %.2f\n", (U64)(OS_TIMER_CLOCK / VBLANKS_PER_SEC), gStats.cpu, diff, ratio);
        }
        else if (!globals.PlaybackMode) {
            xDebugGraphAdd("Frame Rate", s_dbloop_fps - 30.0f);
            xDebugGraphSetScale("Frame Rate", 30.0f);
            xDebugGraphAdd("Raw Surplus", diff / (OS_TIMER_CLOCK / VBLANKS_PER_SEC));
            xDebugGraphSetScale("Raw Surplus", 1.0f);

            if (!xDebugIDontWantYourXprintsOnMyScreen()) {
                DBprintf(DBML_DISP, " \n");
                DBprintf(DBML_DISP, "FPS=%2.2f  RS: %6d  MEM: UNAVAIL\n", s_dbloop_fps, (S32)diff);

                if (globals.enableRealTimeUpdate) {
                    DBprintf(DBML_DISP, "Devkit: %s Connected: %s\n", globals.debugLink->GetDevkitName(),
                             globals.debugLink->GetConnectedComputerName());
                }
            }
        }
#endif

        if (globals.slowdown && !zGameIsPaused()) {
            sTimeElapsed /= 1 << globals.slowdown;
        }
#if DEBUG || RELEASE
        if (globals.ForceCutscene && !globals.cmgr) {
            S16 csncount = xSTAssetCountByType('CSNM');
            S32 i = -1; xTRCPadGetPadPort(i, TRC_PadActive);
            if (mPad[i].pressed & k_XPAD_LEFT) {
                globals.ForceCutscene--;
                if (globals.ForceCutscene <= 0)
                    globals.ForceCutscene = csncount;
            }

            if (mPad[i].pressed & k_XPAD_RIGHT) {
                globals.ForceCutscene++;
                if (globals.ForceCutscene > csncount)
                    globals.ForceCutscene = 1;
            }

            if (globals.ForceCutscene > csncount)
                globals.ForceCutscene = csncount;

            xprintf("UP play cinema = %d\n", globals.ForceCutscene);
            if ((mPad[i].pressed & k_XPAD_UP) && globals.ForceCutscene) {
                for (S32 cnum = 0; cnum < csncount; cnum++) {
                    if (cnum == globals.ForceCutscene - 1) {
                        zEntEvent(
                            zSceneFindObject(((xCutsceneMgrAsset*)xSTFindAssetByType('CSNM', cnum, NULL))->id), eEventEnable);
                        zEntEvent(
                            zSceneFindObject(((xCutsceneMgrAsset*)xSTFindAssetByType('CSNM', cnum, NULL))->id), eEventPreload);
                    } else {
                        zEntEvent(
                            zSceneFindObject(((xCutsceneMgrAsset*)xSTFindAssetByType('CSNM', cnum, NULL))->id), eEventDisable);
                    }
                }
            }
        }
#endif

        sTimeLast = sTimeCurrent;

        t0 = t1;
        t1 = iTimeGet();

        gloop_time += t1 - t0;
        gloop_ct++;
        gloop_time_secs = iTimeDiffSec(gloop_time) / gloop_ct;
        gloop_net_time_secs = iTimeDiffSec(gloop_time - gwait_time) / gloop_ct;

#if DEBUG || RELEASE
        S64 cpustat_sum = iTimeGet();
#endif
        xPadUpdateAllPads(sTimeElapsed);
        xTRCUpdate(0);

        if (gSoak && (enableMenuMasher || enableSuperSoaker)) {
            static bool initSavedInput = true;
            if (initSavedInput) {
                savedAnalog1.x = 0;
                savedAnalog1.y = 0;
                savedAnalog2.x = 0;
                savedAnalog2.y = 0;
                initSavedInput = false;
            }

            S32 startidx = 0;
            while (xTRCPadFindFirst(startidx, TRC_PadActive)) {
                S32 port = xTRCPadGetPadPort(startidx);
                xASSERT_L(1364, port != -1);
                mPad[port].on |= superSoakExtraPadOnInput;
                mPad[port].pressed |= superSoakExtraPadPressInput;
                mPad[port].analog1 = savedAnalog1;
                mPad[port].analog2 = savedAnalog2;

                startidx++;
            }
        }

        if (globals.settings.AttractModeDuringGameplay && !IsPS2Demo()) {
            static F32 sAttractMode_timer = globals.settings.AttractModeDuringGameplay;

            if (!globals.cmgr && !zUIMgrGetScreenLetterBox())
                sAttractMode_timer -= sTimeElapsed;

            for (S32 i = 0; i < 4; i++) {
                bool padActive = xTRCPadIsPort(i, TRC_PadActive);
                bool anyMotion = (mPad[i].on || mPad[i].analog1.x || mPad[i].analog1.y || mPad[i].analog2.x || mPad[i].analog2.y) ? true : false;
                if (padActive && anyMotion)
                    sAttractMode_timer = globals.settings.AttractModeDuringGameplay;
            }

            if (sAttractMode_timer < 0.0f) {
                for (S32 i = 0; i < 4; i++) {
                    if (xTRCPadIsPort(i, TRC_PadActive)) {
                        xTRCPadSetStatePadPort(i, TRC_PadInserted);
                    }

                    if (xTRCPadIsPort(i, TRC_PadMissing)) {
                        xTRCPadSetStatePadPort(i, TRC_Unknown);
                        xTRCPadSetPadStatePort(i, TRC_PadStateUnknown);
                    }

                    if (xTRCPadGetPadStatePort(i) == TRC_PadStateMissingDuringGameplay) {
                        if (xTRCPadIsPort(i, TRC_PadInserted)) {
                            xTRCPadSetPadStatePort(i, TRC_PadStatePresent);
                        } else {
                            xASSERT_L(1451, 0);
                        }
                    }
                }
                xTRCReset();

                globals.firstStartPressed = false;
                globals.sceneCur->pendingPortal = NULL;
                zUIIncrediblesSetPauseType(PAUSE_NORMAL);
                zGameStateSwitchEvent(eEventDispatcher_SetGameState_Exit);
                xTextureManager::Get().FreeMemory();
                sAttractMode_timer = globals.settings.AttractModeDuringGameplay;
                zUIIncrediblesResetGame();
                zUIIncrediblesSetSceneCurrent(1);
            }
        }

        if (IsPS2Demo()) {
            bool initBailTimer = false;
            for (S32 i = 0; i < 4; i++) {
                if (xTRCPadIsPort(i, TRC_PadActive)) {
                    if ((mPad[i].on & (k_XPAD_START | k_XPAD_SELECT)) == (k_XPAD_START | k_XPAD_SELECT)) {
                        xglobals->PS2demo->bail_timer += sTimeElapsed;
                        if (xglobals->PS2demo->bail_timer >= 1.0f) {
                            xglobals->PS2demo->exit_code = SCE_DEMO_ENDREASON_PLAYABLE_QUIT;
                            xglobals->PS2demo->quit = 1;
                        }
                        initBailTimer = true;
                        break;
                    }
                }
            }

            if (!initBailTimer) {
                xglobals->PS2demo->bail_timer = 0.0f;
            }

            if (!zGameIsPaused() && !zMenuRunning() && !globals.cmgr) {
                xglobals->PS2demo->gameplay_timer -= sTimeElapsed;
            }

            if (xglobals->PS2demo->gameplay_timer < 0.0f) {
                xglobals->PS2demo->exit_code = SCE_DEMO_ENDREASON_PLAYABLE_GAMEPLAY_TIMEOUT;
                xglobals->PS2demo->quit = 1;
            }
        }

        iTRC_CHECK_L(1513);

#if DEBUG || RELEASE
        if (globals.PlaybackMode == 3) {
            xprintf_display = 0;
        }
        if (globals.PlaybackMode == 1) {
            for (S32 i = 0; i < CURPLAYERS.size(); i++) {
                PlaybackStruct* cur = globals.PlaybackFrames[i].PlaybackCur;
                cur->on = CURPLAYERS[i]->GetPad()->GetXPad()->on;
                cur->analog1 = CURPLAYERS[i]->GetPad()->GetXPad()->analog1;
                cur->analog2 = CURPLAYERS[i]->GetPad()->GetXPad()->analog2;

                globals.PlaybackFrames[i].PlaybackCur++;

                if (globals.PlaybackFrames[i].PlaybackCur >= globals.PlaybackFrames[i].PlaybackEnd) {
                    iprintf("### ERROR:  playback buffer overflow!  Autosaving playback data!\n");
                    globals.PlaybackMode = 0;
                    sPlaybackForceDump = TRUE;
                }
            }
        }
        else if (globals.PlaybackMode >= 2) {
            for (S32 j = 0; j < CURPLAYERS.size(); j++) {
                PlaybackStruct* cur = globals.PlaybackFrames[j].PlaybackCur;
                sTimeElapsed = 1.0f / sForceUpdateRate;
                CURPLAYERS[j]->GetPad()->GetXPad()->on = cur->on;
                U32 last_on = globals.PlaybackFrames[j].PlaybackCur > globals.PlaybackFrames[j].PlaybackBuf ? cur[-1].on : 0;
                CURPLAYERS[j]->GetPad()->GetXPad()->pressed = cur->on & ~last_on;
                CURPLAYERS[j]->GetPad()->GetXPad()->released = last_on & ~cur->on;
                CURPLAYERS[j]->GetPad()->GetXPad()->analog1 = cur->analog1;
                CURPLAYERS[j]->GetPad()->GetXPad()->analog2 = cur->analog2;

                globals.PlaybackFrames[j].PlaybackCur++;

                if (globals.PlaybackFrames[j].PlaybackCur >= globals.PlaybackFrames[j].PlaybackEnd) {
                    globals.PlaybackMode = 0;
                }
            }
        }
#endif

        {
            S32 i = -1; xTRCPadGetPadPort(i, TRC_PadActive);
            xPadNormalizeAnalog(mPad[i], 40, 127);
        }

        *(volatile F32*)&globals.update_dt = sTimeElapsed; // FAKEMATCH: volatile

        zGameExtras_SceneUpdate(sTimeElapsed);

#if DEBUG || RELEASE
        static F32 paccum;
        static F32 pcount;
        S64 tprof0, tprof1;
        S32 i = -1; xTRCPadGetPadPort(i, TRC_PadActive);

        if (globals.profile && xDebugModeGet() == 3) {
            if (mPad[i].pressed & k_XPAD_A) {
                F32 elapsed = pcount ? paccum / pcount : 0.0f;
                iFuncProfileFuncs(300, 0, elapsed);
                printf("Time elapsed = %f\n", elapsed);
                paccum = 0.0f;
                pcount = 0.0f;
            }

            if (mPad[i].pressed & k_XPAD_B) {
                F32 elapsed = pcount ? paccum / pcount : 0.0f;
                iFuncProfileFuncs(300, 1, elapsed);
                printf("Time elapsed = %f\n", elapsed);
                paccum = 0.0f;
                pcount = 0.0f;
                gLastProfileDump = 1;
            }

            if (mPad[i].pressed & k_XPAD_START) {
                paccum = 0.0f;
                pcount = 0.0f;
                iProfileClear(0);
            }
            if (mPad[i].pressed & k_XPAD_C) iInstrProfileDump(globals.profFunc[0]);
            if (mPad[i].pressed & k_XPAD_D) iInstrProfileDump(globals.profFunc[1]);
            if (mPad[i].pressed & k_XPAD_LEFT) iInstrProfileDump(globals.profFunc[2]);
            if (mPad[i].pressed & k_XPAD_RIGHT) iInstrProfileDump(globals.profFunc[3]);
            if (mPad[i].pressed & k_XPAD_UP) iInstrProfileDump(globals.profFunc[4]);
            if (mPad[i].pressed & k_XPAD_DOWN) iInstrProfileDump(globals.profFunc[5]);
        }

        if (gLastProfileDump == 1 && xDebugModeGet() == 3) {
            iFuncProfileCategoryXPrint();
        }

        if (sPlaybackForceDump ||
            (zPad::GetDebugPad()->Active() && globals.PlaybackMode == 1 && zPad::GetDebugPad()->Pressed(k_XPAD_C))) {
            for (S32 k = 0; k < CURPLAYERS.size(); k++) {
                xFile file;
                char filename[128];

                sprintf(filename, "%d%s", k, globals.PlaybackFile);

                iprintf("Dumping %s...\n", filename);
                iFileOpen(filename, IFILE_WRITE | IFILE_HOST_IO | 0xC, &file);

                iFileWrite(&file, globals.PlaybackFrames[k].PlaybackBuf,
                           (U32)globals.PlaybackFrames[k].PlaybackCur - (U32)globals.PlaybackFrames[k].PlaybackBuf);

                iFileClose(&file);
            }
            iprintf("done.\n");
            sPlaybackForceDump = FALSE;
        }

        tprof0 = iTimeGet();
#endif

        iFileAsyncService();

        xDrawBegin();

#if RELEASE
        if (globals.fromLauncher) {
            S64 start = iTimeGet();

            while (1000.0f * iTimeDiffSec(start, iTimeGet()) < ShortbreadCookieJar) {
            }
        }
#endif

        S32 isPaused = zGameIsPaused();

#if DEBUG || RELEASE
        if (globals.PlaybackMode == 1) {
            for (S32 i = 0; i < CURPLAYERS.size(); i++) {
                globals.PlaybackFrames[i].PlaybackCur->randseed1 = xrand_RandomInt32();
            }
        }
        else if (globals.PlaybackMode >= 2) {
            xrand_RandomInit();
        }
#endif

        GXDrawDone();

        zSceneUpdate(sTimeElapsed);

#if DEBUG || RELEASE
        if (globals.PlaybackMode == 1) {
            for (S32 i = 0; i < CURPLAYERS.size(); i++) {
                globals.PlaybackFrames[i].PlaybackCur->randseed2 = xrand_RandomInt32();
            }
        }
        else if (globals.PlaybackMode >= 2) {
            xrand_RandomInit();
        }
#endif

        if (!isPaused) {
            for (S32 i = 0; i < CURPLAYERS.size(); i++) {
                CURPLAYERS[i]->update(CURPLAYERS[i], globals.sceneCur, sTimeElapsed);
            }
            zPlayerLocationPlatformConnector::UpdateAll(sTimeElapsed);
        }

        if (!isPaused) {
            zCombatSystemUpdate(sTimeElapsed);

            zThrowableSystemUpdate(sTimeElapsed);

            zNPCDodgeListUpdate(sTimeElapsed);

            zReticle_Update(sTimeElapsed);

            zGameSndListenerUpdate(sTimeElapsed);
        }

        xSndMgrUpdate(sTimeElapsed);

        for (S32 i = 0; i < 4; i++) {
            if (xTRCPadIsPort(i, TRC_PadActive))
                xRumble::Manager::Get().Update(&mPad[i], CURPLAYERS[0]->frame->mat.pos, sTimeElapsed, gGameMode == eGameMode_Pause || gGameMode == eGameMode_Save);
        }
        xModelBlur::update_all(sTimeElapsed);

#if DEBUG || RELEASE
        F32 gdt = sTimeElapsed;
        if (globals.slowdown) {
            gdt *= 1 << globals.slowdown;
        }

        if (xDebugModeGet() == 2)
            xDebugTweakUpdate(gdt);

        xDebugGraphUpdate(gdt);
#endif

        S32 asfg;
        if (sTimeElapsed < EPSILON) {
            asfg = 123;
        }
        zCamPreset::update_all(sTimeElapsed);

        if (!isPaused) {
            zCamUpdate(sTimeElapsed);
        }

        xCameraFXBegin(globals.cam->mat);
        xCameraFXUpdate(globals.cam->mat, globals.screen->icam, sTimeElapsed);

        if (!isPaused)
            zScene_UpdateFlyToInterface(sTimeElapsed);

#if DEBUG || RELEASE
        gPendingStats.cpu += iTimeGet() - cpustat_sum;

        static S32 include_xcambegtime_too = 0;
        S64 cpustat_camtime = 0;
        cpustat_camtime = iTimeGet();
#endif

        w0 = iTimeGet();

        zCamPrepareRender();

        if (!isPaused) {
            zGamePreRender();
        }

        zCamBeginRender();

        w1 = iTimeGet();
        gwait_time += w1 - w0;
        gwait_time_secs = iTimeDiffSec(gwait_time) / gloop_ct;

        xScrFxUpdate(globals.screen->icam, sTimeElapsed);

#if DEBUG || RELEASE
        if (include_xcambegtime_too) {
            cpustat_camtime = iTimeGet() - cpustat_camtime;

            gPendingStats.cpu += cpustat_camtime;
        }

        S64 cpustat_sumtoo = iTimeGet();
#endif

        zVolume_OccludePrecalc(&globals.cam->mat.pos);

        zSceneRender();

#if DEBUG || RELEASE
        zRenderStateSetDirty(k_ZRENDERSTATE_SRCBLEND | k_ZRENDERSTATE_DESTBLEND);
        zRenderState(eRenderStateFont);

        if (globals.PlaybackMode && !globals.ForceCutscene && globals.PlaybackFlashDemo)
            zGameDemoText(iTimeGetGame());
#endif

        xFontPrintTopText();

        xDebugUpdate();

#if DEBUG || RELEASE
        if (zPad::GetDebugPad()->Active() && xDebugModeGet() == 2)
            xDebugTweakRender();
#endif

        xDebugGraphRender();

        {
            char tmpStr[384];
            tmpStr[0] = '\0';
            xPad* pad = NULL;
            static S32 displayToggle = 0;
            S32 port = -1;
            if (xTRCPadGetPadPort(port, TRC_PadActive))
                pad = &mPad[port];

            if (pad && (pad->on & (k_XPAD_L1 | k_XPAD_R1)) && (pad->pressed & k_XPAD_B))
                displayToggle = ++displayToggle % 2;

            if (displayToggle && globals.bAllowMasterCheats) {
                zPlayer* human = CURPLAYERS[0]->Get_humanPlayer() ? CURPLAYERS[0] : CURPLAYERS[1];

                sprintf(tmpStr, "NNNN   %.1f %.1f %.1f\n          FPS=%5.2f MEM FREE = %d K\n",
                        human->model->Mat->pos.x, human->model->Mat->pos.y, human->model->Mat->pos.z,
                        s_dbloop_fps, iMemMgrGetMinFreeSpace() / 1024);

                tmpStr[0] = (globals.sceneCur->sceneID >> 24) & 0xFF;
                tmpStr[1] = (globals.sceneCur->sceneID >> 16) & 0xFF;
                tmpStr[2] = (globals.sceneCur->sceneID >> 8) & 0xFF;
                tmpStr[3] = globals.sceneCur->sceneID & 0xFF;
            }

            if (tmpStr[0]) {
                static xfont debugStr = xfont::create(2, NSCREENX(12.0f), NSCREENY(16.0f), 0.0f);

                char* nextToken;
                const char* foo = xStrTok(tmpStr, "\n", &nextToken);
                F32 y = 48.0f;
                if (foo) {
                    debugStr.start_render();
                    while (foo) {
                        debugStr.irender(foo, NSCREENX(40.0f), NSCREENY(y));
                        y += 18.0f;
                        foo = xStrTok(NULL, "\n", &nextToken);
                    }
                    debugStr.stop_render();
                }
            }
        }

        {
            char str[8];
            SCENEIDSTR(xglobals->sceneCur->sceneID, str);
            char tmpstr[256];
            S32 memfree = (iMemMgrGetMinFreeSpace() + 511) >> 10;

            sprintf(tmpstr, " \n");

            if (memfree % 3) { // FAKEMATCH: invented condition
            }

            static xtextbox tb = xtextbox::create(xfont::create(0, NSCREENX(18.0f), NSCREENY(24.0f), 0.0f), screen_bounds, 0);
            tb.bounds = screen_bounds;
            tb.bounds.contract(NSCREENX(8.0f), NSCREENY(84.0f), NSCREENX(8.0f), NSCREENY(24.0f));
            tb.set_text(tmpstr);
            tb.render(false);
        }

#if DEBUG || RELEASE
        gPendingStats.cpu += iTimeGet() - cpustat_sumtoo;
#endif
        xDrawEnd();
#if DEBUG || RELEASE
        S64 cpustat_sumthrice = iTimeGet();

        tprof1 = iTimeGet();
        paccum += iTimeDiffSec(tprof0, tprof1);
        pcount += 1.0f;
#endif

        if (IsPS2Demo() && xglobals->PS2demo->quit) {
            zMusicKill();
            xSndMgrStopSounds(xSndCat_ALL, false);
            xSndMgrUpdate(0.0f);

            for (S32 j = 0; j < 4; j++) {
                if (xTRCPadIsPort(j, TRC_PadActive))
                    iPadStopRumble(&mPad[j]);
            }
        }

        zCamEndRender();
        iEnvEndRenderFX(NULL);

#if DEBUG || RELEASE
        if (!enableSuperSoaker) {
            void* disp;
            void* copy;
            RwGameCubeGetXFBs(&disp, &copy);
            SCREENSHOTService(disp, ssMalloc, ssFree);

            if (gScreenDump == 1)
                iDebugScreenDump(globals.screen->icam);
        }
#endif

        RwGameCubeSetMinRetraceCount(globals.minVSyncCnt);

        iCameraShowRaster(globals.screen->icam);

        xCameraFXEnd(globals.cam->mat, globals.screen->icam);

        zMusicUpdate(sTimeElapsed);

        zGameUpdateMode();

        gFrameCount++;
        gSceneFrameCount++;

        if (ostrich_delay > 0) {
            ostrich_delay--;
        } else {
            zGameSetOstrich(eGameOstrich_InScene);
            bool okToPause = true;

            S32 startidx = 0;
            okToPause = okToPause &&
                        (!(globals.sceneCur->pendingPortal && globals.sceneCur->pendingPortal->passet) ||
                         zUICustomMissionComplete_IsAllowedPaused()) &&
                        false && !globals.NoPadCheck;

            if (okToPause) {
                S32 trccount = zUIGetActivePlayersAtInitiatedPause();
                if (!zGameIsPaused()) {
                    trccount = xTRCPadCountWereActiveTotal();
                    zUISetActivePlayersAtInitiatedPause(trccount);

                    if (trccount == 2) {
                        zUIIncrediblesSetPauseType(PAUSE_JOIN);
                        ((zUICustomJoinScreenManager*)pUICustomDropJoinSceneManager)->SetLockPauseText(false);
                    } else {
                        zUIIncrediblesSetPauseType(PAUSE_NORMAL);
                        ((zUICustomJoinScreenManager*)pUICustomDropJoinSceneManager)->SetLockPauseText(true);
                    }

                    zUISetPadPortInitiatedPause(xTRCPadGetPadPort(startidx));
                    zUISetActivePlayersAtInitiatedPause(trccount);
                    zSceneEnableDrawing(globals.sceneCur, false);
                }
                zGamePauseIfPossible();

                xASSERT_L(2306, trccount > 0);
                ((zUICustomJoinScreenManager*)pUICustomDropJoinSceneManager)->SetDropJoinText(trccount);
                xTRCPadDisplayMessage(startidx, TRC_PadMissing);
            }
        }

        zSaveLoadAutoSaveUpdate();
#if DEBUG || RELEASE
        gPendingStats.cpu += iTimeGet() - cpustat_sumthrice;
#endif

        if (switchScene) {
            static zPortal portal;
            static xPortalAsset portalAsset;

            memset(&portalAsset, 0, sizeof(xPortalAsset));

            portalAsset.baseType = eBaseTypePortal;
            portalAsset.assetCameraID = HASH_START;
            portalAsset.assetMarkerID = HASH_WARP_MARKER;
            portalAsset.sceneID = (switchSceneDest[0] << 24) | (switchSceneDest[1] << 16) |
                                  (switchSceneDest[2] << 8) | switchSceneDest[3];

            zMusicKill();
            zPortalInit(&portal, &portalAsset);
            zSceneSwitch(&portal, 1, false, 0);
            zGameStateSwitchEvent(eEventDispatcher_SetGameState_Play);
        }

        if (!zGameIsPaused() && gExitAfterPause) {
            zGameStateSwitchEvent(eEventDispatcher_SetGameState_Exit);
            zUIIncrediblesResetGame();
            gExitAfterPause = false;
        }

        DoTheMenuMasher();
        DoTheAudioAnnihilator(sTimeElapsed);
        if (!enableMenuMasher && zGameIsPaused()) {
            SpamTheFaceButtons();
        }
    } while (zGameLoopContinue());

    xModelPoolStressTestDisable(eModelPoolStressor_MainLoop);
    iprintf("========= END GAME LOOP (zGameLoop) ==========\n");
}

S32 zGameIsPaused()
{
    if (gGameMode == eGameMode_Pause) {
        return TRUE;
    }
    if (gGameMode == eGameMode_Save) {
        return TRUE;
    }
    if (gGameMode == eGameMode_Title) {
        return TRUE;
    }
    if (gGameMode == eGameMode_Load) {
        return TRUE;
    }
    if (gGameMode == eGameMode_Save) {
        return TRUE;
    }

    if (gGameMode == eGameMode_Intro) {
        return FALSE;
    }
    if (gGameMode == eGameMode_Boot) {
        return TRUE;
    }
    return FALSE;
}

static S32 zGameLoopContinue()
{
    if (IsPS2Demo() && xglobals->PS2demo->quit) {
        return FALSE;
    }

    if (gGameMode == eGameMode_Game) {
        return gGameState == eGameState_Play || gGameState == eGameState_GameOver || gGameState == eGameState_GameStats;
    }

    if (gGameMode == eGameMode_Save) {
        zSaveLoad_SaveLoop();
        sTimeLast = iTimeGet();
        t1 = iTimeGet();
    }

    return TRUE;
}

pause_ability zGameOkToPause()
{
#if DEBUG || RELEASE
    if (xDebugModeGet() == 2) {
        return PA_NONE;
    }
#endif
    if (globals.cmgr || xCMisRunning() || zGameIsPaused() || zPlayer::AllControlOff()) {
        return PA_NONE;
    }

    S32 startidx = 0;

    return PA_MENU;
}

void zGamePause()
{
    xTRACE_FUNCTION_TIME_L(2499, __FILE__);

    if (gGameMode != eGameMode_Pause) {
        zUIMgrSetScreenLetterBox(false);

        zGameModeSwitch(eGameMode_Pause);
        zGameStateSwitch(eGameState_FirstTime);

        xRumble::Manager::Get().StopRumbling();

        zEntEvent("techbutton6_click", eEventPlay);
    }
}

void zGamePauseIfPossible()
{
    if (zGameGetOstrich() != eGameOstrich_InScene)
        return;

    if (zMenuRunning())
        return;

    if (zGameModeGet() == eGameMode_Save || zGameModeGet() == eGameMode_Load)
        return;

    if (globals.cmgr)
        return;

    if (zUIIncrediblesGetPauseType() != PAUSE_JOIN && zUIIncrediblesGetPauseType() != PAUSE_UPGRADE)
        zUIIncrediblesSetPauseType(PAUSE_NORMAL);

    zGamePause();
}

void zGameStall()
{
}

static void zGame_HackDrawCard(F32 x, F32 y, F32 w, F32 h, RwRaster* rast); // UNUSED

#if DEBUG || RELEASE
#define MAX_HEAP_BLOCKS 1024 // GUESSED NAME

void* barray[MAX_HEAP_BLOCKS];
size_t sarray[MAX_HEAP_BLOCKS];
size_t bvisited;

static void visit_heap(void* block, size_t size)
{
    if (bvisited < MAX_HEAP_BLOCKS) {
        barray[bvisited] = block;
        sarray[bvisited] = size;
    }
    bvisited++;
}

s32 mem_free_size = -1;
s32 omem_free_size = -1;

void scene_switch_mem_check()
{
    extern S32 the_heap;
    omem_free_size = mem_free_size;
    mem_free_size = OSCheckHeap(the_heap);

    if (mem_free_size != omem_free_size) {
        iprintf("MEMORY LEAK????? Old size %ld, new size %ld.  (%ld, %6.2fKB)\n", omem_free_size, mem_free_size, mem_free_size - omem_free_size, (mem_free_size - omem_free_size) / 1024.0f);
    }

    bvisited = 0;
    OSVisitAllocated(visit_heap);
}
#endif

static void zGameUpdateMode()
{
    if (gGameMode == eGameMode_Game) {
        if (gSoak) {
            if (gGameState == eGameState_Play && !globals.cmgr) {
                soaktime -= 2.0f * SECS_PER_VBLANK;
                if (soaktime < 0.0f) {
                    xMemDebug_SoakLog(globals.sceneCur->sceneID);

                    gGameState = eGameState_SceneSwitch;
                    dummyPortalAsset.assetCameraID = 0;
                    dummyPortalAsset.assetMarkerID = 0;
                    dummyPortalAsset.ang = 0.0f;
                    dummyPortalAsset.sceneID = PickNextSoak();
                    xASSERT_L(2802, dummyPortalAsset.sceneID);

                    dummyPortal.passet = &dummyPortalAsset;
                    globals.sceneCur->pendingPortal = &dummyPortal;

                    soaktime = SOAK_DELAYRAND * xurand() + SOAK_DELAY;
                }

                if (enableSuperSoaker) {
                    MoveThePlayerAround();
                }
            }
        }
        if (gGameState == eGameState_Play) {
            iTimeGameAdvance(sTimeElapsed);

            S32 startidx = 0;
            while (xTRCPadFindFirstPadState(startidx, TRC_PadStatePresent)) {
                xPad* pad;
                S32 port = xTRCPadGetPadPort(startidx);
                TRCState state = xTRCPadGetStateIdx(startidx);
                pad = &mPad[port];

                S32 startpadidx = 0;

                if (!zUIGetTimer() && (pad->pressed & k_XPAD_START) && (!globals.bAllowMasterCheats || !(pad->on & k_XPAD_E))) {
                    switch (zGameOkToPause()) {
                    case PA_NONE:
                        xTRCReset();
                        break;
                    case PA_MENU:
                        if (!zGameIsPaused()) {
                            S32 padcount;
                            switch (state) {
                            case TRC_PadInserted:
                                padcount = xTRCPadCountWereActiveTotal();
                                if (padcount == 1) {
                                    zGamePause();
                                }
                                break;
                            case TRC_PadActive:
                                padcount = xTRCPadCountWereActiveTotal();
                                zUISetPadPortInitiatedPause(port);
                                zUISetActivePlayersAtInitiatedPause(padcount);
                                zUISetTimer(0.2f);
                                pad->pressed &= ~k_XPAD_SELECT;
                                zGamePause();
                                break;
                            }
                        }
                        break;
                    case PA_STALL:
                        zGameStall();
                        break;
                    }
                }
                else if (!zUIGetTimer() && (globals.enableFriendlyFly || !(pad->pressed & k_XPAD_E)) && globals.enableFriendlyFly && (pad->on & k_XPAD_L1) && (pad->on & k_XPAD_R1)) {
                    DECOMP_FORCEVREGS(0);
                }

                startidx++;
            }

#if DEBUG || RELEASE
            if (zPad::GetDebugPad()->Active() && (g_hiphopResetOnly || (zPad::GetDebugPad()->On(k_XPAD_E) && zPad::GetDebugPad()->Pressed(k_XPAD_A)))) {
                iprintf("resetting scene\n");
                g_hiphopResetOnly = FALSE;

                zSceneBlastDoorReset();
            }
#endif
        }
        else if (gGameState == eGameState_GameStats) {
        } else if (gGameState == eGameState_SceneSwitch) {
            xASSERT_L(3026, globals.sceneCur->pendingPortal);
            xASSERT_L(3027, globals.sceneCur->pendingPortal->passet);

            xModelPoolStressTestDisable(eModelPoolStressor_SwitchScenes);

            xPortalAsset* passet = globals.sceneCur->pendingPortal->passet;
            U32 nextSceneID = passet->sceneID;

            sPlayerMarkerStartID = 0;
            U32 sPlayerMarkerStartCamID = 0;
#if DEBUG || RELEASE
            if (passet->assetMarkerID) {
                iprintf(
                    "WARNING: The portal (%x) will ignore the marker/pointer (%x) because we are portalling to a different scene.\n", passet->id, passet->assetMarkerID);
            }
#endif

            zGameExit();

            xTextureManager::Get().FreeMemory();

#if DEBUG || RELEASE
            scene_switch_mem_check();
#endif

            zGameInit(nextSceneID);
            zGameSetup();

            if (globals.cmgr) {
                zCutsceneMgrFinishLoad(globals.cmgr);
            } else {
                zHud::hud_system::instance().show();
            }

            if (0) {
                sPlayerMarkerStartID = passet->assetMarkerID;
                sPlayerMarkerStartCamID = passet->assetCameraID;
            }

            zSceneStoreCheckPoint(sPlayerMarkerStartCamID);

            sTimeLast = iTimeGet() - (U64)(OS_TIMER_CLOCK / VBLANKS_PER_SEC);

            zGameStateSwitch(eGameState_Play);

            for (S32 i = 0; i < CURPLAYERS.size(); i++) {
                if (CURPLAYERS[i])
                    CURPLAYERS[i]->ResetStats();
            }

            xModelPoolStressTestEnable(eModelPoolStressor_SwitchScenes);

#if DEBUG || RELEASE
            xDebugTextureReport();
#endif
        }
        else if (gGameState == eGameState_LoseChance) {
            zSceneReset();

            zGameStateSwitch(eGameState_Play);
        }
        else if (gGameState == eGameState_GameOver) {
            if (sGameOverTimer == 0.0f) {
                sGameOverTimer = 5.0f;

                xScrFxFade(&g_CLEAR, &g_BLACK, 0.9f * sGameOverTimer, 1);
            } else {
                sGameOverTimer -= sTimeElapsed;
                xprintf("GAME OVER (%f secs)\n", sGameOverTimer);
                if (sGameOverTimer <= 0.0f) {
                    sGameOverTimer = 0.0f;
                    zGameStateSwitch(eGameState_Exit);
                }
            }
        }
        else if (gGameState == eGameState_Exit) {
            sGameOverTimer = 0.0f;
        }
    }
}

void zGameTakeSnapShot(RwCamera*)
{
}

RwCamera* sGameScreenTransCam;
static RpWorld* gWorld;
static RpLight* DirectionalLight;

void zGameScreenTransitionBegin()
{
    if (globals.asyncLoadingScreen) {
        return;
    }
    xTRACE_FUNCTION_TIME_L(3254, __FILE__);

    RwFrame* frame;

    zGameSetOstrich(eGameOstrich_Loading);

    sGameScreenTransCam = iCameraCreate(FB_XRES, FB_YRES);
    if (!sGameScreenTransCam) {
        return;
    }

    DirectionalLight = RpLightCreate(rpLIGHTDIRECTIONAL);
    xASSERT_L(3276, DirectionalLight);
    if (!DirectionalLight) {
        return;
    }

    RwRGBAReal col;
    col.red = col.green = col.blue = 1.0f;
    col.alpha = 0.0f;
    RpLightSetColor(DirectionalLight, &col);

    frame = RwFrameCreate();
    xASSERT_L(3287, frame);
    RpLightSetFrame(DirectionalLight, frame);

    RwBBox box;
    box.sup.x = 10000.0f;
    box.sup.y = 10000.0f;
    box.sup.z = 10000.0f;
    box.inf.x = -10000.0f;
    box.inf.y = -10000.0f;
    box.inf.z = -10000.0f;
    gWorld = RpWorldCreate(&box);
    xASSERT_L(3300, gWorld);

    RpWorldAddCamera(gWorld, sGameScreenTransCam);

    zGameTakeSnapShot(sGameScreenTransCam);
}

void zGameScreenTransitionUpdate(F32 percentComplete, char* msg)
{
    if (globals.asyncLoadingScreen) {
        return;
    }
    if (zMenuIsFirstBoot()) {
        return;
    }
    zGameScreenTransitionUpdate(percentComplete, msg, NULL);
}

U32 bgID = HASH_fx_boomball_smoke_RW3;
F32 bgu1;
F32 bgv1;
F32 bgu2 = 1.333f;
F32 bgv2 = 1.0f;
U8 bgr = 96;
U8 bgg = 96;
U8 bgb = 96;
U8 bga = 128;

void zGameScreenTransitionUpdate(F32 percentComplete, char* msg, U8* rgba)
{
    if (globals.asyncLoadingScreen) {
        return;
    }

    if (zMenuIsFirstBoot()) {
        return;
    }

    RwRGBA back_col = { 0, 0, 0, 255 };

    if (rgba) {
        back_col.red = rgba[0];
        back_col.green = rgba[1];
        back_col.blue = rgba[2];
        back_col.alpha = rgba[3];
    }

    xPadUpdateAllPads(sTimeElapsed);
    xTRCUpdate(0);

    xDrawBegin();

    if (sGameScreenTransCam) {
        iTRC_CHECK_L(3402);

        RwCameraClear(sGameScreenTransCam, &back_col, rwCAMERACLEARIMAGE | rwCAMERACLEARZ);

        RwCameraBeginUpdateWrapper(sGameScreenTransCam);

        RwTexture* tex = (RwTexture*)xSTFindAsset(bgID);
        if (tex) {
            RwRaster* ras = tex->raster;
            if (ras) {
                F32 recipCamZ = 1.0f / RwCameraGetFarClipPlane(sGameScreenTransCam);

                xRenderStateBlendAndZModesSet(rwBLENDONE, rwBLENDZERO, TRUE, FALSE);
                RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, (void*)rwFILTERLINEAR);
                RwRenderStateSet(rwRENDERSTATETEXTURERASTER, (void*)ras);

                RwIm2DVertex vx[4];
                RwReal z = RwIm2DGetFarScreenZ();

                RwIm2DVertexSetScreenX(&vx[0], 0.0f);
                RwIm2DVertexSetScreenY(&vx[0], 0.0f);
                RwIm2DVertexSetScreenZ(&vx[0], z);
                RwIm2DVertexSetRecipCameraZ(&vx[0], recipCamZ);
                RwIm2DVertexSetIntRGBA(&vx[0], bgr, bgb, bgg, bga);
                RwIm2DVertexSetU(&vx[0], bgu1, recipCamZ);
                RwIm2DVertexSetV(&vx[0], bgv1, recipCamZ);

                RwIm2DVertexSetScreenX(&vx[1], 0.0f);
                RwIm2DVertexSetScreenY(&vx[1], FB_YRES);
                RwIm2DVertexSetScreenZ(&vx[1], z);
                RwIm2DVertexSetRecipCameraZ(&vx[1], recipCamZ);
                RwIm2DVertexSetIntRGBA(&vx[1], bgr, bgb, bgg, bga);
                RwIm2DVertexSetU(&vx[1], bgu1, recipCamZ);
                RwIm2DVertexSetV(&vx[1], bgv2, recipCamZ);

                RwIm2DVertexSetScreenX(&vx[2], FB_XRES);
                RwIm2DVertexSetScreenY(&vx[2], 0.0f);
                RwIm2DVertexSetScreenZ(&vx[2], z);
                RwIm2DVertexSetRecipCameraZ(&vx[2], recipCamZ);
                RwIm2DVertexSetIntRGBA(&vx[2], bgr, bgb, bgg, bga);
                RwIm2DVertexSetU(&vx[2], bgu2, recipCamZ);
                RwIm2DVertexSetV(&vx[2], bgv1, recipCamZ);

                RwIm2DVertexSetScreenX(&vx[3], FB_XRES);
                RwIm2DVertexSetScreenY(&vx[3], FB_YRES);
                RwIm2DVertexSetScreenZ(&vx[3], z);
                RwIm2DVertexSetRecipCameraZ(&vx[3], recipCamZ);
                RwIm2DVertexSetIntRGBA(&vx[3], bgr, bgb, bgg, bga);
                RwIm2DVertexSetU(&vx[3], bgu2, recipCamZ);
                RwIm2DVertexSetV(&vx[3], bgv2, recipCamZ);

                RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, vx, 4);

                xRenderStateBlendAndZModesSet(rwBLENDSRCALPHA, rwBLENDINVSRCALPHA, TRUE, TRUE);
            }
        }
    }

    xprintf("Loading... %3.2f\n", percentComplete);
    if (msg) {
        xprintf(msg);
    }

    char meter[256] = "...";
    switch ((loadMeter / 25) % 5) {
    case 0:
        strcpy(meter, "   ");
        break;
    case 1:
        strcpy(meter, ".  ");
        break;
    case 2:
        strcpy(meter, ".. ");
        break;
    case 3:
        strcpy(meter, "...");
        break;
    case 4:
        loadMeter = 0;
        break;
    }

    loadMeter++;

#if DEBUG
    xMem_DB_DispStatSum();
#endif

    xDebugUpdate();
    xDrawEnd();

    if (sGameScreenTransCam) {
        RwCameraEndUpdate(sGameScreenTransCam);

        RwCameraShowRaster(sGameScreenTransCam, NULL, rwRASTERFLIPWAITVSYNC);
    }
}

static void zGameScreenTransition_UIRender(F32 x1, F32 y1, F32 x2, F32 y2, S32 tex); // UNUSED

void zGameScreenTransitionEnd()
{
    if (globals.asyncLoadingScreen) {
        return;
    }
    xTRACE_FUNCTION_TIME_L(3663, __FILE__);

    _rwFrameSyncDirty();

    if (DirectionalLight) {
        RpLightDestroy(DirectionalLight);
        DirectionalLight = NULL;
    }
    if (gWorld) {
        if (sGameScreenTransCam) {
            RpWorldRemoveCamera(gWorld, sGameScreenTransCam);
            iCameraDestroy(sGameScreenTransCam);
            sGameScreenTransCam = NULL;
        }

        RpWorldDestroy(gWorld);
        gWorld = NULL;
    }
}

void zGameInitPlayer(U32)
{
    xEntAsset* asset;
    S32 playerCount = xSTAssetCountByType(kAssetTypePlayer);
    xASSERT_L(3722, xSTAssetCountByType(kAssetTypePlayer) >= 1);

    playerCount = CURPLAYERS.size();
    for (S32 i = 0; i < CURPLAYERS.size(); i++) {
        asset = (xEntAsset*)xSTFindAssetByType(kAssetTypePlayer, i, NULL);
        asset->baseType = eBaseTypePlayer;

        U32 playerTag = zConfig_getPlayerTag(globals.sceneCur->sceneID, i);

        asset->modelInfoID = xStrHash(zConfig_getPlayerModelInfoString(playerTag, i));
        CURPLAYERS[i]->SetLorezModelID(zConfig_getPlayerLorezModelID(playerTag));
        CURPLAYERS[i]->Init(asset);

        zPlayerReset(CURPLAYERS[i]);
    }
}

void zGameSetupPlayer()
{
    xTRACE_FUNCTION_TIME_L(3746, __FILE__);

    zGameResetPlayerToSceneStart();
}

static void zGameResetPlayerToSceneStart()
{
    if (!sPlayerMarkerStartID)
        return;

    pointer_asset* pointer = (pointer_asset*)xSTFindAsset(sPlayerMarkerStartID);

    if (pointer && pointer->valid()) {
        xEntFrame* frame = CURPLAYERS[0]->frame;
        frame->mat.pos = pointer->loc;
        frame->rot.angle = DEG2RAD(pointer->yaw);
        frame->rot.axis = xVec3::m_UnitAxisY;
        xMat3x3Euler(&CURPLAYERS[0]->frame->mat, frame->rot.angle, 0.0f, 0.0f);
        xMat4x3Copy((xMat4x3*)CURPLAYERS[0]->model->Mat, &frame->mat);
        zCamReset();
    } else {
        xMarkerAsset* marker = (xMarkerAsset*)xSTFindAsset(sPlayerMarkerStartID);

        if (marker) {
            xVec3Copy(&CURPLAYERS[0]->frame->mat.pos, &marker->pos);
        }
    }

    sPlayerMarkerStartID = 0;
}

#if DEBUG
static void zGame_hiphop_setupPending(zScene* zscn, zPortal* port, xPortalAsset* pass)
{
    U32 camid = 0;

    char* src = NULL;
    char* tgt = NULL;
    S32 i = 0;

    xVALIDATE_L(3869, !zscn->pendingPortal);

    memset(port, 0, sizeof(zPortal));
    memset(pass, 0, sizeof(xPortalAsset));

    gGameState = eGameState_SceneSwitch;
    camid = globals.checkPoint.initCamID;

    xVALIDATE_L(3882, camid);

    zscn->pendingPortal = port;
    port->passet = pass;
    pass->assetCameraID = camid;
    pass->assetMarkerID = 0;
    pass->ang = 0.0f;
    pass->sceneID = zscn->sceneID;

    src = (char*)&zscn->sceneID;
    tgt = (char*)&pass->sceneID;
    for (i = 0; i < 4; i++) tgt[i] = src[3 - i];
}

static xPortalAsset fakePortalAsset;
static zPortal fakePortal;

static void zGame_DM_reloadCB()
{
    zScene* zscn = globals.sceneCur;
    const char* pmsg = NULL;

    DBprintf(DBML_DISP, "#######X - Reload Updated HIP [HIP only]\n");
    DBprintf(DBML_DISP, "#######O - [unused]\n");
    DBprintf(DBML_DISP, "#####Tri - Quick Scene Reset\n");
    DBprintf(DBML_DISP, "######SQ - Full Scene Reload [HIP and HOP]\n");

    if (zscn->pendingPortal) pmsg = "Scene Switch Pending";
    else if (g_hiphopReloadHIP) pmsg = "Reload In Progress";
    else if (g_hiphopForcePortal) pmsg = "Forced Portal In Progress";
    else pmsg = NULL;

    if (pmsg) {
        DBprintf(DBML_DISP, "zGame: HIPHOP skipped: %s\n", pmsg);
        return;
    }

    if (zPad::GetDebugPad()->Pressed(k_XPAD_A)) {
        g_hiphopReloadHIP = TRUE;
        zGame_hiphop_setupPending(zscn, &fakePortal, &fakePortalAsset);
        DBprintf(DBML_DBG, "zGame: HIP-HOP partial reload triggered\n");
    }
    else if (zPad::GetDebugPad()->Pressed(k_XPAD_B)) {
    } else if (zPad::GetDebugPad()->Pressed(k_XPAD_C)) {
        g_hiphopResetOnly = TRUE;
        DBprintf(DBML_DBG, "zGame: HIP-HOP scene reset triggered\n");
    }
    else if (zPad::GetDebugPad()->Pressed(k_XPAD_D)) {
        g_hiphopForcePortal = TRUE;
        zGame_hiphop_setupPending(zscn, &fakePortal, &fakePortalAsset);
        DBprintf(DBML_DBG, "zGame: HIP-HOP full reload triggered\n");
    }
}
#endif

void zGameDemoText(F32 fTime)
{
    static F32 lastTime = 0.0f;
    static F32 presentTime = 0.0f;
    static const char* TXT_DEMO = NULL;
    if (!TXT_DEMO)
        TXT_DEMO = xTextFindString("TXT_DEMO");
    if (lastTime > fTime)
        lastTime = fTime;
    F32 elapsedTime = fTime - lastTime;
    xASSERT_L(3979, elapsedTime >= 0.0f);
    lastTime = fTime;
    presentTime += elapsedTime;
    if (presentTime > 1.0f) {
        presentTime = 0.0f;
    }

    F32 fAlpha;
    if (presentTime < 0.5f) {
        F32 fPot = presentTime / 0.5f;
        fAlpha = 0.8f * fPot + -0.2f * (1.0f - fPot);
        fAlpha = CLAMP(fAlpha, 0.0f, 1.0f);
    } else {
        F32 fPot = (presentTime - 0.5f) / 0.5f;
        fAlpha = -0.2f * fPot + 0.8f * (1.0f - fPot);
        fAlpha = CLAMP(fAlpha, 0.0f, 1.0f);
    }
    U8 alpha = 255.0f * fAlpha + 0.5f;
    xColor color = { 0xFF, 0xFF, 0x00, alpha };
    xColor dropcolor = { 0x52, 0x00, 0x8B, alpha };
    basic_rect<F32> bounds = { 0.0f, 0.25f, 1.0f, 1.0f };

    static xtextbox tb = xtextbox::create(xfont::create(0, NSCREENX(27.0f), NSCREENY(32.0f), 0.0f, color, bounds, dropcolor, -3.0f, 3.0f), bounds);

    tb.font.color = color;
    tb.font.shadowColor = dropcolor;
    tb.set_text(TXT_DEMO);
    tb.render();
}

static void MoveThePlayerAround()
{
    static xTWEAKABLE S32 max_nextPickupMove = 200;
    static xTWEAKABLE S32 max_nextMove = 200;
    static xTWEAKABLE S32 max_nextKillNPC = 50;
    static xTWEAKABLE S32 max_nextKillPlayer = 500;
    static xTWEAKABLE S32 max_nextOOBTest = 3000;
    static xTWEAKABLE S32 max_nextPlayerAction = 15;
    static xTWEAKABLE S32 max_nextPlayerSwitch = 100;
    static xTWEAKABLE S32 max_nextRunScript = 50;
    static xTWEAKABLE S32 max_nextMoveAnalogSticks = 50;
    static xTWEAKABLE S32 min_nextInAHurry = 1800;
    static xTWEAKABLE S32 max_nextInAHurry = 3600;

    static S32 cnt_nextPickupMove = xrand_RandomRange(0, max_nextPickupMove);
    static S32 cnt_nextMove = xrand_RandomRange(0, max_nextMove);
    static S32 cnt_nextKillNPC = xrand_RandomRange(0, max_nextKillNPC);
    static S32 cnt_nextKillPlayer = xrand_RandomRange(0, max_nextKillPlayer);
    static S32 cnt_nextOOBTest = xrand_RandomRange(0, max_nextOOBTest);
    static S32 cnt_nextPlayerAction = xrand_RandomRange(0, max_nextPlayerAction);
    static S32 cnt_nextPlayerSwitch = xrand_RandomRange(0, max_nextPlayerSwitch);
    static S32 cnt_nextRunScript = xrand_RandomRange(0, max_nextRunScript);
    static S32 cnt_nextMoveAnalogSticks = xrand_RandomRange(0, max_nextMoveAnalogSticks);
    static S32 cnt_nextInAHurry = xrand_RandomRange(min_nextInAHurry, max_nextInAHurry);

    cnt_nextPickupMove--;
    cnt_nextMove--;
    cnt_nextKillNPC--;
    cnt_nextKillPlayer--;
    cnt_nextOOBTest--;
    cnt_nextPlayerAction--;
    cnt_nextPlayerSwitch--;
    cnt_nextRunScript--;
    cnt_nextMoveAnalogSticks--;
    cnt_nextInAHurry--;

    if (SOAK_DELAY < 10.0f)
        SOAK_DELAY = 120.0f;
    if (SOAK_DELAYRAND > 1.0f)
        SOAK_DELAYRAND = 0.0f;

    static S32 workOn = 0;

    xprintf("#%12s: %.2f\n", "Soaktime", soaktime);
    xprintf("#%12s: %4d (active: %d)\n", "Move", cnt_nextMove); // BUG: no argument for the second %d
    xprintf("#%12s: %4d\n", "Kill NPC", cnt_nextKillNPC);
    xprintf("#%12s: %4d\n", "Kill PC", cnt_nextKillPlayer);
    xprintf("#%12s: %4d\n", "PC OBB", cnt_nextOOBTest);
    xprintf("#%12s: %4d\n", "Plyr Action", cnt_nextPlayerAction);
    xprintf("#%12s: %4d\n", "Plyr Switch", cnt_nextPlayerSwitch);

    if (cnt_nextMove < 0) {
        cnt_nextMove = xrand_RandomRange(0, max_nextMove);
    }

    if (cnt_nextRunScript < 0) {
        cnt_nextRunScript = xrand_RandomRange(0, max_nextRunScript);

        zScene& s = *globals.sceneCur;
        zScript* scriptlist = (zScript*)s.baseList[eBaseTypeScript];
        S32 idx_count = s.baseCount[eBaseTypeScript];
        S32 idx_torun = xrand_RandomInt32() % idx_count;
        zScript* script = &scriptlist[idx_torun];

        iprintf("Soak-n-Move: Run Script %s\n", xSceneID2Name(xglobals->sceneCur, script->id));
        zEntEvent(script, eEventRun);
    }

    if (cnt_nextInAHurry < 0) {
        cnt_nextInAHurry = xrand_RandomRange(min_nextInAHurry, max_nextInAHurry);

        if (globals.timeMultiplierTarget < 1.5f)
            globals.timeMultiplierTarget = 2.0f;
        else
            globals.timeMultiplierTarget = 1.0f;

        iprintf("Soak-n-Move: In A Hurry - %s\n",
                globals.timeMultiplierTarget < 1.5f ? "Off" : "On");
    }

    if (superSoak_simulatePlayerAction && !enableMenuMasher && cnt_nextPlayerAction < 0) {
        cnt_nextPlayerAction = xrand_RandomRange(0, max_nextPlayerAction);

        S32 predictableActionTable[40] = {
            k_XPAD_A, k_XPAD_B, k_XPAD_C, k_XPAD_D, k_XPAD_E, k_XPAD_F, k_XPAD_L1, k_XPAD_L2,
            k_XPAD_L3, k_XPAD_R1, k_XPAD_R2, k_XPAD_R3, k_XPAD_R3, k_XPAD_R2, k_XPAD_R1, k_XPAD_L3,
            k_XPAD_L2, k_XPAD_L1, k_XPAD_F, k_XPAD_E, k_XPAD_D, k_XPAD_C, k_XPAD_B, k_XPAD_A,
            k_XPAD_A, k_XPAD_A, k_XPAD_A, k_XPAD_A, k_XPAD_C, k_XPAD_C, k_XPAD_C, k_XPAD_C,
            k_XPAD_B, k_XPAD_B, k_XPAD_B, k_XPAD_B, k_XPAD_D, k_XPAD_D, k_XPAD_D, k_XPAD_D
        };
        S32 randomActionTable[16] = {
            k_XPAD_A, k_XPAD_B, k_XPAD_C, k_XPAD_D, k_XPAD_E, k_XPAD_F, k_XPAD_L1, k_XPAD_L2,
            k_XPAD_L3, k_XPAD_R1, k_XPAD_R2, k_XPAD_R3, k_XPAD_UP, k_XPAD_DOWN, k_XPAD_RIGHT, k_XPAD_LEFT
        };
        S32 action = 0;
        S32 num_action;
        static S32 onElsePress = FALSE;
        static S32 idx_action = 0;
        idx_action++;

        if (0) {
            num_action = 40;
            action = predictableActionTable[idx_action % num_action];
        }

        num_action = 16;
        S32 numSimulKeyPresses = xrand_RandomInt32() % 4;
        for (S32 i = 0; i < numSimulKeyPresses; i++) {
            action |= randomActionTable[xrand_RandomInt32() % num_action];
        }

        if (idx_action > num_action) {
            idx_action = 0;
            onElsePress = !onElsePress;
        }

        iprintf("Soak-n-Move: Player Action %08X\n", action);

        superSoakExtraPadOnInput = 0;
        superSoakExtraPadPressInput = 0;
        if (onElsePress)
            superSoakExtraPadOnInput = action;
        else
            superSoakExtraPadPressInput = action;
    }

    if (cnt_nextMoveAnalogSticks < 0 && !enableMenuMasher) {
        cnt_nextMoveAnalogSticks = xrand_RandomRange(0, max_nextMoveAnalogSticks);

        savedAnalog1.x = xrand_RandomRange(-127, 127);
        savedAnalog1.y = xrand_RandomRange(-127, 127);

        if (xrand_RandomInt32() % 5 == 0) {
            savedAnalog2.x = xrand_RandomRange(-127, 127);
            savedAnalog2.y = xrand_RandomRange(-127, 127);
        } else {
            savedAnalog2.x = 0;
            savedAnalog2.y = 0;
        }
    }
}

static void SpamTheFaceButtons()
{
    if (!enableMenuMasher) {
        S32 framesBetweenSpam = 0;

        savedAnalog1.x = 0;
        savedAnalog1.y = 0;
        savedAnalog2.x = 0;
        savedAnalog2.y = 0;

        static S32 nextButtonPress = framesBetweenSpam;

        superSoakExtraPadOnInput = 0;
        superSoakExtraPadPressInput = 0;

        nextButtonPress--;
        if (nextButtonPress < 0) {
            nextButtonPress = framesBetweenSpam;

            S32 faceButtons[10] = {
                k_XPAD_A, k_XPAD_B, k_XPAD_C, k_XPAD_D, k_XPAD_E, k_XPAD_F, k_XPAD_UP, k_XPAD_RIGHT, k_XPAD_DOWN, k_XPAD_LEFT
            };

            S32 numButtonPresses = xrand_RandomInt32() % 16;
            for (S32 i = 0; i < numButtonPresses; i++) {
                S32 arrayIndex = xrand_RandomInt32() % 10;
                superSoakExtraPadPressInput |= faceButtons[arrayIndex];
            }
        }
    }
}
#define MASHER_ACTION_COUNT 18 // GUESSED NAME
static void DoTheMenuMasher()
{
    if (!enableMenuMasher) {
        return;
    }
    if (SOAK_DELAY < 10.0f)
        SOAK_DELAY = 120.0f;
    if (SOAK_DELAYRAND > 1.0f)
        SOAK_DELAYRAND = 0.0f;

    if (gGameMode == eGameMode_Game) {
        DECOMP_FORCEVREGS(0);
    }

    if (gGameState == 8) {
        DECOMP_FORCEVREGS(0);
    }

    static xTWEAKABLE S32 num_nextKeyPress = 12;
    static xTWEAKABLE S32 num_nextAnalogMovement = 10;

    static S32 cnt_nextKeyPress = num_nextKeyPress;
    static S32 cnt_nextAnalogMovement = num_nextAnalogMovement;

    cnt_nextKeyPress--;
    cnt_nextAnalogMovement--;

    if (cnt_nextAnalogMovement < 0) {
        cnt_nextAnalogMovement = num_nextAnalogMovement;

        savedAnalog1.x = xrand_RandomRange(-127, 127);
        savedAnalog1.y = xrand_RandomRange(-127, 127);
    }

    if (cnt_nextKeyPress > 0) {
        return;
    }
    cnt_nextKeyPress = num_nextKeyPress;

    S32 actionTable[MASHER_ACTION_COUNT] = {
        k_XPAD_A,
        k_XPAD_B,
        k_XPAD_C,
        k_XPAD_D,
        k_XPAD_E,
        k_XPAD_F,
        k_XPAD_L1,
        k_XPAD_L2,
        k_XPAD_L3,
        k_XPAD_R1,
        k_XPAD_R2,
        k_XPAD_R3,
        k_XPAD_SELECT,
        k_XPAD_START,
        k_XPAD_UP,
        k_XPAD_DOWN,
        k_XPAD_RIGHT,
        k_XPAD_LEFT
    };
    char* strz_action[MASHER_ACTION_COUNT] = {
        "k_XPAD_A",
        "k_XPAD_B",
        "k_XPAD_C",
        "k_XPAD_D",
        "k_XPAD_E",
        "k_XPAD_F",
        "k_XPAD_L1",
        "k_XPAD_L2",
        "k_XPAD_L3",
        "k_XPAD_R1",
        "k_XPAD_R2",
        "k_XPAD_R3",
        "k_XPAD_SELECT",
        "k_XPAD_START",
        "k_XPAD_UP",
        "k_XPAD_DOWN",
        "k_XPAD_RIGHT",
        "k_XPAD_LEFT"
    };
    static F32 weightTable[MASHER_ACTION_COUNT] = {
        100.0f,
        100.0f,
        10.0f,
        70.0f,
        1.0f,
        1.0f,
        15.0f,
        22.0f,
        31.0f,
        11.0f,
        2.0f,
        6.0f,
        5.0f,
        5.0f,
        75.0f,
        75.0f,
        50.0f,
        50.0f
    };

    S32 action = xUtil_choose(actionTable, MASHER_ACTION_COUNT, weightTable);

    superSoakExtraPadOnInput = 0;
    superSoakExtraPadPressInput = 0;

    static S32 needNormalize = TRUE;
    static S64 tym_last = 0;
    if (needNormalize) {
        needNormalize = FALSE;

        tym_last = iTimeGet();

        F32 sum = 0.0f;
        for (S32 i = 0; i < MASHER_ACTION_COUNT; i++) {
            sum += weightTable[i];
        }
        xASSERT_L(4631, sum>0.0f);
        for (S32 i = 0; i < MASHER_ACTION_COUNT; i++) {
            weightTable[i] /= sum;
        }
    }

    S32 idx_name = -1;
    for (S32 i = 0; i < MASHER_ACTION_COUNT; i++) {
        if (action != actionTable[i])
            continue;
        idx_name = i;
        break;
    }

    static S32 enableLogging = TRUE;
    if (enableLogging) {
        S64 elap;
        S64 tym = iTimeGet();
        if (tym < tym_last)
            elap = tym + (0xFFFFFFFF - tym_last);
        else
            elap = tym - tym_last;
        tym_last = tym;

        iprintf("MenuMash: {Game: %fs xTime: %.5f Elap: %.5f} KeyPress 0x%08X ('%s')\n",
                iTimeGetGame(), iTimeDiffSec(tym), iTimeDiffSec(elap), action, idx_name < 0 ? "??" : strz_action[idx_name]);
    }

    superSoakExtraPadPressInput = action;
}

#define MAX_LOOPED_SOUNDS 256 // GUESSED NAME

static void DoTheAudioAnnihilator(F32 dt)
{
    static S32 numLooped = 0;
    if (!enableAudioAnnihilator && !numLooped) {
        return;
    }
    struct loopedSound
    {
        xSndHandle sndHandle;
        F32 stopTime;
        bool streamed;
    };
    static loopedSound looped[MAX_LOOPED_SOUNDS];
    if (!gSceneFrameCount) {
        numLooped = 0;
    }

    for (S32 i = 0; i < numLooped; i++) {
        if (looped[i].stopTime <= iTimeGetGame() || !enableAudioAnnihilator) {
            if (looped[i].streamed) {
                iprintf("Stopping streamed sound\n");
            }
            xSndMgrStop(looped[i].sndHandle);
            looped[i] = looped[--numLooped];
            i--;
        }
    }

    if (!enableAudioAnnihilator) {
        return;
    }

    if (SOAK_DELAY < 10.0f)
        SOAK_DELAY = 30.0f;
    if (SOAK_DELAYRAND > 1.0f)
        SOAK_DELAYRAND = 0.0f;

    static F32 num_nextPlayFixed = 0.001f;
    static F32 num_nextPlayRand = 0.001f;
    static S32 num_nextEcho = 33;

    static S32 cnt_nextPlay = -1;
    static S32 cnt_nextEcho = -1;

    if (cnt_nextEcho < 0) {
        cnt_nextEcho = num_nextEcho;

        static S32 echo_on = TRUE;
        echo_on = !echo_on;
        if (echo_on)
            xSndMgrSetEffect(xSndEffect_CAVE);
        else
            xSndMgrSetEffect(xSndEffect_NONE);
    }

    static F32 remainingTime = 0.0f;
    remainingTime += dt;

    while (remainingTime > 0.0f) {
        F32 nextSoundTime = num_nextPlayRand * xurand() + num_nextPlayFixed;
        remainingTime -= nextSoundTime;
        DECOMP_FORCEVREGS(nextSoundTime);
        S32 cnt_soundGroups = xSTAssetCountByType('SGRP');
        S32 idx_toPlay = rand() % cnt_soundGroups;

        U32 size;
        void* asset = xSTFindAssetByType('SGRP', idx_toPlay, &size);
        if (!asset) {
            return;
        }

        xSndGroupHandle groupHandle = (xSndGroupHandle)asset;
        static xVec3 pos_sound = g_O3;
        static xVec3 vel_sound = g_O3;

        static xTWEAKABLE S32 moveAndOrbit = TRUE;
        if (moveAndOrbit) {
            static F32 cycle = 0.0f;
            cycle += 1.0f / 60.0f;
            cycle = xfmod(cycle, 1.0f);

            F32 ang = 2.0f * M_PI * cycle - M_PI;
            F32 cv = icos(ang);
            F32 sv = isin(ang);

            static xTWEAKABLE F32 rad_orbitBase = 500.0f;
            static xTWEAKABLE F32 height = 10.0f;
            static xTWEAKABLE S32 doDebugDraw = TRUE;

            static xVec3 pos_plyrLast = g_O3;
            vel_sound.Sub(*xEntGetPos(CURPLAYERS[0]), pos_plyrLast);
            pos_plyrLast = *xEntGetPos(CURPLAYERS[0]);

            F32 rad_orbit = rad_orbitBase * cv;
            pos_sound = *xEntGetPos(CURPLAYERS[0]);
            pos_sound.AddScale(g_X3, cv * rad_orbit);
            pos_sound.AddScale(g_Z3, sv * rad_orbit);
            pos_sound.AddScale(g_Y3, cv * height);

            if (doDebugDraw) {
                xDrawSetColor(g_FORESTGREEN);
                xDrawLine(xEntGetPos(CURPLAYERS[0]), &pos_sound);
                xDrawArrow(xEntGetPos(CURPLAYERS[0]), &vel_sound, false, 1.0f);
            }
        }

        xSndHandle sndH = xSndMgrPlay(groupHandle, 0, &pos_sound, &vel_sound);

        if (sndH != XSNDMGR_INVALID_SND_HANDLE && (xSndMgrIsLooping(sndH) || xSndMgrIsStreamed(sndH))) {
            if (numLooped < MAX_LOOPED_SOUNDS) {
                looped[numLooped].streamed = xSndMgrIsStreamed(sndH);
                looped[numLooped].sndHandle = sndH;
                looped[numLooped].stopTime = iTimeGetGame() + 3.0f + 60.0f * xrand_RandomFloat();
                numLooped++;
            }
        }
    }
}

static void zGameSndInitListener()
{
    xMat4x3 playerMat = globals.cam->mat;

    S32 NumberOfPlayers = CURPLAYERS.size();
    S32 NumberOfHumanPlayers = 0;
    S32 HumanPlayerNumber = 0;
    for (S32 i = 0; i < NumberOfPlayers; i++) {
        if (CURPLAYERS[i]->Get_humanPlayer()) {
            HumanPlayerNumber = i;
            NumberOfHumanPlayers++;
        }
    }

    if (NumberOfHumanPlayers == 0) {
        xVec3 max, min;

        xMat4x3* curPlayerMat = xEntGetFrame(CURPLAYERS[0]);
        xVec3Copy(&max, &curPlayerMat->pos);
        xVec3Copy(&min, &curPlayerMat->pos);

        for (S32 i = 0; i < NumberOfPlayers; i++) {
            curPlayerMat = xEntGetFrame(CURPLAYERS[i]);

            if (curPlayerMat->pos.x > max.x)
                max.x = curPlayerMat->pos.x;
            if (curPlayerMat->pos.y > max.y)
                max.y = curPlayerMat->pos.y;
            if (xEntGetFrame(CURPLAYERS[i])->pos.z > max.z)
                max.z = curPlayerMat->pos.z;

            if (curPlayerMat->pos.x < min.x)
                min.x = curPlayerMat->pos.x;
            if (curPlayerMat->pos.y < min.y)
                min.y = curPlayerMat->pos.y;
            if (curPlayerMat->pos.z < min.z)
                min.z = curPlayerMat->pos.z;
        }

        playerMat.pos.x = (max.x - min.x) / 2.0f + min.x;
        playerMat.pos.y = (max.y - min.y) / 2.0f + min.y;
        playerMat.pos.z = (max.z - min.z) / 2.0f + min.z;
    } else {
        xVec3 max, min;

        xMat4x3* curPlayerMat = xEntGetFrame(CURPLAYERS[HumanPlayerNumber]);
        xVec3Copy(&max, &curPlayerMat->pos);
        xVec3Copy(&min, &curPlayerMat->pos);

        for (S32 i = 0; i < NumberOfPlayers; i++) {
            if (!CURPLAYERS[i]->Get_humanPlayer())
                continue;

            curPlayerMat = xEntGetFrame(CURPLAYERS[i]);

            if (curPlayerMat->pos.x > max.x)
                max.x = curPlayerMat->pos.x;
            if (curPlayerMat->pos.y > max.y)
                max.y = curPlayerMat->pos.y;
            if (xEntGetFrame(CURPLAYERS[i])->pos.z > max.z)
                max.z = curPlayerMat->pos.z;

            if (curPlayerMat->pos.x < min.x)
                min.x = curPlayerMat->pos.x;
            if (curPlayerMat->pos.y < min.y)
                min.y = curPlayerMat->pos.y;
            if (curPlayerMat->pos.z < min.z)
                min.z = curPlayerMat->pos.z;
        }

        playerMat.pos.x = (max.x - min.x) / 2.0f + min.x;
        playerMat.pos.y = (max.y - min.y) / 2.0f + min.y;
        playerMat.pos.z = (max.z - min.z) / 2.0f + min.z;
    }

    xSndSetListenerData(xSndListener_PLAYER, &playerMat, xVec3::m_Null);

    xSndSetListenerData(xSndListener_CAMERA, &globals.cam->mat, xVec3::m_Null);

    xSndMgrSetListenerSpringType(eListenerSpringType_None);
}

static void zGameSndListenerUpdate(F32 dt)
{
    xMat4x3 playerMat = *xEntGetFrame(CURPLAYERS[0]);
    xVec3 playerVel;
    xMat4x3 cameraMat = globals.cam->mat;

    S32 NumberOfHumanPlayers = 0;
    S32 HumanPlayerNumber = 0;
    for (S32 i = 0; i < CURPLAYERS.size(); i++) {
        if (CURPLAYERS[i]->Get_humanPlayer()) {
            HumanPlayerNumber = i;
            NumberOfHumanPlayers++;
        }
    }

    if (NumberOfHumanPlayers == 1) {
        playerMat.pos = xEntGetFrame(CURPLAYERS[HumanPlayerNumber])->pos;

        if (!xfeq0(dt)) {
            playerVel.ScaleDiff(CURPLAYERS[HumanPlayerNumber]->frame->mat.pos, CURPLAYERS[0]->frame->oldmat.pos, 1.0f / sTimeElapsed);
        } else {
            playerVel.assign(0.0f);
        }
    } else {
        xVec3 camLookAt = zCamLookPlayer();
        xVec3 camPos = globals.cam->mat.pos;

        F32 cameraPlayerBias = zCamGetCameraPlayerAudioBias();

        xVec3 playerLisPos = xVec3::m_Null;
        playerLisPos.Lerp(camLookAt, camPos, cameraPlayerBias);

        if (playerLisPos != xVec3::m_Null) {
            playerMat.pos = playerLisPos;
        }

        if (!xfeq0(dt)) {
            xVec3 player0Vel, player1Vel;
            player0Vel.ScaleDiff(CURPLAYERS[0]->frame->mat.pos, CURPLAYERS[0]->frame->oldmat.pos, 1.0f / sTimeElapsed);
            player1Vel.ScaleDiff(CURPLAYERS[1]->frame->mat.pos, CURPLAYERS[1]->frame->oldmat.pos, 1.0f / sTimeElapsed);

            playerVel = player0Vel; playerVel += player1Vel; playerVel *= 0.5f;
        } else {
            playerVel.assign(0.0f);
        }
    }

    playerMat.right = cameraMat.right;
    playerMat.up = cameraMat.up;
    playerMat.at = cameraMat.at;

    xSndSetListenerData(xSndListener_PLAYER, &playerMat, playerVel);

    xSndSetListenerData(xSndListener_CAMERA, &globals.cam->mat, playerVel);

    static S32 PrevHumanPlayerNumber = HumanPlayerNumber;
    if (zCamIsChangingFocus() || PrevHumanPlayerNumber != HumanPlayerNumber) {
        xSndMgrSetListenerSpringType(eListenerSpringType_Soft);
        PrevHumanPlayerNumber = HumanPlayerNumber;
    } else {
        xSndMgrSetListenerSpringType(eListenerSpringType_None);
    }
}
