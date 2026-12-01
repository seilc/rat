#include "xCommon.h"
#include "zMain.h"

// UNUSED: needed to match (speculative code)
static char* ISG_GC_GAMENAME = "GICE";

#include "iAsync.h"
#include "iCamera.h"
#include "iDebug.h"
#include "iDebugLink.h"
#include "iEnv.h"
#include "iFile.h"
#include "iFMV.h"
#include "iPad.h"
#include "iSnd.h"
#include "iSystem.h"
#include "iTime.h"
#include "iTRC.h"
#include "xColor.h"
#include "xDebug.h"
#include "xEnt.h"
#include "xEntBoulder.h"
#include "xEntMotion.h"
#include "xFile.h"
#include "xFont.h"
#include "xFXHighDynamicRange.h"
#include "xHud.h"
#include "xIni.h"
#include "xMemMgr.h"
#include "xMemory.h"
#include "xModel.h"
#include "xOutputMgr.h"
#include "xPad.h"
#include "xParMgr.h"
#include "xParticleBatch.h"
#include "xPlaybackStruct.h"
#include "xProjectedTexture.h"
#include "xQuickCull.h"
#include "xRand.h"
#include "xRegionSupport.h"
#include "xRenderBuffer.h"
#include "xRenderState.h"
#include "xsavegame.h"
#include "xScrFx.h"
#include "xserializer.h"
#include "xShadowSimple.h"
#include "xSnd.h"
#include "xSndMgr.h"
#include "xstransvc.h"
#include "xString.h"
#include "xSubTitles.h"
#include "xTextAsset.h"
#include "xTRC.h"
#include "xutil.h"
#include "zAssetTypes.h"
#include "zAsync.h"
#include "zCameraTweak.h"
#include "zCheat.h"
#include "zCineFX.h"
#include "zCombatSystem.h"
#include "zCommonPlayer.h"
#include "zComponentTypes.h"
#include "zConfiguration.h"
#include "zDispatcher.h"
#include "zEconomics.h"
#include "zEnt.h"
#include "zEntTrigger.h"
#include "zExplosion.h"
#include "zFMV.h"
#include "zGame.h"
#include "zGameState.h"
#include "zGlobals.h"
#include "zHud.h"
#include "zLoadingScreen.h"
#include "zMenu.h"
#include "zMiniGameManager.h"
#include "zMiniME.h"
#include "zModuleMgr.h"
#include "zNPCManager.h"
#include "zNPCMgr.h"
#include "zPad.h"
#include "zParCmd.h"
#include "zScene.h"
#include "zShrapnel.h"
#include "zSplash.h"
#include "zTalkBox.h"
#include "zTimer.h"
#include "zUICustomLevelManager.h"
#include "zUICustomWireframe.h"
#include "zUIIncredibles.h"
#include "zVar.h"

#include "decomp.h"

#include <ctype.h>
#include <rwcore.h>
#include <stdio.h>
#include <string.h>

F32 VBLANKS_PER_SEC = 60.0f;
F32 SECS_PER_VBLANK = 1.0f / VBLANKS_PER_SEC;
U32 FB_XRES = 640;
U32 FB_YRES = 480;
U32 FB_DEPTH = 24;
U32 SCENE_ID_MNU_INGAME;
U32 SCENE_ID_MNU_START;
S32 GCN_DEMO_PARAM;
eGameVidMode gVidMode;
zGlobals globals;
xGlobals* xglobals = &globals;
F32 ShortbreadCookieJar;

#if DEBUG
#define BUILD_NUMBER 129
#else
#define BUILD_NUMBER 135
#endif

#define PLAYBACK_BUFFER_KB 422

enum eStartupErrors
{
    eNoError,
    eNoFormat,
    eDamagedCard,
    eWrongDevice,
    eNoCards,
    eCorruptFile,
    eMaxSaveFiles,
    eNoController
};

static S32 sShowMenuOnBoot = TRUE;
static st_SERIAL_PERCID_SIZE g_xser_sizeinfo[] = {
    { 'PLYR', 0x148 },
    { 0, 0 }
};

#if DEBUG || RELEASE
S32 gDrawInvisibleWalls;
#endif

static void zMainOutputMgrSetup();
static void zMainInitGlobals();
static void zMainParseINIGlobals(xIniFile* ini);
static void zMainRegisterDebugModeCallbacks();
static void zMainMemLvlChkCB();
static void zMainLoop();
static void zMainReadINI(const char* iniName);
static void zMainMemCardQueryPost(S32 bytesNeeded, S32 availOnDisk, S32 neededFiles, S32 showMsg); // UNUSED
#if RELEASE
static void zMainReadMemReserveINI(const char* iniName);
#endif
static void zMainLoadFontHIP();

void zMainSetPAL()
{
    gVidMode = eGameVidModePAL;
}

void zMainSetNTSC()
{
    gVidMode = eGameVidModeNTSC;
}

namespace {

enum
{
    gMaxCountryCodes = 4
};

S32 gCountryCodeCount;
char gCountryCodes[gMaxCountryCodes][3];

inline void set_rect_vert(RwIm2DVertex& vert, F32 x, F32 y, F32 z, F32 u, F32 v, F32 rcz)
{
    RwIm2DVertexSetScreenX(&vert, x);
    RwIm2DVertexSetScreenY(&vert, y);
    RwIm2DVertexSetScreenZ(&vert, z);
    RwIm2DVertexSetRecipCameraZ(&vert, rcz);
    RwIm2DVertexSetU(&vert, u, rcz);
    RwIm2DVertexSetV(&vert, v, rcz);
    RwIm2DVertexSetIntRGBA(&vert, 255, 255, 255, 255);
}

inline void set_rect_verts(RwIm2DVertex* vert, F32 x, F32 y, F32 w, F32 h, F32 z, F32 ooz)
{
    set_rect_vert(vert[0], x, y, z, 0.0f, 0.0f, ooz);
    set_rect_vert(vert[1], x, y + h, z, 0.0f, 1.0f, ooz);
    set_rect_vert(vert[2], x + w, y, z, 1.0f, 0.0f, ooz);
    set_rect_vert(vert[3], x + w, y + h, z, 1.0f, 1.0f, ooz);
}

void render_rect(const basic_rect<F32>& bounds)
{
    if (bounds.empty()) return;
    RwReal z = RwIm2DGetNearScreenZ();
    if (xabs(z) <= EPSILON) {
        z = (z >= 0.0f) ? EPSILON : -EPSILON;
    }
    F32 cooz = 1.0f / z;
    RwIm2DVertex vert[4];
    set_rect_verts(vert, bounds.x, bounds.y, bounds.w, bounds.h, z, cooz);
    RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, vert, 4);
}

void zMainLanguageSelectionINI(xIniFile* ini)
{
    const char* _buf;
    S32 index = 0;
    _buf = xIniGetString(ini, "LanguageSetting", "", index);
    while (index > 0) {
        xASSERT_L(345, gCountryCodeCount <= gMaxCountryCodes);
        gCountryCodes[gCountryCodeCount][0] = _buf[0];
        gCountryCodes[gCountryCodeCount][1] = _buf[1];
        gCountryCodes[gCountryCodeCount][2] = '\0';
        xSTAddToDiscLanguageConfig(xRegionString(gCountryCodes[gCountryCodeCount]));
        gCountryCodeCount++;
        _buf = xIniGetString(ini, "LanguageSetting", "", index);
    }
}

void zMainLanguageSelection()
{
    F32 flagXRES = FB_XRES;
    F32 flagWidth = 0.226f * flagXRES;
    F32 flagSpacingX = 0.05f * flagXRES;
    F32 flagSpacingY = 0.05f * FB_YRES;
    F32 flagHeight = 0.6f * flagWidth;
    F32 flagStartX = 0.5f * (FB_XRES - 2.0f * (flagWidth + flagSpacingX));
    F32 flagStartY = FB_YRES / 2.0f - (flagHeight + flagSpacingY);
    bool pressedXAfterRemove = true;
    bool ignoreNextRelease = false;
    if (gCountryCodeCount == 0) return;

    if (gCountryCodeCount == 1) {
        xSTSetLocalizationCode(gCountryCodes[0]);
        return;
    }

    S32 memBaseIdx = xMemPushBase();
    zSceneLoadPackFile(IDTAG('M','N','L','S'), XST_OPTS_HIP, false);

    iSndInitSceneLoaded();
    xSndMgrSceneInit();

    RwTexture* textures[gMaxCountryCodes][2];
    S32 highlighted = 0;
    const char* defaultRegion = xRegionCode(xSTGetLocalizationEnum());
    for (S32 i = 0; i < gCountryCodeCount; i++) {
        U32 countryHash = xStrHash(gCountryCodes[i]);
        textures[i][0] = (RwTexture*)xSTFindAsset(countryHash, NULL);
        xASSERT_FMT_L(393, textures[i][0], "Texture asset %s missing", gCountryCodes[i]);
        textures[i][1] = (RwTexture*)xSTFindAsset(xStrHashCat(countryHash, "_active"), NULL);
        // BUG: tests textures[i][0], not textures[i][1]
        xASSERT_FMT_L(395, textures[i][0], "Texture asset %s_active missing", gCountryCodes[i]);
        if (stricmp(defaultRegion, gCountryCodes[i]) == 0) {
            highlighted = i;
        }
    }

    RwTexture* texture;
    RwRaster* background = NULL;
    texture = (RwTexture*)xSTFindAsset(xStrHash("background"), NULL);
    if (texture) {
        background = RwTextureGetRaster(texture);
    }

    RwRaster* noController = NULL;

    iTime prevTime = iTimeGet();
    F32 dt = 0.0f, flashTimer = -0.258f;
    bool pressedA = false;
    bool pressedStart = false;
    bool pressedUp = false;
    bool pressedDown = false;
    bool pressedLeft = false;
    bool pressedRight = false;
    bool exitingFMV = false;
    static F32 sAttractMode_timer = DEBUG ? 5.0f : 45.0f;

    RwCamera* cam = iCameraCreate(FB_XRES, FB_YRES, 0);
    RwRGBA bg = { 0, 0, 0, 0 };
    do {
        xPadUpdateAllPads(dt);

        RwCameraClear(cam, &bg, rwCAMERACLEARIMAGE | rwCAMERACLEARZ | rwCAMERACLEARSTENCIL);
        RwCameraBeginUpdateWrapper(cam);

        RwRenderStateSet(rwRENDERSTATECULLMODE, (void*)rwCULLMODECULLNONE);

        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, background);

        basic_rect<F32> bounds;
        bounds.x = 0.0f;
        bounds.y = 0.0f;
        bounds.w = FB_XRES;
        bounds.h = FB_YRES;
        render_rect(bounds);

        pressedA = false;
        pressedStart = false;
        pressedUp = false;
        pressedDown = false;
        pressedLeft = false;
        pressedRight = false;
        bool FMVinput = false;
        S32 startidx = 0;
        S32 port = -1;
        while (xTRCPadFindFirst(startidx, TRC_PadInserted)) {
            port = xTRCPadGetPadPort(startidx);
            if (exitingFMV) {
                if (mPad[port].on) {
                    FMVinput = true;
                }
            } else {
                if (mPad[port].pressed & k_XPAD_A)
                    pressedA = true;
                if (mPad[port].pressed & k_XPAD_START)
                    pressedStart = true;
                if (mPad[port].pressed & k_XPAD_UP)
                    pressedUp = true;
                else if (mPad[port].pressed & k_XPAD_DOWN)
                    pressedDown = true;
                if (mPad[port].pressed & k_XPAD_LEFT)
                    pressedLeft = true;
                else if (mPad[port].pressed & k_XPAD_RIGHT)
                    pressedRight = true;
                if (pressedA || pressedStart || pressedUp || pressedDown || pressedLeft || pressedRight) break;
            }
            startidx++;
        }

        bool noPad = false;
        if (startidx == -1 && port == -1) {
            noPad = true;
        }

        if (!FMVinput) {
            exitingFMV = false;
        }

        if (pressedLeft || pressedRight) {
            if ((highlighted ^ 1) < gCountryCodeCount)
                highlighted ^= 1;
        }
        else if (pressedUp || pressedDown) {
            if ((highlighted ^ 2) < gCountryCodeCount) {
                highlighted ^= 2;
            }
        }

        for (S32 i = 0; i < gCountryCodeCount; i++) {
            RwRaster* raster = RwTextureGetRaster(textures[i][i == highlighted]);
            RwRenderStateSet(rwRENDERSTATETEXTURERASTER, raster);

            F32 flagX = flagStartX + (i % 2) * (flagSpacingX + flagWidth);
            F32 flayY = flagStartY + (i / 2) * (flagSpacingY + flagHeight);
            basic_rect<F32> bounds;
            bounds.x = flagX;
            bounds.x += (bounds.x >= FB_XRES / 2.0f) ? 0.5f * flagWidth : 0.3f * -flagWidth;
            bounds.y = flayY;
            bounds.w = flagWidth;
            bounds.h = flagHeight;

            render_rect(bounds);
        }

        RwIm3DEnd();
        RwCameraEndUpdate(cam);
        RwCameraShowRaster(cam, NULL, 1);
        xSndMgrUpdate(0.0f);
        iTime time = iTimeGet();
        dt = iTimeDiffSec(prevTime, time);
        sAttractMode_timer -= dt;
        if (sAttractMode_timer < 0.0f) {
            xCamScreen local_screen;
            globals.screen = &local_screen;
            globals.screen->create(FB_XRES, FB_YRES);

            zFMVPlay(zFMVFileGetName(eFMVFile_AttractMode1), -1, 0.1f, 0, true, false, true);

            exitingFMV = true;
            globals.screen->destroy();

            sAttractMode_timer = DEBUG ? 5.0f : 45.0f;

            time = iTimeGet();
        }
        prevTime = time;
    } while (!pressedStart && !pressedA);

    xSndMgrUpdate(0.0f);
    xSTSetLocalizationCode(gCountryCodes[highlighted]);
    xSTUnLoadSceneMany(IDTAG('M','N','L','S'), 1);
    xSndMgrSceneExit();
    S32 new_memBaseIdx = xMemPopBase(0);
    xVALIDATE_L(616, new_memBaseIdx== memBaseIdx);
}

} // namespace

void main(S32 argc, char** argv)
{
    U32 options;
    const char* ini;

    zMainInitGlobals();
    zCheatInit();

    options = 0;
    ini = "RATS.INI";

    options = 4;
    iprintf("\n Program arguments %d ", argc);

    for (S32 i = 1; i < argc; i++) {
        const char* arg = argv[i];

        iprintf("\n Program argument %d: %s", i, arg);
        if (xMemicmp(arg, "-launcher=", 10) == 0) {
            globals.fromLauncher = true;
            strcpy(globals.fromLauncherUser, arg + 10);
            iprintf("\n Launcher detected; user=%s\n", arg + 10);
        } else if (xMemicmp(arg, "-ini=", 5) == 0) {
            ini = arg + 5;
        }
    }

    xrand_RandomInit();

    iSystemInit(options);

    zMainOutputMgrSetup();

    iFMVSystemInit();

    xMemRegisterBaseNotifyFunc(zMainMemLvlChkCB);

    var_init();

    zMainReadINI(ini);

#if RELEASE
    zMainReadMemReserveINI("gcmemreserve.ini");
#endif

    iSystemInitGraphics();

#if DEBUG || RELEASE
    zMainRegisterDebugModeCallbacks();
#endif

    xOutInfo(__FILE__, "sizeof(xEnt)      =%d\n", sizeof(xEnt));
    xOutInfo(__FILE__, "sizeof(xEntCollis)=%d\n", sizeof(xEntCollis));
    xOutInfo(__FILE__, "sizeof(xEntFrame) =%d\n", sizeof(xEntFrame));

    xUtilStartup();

    xSerialStartup(200, g_xser_sizeinfo);

    if (IsPS2Demo()) {
        globals.option_vibration_p1 = 0;
    }

    zDispatcher_Startup();

    zAssetStartup();

    zModule::Mgr_Startup();
    zMiniGameManager::Startup();

    for (S32 j = 0; j < k_XPAD_MAX; j++)
        xPadEnable(j);

    iPadWaitForRevolution();

    if (!globals.showMenuOnBoot) {
        for (S32 i = 0; i < k_XPAD_MAX; i++) {
            if (xTRCPadGetPadStateIdx(i) == TRC_PadMissing)
                xTRCPadSetState(i, TRC_PadActive);
        }
    }

    zMainLanguageSelection();

    zMainLoadFontHIP();
    xfont::init();
    xRenderBufferInit();

#if !(DEBUG || RELEASE)
    iTime startFirstScreen = iTimeGet();

    zMainFirstScreen(1);
#endif

#if DEBUG || RELEASE
    if (globals.enableRealTimeUpdate) {
        iDebugLink::Allocate();
    }
#endif

    xSubTitlesInit();
    xSubTitlesSetSize(xScrFxLetterBoxGetSizeInScreenPercent());
    xScrFxInit();
    xFXHighDynamicRangeInit();

    zExplosion::startup();

    zSplashStartup();
    xProjectedTextureStartup();

#if DEBUG || RELEASE
    xDebugAssertStartup();

#if DEBUG
    DBStartup(DBML_DBG, NULL, NULL, NULL);
#else
    DBStartup(DBML_WARN, NULL, NULL, NULL);
#endif
#endif

    xParMgrInit();
    zParCmdInit();

    iEnvStartup();

    zCameraTweakGlobal_Init();

    if (!IsPS2Demo()) {
        xSGStartup();
    }

    xDebugTimestampScreen();

    zHud::hud_system::instance().Startup();

#if !RELEASE
    if (!IsPS2Demo() && sShowMenuOnBoot) {
        zMainMemCardSpaceQuery();
    }
#endif

    zShrapnel_GameInit();
    zCineFXStartup();

    zComponentTypes_Startup();

    zNPCMgr_Startup();
    zNPCManagerStartup();

    zCombatSystemInit();

    xModelInitOnce();

#if !(DEBUG || RELEASE)
    while (iTimeDiffSec(startFirstScreen, iTimeGet()) < 5.0f) {}
#endif

#if DEBUG
    xDebugReportLoadStats("startup time so far", 2);
#endif

    if (IsPS2Demo() && (xglobals->PS2demo->play_mode == 1 || xglobals->PS2demo->play_mode == 2)) {
        xCamScreen local_screen;
        globals.screen = &local_screen;
        globals.screen->create(FB_XRES, FB_YRES);

        zFMVPlay(zFMVFileGetName(eFMVFile_AttractMode1), -1, 0.1f, 0, true, false, true);

        globals.screen->destroy();

        S32 port = -1;
        xTRCPadGetPadPort(port, TRC_PadInserted);
        xASSERT_L(1058, port > -1 && port < k_XPAD_MAX);

        if (!mPad[port].on) {
            xglobals->PS2demo->exit_code = SCE_DEMO_ENDREASON_ATTRACT_COMPLETE;
            goto shutdown;
        }
    }

    zPadsInit();

    zUIIncrediblesStartup();

#if DEBUG || RELEASE
    if (globals.PlaybackMode) {
        S32 secs = PLAYBACK_BUFFER_KB * 1024 / sizeof(PlaybackStruct) * 2 * SECS_PER_VBLANK;
        iprintf("### Allocating %d KB playback buffers, you have %2d:%2d of playback time\n", PLAYBACK_BUFFER_KB,
                secs / 60, secs % 60);

        for (S32 i = 0; i < 4; i++) {
            globals.PlaybackFrames[i].PlaybackBuf = (PlaybackStruct*)RwMallocL(PLAYBACK_BUFFER_KB * 1024,
                                                                               rwMEMHINTDUR_NADURATION, 1117);
            xASSERT_FMT_L(1121, ( globals.PlaybackFrames[i].PlaybackBuf != NULL ),
                          "Can't allocate %d KB for playback buffer", PLAYBACK_BUFFER_KB);
            memset(globals.PlaybackFrames[i].PlaybackBuf, 0, PLAYBACK_BUFFER_KB * 1024);
            globals.PlaybackFrames[i].PlaybackCur = globals.PlaybackFrames[i].PlaybackBuf;
            globals.PlaybackFrames[i].PlaybackEnd =
                globals.PlaybackFrames[i].PlaybackBuf + PLAYBACK_BUFFER_KB * 1024 / sizeof(PlaybackStruct);
        }
    }
#endif

    zMainLoop();

shutdown:
    zHud::hud_system::instance().Shutdown();

    zNPCMgr_Shutdown();
    zNPCManagerShutdown();
    zModule::Mgr_Shutdown();

    zComponentTypes_Shutdown();

    zCineFXShutdown();

    zCineFXShutdown();

    xProjectedTextureShutdown();

    zAssetShutdown();

    zDispatcher_Shutdown();

    if (!IsPS2Demo()) {
        xSGShutdown();
    }

    xSerialShutdown();
    xUtilShutdown();

#if DEBUG || RELEASE
    xDebugAssertShutdown();

    DBShutdown();
#endif

    iSystemExit();
}

static void zMainOutputMgrSetup()
{
    xOutSetSev(xOutSevErr);

    xOutEnable("zMain.cpp");
    xOutEnable("zGame.cpp");
    xOutEnable("zMenu.cpp");
    xOutEnable("zScene.cpp");
    xOutEnable("PAD");
    xOutEnable("PACKER");
    xOutEnable("FONT");
    xOutEnable("FILE");
    xOutEnable("PAR");
    xOutEnable("ANIM");
    xOutEnable("COLLIS");
    xOutEnable("SOUND");
    xOutEnable("CAMERA");
    xOutEnable("ENV");
    xOutEnable("BSP");
    xOutEnable("HUD");
    xOutEnable("PLAYER");
    xOutEnable("ENT");
    xOutEnable("PLAT");
    xOutEnable("MOVP");
    xOutEnable("PICKUP");
    xOutEnable("EVENT");
    xOutEnable("MATH");
    xOutEnable("UTIL");
    xOutEnable("GRID");
    xOutEnable("GROUP");
    xOutEnable("SAVE");
    xOutEnable("GAME", xOutSevForce);
    xOutEnable("RyzMemData");
    xOutEnable("NPCSpawner");
    xOutEnable("NPCTypesModule");
    xOutEnable("NPCGoals");
    xOutEnable("NPCModes");
    xOutEnable("NPCManager");
    xOutEnable("PACKER", xOutSevWarn);

    xOutInfo(__FILE__, "xOutputMgr set up in %s at %f (%ld).\n", __FUNCTION__, iTimeDiffSec(iTimeGet()), iTimeGet());
}

static void zMainInitGlobals()
{
    globals.sceneFirst = 1;
    globals.timeMultiplier = 1.0f;
    globals.timeMultiplierTarget = 1.0f;

    xOutInfo(__FILE__, "globals inited in %s at %f (%ld).\n", __FUNCTION__, iTimeDiffSec(iTimeGet()), iTimeGet());
}

static void zMainParseINIGlobals(xIniFile* ini)
{
    xScrFxLetterBoxSetSize(xIniGetFloat(ini, "ScrFxLetterBoxSize", 0.0f));
    xScrFxLetterBoxSetAlpha(xIniGetInt(ini, "ScrFxLetterBoxAlpha", 255));

    globals.settings.TakeDamage = xIniGetInt(ini, "g.TakeDamage", 1);

#if DEBUG || RELEASE
    globals.settings.AccelScripts = xIniGetInt(ini, "g.AccelScripts", 0);
#endif

    globals.settings.DamageInvincibility = xIniGetFloat(ini, "g.DamageInvincibility", 5.0f);
    globals.settings.Gravity = xIniGetFloat(ini, "g.Gravity", 30.0f);
    globals.settings.CameraFOV = DEG2RAD(xIniGetFloat(ini, "g.CameraFOV", 75.0f));

    globals.noMovies = xIniGetInt(ini, "NoMovies", 0);

#if DEBUG || RELEASE
    gDrawInvisibleWalls = xIniGetInt(ini, "gDrawInvisibleWalls", gDrawInvisibleWalls);
#endif

    globals.option_vibration_p1 = xIniGetInt(ini, "option_vibration_p1", 0);

    globals.option_subtitles = xIniGetInt(ini, "option_subtitles", 0);

    GCN_DEMO_PARAM = xIniGetInt(ini, "GCNDemo", 0);

    if (GCN_DEMO_PARAM) {
        SCENE_ID_MNU_INGAME = IDTAG(xIniGetString(ini, "MNUD", "MNUD")[0], xIniGetString(ini, "MNUD", "MNUD")[1],
                                    xIniGetString(ini, "MNUD", "MNUD")[2], xIniGetString(ini, "MNUD", "MNUD")[3]);
    } else {
        SCENE_ID_MNU_INGAME = IDTAG(xIniGetString(ini, "MNUI", "MNUI")[0], xIniGetString(ini, "MNUI", "MNUI")[1],
                                    xIniGetString(ini, "MNUI", "MNUI")[2], xIniGetString(ini, "MNUI", "MNUI")[3]);
    }
    const char* SCENE_ID_MNU_START_TEXT = xIniGetString(ini, "MNUS", "MNUS");
    SCENE_ID_MNU_START = IDTAG(SCENE_ID_MNU_START_TEXT[0], SCENE_ID_MNU_START_TEXT[1], SCENE_ID_MNU_START_TEXT[2],
                               SCENE_ID_MNU_START_TEXT[3]);

    const char* videosys = xIniGetString(ini, "VideoSystem", "");

    if (strcmp(videosys, "PAL") == 0) {
        zMainSetPAL();
        iSystemGetWidthHeight(FB_XRES, FB_YRES, true);
        FB_DEPTH = 24;
        VBLANKS_PER_SEC = 50.0f;
        SECS_PER_VBLANK = 1.0f / VBLANKS_PER_SEC;
    } else {
        if (strcmp(videosys, "NTSC") != 0) {
            xFAIL_MSG_L(1477, "VideoSystem: VideoSystem not defined. NTSC used as default.");
        }
        zMainSetNTSC();
        iSystemGetWidthHeight(FB_XRES, FB_YRES, false);
        FB_DEPTH = 24;
        VBLANKS_PER_SEC = 60.0f;
        SECS_PER_VBLANK = 1.0f / VBLANKS_PER_SEC;
    }

    char DEFAULT_REGION_NTSC[3] = "US", DEFAULT_REGION_PAL[3] = "UK";
    const char* defaultregion = xIniGetString(ini, "DefaultRegion", "");
    if (!xRegionCodeIsValid(defaultregion)) {
        xASSERT_FMT_L(1494, *defaultregion == 0, "Region badly defined. Using US/UK as default.");
        if (strcmp(videosys, "PAL") == 0)
            defaultregion = DEFAULT_REGION_PAL;
        else
            defaultregion = DEFAULT_REGION_NTSC;
    }

    xSTSetLocalizationCode(defaultregion);
    xSTAddToDiscLanguageConfig(xRegionString(defaultregion));

    xtextbox::set_japanese_word_breaking(xSTGetLocalizationEnum() == eRegionJP);

    if (xSTGetLocalizationEnum() == eRegionKR || xSTGetLocalizationEnum() == eRegionNL || xSTGetLocalizationEnum() == eRegionJP) {
        globals.option_subtitles = 1;
    }
    SECS_PER_VBLANK = 1.0f / VBLANKS_PER_SEC;

    const char* iniString;
    S32 idx = 0;

    iniString = xIniGetString(ini, "ScenePlayerMapping", "", idx);
    while (idx > 0) {
        S32 playerCount;

        while (isspace(*iniString)) iniString++;
        U32 sceneTag = IDTAG(toupper(iniString[0]), toupper(iniString[1]), toupper(iniString[2]), toupper(iniString[3]));
        iniString += 4;
        zUIAddScene(sceneTag);

        playerCount = 0;
        while (playerCount < 4 && *iniString) {
            while (isspace(*iniString)) {
                iniString++;
            }
            U32 playerTag = IDTAG(toupper(iniString[0]), toupper(iniString[1]), toupper(iniString[2]), toupper(iniString[3]));
            zConfig_setScenePlayer_MapEntry(sceneTag, playerTag);
            playerCount++;
            iniString += 4;
        }
        iniString = xIniGetString(ini, "ScenePlayerMapping", "", idx);
    }
    zUIAllScenesAdded();

    ztalkbox::load_settings(*ini);

    sShowMenuOnBoot = xIniGetInt(ini, "ShowMenuOnBoot", 1);
    globals.showMenuOnBoot = sShowMenuOnBoot != 0;

    globals.asyncLoadingScreen = xIniGetInt(ini, "AsyncLoadingScreen", 1);
    globals.asyncLoadingFlags = xIniGetInt(ini, "AsyncLoadingFlags", 0);

    globals.skipAnimViewer = xIniGetInt(ini, "SkipAnimViewer", 1) != 0;

    globals.skipAsserts = xIniGetInt(ini, "SkipAsserts", 0) != 0;
    if (globals.fromLauncher) {
        globals.skipAsserts = false;
    }
    globals.demoType = (zGlobalDemoType)xIniGetInt(ini, "DemoType", 0);

#if !(DEBUG || RELEASE)
    globals.bAllowMasterCheats = xIniGetInt(ini, "AllowMasterCheats", 0) != 0;
#else
    globals.bAllowMasterCheats = true;
#endif

    globals.FlashWIP = xIniGetInt(ini, "FlashWIP", 0) != 0;

#if DEBUG || RELEASE
    strcpy(globals.startDebugMode, xIniGetString(ini, "DebugMode", ""));
    if (globals.startDebugMode[0]) {
        xDebugModeSetByName(globals.startDebugMode);
    }
    globals.minVSyncCnt = xIniGetInt(ini, "minVSyncCnt", 0);

    if (globals.minVSyncCnt == 0) {
        globals.minVSyncCnt = 1;
    }
#endif

    ShortbreadCookieJar = xIniGetFloat(ini, "ShortbreadCookieJar", 0.0f);

    globals.settings.AttractModeDuringGameplay = xIniGetInt(ini, "AttractModeDuringGameplay", 0);
}

static void zMainRegisterDebugModeCallbacks()
{
#if DEBUG || RELEASE
    xDebugModeAdd("DM_EVENT", zEventDebugModeCB);
    xDebugModeAdd("DM_TRIGGER", zEntTriggerDebugModeCB);
    xDebugModeAdd("DM_PARBATCH", xParticleBatchDebugCB);
#if DEBUG
    xDebugModeAdd("DM_TIMER", zTimerDebugModeCB);
    xDebugModeAdd("DM_SCENE", zSceneDebugModeCB);
    S32 DM_BOULDER = xDebugModeAdd("DM_BOULDER", xEntBoulderDebugModeCB);
    xEntBoulder_DebugID(DM_BOULDER);
    xDebugModeAdd("DM_QUICKCULL", xQuickCullDebugCB);
#endif
#endif
}

static void zMainMemLvlChkCB()
{
#if DEBUG || RELEASE
    if (xOutTrumps(__FILE__, xOutSevInfo) || xOutEnabled(__FILE__) && xOutGetSev() >= xOutSevInfo) { iprintf("-- xMemGetBase()=%d", xMemGetBase()); iprintf(" in %s in %s(%d)", __FUNCTION__, __FILE__, 1713); iprintf("\n"); }
#endif
    zSceneMemLvlChkCB();
}

static void zMainLoop()
{
    xTRACE_FUNCTION_TIME_L(1755, __FILE__);
    S32 loopMemBaseIdx = 0, new_memBaseIdx = 0;

    zMainShowProgressBar(10);

    zVarInit(zVarEntryTable);

    xMemPushBase();
    zSceneLoadPackFile(IDTAG('B','O','O','T'), XST_OPTS_HIP, false);

    zMainShowProgressBar(20);

    zSceneLoadPackFile(IDTAG('P','L','A','T'), XST_OPTS_HIP, true);

    if (IsPS2Demo()) {
        zSceneLoadPackFile("DEMO", XST_OPTS_HIP, true);
    }

    xShadowSimple_Init();

    zMainShowProgressBar(30);

    xMemPushBase();

    zMainShowProgressBar(40);

    zSceneLoadPackFile(SCENE_ID_MNU_INGAME, XST_OPTS_HIP, false);

    static U32 gameSceneID = IDTAG(globals.sceneStart[0], globals.sceneStart[1], globals.sceneStart[2],
                                   globals.sceneStart[3]);

    xMemPushBase();

    xTRCInitMessages();

    static U32 menuModeID = SCENE_ID_MNU_START;

    U32 newGameSceneID = gameSceneID;

    loopMemBaseIdx = xMemPushBase();

    zMainShowProgressBar(50);

    for (bool stop = false; !stop;) {
        xSerialWipeMainBuffer();

        if (sShowMenuOnBoot) {
            extern S32 sFirstBoot;

            bool showLoadingScreen = !sFirstBoot && globals.asyncLoadingScreen;
            if (showLoadingScreen) {
                gzAsyncSceneID = menuModeID;
                loadSceneID = menuModeID;

                zLoadingScreen screen;
                globals.InitializingLoadingScreen = true;
                zAsync::Init(&screen);
                zAsync::Allocate();
                globals.InitializingLoadingScreen = false;

                iAsyncStart(zAsync::RenderThread);
            }

            zMainShowProgressBar(60);

            zMenuInitLoad(menuModeID);

            zMainShowProgressBar(80);

            if (showLoadingScreen) {
                iAsyncTerminate();

                zAsync::Free();
            }

            zMainShowProgressBar(90);

            zMenuInitSetMode(menuModeID);
            zMenuSetup();

            S32 force_draw_black = FALSE;
            zMainShowProgressBar(100);

            newGameSceneID = zMenuLoop(force_draw_black);
            zMenuExit();
        } else {
            sShowMenuOnBoot = TRUE;

            globals.firstStartPressed = true;

            zGameModeSwitch(eGameMode_Game);
            zGameStateSwitch(0);
        }

        if (newGameSceneID == 0) {
            zVarNewGame();
            iTimeSetGame(0.0f);

            gameSceneID = IDTAG(globals.sceneStart[0], globals.sceneStart[1], globals.sceneStart[2],
                                globals.sceneStart[3]);
        } else {
            gameSceneID = newGameSceneID;

            iTimeSetGame(0.0f);
        }

        if (IsPS2Demo() && xglobals->PS2demo->quit) {
            break;
        }

        zGameInit(gameSceneID);

#if DEBUG || RELEASE
        if (globals.PlaybackMode >= 2) {
            for (S32 i = 0; i < CURPLAYERS.size(); i++) {
                U32 pbacksize;
                char pbfilename[128];
                sprintf(pbfilename, "%d%s", i, globals.PlaybackFile);
                if (iFileLoad(pbfilename, (U32*)globals.PlaybackFrames[i].PlaybackBuf, &pbacksize,
                              IFILE_READ | IFILE_HOST_IO)) {
                    globals.PlaybackFrames[i].PlaybackEnd =
                        (PlaybackStruct*)((U8*)globals.PlaybackFrames[i].PlaybackBuf + pbacksize);
                } else {
                    globals.PlaybackMode = 0;
                    xASSERT_FMT_L(2054, 0, "Playbackfile %s failed to load.", pbfilename);
                }
            }
        }
#endif

        iTRC_CHECK_L(2061);

        iprintf("entering zGameSetup\n");
        zGameSetup();

        iProfileClear(gameSceneID);

        iprintf("entering zGameLoop\n");
        zGameLoop();
        zGameExit();

        if (IsPS2Demo() && xglobals->PS2demo->quit) {
            break;
        }
    }

    new_memBaseIdx = xMemPopBase(-1);
    xVALIDATE_L(2086, new_memBaseIdx == loopMemBaseIdx);
}

static void zMainReadINI(const char* iniName)
{
    extern char gScreenDumpPath[];

    const char* str;
    void* buf;
    U32 size;

    buf = iFileLoad(iniName, NULL, &size);
    if (buf) {
        xIniFile* ini = xIniParse((char*)buf, size);
        zUIIncrediblesInitINI(ini);

        if ((str = xIniGetString(ini, "PATH", NULL))) {
            iFileSetPath(str);
        }
        if ((str = xIniGetString(ini, "BOOT", NULL))) {
            if (xStricmp(str, "soak") == 0) {
                gSoak = TRUE;
                strcpy(globals.sceneStart, allsoaklevels[0]);
                soaklevels = allsoaklevels;
            }
            else if (xStricmp(str, "audiomasher") == 0) {
                enableAudioAnnihilator = TRUE;
                gSoak = TRUE;
                strcpy(globals.sceneStart, allsoaklevels[0]);
                soaklevels = allsoaklevels;
            } else {
                U32 num_levels = xStrTokCount(str, " ,", NULL);

                soaklevels = (char**)RwMallocL((num_levels + 1) * sizeof(char*), rwMEMHINTDUR_NADURATION, 2156);

                char* tok = strtok((char*)str, " ,");
                S32 level_count = 0;
                while (tok) {
                    if (strlen(tok) == 4) {
                        soaklevels[level_count] = (char*)RwMallocL(strlen(tok) + 1, rwMEMHINTDUR_NADURATION, 2163);
                        strcpy(soaklevels[level_count], tok);
                        level_count++;
                    } else {
                        DBprintf(DBML_WARN, "boot filename %s is incorrect length (must be %d characters)\n", str, 4);
                    }
                    tok = strtok(NULL, " ,");
                }
                xASSERT_L(2175, level_count == (int)num_levels);

                soaklevels[num_levels] = NULL;
                strupr(soaklevels[0]);

                strcpy(globals.sceneStart, soaklevels[0]);
                if (level_count != 1) {
                    gSoak = TRUE;
                }
            }
        }

#if DEBUG || RELEASE
        globals.MemTrackingLvl = xIniGetInt(ini, "MemTrackingLvl", 0);

        globals.dumpCutscene = xIniGetInt(ini, "dumpCutscene", 0);
        globals.PlaybackMode = xIniGetInt(ini, "PlaybackMode", 0);
        const char* pbackfile = xIniGetString(ini, "PlaybackFile", "default.pbk");
        strcpy(globals.PlaybackFile, pbackfile);
        const char* screendumppath = xIniGetString(ini, "ScreenDumpPath", "");
        globals.PlaybackStartFrame = xIniGetInt(ini, "PlaybackStartFrame", 0);
        globals.PlaybackEndFrame = xIniGetInt(ini, "PlaybackEndFrame", 0);
        globals.PlaybackResolution = xIniGetInt(ini, "PlaybackResolution", 0);
        globals.PlaybackFlashDemo = xIniGetInt(ini, "PlaybackFlashDemo", 0) != 0;

        strcpy(gScreenDumpPath, screendumppath);
        U32 len = strlen(gScreenDumpPath);
        if (gScreenDumpPath[len - 1] != '/' && gScreenDumpPath[len - 1] != '\\') {
            gScreenDumpPath[len] = '\\';
            gScreenDumpPath[len + 1] = '\0';
        }

        iFileFixAbsolutePath(gScreenDumpPath);

        globals.ForceCutscene = xIniGetInt(ini, "ForceCutscene", 0);
        globals.skipAssertWithController = xIniGetInt(ini, "SkippableAssert", 0) != 0;
#endif

        strncpy(globals.profFunc[0], xIniGetString(ini, "ProfFuncTriangle", ""), sizeof(globals.profFunc[0])); globals.profFunc[0][sizeof(globals.profFunc[0]) - 1] = '\0';
        strncpy(globals.profFunc[1], xIniGetString(ini, "ProfFuncSquare", ""), sizeof(globals.profFunc[1])); globals.profFunc[1][sizeof(globals.profFunc[1]) - 1] = '\0';
        strncpy(globals.profFunc[2], xIniGetString(ini, "ProfFuncLeft", ""), sizeof(globals.profFunc[2])); globals.profFunc[2][sizeof(globals.profFunc[2]) - 1] = '\0';
        strncpy(globals.profFunc[3], xIniGetString(ini, "ProfFuncRight", ""), sizeof(globals.profFunc[3])); globals.profFunc[3][sizeof(globals.profFunc[3]) - 1] = '\0';
        strncpy(globals.profFunc[4], xIniGetString(ini, "ProfFuncUp", ""), sizeof(globals.profFunc[4])); globals.profFunc[4][sizeof(globals.profFunc[4]) - 1] = '\0';
        strncpy(globals.profFunc[5], xIniGetString(ini, "ProfFuncDown", ""), sizeof(globals.profFunc[5])); globals.profFunc[5][sizeof(globals.profFunc[5]) - 1] = '\0';

        xSndMgr_ParseINI(ini);

        globals.NoMusic = xIniGetInt(ini, "NoMusic", 0) != 0;
        globals.ForceMono = xIniGetInt(ini, "ForceMono", 0) != 0;
        if (globals.ForceMono)
            xSndSetMode(xSndMode_Mono);
        globals.NoCutscenes = xIniGetInt(ini, "NoCutscenes", 0) != 0;
        globals.NoPadCheck = xIniGetInt(ini, "NoPadCheck", 0) != 0;

        enableSuperSoaker = xIniGetInt(ini, "SuperSoaker", 0) != 0;
        enableAudioAnnihilator = xIniGetInt(ini, "AudioMasher", 0) != 0;
        enableMenuMasher = xIniGetInt(ini, "MenuMasher", 0) != 0;

        const char* watermark = xIniGetString(ini, "Watermark", NULL);
        if (watermark)
            strcpy(globals.watermark, watermark);
        globals.watermarkAlpha = xIniGetInt(ini, "WatermarkAlpha", 48);
        globals.watermarkSize = xIniGetFloat(ini, "WatermarkSize", 40.0f);

        zMainLanguageSelectionINI(ini);

        zMainParseINIGlobals(ini);

        zDispatcherParseINI(ini);

        zEconomics::Init(ini);

        globals.enableHelperAI = xIniGetInt(ini, "EnableHelperAI", 0) != 0;
        globals.enableHelperAIAttack = xIniGetInt(ini, "EnableHelperAIAttack", 1) != 0;

        globals.enableDebugControls = xIniGetInt(ini, "EnableDebugControls", (DEBUG || RELEASE) ? 1 : 0) != 0;

        globals.enableFriendlyFly = xIniGetInt(ini, "EnableFriendlyFly", (DEBUG || RELEASE) ? 1 : 0) != 0;

#if DEBUG || RELEASE
        globals.enableRealTimeUpdate = xIniGetInt(ini, "EnableRealTimeUpdate", 0) != 0;
#endif

        globals.enableHUD = xIniGetInt(ini, "EnableHUD", 0) != 0;

        globals.UnlimitedNukes = xIniGetInt(ini, "UnlimitedNukes", 0) != 0;

#if DEBUG || RELEASE
        S32 arraySize = sizeof(globals.initialRemyPowerUp) / sizeof(globals.initialRemyPowerUp[0]);
        xASSERT_L(2303, arraySize == (S32)ezCommonPlayerUpgradeType_Count);
        globals.initialRemyPowerUp[ezCommonPlayerUpgradeType_Melee] = xIniGetInt(ini, "M.MeleeUpgrade", 0);
        globals.initialRemyPowerUp[ezCommonPlayerUpgradeType_AirMelee] = xIniGetInt(ini, "M.SlamUpgrade", 0);
        globals.initialRemyPowerUp[ezCommonPlayerUpgradeType_Distance] = xIniGetInt(ini, "M.ThrowUpgrade", 0);
        globals.initialRemyPowerUp[ezCommonPlayerUpgradeType_Health] = xIniGetInt(ini, "M.HealthUpgrade", 0);
        globals.initialRemyPowerUp[ezCommonPlayerUpgradeType_NukeCnt] = xIniGetInt(ini, "M.SuperMoveUpgrade", 0);
#endif

        zMiniME::Init(ini);

        xIniDestroy(ini);
    }

    xOutInfo(__FILE__, "ini file parsed in %s at %f (%ld).\n", __FUNCTION__, iTimeDiffSec(iTimeGet()), iTimeGet());

    RwFree(buf);
}

#if RELEASE
static void zMainReadMemReserveINI(const char* iniName)
{
    void* buf;
    U32 size;

    zConfigInitMemReserveMap();

    if (!iFileExists(iniName, NULL)) {
        return;
    }

    buf = iFileLoad(iniName, NULL, &size);

    if (buf) {
        xIniFile* ini = xIniParse((char*)buf, size);

        for (S32 j = 0; j < ini->NumValues; j++) {
            if (stricmp(ini->Values[j].tok, "Disabled") == 0) {
                char* disabledList = (char*)ini->Values[j].val;
                S32 numScenes = strlen(disabledList);
                numScenes = (numScenes + 1) / 5;
                xStrupr(disabledList);

                for (S32 i = 0; i < numScenes; i++) {
                    zConfigDisableSceneMemReserveMapEntry(
                        IDTAG(disabledList[0], disabledList[1], disabledList[2], disabledList[3]));
                    disabledList += 5;
                }
            } else {
                zConfigSetSceneMemReserveMapEntry(
                    IDTAG(toupper(ini->Values[j].tok[0]), toupper(ini->Values[j].tok[1]),
                          toupper(ini->Values[j].tok[2]), toupper(ini->Values[j].tok[3])),
                    atoi(ini->Values[j].val));
            }
        }
    }
}
#endif

void zMainFirstScreen(S32 mode)
{
    RwCamera* cam = iCameraCreate(FB_XRES, FB_YRES, 0);
    RwRGBA bg = { 0, 0, 0, 0 };

    for (S32 i = 0; i < 3; i++) {
        RwCameraClear(cam, &bg, rwCAMERACLEARIMAGE | rwCAMERACLEARZ);
        RwCameraBeginUpdateWrapper(cam);

        if (mode) {
            const char* str = NULL;
            if (globals.demoType) str = xTextFindString("LEGAL TEXT DEMO", NULL);
            if (!str) {
                str = xTextFindString("LEGAL TEXT", NULL);
            }

            xColor yellow = { 0xFF, 0xE6, 0x00, 0xC8 };
            xtextbox tb = xtextbox::create(xfont::create(1, NSCREENX(19.0f), NSCREENY(22.0f), 0.0f, yellow));

            tb.set_text(str);
            tb.bounds = screen_bounds;
            tb.bounds.contract(0.1f);
            tb.bounds.h = tb.yextent();
            tb.bounds.y = 0.5f - 0.5f * tb.bounds.h;
            tb.render();
        }

        RwCameraEndUpdate(cam);
        RwCameraShowRaster(cam, NULL, 1);
    }

    RwCameraShowRaster(cam, NULL, 1);

    iTime startTime = iTimeGet();
    F32 diffTime;
    do {
        iTRC_CHECK();
        diffTime = iTimeDiffSec(startTime, iTimeGet());
    } while (diffTime < 5.0f || diffTime > 200.0f);

    iCameraDestroy(cam);
}

void zMainMemCardSpaceQuery()
{
    S32 bytesNeeded, availOnDisk, neededFiles, do_chk, fullCard;
    bool formatInProgress, formatFailed;
    eStartupErrors startupError;
    S32 activeCard;
    char* workArea;
    s32 resultCode;
    bool A_pressed, B_pressed, D_pressed;
    S32 i;
    if (globals.demoType == zDT_NONE) {
        return;
        bytesNeeded = availOnDisk = neededFiles = do_chk = fullCard = activeCard = resultCode = i = iTRC_CHECK();
        formatInProgress = formatFailed = A_pressed = B_pressed = D_pressed = (startupError = (eStartupErrors)i) != eNoError; workArea = (char*)i;
        zMainMemCardQueryPost(bytesNeeded, availOnDisk, neededFiles, do_chk + fullCard + formatInProgress + formatFailed + startupError + activeCard + (S32)workArea + resultCode + A_pressed + B_pressed + D_pressed + i);
    }
}

static void zMainMemCardRenderText(const char* text, bool enabled); // UNUSED

static void zMainLoadFontHIP()
{
    S32 bootVersionNumber = 0;

    xMemPushBase();

    zSceneLoadPackFile(IDTAG('F','O','N','T'), XST_OPTS_HIP, false);
}

const char* zStealthDebugGetAssertionInfo()
{
    const char* sceneStr = globals.sceneCur ? (const char*)&globals.sceneCur->sceneID : NULL;
    if (!sceneStr) {
        sceneStr = "????";
    }
    xVec3 pos = { 0.0f, 0.0f, 0.0f };
    if (CURPLAYERS.size() > 0 && CURPLAYERS[0] && CURPLAYERS[0]->frame) {
        pos = CURPLAYERS[0]->frame->mat.pos;
    }

    char playerstring[16];
    for (S32 i = 0; i < CURPLAYERS.size(); i++) {
        sprintf(playerstring, "%c%c%c%c", globals.playerTag[i] >> 24, (globals.playerTag[i] >> 16) & 0xFF,
                (globals.playerTag[i] >> 8) & 0xFF, globals.playerTag[i] & 0xFF);
    }

    static char buffer[128];
#if DEBUG
    const char* config = "DEBUG";
#elif RELEASE
    const char* config = "RELDEBUG";
#else
    const char* config = "MASTER";
#endif
    sprintf(buffer, "%d %d\t%s\t%c%c%c%c\t%.4f %.4f %.4f\t%s", BUILD_NUMBER, 0, config, sceneStr[3], sceneStr[2],
            sceneStr[1], sceneStr[0], pos.x, pos.y, pos.z, playerstring);
    return buffer;
}

const char* zStealthDebugGetAssertionHeader()
{
    return "BUILD\tCONFIG\tSCENE\tPOS\tPLAYER";
}

static void DisplayExitCard(U32 assetID, F32 min_time, F32 max_time, F32 x, F32 y, F32 size_x, F32 size_y,
                            bool forcesize); // UNUSED
static void zMainExitScreen(); // UNUSED

DECOMP_FORCEACTIVE("ui_DEMO_I2_Splash_Screen_6_24");

static void zMainShutDown(); // UNUSED

S32 percentageDone;

void zMainShowProgressBar(S32 percentage)
{
    extern S32 sFirstBoot;

    if (!sFirstBoot && globals.asyncLoadingScreen) {
        return;
    }

    if (percentage >= 0) {
        percentageDone = percentage;
    }
    if (percentageDone > 100) {
        percentageDone = 100;
    }

    const char* loadingText = xTextFindString("UI TXT LOADING", NULL);
    if (!loadingText || !*loadingText) {
        loadingText = "Loading";
    }
    S32 spotToInsertColor = textstrlen(loadingText) * percentageDone / 100;

    if (spotToInsertColor < 0)
        spotToInsertColor = 0;
    if (spotToInsertColor > textstrlen(loadingText)) {
        spotToInsertColor = textstrlen(loadingText);
    }

    char textBuffer[128];
    char* working;
    const char* restOfString;

    strcpy(textBuffer, "{font=0}{h*2}{w*2}");
    working = textBuffer + strlen(textBuffer);
    textstrncpy(working, loadingText, spotToInsertColor, &working, &restOfString);
    strcpy(working, "{color=FFFFFFFF}");
    strcat(working, restOfString);
    strcat(working, "{~:c}");

    RwCamera* cam = NULL;
    RwRGBA bg = { 0, 0, 0, 0 };
    cam = iCameraCreate(FB_XRES, FB_YRES, 0);
    RwCameraClear(cam, &bg, rwCAMERACLEARIMAGE | rwCAMERACLEARZ);
    RwCameraBeginUpdateWrapper(cam);

    xColor c1 = { 0xFF, 0xE6, 0x00, 0xFF };
    static xtextbox backGroundTexture = xtextbox::create(xfont::create(0, NSCREENX(19.0f), NSCREENY(22.0f), 0.0f, c1));

    const char* str = xTextFindString("startup_loading_background", NULL);
    if (!str) {
        backGroundTexture.set_text("");
    } else {
        backGroundTexture.set_text(str);
    }

    backGroundTexture.bounds = screen_bounds;
    backGroundTexture.bounds.contract(0.1f);
    backGroundTexture.bounds.h = backGroundTexture.yextent();
    backGroundTexture.bounds.y = 0.5f - 0.5f * backGroundTexture.bounds.h;
    backGroundTexture.render();

    xRenderStateBlendModesSet(rwBLENDSRCALPHA, rwBLENDINVSRCALPHA);

    RenderText(textBuffer, true);

    RwCameraEndUpdate(cam);
    RwCameraShowRaster(cam, NULL, 1);

    iCameraDestroy(cam);
}
