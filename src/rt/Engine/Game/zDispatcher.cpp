#include "xCommon.h"
#include "zDispatcher.h"

#include "iTRC.h"
#include "xCM.h"
#include "xCounter.h"
#include "xEvent.h"
#include "xFXHighDynamicRange.h"
#include "xGroup.h"
#include "xHud.h"
#include "xIni.h"
#include "xMath.h"
#include "xNavigationMeshAsset.h"
#include "xPad.h"
#include "xRumbleEmitter.h"
#include "xRumbleManager.h"
#include "xScrFx.h"
#include "xSnd.h"
#include "xSndMgr.h"
#include "xString.h"
#include "xTRC.h"
#include "xTextureManager.h"
#include "xstransvc.h"
#include "zCam.h"
#include "zCompStateMachine.h"
#include "zEvent.h"
#include "zFMV.h"
#include "zGame.h"
#include "zGameState.h"
#include "zGlobals.h"
#include "zHud.h"
#include "zMain.h"
#include "zMenu.h"
#include "zMiniGameManager.h"
#include "zMiniME.h"
#include "zMusic.h"
#include "zNavigationMesh.h"
#include "zOtherAsset.h"
#include "zPlayer.h"
#include "zSaveLoad.h"
#include "zScene.h"
#include "zUI.h"
#include "zUICustomLevelManager.h"
#include "zUICustomOptionsManager.h"
#include "zUIIncredibles.h"
#include "zUIMgr.h"
#include "zVar.h"

#include "decomp.h"

#include <stdio.h>
#include <string.h>

#define ZDSP_LOOP_SAFETY 31000
// GUESSED NAMES
#define MAX_WORLDS 20
#define MAX_TASKS 10

struct st_ZDISPATCH_CONTEXT
{
    en_DISPATCH_COMMAND cmd;
    void* indata;
    void* inxtra;
    void* result;
};

struct st_ZDISPATCH_DEPOT
{
    st_ZDISPATCH_DATA* raw_pool;
    S32 raw_cnt;
};

struct World
{
    char prefix[2];
    struct
    {
        char id[4];
        char startPointer[2];
    } tasks[MAX_TASKS];
};

static S32 g_zdsp_init;
static S32 g_zdsp_dblog_init;
static st_ZDISPATCH_DEPOT g_zdsp_depot = {};

#if DEBUG
static char* g_zdsp_cmdstrz[] = {
    "ZDSP_CMD_CTRL_CFGGET",
    "ZDSP_CMD_CTRL_CFGSET",
    "ZDSP_CMD_CTRL_VIBEGET",
    "ZDSP_CMD_CTRL_VIBESET",
    "ZDSP_CMD_CTRL_SUBTGET",
    "ZDSP_CMD_CTRL_SUBTSET",
    "ZDSP_CMD_SNDMOD_GET",
    "ZDSP_CMD_SNDMOD_SET",
    "ZDSP_CMD_SNDVOL_GET",
    "ZDSP_CMD_SNDVOL_SET",
    "ZDSP_CMD_SNDVOL_INCR",
    "ZDSP_CMD_SNDVOL_DECR",
    "ZDSP_CMD_MUSVOL_GET",
    "ZDSP_CMD_MUSVOL_SET",
    "ZDSP_CMD_MUSVOL_INCR",
    "ZDSP_CMD_MUSVOL_DECR",
    "ZDSP_CMD_SFXVOL_GET",
    "ZDSP_CMD_SFXVOL_SET",
    "ZDSP_CMD_SFXVOL_INCR",
    "ZDSP_CMD_SFXVOL_DECR",
    "ZDSP_CMD_GSTATE_GET",
    "ZDSP_CMD_GSTATE_SET",
    "ZDSP_CMD_GMODE_GET",
    "ZDSP_CMD_GMODE_SET",
    "ZDSP_CHECKPNT_SET",
    NULL
};
#endif

namespace {
World worlds[MAX_WORLDS];
S16 currentWorld;
S16 currentTask;
S16 currentPointer;
} // namespace

static void ZDSP_instInit(st_ZDISPATCH_DATA* dspdata, xBaseAsset* bass);
static void ZDSP_instInitDep(st_ZDISPATCH_DATA*, zScene*);
static void ZDSP_instReset(st_ZDISPATCH_DATA* dspdata, zScene* zscn);
static void ZDSP_readAsset(st_ZDISPATCH_DATA*);
static S32 ZDSP_doCommand(st_ZDISPATCH_DATA*, st_ZDISPATCH_CONTEXT* cmdCtxt);
static void WRAP_xsnd_setMusicVolume(S32 volLevel);
static void WRAP_xsnd_setSFXVolume(S32 volLevel);
static void WRAP_xpad_setVibrate(S32); // UNUSED
#if DEBUG
static const char* ZDSP_db_cmdStr(en_DISPATCH_COMMAND cmd);
static void ZDSP_db_logsetup();
static void ZDSP_db_screenlog();
static void ZDSP_db_drawinfo(); // UNUSED
static void ZDSP_db_messages(); // UNUSED
static void ZDSP_db_keystroke(); // UNUSED

#define ZDSP_DB_CMD(cmd) DBprintf(DBML_DBG, "ZDSP: Processing Command %s\n", ZDSP_db_cmdStr(cmd)) // GUESSED NAME
#else
#define ZDSP_db_cmdStr(cmd) (cmd)
#define ZDSP_DB_CMD(cmd) // GUESSED NAME
#endif

void zDispatcherParseINI(xIniFile* ini)
{
    memset(worlds, 0, sizeof(worlds));
    currentWorld = 0;
    currentTask = 0;
    currentPointer = 0;
    for (S32 i = 0; i < MAX_WORLDS; i++) {
        char itemName[16], value[256];
        sprintf(itemName, "Menu%02d", i + 1);

        const char* value_ = xIniGetString(ini, itemName, NULL);

        S32 j = 0;
        if (!value_) {
            worlds[i].prefix[0] = 'X';
            worlds[i].prefix[1] = 'X';
        } else {
            strcpy(value, value_);
            char* ltok;
            char* tok = xStrTok(value, " ", &ltok);
            worlds[i].prefix[0] = tok[0];
            worlds[i].prefix[1] = tok[1];

            tok = xStrTok(NULL, " ", &ltok);
            while (tok) {
                if (tok[2] && tok[2] != '.') {
                    worlds[i].tasks[j].id[0] = tok[0];
                    worlds[i].tasks[j].id[1] = tok[1];
                    worlds[i].tasks[j].id[2] = tok[2];
                    worlds[i].tasks[j].id[3] = tok[3];
                    tok += 4;
                } else {
                    worlds[i].tasks[j].id[0] = worlds[i].prefix[0];
                    worlds[i].tasks[j].id[1] = worlds[i].prefix[1];
                    worlds[i].tasks[j].id[2] = tok[0];
                    worlds[i].tasks[j].id[3] = tok[1];
                    tok += 2;
                }

                if (*tok == '.') {
                    worlds[i].tasks[j].startPointer[0] = '0';
                    worlds[i].tasks[j].startPointer[1] = *tok;
                } else {
                    worlds[i].tasks[j].startPointer[0] = -1;
                    worlds[i].tasks[j].startPointer[1] = -1;
                }

                tok = xStrTok(NULL, " ", &ltok);
                j++;
            }
        }
        for (; j < MAX_TASKS; j++) {
            worlds[i].tasks[j].id[0] = worlds[i].prefix[0];
            worlds[i].tasks[j].id[1] = worlds[i].prefix[1];
            worlds[i].tasks[j].id[2] = '0';
            worlds[i].tasks[j].id[3] = '0';
            worlds[i].tasks[j].startPointer[0] = -1;
            worlds[i].tasks[j].startPointer[1] = -1;
        }
    }
}

void zDispatcher_Startup()
{
#if DEBUG
    S32 i = 0;
    const char** strptr = NULL;
    strptr = (const char**)g_zdsp_cmdstrz;
    while (*strptr++) {
        i++;
        xVALIDATE_L(255, i<ZDSP_LOOP_SAFETY);
        if (i > ZDSP_LOOP_SAFETY) break;
    }
    xVALIDATE_L(258, i==ZDSP_CMD_NOMORE);
    if (i != ZDSP_CMD_NOMORE) {
        DBprintf(DBML_WARN, "ZDSP: ERROR - Command ID/strings out of sync\n");
    }
#endif
}

void zDispatcher_Shutdown()
{
}

void zDispatcher_scenePrepare()
{
    st_ZDISPATCH_DEPOT* depot = &g_zdsp_depot;

    if (g_zdsp_init++ == 0) {
#if DEBUG
        ZDSP_db_logsetup();
#endif

        memset(depot, 0, sizeof(st_ZDISPATCH_DEPOT));
    }
}

void zDispatcher_sceneFinish()
{
    st_ZDISPATCH_DEPOT* depot = &g_zdsp_depot;

    if (--g_zdsp_init == 0) {
        memset(depot, 0, sizeof(st_ZDISPATCH_DEPOT));
    }
}

st_ZDISPATCH_DATA* zDispatcher_memPool(S32 cnt)
{
    st_ZDISPATCH_DATA* pool = NULL;
    st_ZDISPATCH_DEPOT* depot = &g_zdsp_depot;

    xVALIDATE_L(308, cnt);
    if (cnt < 1) return pool;

    pool = (st_ZDISPATCH_DATA*)xMEMALLOC_L(cnt * (S32)sizeof(st_ZDISPATCH_DATA), 0, eMemMgrTag_Message, IDTAG('Z','D','S','P'), 311); // FAKEMATCH: cast
    xVALIDATE_L(312, pool);
    memset(pool, 0, cnt * sizeof(st_ZDISPATCH_DATA));

    depot->raw_pool = pool;
    depot->raw_cnt = cnt;

    return pool;
}

st_ZDISPATCH_DATA* zDispatcher_getInst(st_ZDISPATCH_DATA* pool, S32 idx)
{
    xVALIDATE_L(330, idx>=0);
    return &pool[idx];
}

#if DEBUG
DECOMP_FORCEACTIVE("%s(%d) : (idx<depot->raw_cnt) in '%s'\n")
#endif

void zDispatcher_Init(st_ZDISPATCH_DATA* dspdata, xBaseAsset* bass)
{
    ZDSP_instInit(dspdata, bass);
    dspdata->last_checkpoint_hit = NULL;
}

void zDispatcher_InitDep(st_ZDISPATCH_DATA* dspdata, zScene* zscn)
{
    ZDSP_instInitDep(dspdata, zscn);
}

void zDispatcher_Save(st_ZDISPATCH_DATA* dspdata, xSerial* s)
{
    xBaseSave(dspdata, s);
}

void zDispatcher_Load(st_ZDISPATCH_DATA* dspdata, xSerial* s)
{
    xBaseLoad(dspdata, s);
}

static void ZDSP_instInit(st_ZDISPATCH_DATA* dspdata, xBaseAsset* bass)
{
    xVALIDATE_L(404, dspdata);
    xVALIDATE_L(405, bass->baseType == eBaseTypeDispatcher);

    xBaseInit(dspdata, bass);

    dspdata->rawass = bass;
    dspdata->eventFunc = ZDSP_elcb_event;

    if (dspdata->linkCount) {
        dspdata->link = (const xLinkAsset*)(dspdata->rawass + 1);
    } else {
        dspdata->link = NULL;
    }
    ZDSP_readAsset(dspdata);
}

static void ZDSP_instInitDep(st_ZDISPATCH_DATA*, zScene*)
{
}

static void ZDSP_instReset(st_ZDISPATCH_DATA* dspdata, zScene* zscn)
{
    xBaseAsset* hold_rawass = NULL;

    hold_rawass = (xBaseAsset*)dspdata->rawass;

    xBaseReset(dspdata, hold_rawass);

    dspdata->placeholder = 0;

    ZDSP_instInit(dspdata, hold_rawass);
    ZDSP_instInitDep(dspdata, zscn);
}

static void ZDSP_readAsset(st_ZDISPATCH_DATA*)
{
}

void ZDSP_injectCmd(st_ZDISPATCH_DATA* dspdata, en_DISPATCH_COMMAND cmd)
{
    ZDSP_injectCmd(dspdata, cmd, NULL, NULL, NULL);
}

void ZDSP_injectCmd(st_ZDISPATCH_DATA* dspdata, en_DISPATCH_COMMAND cmd, S32 indata)
{
    ZDSP_injectCmd(dspdata, cmd, &indata, NULL, NULL);
}

void ZDSP_injectCmd(st_ZDISPATCH_DATA* dspdata, en_DISPATCH_COMMAND cmd, void* indata, void* inxtra, void* result)
{
    st_ZDISPATCH_CONTEXT cmdctxt = { ZDSP_CMD_INITDFLT, NULL, NULL, NULL };
    S32 rc = 0;

    cmdctxt.cmd = cmd;
    cmdctxt.indata = indata;
    cmdctxt.inxtra = inxtra;
    cmdctxt.result = result;

    rc = ZDSP_doCommand(dspdata, &cmdctxt);
    if (!rc) {
        DBprintf(DBML_WARN, "ZDSP: command ERROR: '%s' 0x%08X 0x%08X 0x%08X\n", ZDSP_db_cmdStr(cmd), indata, inxtra, result);
    }
}

static S32 ZDSP_doCommand(st_ZDISPATCH_DATA*, st_ZDISPATCH_CONTEXT* cmdCtxt)
{
    S32 isok = 1;
    S32 iv = 0;
    en_DISPATCH_COMMAND cmd = cmdCtxt->cmd;
    void* indata = cmdCtxt->indata;
    void* result = cmdCtxt->result;
    static S32 warned = 0;
    if (!warned) {
        DBprintf(DBML_WARN, "ZDSP: Routine not available: Set Controller Config\n");

        DBprintf(DBML_WARN, "ZDSP: Routine not available: Set Controller Vibrate\n");

        warned = 1;
    }

    switch (cmd) {
    case ZDSP_CMD_CTRL_CFGGET:
        ZDSP_DB_CMD(ZDSP_CMD_CTRL_CFGGET);
        xVALIDATE_L(694, result);
        *(S32*)result = 0;
        break;
    case ZDSP_CMD_CTRL_CFGSET:
        ZDSP_DB_CMD(ZDSP_CMD_CTRL_CFGSET);
        if (result) *(S32*)result = 0;
        break;
    case ZDSP_CMD_CTRL_VIBE_P1_GET:
        ZDSP_DB_CMD(ZDSP_CMD_CTRL_VIBE_P1_GET);
        xVALIDATE_L(714, result);
        *(S32*)result = zVarEntryCB_VibrationOnP1(NULL);
        break;
    case ZDSP_CMD_CTRL_VIBE_P2_GET:
        ZDSP_DB_CMD(ZDSP_CMD_CTRL_VIBE_P2_GET);
        xVALIDATE_L(724, result);
        *(S32*)result = zVarEntryCB_VibrationOnP2(NULL);
        break;
    case ZDSP_CMD_CTRL_VIBE_P1_SET:
    {
        ZDSP_DB_CMD(ZDSP_CMD_CTRL_VIBE_P1_SET);
        iv = *(S32*)indata;
        bool changed = globals.option_vibration_p1_menu != iv;
        if (!zUICustomOptionsScreenIsInSystemMessage())
            changed = true;
        globals.option_vibration_p1 = iv;

        S32 padPort = xTRCPadGetPort_Player1();
        if (padPort != -1) {
            xASSERT_L(742, xTRCPadIsPort( padPort, TRC_PadActive ));
        } else {
            xTRCPadGetPadPort(padPort, TRC_PadActive);
            xASSERT_L(747, padPort != -1);
        }
        xPadRumbleEnable(padPort, iv);

        if (iv && changed) {
            static xRumble::effectAsset effectAsset;

            memset(&effectAsset, 0, sizeof(effectAsset));
            effectAsset.version = xRumble::effectAsset::VERSION;
            if (globals.sceneCur->sceneID == IDTAG('M','N','U','S'))
                effectAsset.time = 0.5f;
            else
                effectAsset.time = 0.25f;
            effectAsset.intensity = 1.0f;
            effectAsset.id = xStrHash("VibrationSet");
            effectAsset.type = 0;
            effectAsset.rumbleInPause = 1;
            static xRumble::effect effect(&effectAsset);
            xRumble::Manager::Get().Add(&mPad[padPort], &effect);
        }
        break;
    }
    case ZDSP_CMD_CTRL_VIBE_P2_SET: {
        ZDSP_DB_CMD(ZDSP_CMD_CTRL_VIBE_P2_SET);
        iv = *(S32*)indata;
        bool changed = globals.option_vibration_p2_menu != iv;
        if (!zUICustomOptionsScreenIsInSystemMessage())
            changed = true;
        globals.option_vibration_p2 = iv;

        S32 padPort = xTRCPadGetPort_Player2();
        if (padPort != -1) {
            xASSERT_L(783, xTRCPadIsPort( padPort, TRC_PadActive ));
        } else {
            xTRCPadGetPadPort(padPort, TRC_PadActive);
            xASSERT_L(788, padPort != -1);
        }
        xPadRumbleEnable(padPort, iv);

        if (iv && changed) {
            static xRumble::effectAsset effectAsset;

            memset(&effectAsset, 0, sizeof(effectAsset));
            effectAsset.version = xRumble::effectAsset::VERSION;
            if (globals.sceneCur->sceneID == IDTAG('M','N','U','S'))
                effectAsset.time = 0.5f;
            else
                effectAsset.time = 0.25f;
            effectAsset.intensity = 1.0f;
            effectAsset.id = xStrHash("VibrationSet");
            effectAsset.type = 0;
            effectAsset.rumbleInPause = 1;
            static xRumble::effect effect(&effectAsset);
            xRumble::Manager::Get().Add(&mPad[padPort], &effect);
        }
        break;
    }
    case ZDSP_CMD_CTRL_SUBTSET:
        ZDSP_DB_CMD(ZDSP_CMD_CTRL_SUBTSET);
        globals.option_subtitles = iv = *(S32*)indata;
        break;
    case ZDSP_CMD_SNDMOD_GET:
        ZDSP_DB_CMD(ZDSP_CMD_SNDMOD_GET);
        xVALIDATE_L(831, result);
        *(S32*)result = zVarEntryCB_SndMode();
        break;
    case ZDSP_CMD_SNDMOD_SET:
        ZDSP_DB_CMD(ZDSP_CMD_SNDMOD_SET);
        iv = *(S32*)indata;
        if (iv == 0) xSndSetMode(xSndMode_Mono);
        else if (iv == 1) xSndSetMode(xSndMode_Dolby);
        else {
            DBprintf(DBML_WARN, "Unsupported sound mode: %d\n", iv);
        }

        if (result) *(S32*)result = zVarEntryCB_SndMode();
        break;
    case ZDSP_CMD_MUSVOL_GET:
        ZDSP_DB_CMD(ZDSP_CMD_MUSVOL_GET);
        xVALIDATE_L(857, result);
        *(S32*)result = zVarEntryCB_SndMusicVol();
        break;
    case ZDSP_CMD_MUSVOL_SET:
        ZDSP_DB_CMD(ZDSP_CMD_MUSVOL_SET);
        WRAP_xsnd_setMusicVolume(*(S32*)indata);
        if (result) *(S32*)result = zVarEntryCB_SndMusicVol();
        break;
    case ZDSP_CMD_MUSVOL_INCR:
        ZDSP_DB_CMD(ZDSP_CMD_MUSVOL_INCR);
        iv = zVarEntryCB_SndMusicVol();
        if (indata) iv += *(S32*)indata;
        else iv++;

        WRAP_xsnd_setMusicVolume(iv);

        if (result) *(S32*)result = zVarEntryCB_SndMusicVol();
        break;
    case ZDSP_CMD_MUSVOL_DECR:
        ZDSP_DB_CMD(ZDSP_CMD_MUSVOL_DECR);
        iv = zVarEntryCB_SndMusicVol();
        if (indata) iv -= *(S32*)indata;
        else iv--;

        WRAP_xsnd_setMusicVolume(iv);

        if (result) *(S32*)result = zVarEntryCB_SndMusicVol();
        break;
    case ZDSP_CMD_SFXVOL_GET:
        ZDSP_DB_CMD(ZDSP_CMD_SFXVOL_GET);
        xVALIDATE_L(905, result);
        *(S32*)result = zVarEntryCB_SndFXVol();
        break;
    case ZDSP_CMD_SFXVOL_SET:
        ZDSP_DB_CMD(ZDSP_CMD_SFXVOL_SET);
        WRAP_xsnd_setSFXVolume(*(S32*)indata);
        if (result) *(S32*)result = zVarEntryCB_SndFXVol();
        break;
    case ZDSP_CMD_SFXVOL_INCR:
        ZDSP_DB_CMD(ZDSP_CMD_SFXVOL_INCR);
        iv = zVarEntryCB_SndFXVol();
        if (indata) iv += *(S32*)indata;
        else iv++;

        WRAP_xsnd_setSFXVolume(iv);

        if (result) *(S32*)result = zVarEntryCB_SndFXVol();
        break;
    case ZDSP_CMD_SFXVOL_DECR:
        ZDSP_DB_CMD(ZDSP_CMD_SFXVOL_DECR);
        iv = zVarEntryCB_SndFXVol();
        if (indata) iv -= *(S32*)indata;
        else iv--;

        WRAP_xsnd_setSFXVolume(iv);

        if (result) *(S32*)result = zVarEntryCB_SndFXVol();
        break;
    case ZDSP_CMD_GSTATE_GET:
        ZDSP_DB_CMD(ZDSP_CMD_GSTATE_GET);
        xVALIDATE_L(957, result);
        *(S32*)result = zGameStateGet();
        break;
    case ZDSP_CMD_GSTATE_SET:
        ZDSP_DB_CMD(ZDSP_CMD_GSTATE_SET);
        iv = *(S32*)indata;
        zGameStateSwitch(iv);
        if (result) *(S32*)result = zGameStateGet();
        break;
    case ZDSP_CMD_GMODE_GET:
        ZDSP_DB_CMD(ZDSP_CMD_GMODE_GET);
        xVALIDATE_L(978, result);
        *(S32*)result = zGameModeGet();
        break;
    case ZDSP_CMD_GMODE_SET:
    {
        ZDSP_DB_CMD(ZDSP_CMD_GMODE_SET);
        DBprintf(DBML_WARN, "May need to cast as eGameMode - depends on compiler\n");
        iv = *(S32*)indata;
        eGameMode want = (eGameMode)iv;
        zGameModeSwitch(want);
        if (result) *(S32*)result = zGameModeGet();
        break;
    }
    case ZDSP_CHECKPNT_SET:
        ZDSP_DB_CMD(ZDSP_CHECKPNT_SET);
        break;
    default:
        DBprintf(DBML_WARN, "Unknown command %d\n", cmd);
        break;
    }
    return isok;
}

void ZDSP_elcb_event(xBase* from, xBase* xb, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32 toParamWidgetID)
{
    st_ZDISPATCH_DATA* dspdata = (st_ZDISPATCH_DATA*)xb;
    xVALIDATE_L(1025, xb->baseType == eBaseTypeDispatcher);

    switch (toEvent) {
    case eEventReset:
    case eEventDebugReset:
        ZDSP_instReset(dspdata, globals.sceneCur);
        break;
    case eEventMusicNewSong:
        zMusicNewSongEvent(toParam, toParamWidgetID);
        break;
    case eEventMusicTempSong:
        zMusicTempSongEvent(toParam, toParamWidgetID);
        break;
    case eEventMusicTempSongStop:
        zMusicTempSongStopEvent();
        break;
    case eEventDispatcher_DisableAutoSave:
        globals.autoSaveFeature = false;
        break;
    case eEventDispatcher_PadCfg_PresetA:
        ZDSP_injectCmd(dspdata, ZDSP_CMD_CTRL_CFGSET, 0);
        break;
    case eEventDispatcher_PadCfg_PresetB:
        ZDSP_injectCmd(dspdata, ZDSP_CMD_CTRL_CFGSET, 1);
        break;
    case eEventDispatcher_PadCfg_PresetC:
        ZDSP_injectCmd(dspdata, ZDSP_CMD_CTRL_CFGSET, 2);
        break;
    case eEventDispatcher_PadCfg_PresetD:
        ZDSP_injectCmd(dspdata, ZDSP_CMD_CTRL_CFGSET, 3);
        break;
    case eEventDispatcher_PadVibrateOn_P1:
    {
        S32 old_vibration = globals.option_vibration_p1;
        ZDSP_injectCmd(dspdata, ZDSP_CMD_CTRL_VIBE_P1_SET, 1);
        if (toParamWidget && !old_vibration) {
            S32 padPort = xTRCPadGetPort_Player1();
            xASSERT_L(1083, padPort != -1);
            xASSERT_L(1084, xTRCPadIsPort( padPort, TRC_PadActive ));
            zEntEvent(toParamWidget, eEventStartRumbleEffect, (S8)padPort);
        }
        break;
    }
    case eEventDispatcher_PadVibrateOn_P2:
    {
        S32 old_vibration = globals.option_vibration_p2;
        ZDSP_injectCmd(dspdata, ZDSP_CMD_CTRL_VIBE_P2_SET, 1);
        if (toParamWidget && !old_vibration) {
            S32 padPort = xTRCPadGetPort_Player2();
            xASSERT_L(1097, padPort != -1);
            xASSERT_L(1098, xTRCPadIsPort( padPort, TRC_PadActive ));
            zEntEvent(toParamWidget, eEventStartRumbleEffect, (S8)padPort);
        }
        break;
    }
    case eEventDispatcher_PadVibrateOff_P1:
        ZDSP_injectCmd(dspdata, ZDSP_CMD_CTRL_VIBE_P1_SET, 0);
        break;
    case eEventDispatcher_PadVibrateOff_P2:
        ZDSP_injectCmd(dspdata, ZDSP_CMD_CTRL_VIBE_P2_SET, 0);
        break;
    case eEventDispatcher_SubtitlesOn:
        ZDSP_injectCmd(dspdata, ZDSP_CMD_CTRL_SUBTSET, 1);
        break;
    case eEventDispatcher_SubtitlesOff:
        ZDSP_injectCmd(dspdata, ZDSP_CMD_CTRL_SUBTSET, 0);
        break;
    case eEventDispatcher_SoundMono:
        ZDSP_injectCmd(dspdata, ZDSP_CMD_SNDMOD_SET, 0);
        break;
    case eEventDispatcher_SoundStereo:
        ZDSP_injectCmd(dspdata, ZDSP_CMD_SNDMOD_SET, 1);
        break;
    case eEventDispatcher_SoundMasterIncrease:
        ZDSP_injectCmd(dspdata, ZDSP_CMD_SNDVOL_INCR);
        break;
    case eEventDispatcher_SoundMasterDecrease:
        ZDSP_injectCmd(dspdata, ZDSP_CMD_SNDVOL_DECR);
        break;
    case eEventDispatcher_SoundMusicIncrease:
        ZDSP_injectCmd(dspdata, ZDSP_CMD_MUSVOL_INCR);
        break;
    case eEventDispatcher_SoundMusicDecrease:
        ZDSP_injectCmd(dspdata, ZDSP_CMD_MUSVOL_DECR);
        break;
    case eEventDispatcher_SoundSFXIncrease:
        ZDSP_injectCmd(dspdata, ZDSP_CMD_SFXVOL_INCR);
        break;
    case eEventDispatcher_SoundSFXDecrease:
        ZDSP_injectCmd(dspdata, ZDSP_CMD_SFXVOL_DECR);
        break;
    case eEventDispatcher_SetSoundEffect:
    {
        xSndEffect seffect = (xSndEffect)(S32)toParam[0];
        xSndMgrSetEffect(seffect);
        break;
    }
    case eEventAllowAttractMode:
        zMenuAllowAtract(true);
        break;
    case eEventDisallowAttractMode:
        zMenuAllowAtract(false);
        break;
    case eEventDispatcher_SetIntroState_Sony:
    case eEventDispatcher_SetIntroState_Publisher:
    case eEventDispatcher_SetIntroState_Developer:
    case eEventDispatcher_SetIntroState_License:
    case eEventDispatcher_SetIntroState_Count:
    case eEventDispatcher_SetTitleState_Start:
    case eEventDispatcher_SetTitleState_Attract:
    case eEventDispatcher_SetTitleState_Count:
    case eEventDispatcher_SetLoadState_SelectMemCard:
    case eEventDispatcher_SetLoadState_SelectSlot:
    case eEventDispatcher_SetLoadState_Loading:
    case eEventDispatcher_SetLoadState_Count:
    case eEventDispatcher_SetOptionsState_Options:
    case eEventDispatcher_SetOptionsState_Count:
    case eEventDispatcher_SetSaveState_SelectMemCard:
    case eEventDispatcher_SetSaveState_SelectSlot:
    case eEventDispatcher_SetSaveState_Saving:
    case eEventDispatcher_SetSaveState_Count:
    case eEventDispatcher_SetPauseState_Pause:
    case eEventDispatcher_SetPauseState_Options:
    case eEventDispatcher_SetPauseState_Count:
    case eEventDispatcher_SetGameState_LoseChance:
    case eEventDispatcher_SetGameState_GameOver:
    case eEventDispatcher_SetGameState_SceneSwitch:
    case eEventDispatcher_SetGameState_Dead:
    case eEventDispatcher_GameState_Exit:
    case eEventDispatcher_SetGameState_Exit:
        zGameStateSwitchEvent(toEvent);
        break;
    case eEventDispatcher_SetGameState_Play:
    {
        ePauseType pauseType = zUIIncrediblesGetPauseType();
        if (pauseType == PAUSE_NORMAL || pauseType == PAUSE_UPGRADE || pauseType == PAUSE_JOIN) {
            DECOMP_FORCEVREGS(globals.sceneCur);
        }
        zGameStateSwitchEvent(toEvent);
        break;
    }
    case eEventDispatcher_SetPauseType:
        zUIIncrediblesSetPauseType((ePauseType)(U32)toParam[0]);
        break;
    case eEventSetActiveNavigationMesh:
    {
        xASSERT_FMT_L(1269, toParamWidget,
                      "Dispatcher event SetActiveNavigationMesh expects a NavigationMesh type widget as a parameter");
        xASSERT_FMT_L(1270, toParamWidget->baseType == eBaseTypeNavigationMesh, "Dispatcher event SetActiveNavigationMesh expects a NavigationMesh type widget as a parameter");
        zNavigationMesh* navMesh = (zNavigationMesh*)toParamWidget;
        navMesh->SetNavigationMeshActive();
        break;
    }
    case eEventDispatcher_PauseGame_Safe:
        if (zGameOkToPause())
            zGamePause();
        break;
    case eEventDispatcher_PauseGame:
        zGamePause();
        break;
    case eEventDispatcher_SetGameState_FirstTime:
        globals.autoSaveFeature = false;
        zGameStateSwitchEvent(toEvent);
        break;
    case eEventDispatcher_SLBack:
    case eEventDispatcher_SLCancel:
    case eEventDispatcher_SLRetry:
    case eEventDispatcher_SLSelectCard:
    case eEventDispatcher_SLSelectSlot:
    case eEventDispatcher_SLOkay:
    case eEventDispatcher_UserSelectYes:
    case eEventDispatcher_UserSelectNo:
    case eEventDispatcher_UserSelectBack:
    case eEventDispatcher_UserSelectionReset:
    case eEventDispatcher_LoadSavePromptDead:
    case eEventDispatcher_PromptExiting:
    case eEventDispatcher_PromptForceExit:
        zSaveLoad_DispatchCB(toEvent, toParam);
        break;
    case eEventDispatcher_StoreCheckPoint:
    {
        zPlayerCheckPoint checkPoints[4];
        if (CURPLAYERS.size() > 1) {
            xASSERT_FMT_L(1321, toParamWidget->baseType == eBaseTypeGroup,
                          "Sorry, there are multiple players, so you must send the event to a group of pointers. This is going to crash");
            xGroup* pointerGroup = (xGroup*)toParamWidget;
            xASSERT_FMT_L(1323, pointerGroup->asset->itemCount == CURPLAYERS.size(), "There are %i players in the scene, but %i pointers in your group. Please make those numbers equal. This will crash", CURPLAYERS.size(), pointerGroup->asset->itemCount);
            for (S32 i = 0; i < CURPLAYERS.size(); i++) {
                pointer_asset* pointerAsset = (pointer_asset*)pointerGroup->item[i];
                xASSERT_FMT_L(1327, pointerAsset->valid(), "Trying to set a check point NOT using a POINTER from 0x%X with name %s. Please change this to a POINTER. This will crash", from->id, xSTAssetName(from->id));
                xVec3Copy(&checkPoints[i].position, &pointerAsset->loc);
                checkPoints[i].rotation = DEG2RAD(pointerAsset->yaw);
            }
        } else {
            pointer_asset* pointerAsset = (pointer_asset*)toParamWidget;
            xASSERT_FMT_L(1335, pointerAsset->valid(), "Trying to set a check point NOT using a POINTER from 0x%X with name %s. Please change this to a POINTER. This will crash", from->id, xSTAssetName(from->id));
            xVec3Copy(&checkPoints[0].position, &pointerAsset->loc);
            checkPoints[0].rotation = DEG2RAD(pointerAsset->yaw);
        }

        if (dspdata->last_checkpoint_hit != toParamWidget) {
            zUIIncrediblesHitCheckPoint();
            dspdata->last_checkpoint_hit = toParamWidget;
        }

        zSceneStoreCheckPoint(checkPoints, 0);
        break;
    }
    case eEventDispatcher_ShowHud:
        zHud::hud_system::instance().show();
        break;
    case eEventDispatcher_HideHud:
        zHud::hud_system::instance().hide();
        break;
    case eEventDispatcher_FadeOut:
        xScrFxFade(&g_CLEAR, &g_BLACK, toParam[0], 1);
        break;
    case eEventDispatcherAssert:
    {
#if DEBUG || RELEASE
        char events[512] = "";
        U32 c = MAX_EVENT_LOG_LINES;
        U32 len = 0;

        while (len < sizeof(events) - 1) {
            c--;
            len += strlen(zEventLogBuf[c]);
        }

        c++;
        strcpy(events, zEventLogBuf[c]);
        for (U32 i = c + 1; i < MAX_EVENT_LOG_LINES - 1; i++)
            strcat(events, zEventLogBuf[i]);

        char log[512];
        strncpy(log, events, sizeof(log));
        if (xglobals->fromLauncher) xASSERT_FMT_L(1393, 0, log);
#endif
        break;
    }
    case eEventHDRFade:
    {
        S32 glow = toParam[1] == 0.0f ? -1 : (S32)(0.5f + toParam[1]);
        S32 darken = toParam[2] == 0.0f ? -1 : (S32)(0.5f + toParam[2]);
        xFXHighDynamicRangeSetBackground(glow, darken, toParam[0]);
        break;
    }
    case eEventPlayMovie:
    {
        xTextureManager::Get().FreeMemory();
        eFMVFile fmv = (eFMVFile)(U32)toParam[0];

        zUIIncrediblesPlayedMovie(fmv);
        const zFMVFile* file = zFMVFileGetFile(fmv);
        if (file) {
            U32 buttons = k_XPAD_A | k_XPAD_START;
            xRegion region = xSTGetLocalizationEnum();
            if (region == eRegionJP || region == eRegionKR)
                buttons |= k_XPAD_B;
            else
                buttons |= k_XPAD_C;

            const char* pMovieFileName = file->fileName; buttons |= k_XPAD_D;

            zFMVPlay(pMovieFileName, buttons, 0.1f, file->subtitleID, true, true);
        }
        break;
    }
    case eEventDispatcherScreenAdjustON:
        zSceneEnableScreenAdj(1);
        zSceneSetOldScreenAdj();
        break;
    case eEventDispatcherScreenAdjustOFF:
        zSceneEnableScreenAdj(0);
        break;
    case eEventForceSceneReset:
        zSceneReset();
        break;
    case eEventCameraFXShake:
        xCameraFXShake(toParam[0], toParam[1], toParam[2], toParam[3], 0.0f, NULL, NULL, false);
        break;
    case eEventWarpSetTask:
        currentTask = toParam[0] - 1.0f;
        if (toParam[0] != (S32)toParam[0]) {
            F32 pointer = toParam[0] - (S32)toParam[0];
            pointer *= 10.0f;
            currentPointer = pointer - 1.0f;
        } else {
            currentPointer = 0;
        }

        if (currentTask < 0 || currentTask >= MAX_TASKS) {
#if DEBUG || RELEASE
            printf("WARNING: task is out of range\n");
#endif
            currentTask = 0;
        }
        break;
    case eEventWarpSetWorld:
        currentWorld = toParam[0] - 1.0f;
        if (currentWorld < 0 || currentWorld >= MAX_WORLDS) {
#if DEBUG || RELEASE
            printf("WARNING: world is out of range\n");
#endif
            currentWorld = 0;
        }
        break;
    case eEventWarpGo:
        if (toParam[1] != 0.0f)
            zUIIncrediblesWarp(*(U32*)toParam);
        else if (toParam[2] == 1.0f && toParamWidget && toParamWidget->baseType == eBaseTypeCounter)
            zUIIncrediblesWarpDirect(
                zUIGetSceneNumberByID(zMiniGameManagerGetSceneID((xCounter*)toParamWidget)));
        else if (toParamWidget && toParamWidget->baseType == eBaseTypeCounter)
            zUIIncrediblesWarp((xCounter*)toParamWidget);
        else if (toParam[0] != 0.0f)
            zUIIncrediblesWarpDirect(toParam[0]);
        else {
            xRumble::Manager::Get().Reset();
            zUIIncrediblesWarp(SCENE_ID_MNU_START);
        }
        break;
    case eEventSceneEnableDraw:
        if (!globals.sceneCur->pendingPortal || globals.sceneCur->pendingPortal->passet->sceneID == globals.sceneCur->sceneID) {
            zSceneEnableDrawing(globals.sceneCur, true);
        }
        break;
    case eEventSceneDisableDraw:
        zSceneEnableDrawing(globals.sceneCur, false);
        break;
    case eEventSetCameraStartOrientation:
        zCamSetStartOrientation(toParamWidgetID);
        break;
    case eEventCreditsStart:
        xCMstart((xCreditsData*)toParamWidget, toParam[0], xb);
        break;
    case eEventCreditsStop:
        xCMstop();
        break;
    case eEventCreditsSetDest:
        xCMsetDest(toParam[0], toParam[1], toParam[2], toParam[3]);
        break;
    case eEventUIEnableHDR:
        zUIMgrEnableHDR(true);
        break;
    case eEventUIDisableHDR:
        zUIMgrEnableHDR(false);
        break;
    case eEventAutoSave:
        if (globals.autoSaveFeature)
            zSaveLoad_TriggerAutoSave();
        break;
    case eEventUIXboxDemoExitToLauncher:
        if (GCN_DEMO_PARAM) {
            ResetButton::ResetSystem();
        }
        break;
    case eEventOpenBonus:
        if (toParam[0] < 0.0f)
            zUIIncrediblesPlayedMovie(-toParam[0]);
        else
            zUIIncrediblesOpenBonus(toParam[0]);
        break;
    case UNUSED_eEventFlagLevel:
        xFAIL_MSG_L(1636,
                    "I was assured this event was not being used... It certainly doesn't do anything, so why send it this event?");
        break;
    case eEventUIResetUnlockables:
        zUIIncrediblesResetGame();
        break;
    case UNUSED_eEventUIGetBattleScenes:
        xASSERT_FMT_L(1644, 0, "Battle Mode is removed. How did you get here!?");
        break;
    case UNUSED_eEventUIIsBattleScene:
        xASSERT_FMT_L(1647, 0, "Battle Mode is removed. How did you get here!?");
        break;
    case eEventUIUnlock:
        xASSERT_L(1652, toParamWidget);
        ((zUI*)toParamWidget)->locked = false;
        break;
    case eEventUILock:
        xASSERT_L(1656, toParamWidget);
        ((zUI*)toParamWidget)->locked = true;
        break;
    case eEventCameraFocusOnAI:
        globals.cameraAIFocus = TRUE;
        break;
    case eEventCameraFocusOnAIReset:
        globals.cameraAIFocus = FALSE;
        break;
    case eEventCameraYTrackingOn:
    case eEventCameraYTrackingReset:
        zCamSetYTracking(toEvent == eEventCameraYTrackingOn);
        break;
    case eEventEnable:
    case eEventCookingMinigameStart:
        zMiniME::StartMinigame(toParamWidgetID, toParam[0], toParam);
        break;
    case eEventMiniGameSetPlayerCount:
    {
        xCounter* counter = (xCounter*)toParamWidget;
        globals.mgManager->SetUserSetPlayerCount(counter->count);
        break;
    }
    case eEventMiniGameReset:
        zSceneReset();
        globals.mgManager->Reset();
        break;
    case eEventSceneBegin:
    case eEventSceneEnd:
    case eEventRoomBegin:
    case eEventRoomEnd:
    case eEventNPCPlayAnim:
        break;
    default:
        DBprintf(DBML_VDBG, "ZDSP: Unknown event %d\n", toEvent);
        break;
    }
}

static void WRAP_xsnd_setMusicVolume(S32 volLevel)
{
    xVALIDATE_L(1715, volLevel>=0);
    F32 flt_snd = 0.1f * volLevel;
    flt_snd = CLAMP(flt_snd, 0.0f, 1.0f);
    xSndMixerSetVolume(xSndMixerFader_MUSIC_GROUP, flt_snd);
}

static void WRAP_xsnd_setSFXVolume(S32 volLevel)
{
    xVALIDATE_L(1725, volLevel>=0);
    F32 flt_snd = 0.1f * volLevel;
    flt_snd = CLAMP(flt_snd, 0.0f, 1.0f);
    xSndMixerSetVolume(xSndMixerFader_SFX_GROUP, flt_snd);
}

#if DEBUG
static const char* ZDSP_db_cmdStr(en_DISPATCH_COMMAND cmd)
{
    return g_zdsp_cmdstrz[cmd];
}

static void ZDSP_db_logsetup()
{
    if (!g_zdsp_dblog_init) {
        xDebugModeAdd("dm_dispatcher", ZDSP_db_screenlog);
        g_zdsp_dblog_init = 1;
    }
}

static void ZDSP_db_screenlog()
{
}

DECOMP_FORCEACTIVE("ZDSP_DB: Keystroke: ", "X\n", "O\n", "Tri\n", "Square\n", "R1\n", "R2\n", "L1\n", "L2\n", "Up\n", "Down\n",
                   "Left\n", "Right\n", "\n")
#endif

#if DEBUG || RELEASE
DECOMP_FORCEACTIVE("task > 0", "Use 1..n ordering for tasks")
#endif

void zDispatcher_FindWorldTask(U32 sceneID, S32& world, S32& task)
{
    char sceneName[4];
    sceneName[0] = sceneID >> 24;
    sceneName[1] = (sceneID >> 16) & 0xFF;
    sceneName[2] = (sceneID >> 8) & 0xFF;
    sceneName[3] = sceneID & 0xFF;

    world = 0;
    task = 0;

    for (S32 i = 0; i < MAX_WORLDS; i++) {
        for (S32 j = 0; j < MAX_TASKS; j++) {
            if (*(U32*)sceneName == *(U32*)worlds[i].tasks[j].id) {
                world = i + 1;
                task = j + 1;
                return;
            }
        }
    }
}
