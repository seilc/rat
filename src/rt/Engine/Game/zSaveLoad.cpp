#include "xCommon.h"
#include "zSaveLoad.h"

#include "xDraw.h"
#include "xEnt.h"
#include "xHudText.h"
#include "xPad.h"
#include "xParMgr.h"
#include "xRenderBuffer.h"
#include "xsavegamepv.h"
#include "xserializer.h"
#include "xTextAsset.h"
#include "xTRC.h"
#include "zCam.h"
#include "zEvent.h"
#include "zGame.h"
#include "zGameState.h"
#include "zGlobals.h"
#include "zMain.h"
#include "zPlayer.h"
#include "zScene.h"
#include "zUICustomJoinScreenManager.h"
#include "zUICustomSaveLoad.h"
#include "zUICustomSysMessage.h"
#include "zUIIncredibles.h"

#include "decomp.h"

#define MAX_GAMESLOTS 3

// GUESSED NAMES, except SL_FALSE, SL_CANCEL
enum
{
    SL_FALSE,
    SL_TRUE,
    SL_CANCEL,
    SL_OKAY,
    SL_BACK,
    SL_NOCARD,
    SL_UNFORMATTED,
    SL_DAMAGED,
    SL_YANKED,
    SL_WRONGDEVICE,
    SL_NOSPACE,
    SL_FORMATTED,
    SL_NOOVERWRITE,
    SL_RETRY,
    SL_CONTINUE
};

// GUESSED NAMES
enum
{
    SL_UI_LD_GAMESLOT_GROUP,
    SL_UI_LD_MC_GROUP,
    SL_UI_LOADSAVE_FORMATPROMPT_GROUP,
    SL_UI_LOADSAVE_MCMISSING_GROUP,
    SL_UI_LD_MC_1,
    SL_UI_LD_MC_2,
    SL_UI_LD_SLOT0,
    SL_UI_LD_SLOT1,
    SL_UI_LD_SLOT2,
    SL_UI_LD_GAMESLOT_3,
    SL_UI_LD_GAMESLOT_4,
    SL_UI_LD_GAMESLOT_5,
    SL_UI_LD_GAMESLOT_6,
    SL_UI_LD_GAMESLOT_7,
    SL_UI_LOAD_FORMATPROMPT,
    SL_UI_SAVE_FORMATYES,
    SL_UI_SAVE_FORMATNO,
    SL_UI_SAVE_MCMISSING,
    SL_UI_LOAD_NOGAMES,
    SL_UI_LOAD_NOGAME,
    SL_UI_START_GROUP,
    SL_UI_SV_GAMESLOT_GROUP,
    SL_UI_SV_MC_GROUP,
    SL_UI_SV_MC_1,
    SL_UI_SV_MC_2,
    SL_UI_SV_SLOT0,
    SL_UI_SV_SLOT1,
    SL_UI_SV_SLOT2,
    SL_UI_SV_GAMESLOT_3,
    SL_UI_SV_GAMESLOT_4,
    SL_UI_SV_GAMESLOT_5,
    SL_UI_SV_GAMESLOT_6,
    SL_UI_SV_GAMESLOT_7,
    SL_UI_SAVE_FORMATPROMPT,
    SL_UI_SAVE_OVERWRITE,
    SL_UI_SAVE_MCDAMAGED,
    SL_UI_LOADSAVE_MCMISSING_GROUP_2,
    SL_UI_SAVE_NOSPACE,
    SL_UI_SAVE_NOSPACEGAME,
    SL_UI_LOAD_DONTREMOVE,
    SL_UI_SAVE_DONTREMOVE,
    SL_UI_SAVE_DONTREMOVE_2,
    SL_UI_LOAD_BADLOAD,
    SL_UI_SAVE_BADSAVE,
    SL_UI_LOAD_BADFORMAT,
    SL_UI_LOAD_BADFORMATNOMC,
    SL_UI_SAVE_BADFORMAT,
    SL_UI_SAVE_BADFORMATNOMC,
    SL_UI_LOAD_FORMATCONFIRM,
    SL_UI_SAVE_FORMATCONFIRM,
    SL_UI_SAVE_FORMATGROUP,
    SL_UI_SAVE_DISKFREE,
    SL_UI_SAVE_DISKFREE_2,
    SL_UI_SAVE_DAMAGEDMC,
    SL_UI_SAVE_CARDYANKED,
    SL_UI_LOAD_MCDAMAGED,
    SL_UI_SAVE_MCDAMAGED_2,
    SL_UI_SAVE_CARDWRONGDEVICE,
    SL_UI_SAVE_CARDWRONGDEVICE_2,
    SL_UI_LOAD_DAMAGEDSAVE,
    SL_UI_LOAD_DAMAGEDSAVE_2,
    SL_UI_SAVE_OVERWRITE_GROUP,
    SL_UI_SAVE_OVERWRITE_NO,
    SL_UI_PREV_SCREEN_HANDLER,
    SL_UI_LOADSAVE_OKBACK_PROMPT_CONTROLLER,
    SL_UI_LOADSAVE_BACK_PROMPT_CONTROLLER,
    SL_UI_LOADSAVE_PROMPT_CONTROLLER,
    SL_UI_SAVE_COMPLETED,
    SL_UI_LOADSAVE_YESNO_PROMPT_CONTROLLER,
    SL_UI_LOAD_COMPLETED,
    SL_UI_MC_NOW_CHECKING,
    SL_UI_LOAD_NOFORMAT,
    SL_UI_COUNT
};

struct zSaveLoadUI
{
    U32 entry;
    U32 nameID;
    char* name;
};

static U32 saveSuccess;
static F32 saveload_time_elapsed = 0.01f;
static F32 saveload_time_last;
static F32 saveload_time_current;
static S32 currentCard = -1;
static S32 currentGame = -1;
static S32 saveLoadPromptSel;
static S32 badCard;
static U32 startSceneID;
static S32 sAvailable;
static S32 sNeeded;
static S32 sAccessType;
static F32 dontPoll = 1.0f;
S32 autoSaveCard = -1;
S32 prevSelectCard = -1;
S32 prevSelectGame = -1;

// loadState, saveState
// GUESSED NAMES
#define k_ZSAVELOAD_STATE_CARD_CHECK 0
#define k_ZSAVELOAD_STATE_CARD_PICK 1
#define k_ZSAVELOAD_STATE_GAME_SELECT 2
#define k_ZSAVELOAD_STATE_DONE 6
#define k_ZSAVELOAD_STATE_LOAD_BACK 8
#define k_ZSAVELOAD_STATE_LOAD_GAME 9
#define k_ZSAVELOAD_STATE_SAVE_GAME 10
#define k_ZSAVELOAD_STATE_SAVE_BACK 11
#define k_ZSAVELOAD_STATE_CONTINUE 12

namespace {
bool sIsLoading = true;
S32 loadState;
S32 saveState;
} // namespace

static char currSceneStr[32] = "TEMP";
static char sceneRead[32] = "0000";
S32 g_promptUserSelection = k_ZSAVELOAD_PROMPT_NONE;

zSaveLoadUI zSaveLoadUITable[SL_UI_COUNT + 1] = {
    { SL_UI_LD_GAMESLOT_GROUP, 0, "UI SAVE GAMESLOT GROUP" },
    { SL_UI_LD_MC_GROUP, 0, "UI SAVE MC GROUP" },
    { SL_UI_LOADSAVE_FORMATPROMPT_GROUP, 0, "UI LOADSAVE FORMATPROMPT GROUP" },
    { SL_UI_LOADSAVE_MCMISSING_GROUP, 0, "UI LOADSAVE MCMISSING GROUP" },
    { SL_UI_LD_MC_1, 0, "UI SAVE MC 1 TEXT" },
    { SL_UI_LD_MC_2, 0, "UI SAVE MC 2 TEXT" },
    { SL_UI_LD_SLOT0, 0, "UI SAVE SLOT0 TEXT" },
    { SL_UI_LD_SLOT1, 0, "UI SAVE SLOT1 TEXT" },
    { SL_UI_LD_SLOT2, 0, "UI SAVE SLOT2 TEXT" },
    { SL_UI_LD_GAMESLOT_3, 0, "ld gameslot 3" },
    { SL_UI_LD_GAMESLOT_4, 0, "ld gameslot 4" },
    { SL_UI_LD_GAMESLOT_5, 0, "ld gameslot 5" },
    { SL_UI_LD_GAMESLOT_6, 0, "ld gameslot 6" },
    { SL_UI_LD_GAMESLOT_7, 0, "ld gameslot 7" },
    { SL_UI_LOAD_FORMATPROMPT, 0, "UI TXT LOAD FORMATPROMPT" },
    { SL_UI_SAVE_FORMATYES, 0, "UI SAVE FORMATYES TEXT" },
    { SL_UI_SAVE_FORMATNO, 0, "UI SAVE FORMATNO TEXT" },
    { SL_UI_SAVE_MCMISSING, 0, "UI TXT SAVE MCMISSING" },
    { SL_UI_LOAD_NOGAMES, 0, "UI TXT LOAD NOGAMES" },
    { SL_UI_LOAD_NOGAME, 0, "UI TXT LOAD NOGAME" },
    { SL_UI_START_GROUP, 0, "start group" },
    { SL_UI_SV_GAMESLOT_GROUP, 0, "UI SAVE GAMESLOT GROUP" },
    { SL_UI_SV_MC_GROUP, 0, "UI SAVE MC GROUP" },
    { SL_UI_SV_MC_1, 0, "UI SAVE MC 1 TEXT" },
    { SL_UI_SV_MC_2, 0, "UI SAVE MC 2 TEXT" },
    { SL_UI_SV_SLOT0, 0, "UI SAVE SLOT0 TEXT" },
    { SL_UI_SV_SLOT1, 0, "UI SAVE SLOT1 TEXT" },
    { SL_UI_SV_SLOT2, 0, "UI SAVE SLOT2 TEXT" },
    { SL_UI_SV_GAMESLOT_3, 0, "sv gameslot 3" },
    { SL_UI_SV_GAMESLOT_4, 0, "sv gameslot 4" },
    { SL_UI_SV_GAMESLOT_5, 0, "sv gameslot 5" },
    { SL_UI_SV_GAMESLOT_6, 0, "sv gameslot 6" },
    { SL_UI_SV_GAMESLOT_7, 0, "sv gameslot 7" },
    { SL_UI_SAVE_FORMATPROMPT, 0, "UI TXT SAVE FORMATPROMPT" },
    { SL_UI_SAVE_OVERWRITE, 0, "UI TXT SAVE OVERWRITE" },
    { SL_UI_SAVE_MCDAMAGED, 0, "UI TXT SAVE MCDAMAGED" },
    { SL_UI_LOADSAVE_MCMISSING_GROUP_2, 0, "UI LOADSAVE MCMISSING GROUP" },
    { SL_UI_SAVE_NOSPACE, 0, "UI TXT SAVE NOSPACE" },
    { SL_UI_SAVE_NOSPACEGAME, 0, "UI TXT SAVE NOSPACEGAME" },
    { SL_UI_LOAD_DONTREMOVE, 0, "UI TXT LOAD DONTREMOVE" },
    { SL_UI_SAVE_DONTREMOVE, 0, "UI TXT SAVE DONTREMOVE" },
    { SL_UI_SAVE_DONTREMOVE_2, 0, "UI TXT SAVE DONTREMOVE" },
    { SL_UI_LOAD_BADLOAD, 0, "UI TXT LOAD BADLOAD" },
    { SL_UI_SAVE_BADSAVE, 0, "UI TXT SAVE BADSAVE" },
    { SL_UI_LOAD_BADFORMAT, 0, "UI TXT LOAD BADFORMAT" },
    { SL_UI_LOAD_BADFORMATNOMC, 0, "UI TXT LOAD BADFORMATNOMC" },
    { SL_UI_SAVE_BADFORMAT, 0, "UI TXT SAVE BADFORMAT" },
    { SL_UI_SAVE_BADFORMATNOMC, 0, "UI TXT SAVE BADFORMATNOMC" },
    { SL_UI_LOAD_FORMATCONFIRM, 0, "UI LOAD FORMATCONFIRM TEXT" },
    { SL_UI_SAVE_FORMATCONFIRM, 0, "UI SAVE FORMATCONFIRM TEXT" },
    { SL_UI_SAVE_FORMATGROUP, 0, "UI SAVE FORMATGROUP" },
    { SL_UI_SAVE_DISKFREE, 0, "UI SAVE DISKFREE TEXT" },
    { SL_UI_SAVE_DISKFREE_2, 0, "UI SAVE DISKFREE TEXT" },
    { SL_UI_SAVE_DAMAGEDMC, 0, "UI TXT SAVE DAMAGEDMC" },
    { SL_UI_SAVE_CARDYANKED, 0, "UI TXT SAVE CARDYANKED" },
    { SL_UI_LOAD_MCDAMAGED, 0, "UI TXT LOAD MCDAMAGED" },
    { SL_UI_SAVE_MCDAMAGED_2, 0, "UI TXT SAVE MCDAMAGED" },
    { SL_UI_SAVE_CARDWRONGDEVICE, 0, "UI TXT SAVE CARDWRONGDEVICE" },
    { SL_UI_SAVE_CARDWRONGDEVICE_2, 0, "UI TXT SAVE CARDWRONGDEVICE" },
    { SL_UI_LOAD_DAMAGEDSAVE, 0, "UI TXT LOAD DAMAGEDSAVE" },
    { SL_UI_LOAD_DAMAGEDSAVE_2, 0, "UI TXT LOAD DAMAGEDSAVE" },
    { SL_UI_SAVE_OVERWRITE_GROUP, 0, "UI SAVE OVERWRITE GROUP" },
    { SL_UI_SAVE_OVERWRITE_NO, 0, "UI SAVE OVERWRITE NO TEXT" },
    { SL_UI_PREV_SCREEN_HANDLER, 0, "UI PREV SCREEN HANDLER" },
    { SL_UI_LOADSAVE_OKBACK_PROMPT_CONTROLLER, 0, "UI LOADSAVE OKBACK PROMPT CONTROLLER" },
    { SL_UI_LOADSAVE_BACK_PROMPT_CONTROLLER, 0, "UI LOADSAVE BACK PROMPT CONTROLLER" },
    { SL_UI_LOADSAVE_PROMPT_CONTROLLER, 0, "UI LOADSAVE PROMPT CONTROLLER" },
    { SL_UI_SAVE_COMPLETED, 0, "UI TXT SAVE COMPLETED" },
    { SL_UI_LOADSAVE_YESNO_PROMPT_CONTROLLER, 0, "UI LOADSAVE YESNO PROMPT CONTROLLER" },
    { SL_UI_LOAD_COMPLETED, 0, "UI TXT LOAD COMPLETED" },
    { SL_UI_MC_NOW_CHECKING, 0, "UI TXT MC NOW CHECKING" },
    { SL_UI_LOAD_NOFORMAT, 0, "UI TXT LOAD NOFORMAT" },
    { 0, 0, NULL },
};

zSaveLoadGame zSaveLoadGameTable[MAX_GAMESLOTS];

namespace {

void WaitAndSpin(F32 sec)
{
    S64 startTime = iTimeGet();
    S64 now = startTime;
    while (iTimeDiffSec(startTime, now) < sec) {
        if (globals.autoSaveFeature) {
            XSGAutoData* autodata = xSGAutoSave_GetCache();
            if (autodata)
                autodata->Refresh();
        }
        zSaveLoad_Tick();
        now = iTimeGet();
    }
}

void zUI_SysMessage(S32 msgType, U32 event, bool delay)
{
    F32 toParams[4] = { 0.0f, msgType, 0.0f, 0.0f };
    *(U32*)&toParams[0] = zSaveLoadUITable[event].nameID;
    pUICustomSaveLoadManager->HandleEvent(NULL, eEventVisible, toParams, NULL, 0);

    if (delay)
        WaitAndSpin(3.02f);
}

void zUI_SysMessageID(S32 msgType, U32 msgID, bool delay)
{
    F32 toParams[4] = { 0.0f, msgType, 0.0f, 0.0f };
    *(U32*)&toParams[0] = msgID;
    pUICustomSaveLoadManager->HandleEvent(NULL, eEventVisible, toParams, NULL, 0);
    if (delay)
        WaitAndSpin(3.02f);
}

void UnselectGameSlot(bool resetMotion)
{
    zUI* gc0 = (zUI*)zSceneFindObject(xStrHash("UI SAVE SLOT0 TEXT"));
    zUI* gc1 = (zUI*)zSceneFindObject(xStrHash("UI SAVE SLOT1 TEXT"));
    zUI* gc2 = (zUI*)zSceneFindObject(xStrHash("UI SAVE SLOT2 TEXT"));
    if (gc0 && gc0->selected)
        zSaveLoad_UIEvent(SL_UI_LD_SLOT0, eEventUIUnselect);
    if (gc1 && gc1->selected) {
        zSaveLoad_UIEvent(SL_UI_LD_SLOT1, eEventUIUnselect);
        if (resetMotion)
            zSaveLoad_UIEvent(SL_UI_LD_SLOT1, eEventUIResetMotion);
    }
    if (gc2 && gc2->selected) {
        zSaveLoad_UIEvent(SL_UI_LD_SLOT2, eEventUIUnselect);
        if (resetMotion)
            zSaveLoad_UIEvent(SL_UI_LD_SLOT2, eEventUIResetMotion);
    }
}

} // namespace

void zSaveLoad_Tick()
{
    saveload_time_current = (1.0f / OS_TIMER_CLOCK) * iTimeGet();
    saveload_time_elapsed = saveload_time_current - saveload_time_last;
    if (saveload_time_elapsed < 0.0f) {
        saveload_time_elapsed = SECS_PER_VBLANK;
        DBprintf(DBML_DBG, "zGameLoop: WAY jacked up saveload_time_elapsed! (%f)\n", saveload_time_elapsed);
    }
    else if (saveload_time_elapsed > 0.1f) {
        saveload_time_elapsed = SECS_PER_VBLANK;
        DBprintf(DBML_DBG, "zGameLoop: jacked up time_elapsed (%f) ... DMA? IRQ?\n", saveload_time_elapsed);
    }

    dontPoll -= saveload_time_elapsed;

    saveload_time_last = saveload_time_current;

    sTimeCurrent = iTimeGet();
    sTimeElapsed = iTimeDiffSec(sTimeLast, sTimeCurrent);
    sTimeLast = sTimeCurrent;

    xSTATS_BEGIN_CPU();

    if (saveState != k_ZSAVELOAD_STATE_SAVE_GAME && loadState != k_ZSAVELOAD_STATE_LOAD_GAME) {
        xPadUpdateAllPads(saveload_time_elapsed);
        xTRCUpdate(0);

        bool showTRCMessage = true;
        S32 startidx = 0;
        showTRCMessage = showTRCMessage && false && !globals.NoPadCheck;

        if (showTRCMessage) {
            S32 trccount = zUIGetActivePlayersAtInitiatedPause();
            if (trccount)
                ((zUICustomJoinScreenManager*)pUICustomDropJoinSceneManager)->SetDropJoinText(trccount);
            xTRCPadDisplayMessage(startidx, TRC_PadMissing);
        }
    }

    iTRC_CHECK_L(517);

    xDrawBegin();

    xParMgrUpdate(saveload_time_elapsed);

    zSceneUpdate(saveload_time_elapsed);

    xMat4x3 playerMat = *xEntGetFrame(CURPLAYERS[0]);
    playerMat.pos.y += 0.6f;
    xSndSetListenerData(xSndListener_CAMERA, &globals.cam->mat, globals.cam->vel);
    xVec3 playerVel;
    playerVel.ScaleDiff(CURPLAYERS[0]->frame->mat.pos, CURPLAYERS[0]->frame->oldmat.pos, 1.0f / sTimeElapsed);
    xSndSetListenerData(xSndListener_PLAYER, &playerMat, playerVel);
    xSndMgrUpdate(0.0f);

    zCamUpdate(saveload_time_elapsed);
    zCamPrepareRender();
    zCamBeginRender();
    zSceneRender();
    xDebugUpdate();
    xSTATS_END_CPU();
    xDrawEnd();
    zCamEndRender();

#if DEBUG || RELEASE
    if (gScreenDump == exSD_NATIVE)
        iDebugScreenDump(globals.screen->icam);
#endif
    iCameraShowRaster(globals.screen->icam);
    gFrameCount++;
}

U32 zSaveLoad_poll(S32 retValue)
{
    if (dontPoll < 0.0f) {
        dontPoll = 1.0f;
        S32 val = zSaveLoad_CardCheckSingle(currentCard);
        if (!val) {
            saveLoadPromptSel = retValue;
            currentGame = 0;
            XSGAutoData* autodata = xSGAutoSave_GetCache();
            if (autodata)
                autodata->Discard();
        }
        return 1;
    }
    return 0;
}

void zSaveLoadInit()
{
    zSaveLoadUITableInit(zSaveLoadUITable);
    zSaveLoadGameTableInit(zSaveLoadGameTable);
}

void zSaveLoadGameTableInit(zSaveLoadGame* table)
{
    for (S32 i = 0; i < MAX_GAMESLOTS; i++) {
        table[i].label[0] = '\0';
        table[i].date[0] = '\0';
        table[i].progress = 0;
        table[i].size = 0;
        table[i].thumbIconIndex = 0;
    }
}

void zSaveLoadUITableInit(zSaveLoadUI* table)
{
    for (S32 i = 0; i < SL_UI_COUNT; i++) {
        table[i].nameID = xStrHash(table[i].name);
    }
}

void zSaveLoad_UIEvent(S32 ui, U32 event)
{
    U32 id = zSaveLoadUITable[ui].nameID;
    xBase* sendTo = zSceneFindObject(id);
    xASSERT_L(616, sendTo);
    zEntEvent(sendTo, event);
}

st_XSAVEGAME_DATA* zSaveLoadSGInit(en_SAVEGAME_MODE mode)
{
    if (mode == XSG_MODE_LOAD)
        zUI_SysMessage(k_ZUISAVELOAD_MSG_INFO, SL_UI_LOAD_DONTREMOVE, false);
    else
        zUI_SysMessage(k_ZUISAVELOAD_MSG_INFO, SL_UI_SAVE_DONTREMOVE, false);
    WaitAndSpin(1.0f);
    return xSGInit(mode);
}

S32 zSaveLoadSGDone(st_XSAVEGAME_DATA* xsgdata)
{
    return xSGDone(xsgdata);
}
S32 zSaveLoad_getgame()
{
    return currentGame;
}
S32 zSaveLoad_getcard()
{
    return currentCard;
}
S32 zSaveLoad_getMCavailable()
{
    return sAvailable;
}
S32 zSaveLoad_getMCneeded()
{
    return sNeeded;
}
S32 zSaveLoad_getMCAccessType()
{
    return sAccessType;
}
S32 zSaveLoadGetAutoSaveCard()
{
    return autoSaveCard;
}

S32 format(S32 num, S32 mode)
{
    st_XSAVEGAME_DATA* ldinst = NULL;
    ldinst = zSaveLoadSGInit(mode == k_ZSAVELOAD_MODE_LOAD ? XSG_MODE_LOAD : XSG_MODE_SAVE);
    xVALIDATE_L(674, ldinst);
    S32 tgtcnt, tgtmax, rc = SL_FALSE;
    tgtcnt = xSGTgtCount(ldinst, &tgtmax);
    switch (tgtcnt) {
    case 2:
        xSGTgtSelect(ldinst, num);
        rc = xSGTgtFormatTgt(ldinst, num);
        DBprintf(DBML_TEST, "Target %d %s formatted\n", num, rc ? "is" : "is not");
        zSaveLoadSGDone(ldinst);
        if (rc == -1) {
            zSaveLoad_ErrorFormatCardYankedPrompt(mode);
            rc = SL_NOCARD;
            break;
        }
        if (rc == 0) {
            DECOMP_FORCEVREGS(mode);
            zSaveLoad_ErrorFormatPrompt(mode);
        }
        if (rc)
            rc = SL_TRUE;
        break;
    case 1:
    {
        S32 tgtslot = xSGTgtPhysSlotIdx(ldinst, 0);
        if (tgtslot != num) {
            zSaveLoadSGDone(ldinst);
            rc = SL_NOCARD;
            break;
        }
        if (tgtslot ^ num) { zSaveLoadSGDone(ldinst); break; }
        xSGTgtSelect(ldinst, 0);
        rc = xSGTgtFormatTgt(ldinst, 0);
        DBprintf(DBML_TEST, "Target %d %s formatted\n", num, rc ? "is" : "is not");
        zSaveLoadSGDone(ldinst);
        if (rc == -1) {
            zSaveLoad_ErrorFormatCardYankedPrompt(mode);
            rc = SL_NOCARD;
            break;
        } else if (rc == 0) {
            zSaveLoad_ErrorFormatPrompt(mode);
        }
        break;
    }
    case 0:
        rc = SL_NOCARD;
        zSaveLoadSGDone(ldinst);
        break;
    }
    return rc;
}

S32 CardtoTgt(S32 card)
{
    st_XSAVEGAME_DATA* ldinst = NULL;
    ldinst = xSGInit(XSG_MODE_LOAD);
    xVALIDATE_L(793, ldinst);
    S32 tgtcnt, tgtmax;
    tgtcnt = xSGTgtCount(ldinst, &tgtmax);
    switch (tgtcnt) {
    case 2:
        xSGDone(ldinst);
        return card;
    case 1:
        xSGDone(ldinst);
        return 0;
    case 0:
        xSGDone(ldinst);
        return -1;
    }
    return -1;
}

S32 zSaveLoad_CardCount()
{
    st_XSAVEGAME_DATA* ldinst = NULL;
    ldinst = xSGInit(XSG_MODE_LOAD);
    xVALIDATE_L(834, ldinst);
    S32 tgtcnt, tgtmax;
    tgtcnt = xSGTgtCount(ldinst, &tgtmax);
    xSGDone(ldinst);
    if (tgtcnt)
        return 1;
    return 0;
}

S32 zSaveLoad_Loop(bool freeInv, S32 returnEvent, S32 pollEvent)
{
    saveLoadPromptSel = -1;
    while (saveLoadPromptSel == -1) {
        zSaveLoad_Tick();
        if (pollEvent > -1)
            zSaveLoad_poll(pollEvent);
    }
    if (freeInv)
        zSaveLoad_UIEvent(SL_UI_SAVE_DISKFREE_2, eEventInvisible);
    if (returnEvent > -1)
        return returnEvent;
    return saveLoadPromptSel;
}

S32 zSaveLoad_CardPrompt(S32 mode)
{
    zUI_SysMessage(mode == k_ZSAVELOAD_MODE_LOAD ? k_ZUISAVELOAD_MSG_CONTINUE : k_ZUISAVELOAD_MSG_CONTINUE_NO_SAVE, SL_UI_SAVE_MCMISSING, false);
    return zSaveLoad_Loop(false);
}

S32 zSaveLoad_CardPromptFormat(S32 mode)
{
    zUI_SysMessage(mode == k_ZSAVELOAD_MODE_LOAD ? k_ZUISAVELOAD_MSG_FORMAT : k_ZUISAVELOAD_MSG_FORMAT_NO_SAVE, SL_UI_SAVE_FORMATPROMPT, false);
    saveLoadPromptSel = -1;
    while (saveLoadPromptSel == -1) {
        zSaveLoad_Tick();
    }
    return saveLoadPromptSel;
}

S32 zSaveLoad_CardPromptSpace(S32 mode)
{
    zUI_SysMessage(mode == k_ZSAVELOAD_MODE_LOAD ? k_ZUISAVELOAD_MSG_CONTINUE : k_ZUISAVELOAD_MSG_CONTINUE_NO_SAVE, SL_UI_SAVE_NOSPACE, false);
    return zSaveLoad_Loop(false);
}

S32 zSaveLoad_CardPromptGames(S32 mode)
{
    zUI_SysMessage(mode == k_ZSAVELOAD_MODE_LOAD ? k_ZUISAVELOAD_MSG_CONTINUE : k_ZUISAVELOAD_MSG_CONTINUE_NO_SAVE, SL_UI_LOAD_NOGAMES, false);
    return zSaveLoad_Loop(false);
}

S32 zSaveLoad_CardPromptGameSlotEmpty(S32 mode)
{
    zUI_SysMessage(mode == k_ZSAVELOAD_MODE_LOAD ? k_ZUISAVELOAD_MSG_CONTINUE : k_ZUISAVELOAD_MSG_CONTINUE_NO_SAVE, SL_UI_LOAD_NOGAME, false);
    return zSaveLoad_Loop(false, -1, SL_NOCARD);
}

S32 zSaveLoad_CardPromptOverwrite()
{
    zUI_SysMessage(k_ZUISAVELOAD_MSG_RESPONSE, SL_UI_SAVE_OVERWRITE, false);
    return zSaveLoad_Loop(false, -1, SL_NOCARD);
}

S32 zSaveLoad_ErrorPrompt(S32 mode)
{
    zUI_SysMessage(mode == k_ZSAVELOAD_MODE_LOAD ? k_ZUISAVELOAD_MSG_CONTINUE : k_ZUISAVELOAD_MSG_CONTINUE_NO_SAVE, mode == k_ZSAVELOAD_MODE_LOAD ? SL_UI_LOAD_BADLOAD : SL_UI_SAVE_BADSAVE, false);
    if (mode == k_ZSAVELOAD_MODE_SAVE)
        zSaveLoad_UIEvent(SL_UI_SAVE_DISKFREE_2, eEventInvisible);
    saveLoadPromptSel = -1;
    while (saveLoadPromptSel == -1)
        zSaveLoad_Tick();
    return saveLoadPromptSel;
}

S32 zSaveLoad_DamagedSaveGameErrorPrompt(S32)
{
    zUI_SysMessage(k_ZUISAVELOAD_MSG_CONFIRM, SL_UI_LOAD_DAMAGEDSAVE, false);
    return zSaveLoad_Loop(true);
}

S32 zSaveLoad_CardWrongDeviceErrorPrompt(S32 mode)
{
    zUI_SysMessage(mode == k_ZSAVELOAD_MODE_LOAD ? k_ZUISAVELOAD_MSG_CONTINUE : k_ZUISAVELOAD_MSG_CONTINUE_NO_SAVE, mode == k_ZSAVELOAD_MODE_LOAD ? SL_UI_SAVE_CARDWRONGDEVICE : SL_UI_SAVE_CARDWRONGDEVICE_2, false);
    return zSaveLoad_Loop(true);
}

S32 zSaveLoad_CardDamagedErrorPrompt(S32 mode)
{
    zUI_SysMessage(mode == k_ZSAVELOAD_MODE_LOAD ? k_ZUISAVELOAD_MSG_CONTINUE : k_ZUISAVELOAD_MSG_CONTINUE_NO_SAVE, mode == k_ZSAVELOAD_MODE_LOAD ? SL_UI_LOAD_MCDAMAGED : SL_UI_SAVE_MCDAMAGED_2, false);
    return zSaveLoad_Loop(true);
}

S32 zSaveLoad_SaveDamagedErrorPrompt(S32 mode)
{
    zUI_SysMessage(mode == k_ZSAVELOAD_MODE_LOAD ? k_ZUISAVELOAD_MSG_CONTINUE : k_ZUISAVELOAD_MSG_CONTINUE_NO_SAVE, SL_UI_SAVE_DAMAGEDMC, false);
    return zSaveLoad_Loop(true);
}

S32 zSaveLoad_CardYankedErrorPrompt(S32 mode)
{
    zUI_SysMessage(mode == k_ZSAVELOAD_MODE_LOAD ? k_ZUISAVELOAD_MSG_CONTINUE : k_ZUISAVELOAD_MSG_CONTINUE_NO_SAVE, SL_UI_SAVE_CARDYANKED, false);
    return zSaveLoad_Loop(true);
}

S32 zSaveLoad_ErrorFormatPrompt(S32 mode)
{
    zUI_SysMessage(mode == k_ZSAVELOAD_MODE_LOAD ? k_ZUISAVELOAD_MSG_CONTINUE : k_ZUISAVELOAD_MSG_CONTINUE_NO_SAVE, mode == k_ZSAVELOAD_MODE_LOAD ? SL_UI_LOAD_BADFORMAT : SL_UI_SAVE_BADFORMAT, false);
    return zSaveLoad_Loop(true, SL_UNFORMATTED);
}

S32 zSaveLoad_ErrorFormatCardYankedPrompt(S32 mode)
{
    zUI_SysMessage(mode == k_ZSAVELOAD_MODE_LOAD ? k_ZUISAVELOAD_MSG_CONTINUE : k_ZUISAVELOAD_MSG_CONTINUE_NO_SAVE, mode == k_ZSAVELOAD_MODE_LOAD ? SL_UI_LOAD_BADFORMATNOMC : SL_UI_SAVE_BADFORMATNOMC, false);
    return zSaveLoad_Loop(true, SL_UNFORMATTED);
}

S32 zSaveLoad_CardCheckSingle(S32 num)
{
    st_XSAVEGAME_DATA* ldinst = NULL;
    ldinst = xSGInit(XSG_MODE_LOAD);
    xVALIDATE_L(1063, ldinst);
    S32 tgtcnt, tgtmax;
    tgtcnt = xSGTgtCount(ldinst, &tgtmax);
    S32 tgtslot, card;
    switch (tgtcnt) {
    case 2:
        xSGDone(ldinst);
        return SL_TRUE;
    case 1:
        tgtslot = xSGTgtPhysSlotIdx(ldinst, 0);
        xSGDone(ldinst);
        card = iSGCheckForWrongDevice();
        if (card >= 0) {
            if (card == num)
                return SL_WRONGDEVICE;
        }
        if (tgtslot == num)
            return SL_TRUE;
        return SL_FALSE;
    case 0:
        card = iSGCheckForWrongDevice();
        if (card >= 0) {
            xSGDone(ldinst);
            return card == num ? SL_WRONGDEVICE : 0;
        }
        xSGDone(ldinst);
        return SL_FALSE;
    }
    return -1;
}

S32 zSaveLoad_CardCheckFormattedSingle(S32 num)
{
    st_XSAVEGAME_DATA* ldinst = NULL;
    ldinst = xSGInit(XSG_MODE_LOAD);
    xVALIDATE_L(1142, ldinst);
    S32 tgtcnt, tgtmax, rc = SL_FALSE;
    tgtcnt = xSGTgtCount(ldinst, &tgtmax);
    switch (tgtcnt) {
    case 2:
        rc = xSGTgtIsFormat(ldinst, num);
        DBprintf(DBML_TEST, "Target %d %s formatted\n", num, rc ? "is" : "is not");
        switch (rc) {
        case -1:
            rc = SL_DAMAGED;
            break;
        case 1:
            rc = SL_TRUE;
            break;
        default:
            rc = SL_FALSE;
            break;
        }
        break;
    case 1:
    {
        S32 tgtslot = xSGTgtPhysSlotIdx(ldinst, 0);
        if (tgtslot != num) {
            rc = -1;
            break;
        }
        if (tgtslot ^ num) { DECOMP_FORCEVREGS(0); break; }
        rc = xSGTgtIsFormat(ldinst, 0);
        DBprintf(DBML_TEST, "Target %d %s formatted\n", num, rc ? "is" : "is not");
        switch (rc) {
        case -1:
            rc = SL_DAMAGED;
            break;
        case 1:
            rc = SL_TRUE;
            break;
        default:
            rc = SL_FALSE;
            break;
        }
        break;
    }
    case 0:
        rc = -1;
        break;
    }
    xSGDone(ldinst);
    return rc;
}

S32 zSaveLoad_CardCheckSpaceSingle_doCheck(st_XSAVEGAME_DATA* xsgdata, S32 num)
{
    S32 rc = 0;
    rc = xSGTgtIsFormat(xsgdata, num);
    xVALIDATE_L(1246, rc);
    if (rc <= 0)
        return SL_UNFORMATTED;
    rc = xSGTgtSelect(xsgdata, num);
    xVALIDATE_L(1251, rc);
    rc = xSGTgtHasGameDir(xsgdata, num);
    DBprintf(DBML_VDBG, "MemCard idx %d %s SD game directory\n", num, rc ? "has" : "does not have");
    if (rc == 1) {
        rc = xSGTgtHaveRoom(xsgdata, num, 0xCC00, -1, &sNeeded, &sAvailable);
    } else {
        rc = xSGTgtHaveRoom(xsgdata, num, 0xCC00, -1, &sNeeded, &sAvailable);
    }
    if (rc == 0) rc = SL_FALSE;
    return rc;
}

S32 zSaveLoad_CardCheckSpaceSingle(S32 num)
{
    st_XSAVEGAME_DATA* ldinst = NULL;
    ldinst = xSGInit(XSG_MODE_SAVE);
    xVALIDATE_L(1296, ldinst);
    S32 tgtcnt, tgtmax, rc = SL_FALSE;
    tgtcnt = xSGTgtCount(ldinst, &tgtmax);
    switch (tgtcnt) {
    case 2:
        rc = zSaveLoad_CardCheckSpaceSingle_doCheck(ldinst, num);
        if (rc)
            rc = SL_TRUE;
        break;
    case 1:
    {
        S32 tgtslot = xSGTgtPhysSlotIdx(ldinst, 0);
        if (tgtslot != num)
            rc = SL_NOCARD;
        if (tgtslot ^ num) { DECOMP_FORCEVREGS(0); break; }
        rc = zSaveLoad_CardCheckSpaceSingle_doCheck(ldinst, 0);
        break;
    }
    case 0:
        rc = SL_NOCARD;
        break;
    }
    xSGDone(ldinst);
    return rc;
}

S32 zSaveLoad_CardCheckGamesSingle_doCheck(st_XSAVEGAME_DATA* xsgdata, S32 num)
{
    S32 rc = 0;
    rc = xSGTgtIsFormat(xsgdata, num);
    xVALIDATE_L(1352, rc);
    if (rc <= 0)
        return SL_UNFORMATTED;
    rc = xSGTgtSelect(xsgdata, num);
    xVALIDATE_L(1357, rc);
    rc = xSGTgtHasGameDir(xsgdata, num);
    xVALIDATE_L(1359, rc);
    if (rc == 0)
        return SL_FALSE;
    rc = xSGTgtHaveRoom(xsgdata, num, 0xCC00, -1, &sNeeded, &sAvailable);
    if (rc == 0)
        rc = SL_FALSE;
    return rc;
}

S32 zSaveLoad_CardCheckGamesSingle(S32 num)
{
    st_XSAVEGAME_DATA* ldinst = NULL;
    ldinst = xSGInit(XSG_MODE_LOAD);
    xVALIDATE_L(1386, ldinst);
    S32 tgtcnt, tgtmax, rc = SL_FALSE;
    tgtcnt = xSGTgtCount(ldinst, &tgtmax);
    switch (tgtcnt) {
    case 2:
        rc = zSaveLoad_CardCheckGamesSingle_doCheck(ldinst, num);
        if (rc)
            rc = SL_TRUE;
        break;
    case 1:
    {
        S32 tgtslot = xSGTgtPhysSlotIdx(ldinst, 0);
        if (tgtslot != num)
            rc = SL_NOCARD;
        if (tgtslot ^ num) { DECOMP_FORCEVREGS(0); break; }
        rc = zSaveLoad_CardCheckGamesSingle_doCheck(ldinst, 0);
        break;
    }
    case 0:
        rc = SL_NOCARD;
        break;
    }
    xSGDone(ldinst);
    return rc;
}

S32 zSaveLoad_CardCheckSlotEmpty_hasGame_doCheck(st_XSAVEGAME_DATA* xsgdata, S32 num, S32 game)
{
    S32 rc = 0;
    rc = xSGTgtIsFormat(xsgdata, num);
    xVALIDATE_L(1449, rc);
    if (rc <= 0)
        return -1;
    rc = xSGTgtSelect(xsgdata, num);
    xVALIDATE_L(1460, rc);
    rc = xSGGameIsEmpty(xsgdata, game);
    xVALIDATE_L(1462, rc);
    if (rc) {
        rc = SL_FALSE;
    }
    else if (rc == 0) {
        rc = SL_TRUE;
    }
    return rc;
}

S32 zSaveLoad_CardCheckSlotEmpty_hasGame(S32 num, S32 game)
{
    st_XSAVEGAME_DATA* ldinst = NULL;
    ldinst = xSGInit(XSG_MODE_LOAD);
    xVALIDATE_L(1522, ldinst);
    S32 tgtcnt, tgtmax, rc = SL_FALSE;
    tgtcnt = xSGTgtCount(ldinst, &tgtmax);
    switch (tgtcnt) {
    case 2:
        rc = zSaveLoad_CardCheckSlotEmpty_hasGame_doCheck(ldinst, num, game);
        if (rc == SL_NOSPACE)
            break;
        if (rc == SL_FALSE)
            break;
        rc = SL_TRUE;
        break;
    case 1:
    {
        S32 tgtslot = xSGTgtPhysSlotIdx(ldinst, 0);
        if (tgtslot != num)
            rc = -1;
        if (tgtslot ^ num) { DECOMP_FORCEVREGS(0); break; }
        rc = zSaveLoad_CardCheckSlotEmpty_hasGame_doCheck(ldinst, 0, game);
        break;
    }
    case 0:
        rc = -1;
        break;
    }
    xSGDone(ldinst);
    return rc;
}

S32 zSaveLoad_CardCheckSlotOverwrite_Free(S32 num, S32 game)
{
    S32 result = zSaveLoad_CardCheckSlotEmpty_hasGame(num, game);
    switch (result) {
    case -1:
        return result;
    case SL_FALSE:
        return SL_TRUE;
    case SL_TRUE:
        return SL_FALSE;
    case SL_NOSPACE:
        return SL_NOSPACE;
    default:
        xFAIL_L(1610);
        return SL_FALSE;
    }
}

S32 zSaveLoad_CardCheck(S32 cardNumber, S32 mode)
{
    xASSERT_L(1620, cardNumber != -1);
    S32 result, cardResult = zSaveLoad_CardCheckSingle(cardNumber);
    if (zSaveLoad_CardCount() == 0)
        currentCard = -1;
    else
        currentCard = cardNumber;
    while (cardResult == SL_FALSE) {
        badCard = TRUE;
        result = zSaveLoad_CardPrompt(mode);
        if (result == SL_CANCEL || result == SL_BACK || result == SL_OKAY || result == SL_CONTINUE)
            return result;
        xASSERT_L(1640, cardNumber != -1);
        cardResult = zSaveLoad_CardCheckSingle(cardNumber);
        xASSERT_L(1642, cardNumber != -1);
        if (zSaveLoad_CardCount() == 0)
            currentCard = -1;
        else {
            if (cardResult == SL_FALSE)
                cardResult = zSaveLoad_CardCheckSingle(cardNumber);
            currentCard = cardNumber;
        }
    }
    if (cardResult == SL_WRONGDEVICE)
        return SL_WRONGDEVICE;
    if (result == SL_RETRY) {
        if (cardResult == SL_TRUE)
            return SL_TRUE;
        return result;
    }
    return SL_TRUE;
}

S32 zSaveLoad_CardCheckFormatted(S32 cardNumber, S32 mode)
{
    S32 result;
    while ((result = zSaveLoad_CardCheckFormattedSingle(cardNumber)) != SL_TRUE) {
        badCard = TRUE;
        if (result == -1 || result == SL_DAMAGED)
            return result;
        result = zSaveLoad_CardPromptFormat(mode);
        if (result == SL_CANCEL || result == SL_BACK || result == SL_CONTINUE || result == SL_RETRY)
            return result;
        sAccessType = k_ZSAVELOAD_ACCESS_FORMAT;
        result = format(cardNumber, mode);
        if (result != SL_TRUE)
            return result;
        return SL_FORMATTED;
    }
    return SL_TRUE;
}

S32 zSaveLoad_CardCheckValid(S32 cardNumber, S32 mode)
{
    if (mode == k_ZSAVELOAD_MODE_LOAD)
        return zSaveLoad_CardCheckGames(cardNumber, mode);
    return zSaveLoad_CardCheckSpace(cardNumber, mode);
}

S32 zSaveLoad_CardCheckSpace(S32 cardNumber, S32 mode)
{
    S32 result = zSaveLoad_CardCheckSpaceSingle(cardNumber);
    while (result != SL_TRUE && result != SL_OKAY) {
        badCard = TRUE;
        S32 tmp = zSaveLoad_CardCheckSpaceSingle(cardNumber);
        if (tmp == -1 || tmp == SL_UNFORMATTED || tmp == SL_NOCARD)
            return tmp;
        result = zSaveLoad_CardPromptSpace(mode);
        xASSERT_L(1749, cardNumber != -1);
        if (result == SL_RETRY)
            result = zSaveLoad_CardCheckSpaceSingle(cardNumber);
        if (result == SL_CANCEL || result == SL_BACK || result == SL_CONTINUE)
            return result;
    }
    return result;
}

S32 zSaveLoad_CardCheckGames(S32 cardNumber, S32 mode)
{
    S32 result = zSaveLoad_CardCheckGamesSingle(cardNumber);
    while (result != SL_TRUE && result != SL_OKAY) {
        badCard = TRUE;
        S32 tmp = zSaveLoad_CardCheckGamesSingle(cardNumber);
        if (tmp == -1 || tmp == SL_UNFORMATTED || tmp == SL_NOCARD)
            return tmp;
        result = zSaveLoad_CardPromptGames(mode);
        xASSERT_L(1774, cardNumber != -1);
        if (result == SL_RETRY)
            result = zSaveLoad_CardCheckGamesSingle(cardNumber);
        if (result == SL_CANCEL || result == SL_BACK || result == SL_CONTINUE)
            return result;
    }
    return result;
}

S32 zSaveLoad_CardCheckGameSlot(S32 cardNumber, S32 gameNumber, S32 mode)
{
    if (mode == k_ZSAVELOAD_MODE_LOAD)
        return zSaveLoad_CardCheckSlotEmpty(cardNumber, gameNumber, mode);
    return zSaveLoad_CardCheckSlotOverwrite(cardNumber, gameNumber);
}

S32 zSaveLoad_CardCheckSlotEmpty(S32 cardNumber, S32 gameNumber, S32 mode)
{
    S32 result = zSaveLoad_CardCheckSlotEmpty_hasGame(cardNumber, gameNumber);
    while (result != SL_TRUE && result != SL_OKAY) {
        result = zSaveLoad_CardCheckSlotEmpty_hasGame(cardNumber, gameNumber);
        if (result == -1 || result == SL_UNFORMATTED)
            return result;
        result = zSaveLoad_CardPromptGameSlotEmpty(mode);
        if (result == SL_CANCEL || result == SL_BACK || result == SL_CONTINUE)
            return result;
    }
    return result;
}

S32 zSaveLoad_CardCheckSlotOverwrite(S32 cardNumber, S32 gameNumber)
{
    S32 result = zSaveLoad_CardCheckSlotOverwrite_Free(cardNumber, gameNumber);
    DECOMP_FORCEREGISTER(cardNumber);
    DECOMP_FORCEREGISTER(gameNumber);
    while (result != SL_TRUE || result == SL_NOSPACE) {
        if (result == -1 || result == SL_NOSPACE)
            return result;
        result = zSaveLoad_CardPromptOverwrite();
        if (result == SL_NOCARD)
            return result;
        if (result != SL_CANCEL && result != SL_BACK)
            break;
        return SL_CANCEL;
    }
    return SL_TRUE;
}

S32 zSaveLoad_CardPick(S32 mode)
{
    S32 result = SL_FALSE, done;
    bool formatDone;
    currentCard = -1; saveLoadPromptSel = -1; done = SL_FALSE;

    formatDone = false;
    zSaveLoad_UIEvent(mode == k_ZSAVELOAD_MODE_LOAD ? SL_UI_LD_MC_GROUP : SL_UI_SV_MC_GROUP, eEventVisible);
    if (prevSelectCard >= 0) {
        zSaveLoad_UIEvent(prevSelectCard + SL_UI_SV_MC_1, eEventUIFocusOn_Select);
        prevSelectCard = -1;
    } else {
        zSaveLoad_UIEvent(SL_UI_SV_MC_1, eEventUIFocusOn_Select);
    }

    while (done == SL_FALSE && saveLoadPromptSel == -1) {
        if (currentCard != -1) {
            zSaveLoad_UIEvent(mode == k_ZSAVELOAD_MODE_LOAD ? SL_UI_LD_MC_GROUP : SL_UI_SV_MC_GROUP, eEventUIFocusOff);
            zSaveLoad_UIEvent(currentCard + SL_UI_LD_MC_1, eEventUIUnselect);
            prevSelectCard = currentCard;

            S32 oldCurrentCard = currentCard;
            done = zSaveLoad_CardCheck(currentCard, mode);
            switch (done) {
            case SL_CANCEL:
            case SL_OKAY:
            case SL_BACK:
            case SL_RETRY:
            case SL_CONTINUE:
                currentCard = -1;
                saveLoadPromptSel = -1;
                continue;
            case -1:
                saveLoadPromptSel = -1; done = SL_FALSE;
                continue;
            case SL_WRONGDEVICE:
                done = zSaveLoad_CardWrongDeviceErrorPrompt(mode);
                xASSERT_L(1951, currentCard != -1);
                currentCard = oldCurrentCard;
                if (currentCard >= 0)
                    zSaveLoad_UIEvent(currentCard + SL_UI_SV_MC_1, eEventUIFocusOn_Select);
                else
                    zSaveLoad_UIEvent(SL_UI_SV_MC_1, eEventUIFocusOn_Select);
                saveLoadPromptSel = -1;
                if (done != SL_RETRY)
                    currentCard = -1;
                if (done != SL_CONTINUE && done != SL_BACK)
                    done = SL_FALSE;
                xASSERT_L(1970, !(done == SL_FALSE && currentCard == -1 && saveLoadPromptSel == -1));
                continue;
            case SL_FALSE:
                xASSERT_L(1973, !(done == SL_FALSE && currentCard == -1 && saveLoadPromptSel == -1));
                break;
            }

            if (!(mode == k_ZSAVELOAD_MODE_LOAD && false)) {
                done = zSaveLoad_CardCheckFormatted(currentCard, mode);
                switch (done) {
                case SL_NOCARD:
                case SL_RETRY:
                    done = SL_FALSE;
                    if (saveLoadPromptSel == SL_OKAY || saveLoadPromptSel == SL_RETRY) {
                        saveLoadPromptSel = -1;
                        continue;
                    }
                    if (saveLoadPromptSel == SL_BACK) {
                        currentCard = -1;
                        return -1;
                    }
                    xASSERT_L(2003, !(done == SL_FALSE && currentCard == -1 && saveLoadPromptSel == -1));
                    break;
                case SL_UNFORMATTED:
                    saveLoadPromptSel = -1; done = SL_UNFORMATTED;
                    currentCard = -1;
                    continue;
                case SL_DAMAGED:
                    done = zSaveLoad_CardDamagedErrorPrompt(mode);
                    if (done == SL_RETRY)
                        done = SL_FALSE;
                    saveLoadPromptSel = -1;
                    xASSERT_L(2022, !(done == SL_FALSE && currentCard == -1 && saveLoadPromptSel == -1));
                    continue;
                case SL_CANCEL:
                case SL_OKAY:
                case SL_BACK:
                case SL_CONTINUE:
                    saveLoadPromptSel = -1;
                    if (done == SL_CANCEL && gSysMessageManager_active)
                        done = SL_FALSE;
                    else
                        currentCard = -1;
                    xASSERT_L(2040, !(done == SL_FALSE && currentCard == -1 && saveLoadPromptSel == -1));
                    continue;
                case -1:
                    saveLoadPromptSel = -1;
                    done = SL_FALSE;
                    if (currentCard == -1)
                        currentCard = oldCurrentCard;
                    xASSERT_L(2050, !(done == SL_FALSE && currentCard == -1 && saveLoadPromptSel == -1));
                    continue;
                case SL_FORMATTED:
                    saveLoadPromptSel = -1; formatDone = true;
                    break;
                }
            }

            done = zSaveLoad_CardCheckValid(currentCard, mode);
            switch (done) {
            case SL_NOCARD:
            case SL_UNFORMATTED:
                done = SL_FALSE;
                saveLoadPromptSel = -1;
                xASSERT_L(2113, !(done == SL_FALSE && currentCard == -1 && saveLoadPromptSel == -1));
                continue;
            case SL_CANCEL:
            case SL_OKAY:
            case SL_BACK:
            case SL_CONTINUE:
                saveLoadPromptSel = -1;
                currentGame = -1;
                xASSERT_L(2126, !(done == SL_FALSE && currentCard == -1 && saveLoadPromptSel == -1));
                break;
            case -1:
                done = SL_FALSE;
                saveLoadPromptSel = -1;
                xASSERT_L(2133, !(done == SL_FALSE && currentCard == -1 && saveLoadPromptSel == -1));
                continue;
            }
        }
        zSaveLoad_Tick();
    }

    zSaveLoad_UIEvent(mode == k_ZSAVELOAD_MODE_LOAD ? SL_UI_LD_MC_GROUP : SL_UI_SV_MC_GROUP, eEventInvisible);
    zSaveLoad_UIEvent(mode == k_ZSAVELOAD_MODE_LOAD ? SL_UI_LD_MC_GROUP : SL_UI_SV_MC_GROUP, eEventUIFocusOff);

    zUI* mc1 = (zUI*)zSceneFindObject(xStrHash("UI SAVE MC 1 TEXT"));
    zUI* mc2 = (zUI*)zSceneFindObject(xStrHash("UI SAVE MC 2 TEXT"));
    if (mc1 && mc1->selected)
        zSaveLoad_UIEvent(SL_UI_LD_MC_1, eEventUIUnselect);
    if (mc2 && mc2->selected) {
        zSaveLoad_UIEvent(SL_UI_LD_MC_2, eEventUIUnselect);
        zSaveLoad_UIEvent(SL_UI_LD_MC_2, eEventUIResetMotion);
    }

    if (formatDone && done == SL_TRUE)
        return SL_FORMATTED;
    if (done == SL_TRUE)
        return done;
    if (saveLoadPromptSel != -1)
        return saveLoadPromptSel;
    return done;
}

static bool IsValidName(char* name)
{
    if (strcmp(name, "") == 0)
        return false;
    if (strcmp(name, xTextFindString(xStrHash("UI TXT SAVE DAMAGED SAVE NAME"))) == 0)
        return false;
    return true;
}

static void BuildIt(char* build_txt, S32 i)
{
    char date1[32] = {};
    char date2[32];
    char biggerbuf[256] = {};
    char displaySizeUnit[32];

    const char* damaged_save_name = xTextFindString(xStrHash("UI TXT SAVE DAMAGED SAVE NAME"));
    const char* empty_save_name = xTextFindString(xStrHash("UI TXT SAVE EMPTY SAVE NAME"));

    if (!IsValidName(zSaveLoadGameTable[i].label)) {
        strcpy(build_txt, damaged_save_name);
        return;
    }

    strncpy(date1, zSaveLoadGameTable[i].date, 5);
    date1[2] = '/';
    sprintf(biggerbuf, "%s/%c%c", date1, zSaveLoadGameTable[i].date[8], zSaveLoadGameTable[i].date[9]);
    strncpy(date2, biggerbuf, sizeof(date2));
    date2[sizeof(date2) - 1] = '\0';

    memset(displaySizeUnit, 0, sizeof(displaySizeUnit));

    if (zMainIsPAL()) {
        if (zSaveLoadGameTable[i].size == 1)
            strcpy(displaySizeUnit, "bloc");
        else
            strcpy(displaySizeUnit, "blocs");
    } else {
        if (zSaveLoadGameTable[i].size == 1)
            strcpy(displaySizeUnit, "block");
        else
            strcpy(displaySizeUnit, "blocks");
    }

    sprintf(biggerbuf, "%d%%  %s    (%d %s)\n%s", zSaveLoadGameTable[i].progress, date2,
            zSaveLoadGameTable[i].size, displaySizeUnit, zSaveLoadGameTable[i].label);

    strncpy(build_txt, biggerbuf, 128);

    date1[31] = '\0';
}

void zSaveLoad_BuildName(char* name_txt, size_t max_len, S32 idx)
{
    char desired[128], current_name[128];

    xASSERT_L(2331, idx < MAX_GAMESLOTS);

    BuildIt(desired, idx);

    const char* damaged_save_name = xTextFindString(xStrHash("UI TXT SAVE DAMAGED SAVE NAME"));

    S32 counter = 0;
    for (S32 i = 0; i < idx; i++) {
        BuildIt(current_name, i);

        if (strcmp(zSaveLoadGameTable[i].label, zSaveLoadGameTable[idx].label) == 0 &&
            strcmp(current_name, damaged_save_name) != 0) {
            counter++;
        }
    }

    if (counter > 0) {
        xASSERT_L(2365, strlen(desired) < max_len-4);
        sprintf(name_txt, "%s (%d)", desired, counter);
        name_txt[max_len] = '\0';
    } else {
        strcpy(name_txt, desired);
    }
}

S32 zSaveLoad_GameSelect(S32 mode, bool waitInput)
{
    S32 done = SL_FALSE;
    badCard = TRUE;

    zUIText* uiTxtSavedGame1 = (zUIText*)zSceneFindObject(xStrHash("UI SAVE SLOT0 TEXT"));
    zUIText* uiTxtSavedGame2 = (zUIText*)zSceneFindObject(xStrHash("UI SAVE SLOT1 TEXT"));
    zUIText* uiTxtSavedGame3 = (zUIText*)zSceneFindObject(xStrHash("UI SAVE SLOT2 TEXT"));

    xASSERT_L(2391, uiTxtSavedGame1);
    xASSERT_L(2392, uiTxtSavedGame2);
    xASSERT_L(2393, uiTxtSavedGame3);

    uiTxtSavedGame1->SetClearLayoutCache(true);
    uiTxtSavedGame2->SetClearLayoutCache(true);
    uiTxtSavedGame3->SetClearLayoutCache(true);

    while (badCard) {
        currentGame = -1;
        saveLoadPromptSel = -1;

        S32 rc;
        st_XSAVEGAME_DATA* svinst;

        S32 use_tgt = CardtoTgt(currentCard);
        if (use_tgt == -1)
            return SL_NOCARD;

        S32 emptyCount = 0;

        for (S32 i = 0; i < MAX_GAMESLOTS; i++) {
            svinst = xSGInit(XSG_MODE_LOAD);
            xVALIDATE_L(2421, svinst);

            rc = xSGTgtSelect(svinst, use_tgt);
            xVALIDATE_L(2424, rc);

            if (xSGGameIsEmpty(svinst, i)) {
                const char* empty_string = xTextFindString(xStrHash("UI TXT SAVE EMPTY SAVE NAME"));
                strcpy(zSaveLoadGameTable[i].label, empty_string);
                strcpy(zSaveLoadGameTable[i].date, empty_string);
                zSaveLoadGameTable[i].progress = 0;
                zSaveLoadGameTable[i].size = 0;
                zSaveLoadGameTable[i].thumbIconIndex = -1;
                emptyCount++;
            }

            else if (iSGIsGameCorrupt(svinst->isgsess, i)) {
                const char* damaged_string = xTextFindString(xStrHash("UI TXT SAVE DAMAGED SAVE NAME"));
                strcpy(zSaveLoadGameTable[i].label, damaged_string);
                strcpy(zSaveLoadGameTable[i].date, damaged_string);
                zSaveLoadGameTable[i].progress = 0;
                zSaveLoadGameTable[i].size = 0;
                zSaveLoadGameTable[i].thumbIconIndex = -1;
            } else {
                strcpy(zSaveLoadGameTable[i].label, xSGGameLabel(svinst, i));

                if (strcmpi(zSaveLoadGameTable[i].label, zSceneGetLevelName(SCENE_ID_MNU_START)) == 0) {
                    strcpy(zSaveLoadGameTable[i].label,
                           zSceneGetLevelName(IDTAG(globals.sceneStart[0], globals.sceneStart[1], globals.sceneStart[2], globals.sceneStart[3])));
                }

                strcpy(zSaveLoadGameTable[i].date, xSGGameModDate(svinst, i));
                zSaveLoadGameTable[i].progress = xSGGameProgress(svinst, i);
                zSaveLoadGameTable[i].size = xSGGameSize(svinst, i);

                zSaveLoadGameTable[i].size = (zSaveLoadGameTable[i].size + 8191) & ~8191;
                zSaveLoadGameTable[i].size /= 8192;
                zSaveLoadGameTable[i].size += 3;

                zSaveLoadGameTable[i].thumbIconIndex = xSGGameThumbIndex(svinst, i);
                if (strcmpi(zSaveLoadGameTable[i].label, "") == 0)
                    zSaveLoadGameTable[i].thumbIconIndex = -1;
            }

            rc = xSGDone(svinst);
            xVALIDATE_L(2539, rc);
        }

        zSaveLoad_UIEvent(SL_UI_SV_GAMESLOT_GROUP, eEventVisible);
        if (prevSelectGame >= 0) {
            zSaveLoad_UIEvent(prevSelectGame + SL_UI_SV_SLOT0, eEventUIFocusOn_Select);
            prevSelectGame = -1;
        } else
            zSaveLoad_UIEvent(SL_UI_SV_SLOT0, eEventUIFocusOn_Select);
        if (mode == k_ZSAVELOAD_MODE_SAVE)
            zSaveLoad_UIEvent(SL_UI_SAVE_DISKFREE, eEventVisible);
        badCard = FALSE;

        if (!waitInput)
            return SL_TRUE;

        while (done == SL_FALSE && saveLoadPromptSel == -1) {
            zSaveLoad_Tick();
            zSaveLoad_poll(SL_OKAY);

            if (saveLoadPromptSel == SL_BACK)
                done = saveLoadPromptSel;

            if (currentGame != -1) {
                prevSelectGame = currentGame;
                done = zSaveLoad_CardCheck(currentCard, mode);
                if (done != SL_TRUE) {
                    currentGame = -1;
                    badCard = FALSE;
                    if (done == SL_WRONGDEVICE) {
                        zSaveLoad_CardWrongDeviceErrorPrompt(mode);
                        done = SL_WRONGDEVICE;
                    }
                    break;
                }

                if (!(mode == k_ZSAVELOAD_MODE_LOAD && false)) {
                    done = zSaveLoad_CardCheckFormatted(currentCard, mode);
                    if (done != SL_TRUE) {
                        switch (done) {
                        case SL_NOCARD:
                            saveLoadPromptSel = -1; done = SL_FALSE;
                            break;
                        case SL_DAMAGED:
                            done = zSaveLoad_CardDamagedErrorPrompt(mode);
                            done = SL_DAMAGED;
                            saveLoadPromptSel = -1;
                            badCard = FALSE;
                            break;
                        case SL_CANCEL:
                            currentGame = -1;
                            badCard = FALSE;
                            break;
                        }
                        continue;
                    }
                }

                done = zSaveLoad_CardCheckValid(currentCard, mode);
                if (done != SL_TRUE) {
                    switch (done) {
                    case SL_BACK:
                        break;
                    case SL_NOCARD:
                    case SL_UNFORMATTED:
                        saveLoadPromptSel = -1; done = SL_FALSE;
                        continue;
                    case SL_CANCEL:
                    case SL_OKAY:
                        saveLoadPromptSel = -1;
                        currentGame = -1;
                        badCard = FALSE;
                        continue;
                    }
                }

                if (!badCard) {
                    done = zSaveLoad_CardCheckGameSlot(currentCard, currentGame, mode);
                    if (done != SL_TRUE) {
                        switch (done) {
                        case SL_OKAY:
                        case SL_BACK:
                        case SL_CONTINUE:
                            saveLoadPromptSel = -1; done = SL_BACK;
                            currentGame = -1;
                            break;
                        case -1:
                        case SL_NOCARD:
                            saveLoadPromptSel = -1; done = SL_FALSE;
                            break;
                        case SL_CANCEL:
                            currentGame = -1;
                            done = SL_NOOVERWRITE;
                            saveLoadPromptSel = -1;
                            break;
                        default:
                            xFAIL_L(2769);
                            break;
                        }
                    }
                } else {
                    currentGame = -1; done = SL_FALSE;
                }
            }
        }
    }

    if (mode == k_ZSAVELOAD_MODE_LOAD)
        zSaveLoad_UIEvent(SL_UI_LD_GAMESLOT_GROUP, eEventEnable);
    zSaveLoad_UIEvent(mode == k_ZSAVELOAD_MODE_LOAD ? SL_UI_LD_GAMESLOT_GROUP : SL_UI_SV_GAMESLOT_GROUP, eEventUIFocusOff);
    UnselectGameSlot(true);

    return done;
}

static bool preAutoSaving;
bool autosaveErrorHack;

bool zSaveLoadGetPreAutoSave()
{
    return preAutoSaving;
}

void zSaveLoadPreAutoSave(bool onOff)
{
    if (!preAutoSaving && onOff)
        autosaveErrorHack = false;

    if (preAutoSaving = onOff) {
        ResetButton::DisableReset();
    } else {
        ResetButton::EnableReset();
    }
}

void zSaveLoadAutoSaveUpdate()
{
    xBase* sendTo = NULL;
    if (globals.autoSaveFeature) {
        if (preAutoSaving && xSTGetLocalizationEnum() == eRegionKR) {
            char* list[3] = { "AUTO_SAVE", "AUTO_SAVE_CHANGED", NULL };
            for (S32 i = 0; list[i]; i++) {
                zUITextAsset* asset = (zUITextAsset*)xSTFindAsset(xStrHash(list[i]));
                if (asset->fontSizeW == 16) {
                    asset->fontSizeW = 21;
                    asset->fontSizeH = 21;
                    asset->fontSpacingX = 21;
                    asset->fontSpacingY = 21;
                }
            }
        }

        if (preAutoSaving) {
            XSGAutoData* autodata = xSGAutoSave_GetCache();
            S32 lastCard = autodata->LastPhysicalSlot();

            if (lastCard >= 0) {
                autoSaveCard = lastCard;

                s32 memSize, sectorSize;
                S32 resultCode = CARDProbeEx(lastCard, &memSize, &sectorSize);
                switch (resultCode) {
                case CARD_RESULT_READY:
                case CARD_RESULT_BUSY:
                    return;
                default:
                    autosaveErrorHack = true;
                    zUI_SysMessageID(k_ZUISAVELOAD_MSG_CONFIRM_TRIANGLE, xStrHash("AUTO SAVE FAILED TXT"), false);
                    globals.autoSaveFeature = false;
                    zSaveLoadPreAutoSave(false);
                }
            }
        }
    }
}

S32 zSaveLoad_DoAutoSave()
{
    S32 success = FALSE;
    S32 teststat = TRUE;
    S32 rc = 1;
    en_XSGASYNC_STATUS asstat = XSG_ASTAT_NOOP;
    st_XSAVEGAME_DATA* svinst;

    startSceneID = zUIIncrediblesGetAutoSaveStage();

    XSGAutoData* autodata = xSGAutoSave_GetCache();
    xASSERT_L(3095, autodata);
    if (!autodata)
        return -1;

    if (!autodata->IsValid())
        return -1;

    S32 use_tgt = CardtoTgt(autodata->LastTarget());

    S32 use_game = autodata->LastGame();
    S32 lastPhysicalSlot = autodata->LastPhysicalSlot();

    autodata->Discard();

    svinst = xSGInit(XSG_MODE_SAVE);
    xVALIDATE_L(3115, svinst);
    S32 physicalSlot = xSGTgtPhysSlotIdx(svinst, use_tgt);
    if (physicalSlot != lastPhysicalSlot) {
        xASSERT_FMT_L(3121, lastPhysicalSlot == 1 && physicalSlot == 0,
                      "Something is seriously wrong with the target/slot logic... Well, lots of things are wrong with it, but now it won't function correctly");
        use_tgt = 1;
    }

    xSGTgtSelect(svinst, use_tgt);

    xSGGameSet(svinst, use_game);

    if (!svinst) teststat = FALSE;

    zSceneSave(globals.sceneCur);

    rc = xSGAddSaveClient(svinst, IDTAG('R','O','O','M'), NULL, xSGT_SaveInfoCB, xSGT_SaveProcCB);
    xVALIDATE_L(3137, rc);
    rc = xSGAddSaveClient(svinst, IDTAG('P','R','E','F'), NULL, xSGT_SaveInfoPrefsCB, xSGT_SaveProcPrefsCB);
    xVALIDATE_L(3141, rc);

    rc = xSerial_svgame_register(svinst, XSG_MODE_SAVE);
    xVALIDATE_L(3146, rc);

    U32 progress = zSceneCalcProgress();
    char label[64];
    const char* area = zSceneGetLevelName(startSceneID);
    xASSERT_L(3153, strlen(area)<64);
    strncpy(label, area, sizeof(label));

    rc = xSGSetup(svinst, use_game, label, progress, 0, zSceneGetLevelIndex());
    xVALIDATE_L(3168, rc);
    if (!rc)
        teststat = FALSE;

    if (teststat) {
        rc = xSGProcess(svinst);
        if (rc) asstat = xSGAsyncStatus(svinst, 1, NULL);

        S32 testing = xSGGameIsEmpty(svinst, use_game);

        if (!xSGTgtHasGameDir(svinst, use_tgt))
            xVALIDATE_L(3187, rc);
        if (!rc)
            teststat = FALSE;
        else {
            switch (asstat) {
            case XSG_ASTAT_NOOP:
                DBprintf(DBML_TEST, "xSGTest: Bad Save Queue?\n");
                break;
            case XSG_ASTAT_INPROG:
                DBprintf(DBML_TEST, "xSGTest: Save INPROG? blk?\n");
                break;
            case XSG_ASTAT_SUCCESS:
                DBprintf(DBML_TEST, "xSGTest: Saved GameData\n");
                success = TRUE;
                break;
            case XSG_ASTAT_FAILED:
                DBprintf(DBML_TEST, "xSGTest: Bad Save\n");
                success = FALSE;
                break;
            default:
                DBprintf(DBML_TEST, "Unknown ASSTAT (%d)\n", asstat);
                break;
            }
        }
    }

    if (teststat) {
        rc = xSGWrapup(svinst);
        if (!rc) teststat = FALSE;
    }

    rc = xSGDone(svinst);
    xVALIDATE_L(3226, rc);
    if (!rc) teststat = FALSE;

    if (success && teststat) {
        if (autodata) {
            S32 physicalSlot = xSGTgtPhysSlotIdx(svinst, use_tgt);
            autodata->SetCache(use_tgt, use_game, physicalSlot);

            globals.autoSaveFeature = true;
        }

        return SL_TRUE;
    }

    if (autodata)
        autodata->Discard();

    globals.autoSaveFeature = false;
    return -1;
}

S32 zSaveLoad_SaveGame()
{
    startSceneID = globals.sceneCur->sceneID;

    S32 success = FALSE;
    S32 teststat = TRUE;
    S32 rc = 1;
    en_XSGASYNC_STATUS asstat = XSG_ASTAT_NOOP;

    st_XSAVEGAME_DATA* svinst = NULL;

    S32 use_tgt = CardtoTgt(currentCard);
    autoSaveCard = currentCard;
    S32 use_game = currentGame;

    svinst = zSaveLoadSGInit(XSG_MODE_SAVE);
    xVALIDATE_L(3275, svinst);
    DECOMP_FORCEREGISTER(rc);

    if (!xSGCheckMemoryCard(svinst, currentCard)) {
        iprintf("\n### Amrit: Ass saved from savegame stupidity!! ###");
        zSaveLoadSGDone(svinst);
        return SL_YANKED;
    }

    xSGTgtSelect(svinst, use_tgt);
    xSGGameSet(svinst, use_game);

    if (!svinst)
        teststat = FALSE;

    zSceneSave(globals.sceneCur);

    rc = xSGAddSaveClient(svinst, IDTAG('R','O','O','M'), NULL, xSGT_SaveInfoCB, xSGT_SaveProcCB);
    xVALIDATE_L(3333, rc);

    rc = xSGAddSaveClient(svinst, IDTAG('P','R','E','F'), NULL, xSGT_SaveInfoPrefsCB, xSGT_SaveProcPrefsCB);
    xVALIDATE_L(3336, rc);

    rc = xSerial_svgame_register(svinst, XSG_MODE_SAVE);
    xVALIDATE_L(3341, rc);

    U32 progress = zSceneCalcProgress();
    char label[256];
    const char* area = zSceneGetLevelName(startSceneID);
    xASSERT_L(3348, strlen(area) < 256);
    strncpy(label, area, sizeof(label));

    rc = xSGSetup(svinst, use_game, label, progress, 0, zSceneGetLevelIndex());
    xVALIDATE_L(3363, rc);
    if (!rc)
        teststat = FALSE;

    en_XSG_WHYFAIL whyFail = XSG_WHYERR_NONE;

    if (teststat) {
        rc = xSGProcess(svinst);
        if (rc)
            asstat = xSGAsyncStatus(svinst, 1, &whyFail);

        S32 testing = xSGGameIsEmpty(svinst, use_game);

        if (!xSGTgtHasGameDir(svinst, use_tgt))
            xVALIDATE_L(3389, rc);
        if (!rc)
            teststat = FALSE;
        else {
            switch (asstat) {
            case XSG_ASTAT_NOOP:
                DBprintf(DBML_TEST, "xSGTest: Bad Save Queue?\n");
                break;
            case XSG_ASTAT_INPROG:
                DBprintf(DBML_TEST, "xSGTest: Save INPROG? blk?\n");
                break;
            case XSG_ASTAT_SUCCESS:
                DBprintf(DBML_TEST, "xSGTest: Saved GameData\n");
                success = TRUE;
                break;
            case XSG_ASTAT_FAILED:
                DBprintf(DBML_TEST, "xSGTest: Bad Save\n");
                success = FALSE;
                break;
            default:
                DBprintf(DBML_TEST, "Unknown ASSTAT (%d)\n", asstat);
                break;
            }
        }
    }

    if (teststat) {
        rc = xSGWrapup(svinst);
        if (!rc) teststat = FALSE;
    }

    if (!xSGCheckMemoryCard(svinst, currentCard)) {
        iprintf("\n### Amrit: Ass saved from savegame stupidity!! ###");
        zSaveLoadSGDone(svinst);
        return SL_YANKED;
    }

    rc = zSaveLoadSGDone(svinst);
    xVALIDATE_L(3440, rc);
    if (!rc) teststat = FALSE;

    XSGAutoData* asg = xSGAutoSave_GetCache();
    if (success && teststat) {
        S32 physicalSlot = xSGTgtPhysSlotIdx(svinst, use_tgt);
        asg->SetCache(use_tgt, use_game, physicalSlot);
        globals.autoSaveFeature = true;
        return SL_TRUE;
    }

    asg->Discard();
    switch (whyFail) {
    case XSG_WHYERR_DAMAGE:
    case XSG_WHYERR_OTHER:
        return SL_DAMAGED;
    case XSG_WHYERR_NOCARD:
    case XSG_WHYERR_CARDYANKED:
        return SL_YANKED;
    }

    return -1;
}

S32 zSaveLoad_LoadGame()
{
    const char* damaged_save_name = xTextFindString(xStrHash("UI TXT SAVE DAMAGED SAVE NAME"));
    if (!IsValidName(zSaveLoadGameTable[currentGame].label))
        return SL_DAMAGED;

    S32 success = FALSE, teststat = TRUE, rc;
    en_XSGASYNC_STATUS asstat = XSG_ASTAT_NOOP;
    st_XSAVEGAME_DATA* ldinst;

    S32 use_tgt = CardtoTgt(currentCard);
    autoSaveCard = currentCard;
    ldinst = zSaveLoadSGInit(XSG_MODE_LOAD);
    xVALIDATE_L(3511, ldinst);

    rc = xSGTgtSelect(ldinst, use_tgt);
    xVALIDATE_L(3514, rc);

    xSGGameSet(ldinst, currentGame);

    if (!ldinst)
        teststat = FALSE;

    rc = xSGAddLoadClient(ldinst, IDTAG('R','O','O','M'), NULL, xSGT_LoadLoadCB);
    xVALIDATE_L(3527, rc);
    rc = xSGAddLoadClient(ldinst, IDTAG('P','R','E','F'), NULL, xSGT_LoadPrefsCB);
    xVALIDATE_L(3530, rc);

    rc = xSerial_svgame_register(ldinst, XSG_MODE_LOAD);
    xVALIDATE_L(3535, rc);

    rc = xSGSetup(ldinst);
    xVALIDATE_L(3538, rc);
    if (!rc)
        teststat = FALSE;

    en_XSG_WHYFAIL whyFail = XSG_WHYERR_NONE;

    if (teststat) {
        rc = xSGProcess(ldinst);
        if (rc)
            asstat = xSGAsyncStatus(ldinst, 1, &whyFail);
        xVALIDATE_L(3553, rc);
        if (!rc)
            teststat = FALSE;
        else {
            switch (asstat) {
            case XSG_ASTAT_NOOP:
                DBprintf(DBML_TEST, "xSGTest: Bad Load Queue?\n");
                break;
            case XSG_ASTAT_INPROG:
                DBprintf(DBML_TEST, "xSGTest: Load INPROG?!? block?\n");
                break;
            case XSG_ASTAT_SUCCESS:
                DBprintf(DBML_TEST, "xSGTest: Loaded GameData\n");
                success = TRUE;
                break;
            case XSG_ASTAT_FAILED:
                DBprintf(DBML_TEST, "xSGTest: Bad Load\n");
                success = FALSE;
                break;
            default:
                DBprintf(DBML_TEST, "Unknown ASSTAT (%d)\n", asstat);
                break;
            }
        }
    }

    if (teststat) {
        rc = xSGWrapup(ldinst);

        if (rc < 0) {
            whyFail = XSG_WHYERR_OTHER; teststat = FALSE;
        }

        else if (!rc) {
            teststat = FALSE;
        }
    }

    rc = zSaveLoadSGDone(ldinst);
    xVALIDATE_L(3602, rc);
    if (!rc)
        teststat = FALSE;
    XSGAutoData* asg = xSGAutoSave_GetCache();

    if (success && teststat) {
        S32 use_game = currentGame;
        S32 physicalSlot = xSGTgtPhysSlotIdx(ldinst, use_tgt);
        asg->SetCache(use_tgt, use_game, physicalSlot);
        globals.autoSaveFeature = true;
        zSceneLoad(globals.sceneCur);
        return SL_TRUE;
    }

    asg->Discard();
    switch (whyFail) {
    case XSG_WHYERR_OTHER:
        return SL_DAMAGED;
    }

    return -1;
}

U32 zSaveLoad_LoadLoop()
{
    S32 result;
    zSaveLoadInit();
    zSaveLoad_UIEvent(SL_UI_PREV_SCREEN_HANDLER, eEventUIFocusOff);

    sAccessType = k_ZSAVELOAD_ACCESS_LOAD;
    sIsLoading = true;

    loadState = k_ZSAVELOAD_STATE_CARD_CHECK;
    saveLoadPromptSel = -1;
    while (loadState != k_ZSAVELOAD_STATE_DONE) {
        g_promptUserSelection = k_ZSAVELOAD_PROMPT_NONE;
        switch (loadState) {
        case k_ZSAVELOAD_STATE_CARD_CHECK:
        {
            bool hasCard = true;
            while (zSaveLoad_CardCount() == 0) {
                S32 wrongDeviceSlot = iSGCheckForWrongDevice();
                if (wrongDeviceSlot >= 0) {
                    currentCard = wrongDeviceSlot;
                    result = zSaveLoad_CardWrongDeviceErrorPrompt(k_ZSAVELOAD_MODE_LOAD);
                    currentCard = -1;
                } else {
                    currentCard = -1;
                    result = zSaveLoad_CardPrompt(k_ZSAVELOAD_MODE_LOAD);
                }

                if (result == SL_CANCEL || result == SL_BACK || result == SL_OKAY || result == SL_RETRY || result == SL_CONTINUE) {
                    loadState = k_ZSAVELOAD_STATE_LOAD_BACK;
                    hasCard = false;

                    if (zSaveLoad_CardCount())
                        hasCard = true;
                    else {
                        xASSERT_L(3699, result != SL_CANCEL);
                        if (result == SL_OKAY || result == SL_RETRY)
                            loadState = k_ZSAVELOAD_STATE_CARD_CHECK;
                        if (result == SL_CONTINUE)
                            loadState = k_ZSAVELOAD_STATE_CONTINUE;
                    }
                    break;
                }
            }
            if (hasCard)
                loadState = k_ZSAVELOAD_STATE_CARD_PICK;
            break;
        }
        case k_ZSAVELOAD_STATE_CARD_PICK:
        {
            S32 tmp = zSaveLoad_CardPick(k_ZSAVELOAD_MODE_LOAD);
            switch (tmp) {
            case SL_CONTINUE:
                if (zSaveLoad_CardCount())
                    loadState = k_ZSAVELOAD_STATE_CARD_CHECK;
                else
                    loadState = k_ZSAVELOAD_STATE_CONTINUE;
                break;
            case SL_TRUE:
                loadState = k_ZSAVELOAD_STATE_GAME_SELECT;
                break;
            case SL_BACK:
                loadState = k_ZSAVELOAD_STATE_LOAD_BACK;
                break;
            case -1:
            case SL_CANCEL:
                loadState = k_ZSAVELOAD_STATE_CARD_CHECK;
                break;
            default:
                loadState = k_ZSAVELOAD_STATE_CARD_CHECK;
                break;
            }
            break;
        }
        case k_ZSAVELOAD_STATE_GAME_SELECT:
        {
            S32 tmp = zSaveLoad_GameSelect(k_ZSAVELOAD_MODE_LOAD, true);
            switch (tmp) {
            case SL_CANCEL:
            case SL_OKAY:
            case SL_BACK:
            case SL_NOCARD:
            case SL_UNFORMATTED:
            case SL_DAMAGED:
            case SL_WRONGDEVICE:
            case SL_RETRY:
            case SL_CONTINUE:
                loadState = k_ZSAVELOAD_STATE_CARD_CHECK;
                zSaveLoad_UIEvent(SL_UI_LD_GAMESLOT_GROUP, eEventUIFocusOff);
                zSaveLoad_UIEvent(SL_UI_LD_GAMESLOT_GROUP, eEventInvisible);
                UnselectGameSlot(false);
                if (zSaveLoad_CardCount() == 0 && (tmp == SL_BACK || tmp == SL_CONTINUE || tmp == SL_RETRY))
                    loadState = k_ZSAVELOAD_STATE_LOAD_BACK;
                break;
            case SL_TRUE:
                loadState = k_ZSAVELOAD_STATE_LOAD_GAME;
                break;
            case -1:
                zSaveLoad_ErrorPrompt(k_ZSAVELOAD_MODE_LOAD);
                loadState = k_ZSAVELOAD_STATE_CARD_PICK;
                break;
            default:
                xFAIL_L(3779);
            }
            break;
        }
        case k_ZSAVELOAD_STATE_LOAD_BACK:
        case k_ZSAVELOAD_STATE_CONTINUE:
            zGameModeSwitch(eGameMode_Title);
            zGameStateSwitch(eTitleState_Start);

            zSaveLoad_UIEvent(SL_UI_LD_GAMESLOT_GROUP, eEventInvisible);
            zSaveLoad_UIEvent(SL_UI_LD_GAMESLOT_GROUP, eEventUIFocusOff);
            UnselectGameSlot(false);

            loadState = k_ZSAVELOAD_STATE_DONE;
            break;
        case k_ZSAVELOAD_STATE_LOAD_GAME:
        {
            S32 result = zSaveLoad_LoadGame();
            switch (result) {
            case SL_TRUE:
                zUI_SysMessage(k_ZUISAVELOAD_MSG_INFO, SL_UI_LOAD_COMPLETED, true);

                zGameModeSwitch(eGameMode_Game);
                zGameStateSwitch(eGameState_FirstTime);
                loadState = k_ZSAVELOAD_STATE_DONE;
                globals.autoSaveFeature = true;
                break;
            case SL_DAMAGED:
                loadState = k_ZSAVELOAD_STATE_GAME_SELECT;
                zSaveLoad_DamagedSaveGameErrorPrompt(k_ZSAVELOAD_MODE_LOAD);
                saveLoadPromptSel = -1;
                break;
            default:
                loadState = k_ZSAVELOAD_STATE_CARD_CHECK;

                zSaveLoad_ErrorPrompt(k_ZSAVELOAD_MODE_LOAD);

                currentCard = -1;
                zSaveLoad_UIEvent(SL_UI_SV_GAMESLOT_GROUP, eEventUIFocusOff);
                zSaveLoad_UIEvent(SL_UI_SV_GAMESLOT_GROUP, eEventInvisible);
                UnselectGameSlot(false);
                zSaveLoad_UIEvent(SL_UI_SAVE_DISKFREE_2, eEventInvisible);

                saveLoadPromptSel = -1;
            }
            break;
        }
        case k_ZSAVELOAD_STATE_DONE:
            break;
        }
    }

    if (globals.autoSaveFeature) {
        XSGAutoData* autodata = xSGAutoSave_GetCache();
        if (autodata)
            autodata->Refresh();
    }

    sAccessType = k_ZSAVELOAD_ACCESS_CARD;
    zSaveLoad_UIEvent(SL_UI_PREV_SCREEN_HANDLER, eEventUIFocusOn);
    zSaveLoad_UIEvent(SL_UI_PREV_SCREEN_HANDLER, eEventPadPressTriangle);

    return IDTAG(sceneRead[0], sceneRead[1], sceneRead[2], sceneRead[3]);
}

U32 zSaveLoad_SaveLoop()
{
    zSaveLoadInit();
    zSaveLoad_UIEvent(SL_UI_PREV_SCREEN_HANDLER, eEventUIFocusOff);
    zSaveLoad_UIEvent(SL_UI_SV_GAMESLOT_GROUP, eEventInvisible);
    zSaveLoad_UIEvent(SL_UI_SV_GAMESLOT_GROUP, eEventUIFocusOff);

    S32 result;
    sIsLoading = false;
    saveSuccess = FALSE;

    saveLoadPromptSel = -1;
    saveState = k_ZSAVELOAD_STATE_CARD_CHECK;
    while (saveState != k_ZSAVELOAD_STATE_DONE) {
        g_promptUserSelection = k_ZSAVELOAD_PROMPT_NONE;
        switch (saveState) {
        case k_ZSAVELOAD_STATE_CARD_CHECK:
        {
            bool hasCard = true;
            while (zSaveLoad_CardCount() == 0) {
                S32 wrongDeviceSlot = iSGCheckForWrongDevice();
                if (wrongDeviceSlot >= 0) {
                    currentCard = wrongDeviceSlot;
                    result = zSaveLoad_CardWrongDeviceErrorPrompt(k_ZSAVELOAD_MODE_SAVE);
                    currentCard = -1;
                } else
                    result = zSaveLoad_CardPrompt(k_ZSAVELOAD_MODE_SAVE);
                if (result == SL_CANCEL || result == SL_BACK || result == SL_OKAY || result == SL_RETRY) {
                    if (zSaveLoad_CardCount()) {
                        hasCard = true;
                        break;
                    } else {
                        xASSERT_L(3933, result != SL_CANCEL);
                        if (result == SL_BACK) {
                            saveState = k_ZSAVELOAD_STATE_DONE;
                            gGameMode = eGameMode_Pause;
                        }
                        hasCard = false;
                        break;
                    }
                } else if (result == SL_CONTINUE) {
                    saveState = k_ZSAVELOAD_STATE_CONTINUE;
                    hasCard = false;
                    break;
                }
            }
            if (hasCard)
                saveState = k_ZSAVELOAD_STATE_CARD_PICK;
            break;
        }
        case k_ZSAVELOAD_STATE_CARD_PICK:
        {
            S32 tmp = zSaveLoad_CardPick(k_ZSAVELOAD_MODE_SAVE);
            switch (tmp) {
            case SL_CONTINUE:
                saveState = k_ZSAVELOAD_STATE_CONTINUE;
                break;
            case SL_TRUE:
                saveState = k_ZSAVELOAD_STATE_GAME_SELECT;
                break;
            case SL_BACK:
                if (globals.sceneCur->sceneID != SCENE_ID_MNU_START) {
                    saveState = k_ZSAVELOAD_STATE_DONE;
                    gGameMode = eGameMode_Pause;
                    zSaveLoad_UIEvent(SL_UI_SV_GAMESLOT_GROUP, eEventInvisible);
                    zSaveLoad_UIEvent(SL_UI_SV_GAMESLOT_GROUP, eEventUIFocusOff);
                    UnselectGameSlot(false);
                } else {
                    saveState = k_ZSAVELOAD_STATE_SAVE_BACK;
                }
                break;
            case SL_FORMATTED:
                zUI_SysMessageID(k_ZUISAVELOAD_MSG_INFO, xStrHash("UI TXT FORMAT COMPLETED"), true);
                saveState = k_ZSAVELOAD_STATE_SAVE_GAME;
                currentGame = 0;
                break;
            case SL_OKAY:
                if (zSaveLoad_CardCount() == 0)
                    saveState = k_ZSAVELOAD_STATE_CARD_CHECK;
                break;
            default:
                saveState = k_ZSAVELOAD_STATE_CARD_CHECK;
                break;
            }
            break;
        }
        case k_ZSAVELOAD_STATE_GAME_SELECT:
        {
            sAccessType = k_ZSAVELOAD_ACCESS_SAVE;
            S32 tmp = zSaveLoad_GameSelect(k_ZSAVELOAD_MODE_SAVE, true);
            switch (tmp) {
            case SL_CANCEL:
            case SL_OKAY:
            case SL_BACK:
            case SL_NOCARD:
            case SL_UNFORMATTED:
            case SL_DAMAGED:
            case SL_WRONGDEVICE:
            case SL_RETRY:
            case SL_CONTINUE:
                saveState = k_ZSAVELOAD_STATE_CARD_CHECK;
                currentCard = -1;
                zSaveLoad_UIEvent(SL_UI_SV_GAMESLOT_GROUP, eEventUIFocusOff);
                zSaveLoad_UIEvent(SL_UI_SV_GAMESLOT_GROUP, eEventInvisible);
                UnselectGameSlot(false);
                zSaveLoad_UIEvent(SL_UI_SAVE_DISKFREE_2, eEventInvisible);
                if (zSaveLoad_CardCount() == 0 && (tmp == SL_BACK || tmp == SL_RETRY))
                    saveState = k_ZSAVELOAD_STATE_SAVE_BACK;
                if (tmp == SL_CONTINUE)
                    saveState = k_ZSAVELOAD_STATE_CONTINUE;
                break;
            case SL_TRUE:
                saveState = k_ZSAVELOAD_STATE_SAVE_GAME;
                break;
            case -1:
                zSaveLoad_ErrorPrompt(k_ZSAVELOAD_MODE_SAVE);
                saveState = k_ZSAVELOAD_STATE_CARD_PICK;
                break;
            case SL_NOOVERWRITE:
                break;
            case SL_FORMATTED:
                saveState = k_ZSAVELOAD_STATE_SAVE_GAME;
                currentGame = 0;
                break;
            default:
                xFAIL_L(4073);
            }
            break;
        }
        case k_ZSAVELOAD_STATE_SAVE_BACK:
        case k_ZSAVELOAD_STATE_CONTINUE:
            if (globals.sceneCur->sceneID != SCENE_ID_MNU_START) {
                gGameMode = eGameMode_Pause;
                zSaveLoad_UIEvent(SL_UI_SV_GAMESLOT_GROUP, eEventInvisible);
                zSaveLoad_UIEvent(SL_UI_SV_GAMESLOT_GROUP, eEventUIFocusOff);
                UnselectGameSlot(false);
            } else {
                zGameModeSwitch(eGameMode_Title);
                zGameStateSwitch(eTitleState_Start);
                xBase* sendTo = NULL;
                zSaveLoad_UIEvent(SL_UI_LD_GAMESLOT_GROUP, eEventInvisible);
                zSaveLoad_UIEvent(SL_UI_LD_GAMESLOT_GROUP, eEventUIFocusOff);
                UnselectGameSlot(false);
            }
            saveState = k_ZSAVELOAD_STATE_DONE;
            break;
        case k_ZSAVELOAD_STATE_SAVE_GAME:
        {
            sAccessType = k_ZSAVELOAD_ACCESS_SAVE;
            S32 oldGame = currentGame;

            ResetButton::DisableReset();

            result = zSaveLoad_SaveGame();

            ResetButton::EnableReset();
            iTRC_CHECK_L(4120);

            if (result == SL_TRUE) {
                globals.autoSaveFeature = true;

                zSaveLoad_CardCheckValid(currentCard, k_ZSAVELOAD_MODE_SAVE);

                zSaveLoad_GameSelect(k_ZSAVELOAD_MODE_SAVE, false);
                zSaveLoad_UIEvent(SL_UI_SV_SLOT0, eEventUIFocusOff_Unselect);
                zSaveLoad_UIEvent(SL_UI_SV_SLOT1, eEventUIFocusOff_Unselect);
                zSaveLoad_UIEvent(SL_UI_SV_SLOT2, eEventUIFocusOff_Unselect);

                zUIText* uiTxtSavedGame1 = (zUIText*)zSceneFindObject(xStrHash("UI SAVE SLOT0 TEXT"));
                zUIText* uiTxtSavedGame2 = (zUIText*)zSceneFindObject(xStrHash("UI SAVE SLOT1 TEXT"));
                zUIText* uiTxtSavedGame3 = (zUIText*)zSceneFindObject(xStrHash("UI SAVE SLOT2 TEXT"));
                xASSERT_L(4138, uiTxtSavedGame1);
                xASSERT_L(4139, uiTxtSavedGame2);
                xASSERT_L(4140, uiTxtSavedGame3);

                uiTxtSavedGame1->SetClearLayoutCache(true);
                uiTxtSavedGame2->SetClearLayoutCache(true);
                uiTxtSavedGame3->SetClearLayoutCache(true);

                gGameMode = eGameMode_Pause;
                zSaveLoad_UIEvent(SL_UI_SAVE_DISKFREE_2, eEventInvisible);
                zUI_SysMessage(k_ZUISAVELOAD_MSG_INFO, SL_UI_SAVE_COMPLETED, true);

                saveSuccess = TRUE;
                saveLoadPromptSel = -1;
                if (globals.sceneCur->sceneID == SCENE_ID_MNU_START) {
                    zSceneSetLastSceneID(globals.sceneCur->sceneID);

                    saveState = k_ZSAVELOAD_STATE_CARD_PICK;
                    xBase* sendTo = zSceneFindObject(xStrHash("UI NEW GAME CONTROLLER"));
                    zEntEvent(sendTo, eEventUISignalSwitchScreens);

                    goto refresh;
                } else {
                    saveState = k_ZSAVELOAD_STATE_GAME_SELECT;
                    prevSelectGame = oldGame;
                }
                break;
            }

            saveState = k_ZSAVELOAD_STATE_CARD_CHECK;

            switch (result) {
            case SL_DAMAGED:
                zSaveLoad_SaveDamagedErrorPrompt(k_ZSAVELOAD_MODE_SAVE);
                break;
            case SL_YANKED:
                zSaveLoad_CardYankedErrorPrompt(k_ZSAVELOAD_MODE_SAVE);
                break;
            case SL_NOSPACE:
                zSaveLoad_CardPromptSpace(k_ZSAVELOAD_MODE_SAVE);
                break;
            case SL_WRONGDEVICE:
            default:
                zSaveLoad_ErrorPrompt(k_ZSAVELOAD_MODE_SAVE);
                break;
            }

            currentCard = -1;
            zSaveLoad_UIEvent(SL_UI_SV_GAMESLOT_GROUP, eEventUIFocusOff);
            zSaveLoad_UIEvent(SL_UI_SV_GAMESLOT_GROUP, eEventInvisible);
            UnselectGameSlot(false);
            zSaveLoad_UIEvent(SL_UI_SAVE_DISKFREE_2, eEventInvisible);
            break;
        }
        case k_ZSAVELOAD_STATE_DONE:
            break;
        }
    }

    sAccessType = k_ZSAVELOAD_ACCESS_CARD;
    zSaveLoad_UIEvent(SL_UI_PREV_SCREEN_HANDLER, eEventUIFocusOn);
    zSaveLoad_UIEvent(SL_UI_PREV_SCREEN_HANDLER, eEventPadPressTriangle);

refresh:
    if (globals.autoSaveFeature) {
        XSGAutoData* autodata = xSGAutoSave_GetCache();
        if (autodata)
            autodata->Refresh();
    }

    return saveSuccess;
}

void zSaveLoad_DispatchCB(U32 dispatchEvent, const F32* toParam)
{
    st_XSAVEGAME_DATA* inst = NULL;
    switch (dispatchEvent) {
    case eEventDispatcher_SLRetry:
        saveLoadPromptSel = SL_RETRY;
        break;
    case eEventDispatcher_SLContinue:
        saveLoadPromptSel = SL_CONTINUE;
        break;

    case eEventDispatcher_SLBack:
        saveLoadPromptSel = SL_BACK;
        break;
    case eEventDispatcher_SLCancel:
        xFAIL_L(4254);
        break;

    case eEventDispatcher_SLSelectCard:
        currentCard = toParam[0];
        inst = xSGInit(gGameMode == eGameMode_Save ? XSG_MODE_SAVE : XSG_MODE_LOAD);
        zSaveLoad_CardCheckSpaceSingle_doCheck(inst, currentCard);
        xSGDone(inst);
        break;

    case eEventDispatcher_SLSelectSlot:
        currentGame = toParam[0];
        break;
    case eEventDispatcher_SLOkay:
        saveLoadPromptSel = SL_OKAY;
        break;
    case eEventDispatcher_UserSelectYes:
        g_promptUserSelection = k_ZSAVELOAD_PROMPT_YES;
        break;
    case eEventDispatcher_UserSelectNo:
        g_promptUserSelection = k_ZSAVELOAD_PROMPT_NO;
        break;
    case eEventDispatcher_UserSelectBack:
        g_promptUserSelection = k_ZSAVELOAD_PROMPT_BACK;
        break;
    case eEventDispatcher_UserSelectionReset:
        g_promptUserSelection = k_ZSAVELOAD_PROMPT_NONE;
        break;
    }
}

S32 xSGT_SaveInfoCB(void*, st_XSAVEGAME_DATA*, S32* need, S32* most)
{
    S32 slen = 0;

    xVALIDATE_L(4297, need);

    DBprintf(DBML_TEST, "SaveGame Test - Info callback called\n");

    slen = xSGWriteStrLen(currSceneStr);
    *need = slen;
    *most = *need * 2;
    DBprintf(DBML_TEST, "SaveGame Test - Info Requesting %d (max: %d)\n", *need, *most);

    return 1;
}

S32 xSGT_SaveProcCB(void*, st_XSAVEGAME_DATA* xsgdata, st_XSAVEGAME_WRITECONTEXT* wctxt)
{
    S32 amy = 0, sum = 0;

    DBprintf(DBML_TEST, "SaveGame Test - Process callback called\n");

    strcpy(currSceneStr, xUtil_idtag2string(startSceneID));

    amy = xSGWriteData(xsgdata, wctxt, currSceneStr, 1, strlen(currSceneStr));

    xVALIDATE_L(4326, amy == (S32)strlen(currSceneStr));
    sum += amy;
    xVALIDATE_L(4328, amy == (S32)strlen(currSceneStr));

    return sum + 1;
}

S32 xSGT_SaveInfoPrefsCB(void*, st_XSAVEGAME_DATA*, S32* need, S32* most)
{
    xVALIDATE_L(4337, need);

    S32 slen = 0;
    slen += sizeof(S32);
    slen += sizeof(F32);
    slen += sizeof(F32);
    slen += sizeof(S32);
    slen += sizeof(S32);
    slen += sizeof(S32);
    *need = slen;
    *most = *need * 2;
    DBprintf(DBML_TEST, "SaveGame Prefs - Info Requesting %d (max: %d)\n", *need, *most);

    return 1;
}

S32 xSGT_SaveProcPrefsCB(void*, st_XSAVEGAME_DATA* xsgdata, st_XSAVEGAME_WRITECONTEXT* wctxt)
{
    S32 amy = 0, sum = 0;
    F32 fMusicVolume = xSndMixerGetVolume(xSndMixerFader_MUSIC_GROUP);
    F32 f3DVolume = xSndMixerGetVolume(xSndMixerFader_SFX_GROUP);
    DBprintf(DBML_TEST, "SaveGame Prefs - Process callback called\n");

    amy = xSGWriteData(xsgdata, wctxt, (S32*)&gSnd.sndMode);
    sum += amy;
    xVALIDATE_L(4366, amy==1);
    amy = xSGWriteData(xsgdata, wctxt, &fMusicVolume);
    sum += amy;
    xVALIDATE_L(4369, amy==1);
    amy = xSGWriteData(xsgdata, wctxt, &f3DVolume);
    sum += amy;
    xVALIDATE_L(4372, amy==1);
    amy = xSGWriteData(xsgdata, wctxt, &globals.option_vibration_p1);
    sum += amy;
    xVALIDATE_L(4375, amy==1);
    amy = xSGWriteData(xsgdata, wctxt, &globals.option_vibration_p2);
    sum += amy;
    xVALIDATE_L(4378, amy==1);
    amy = xSGWriteData(xsgdata, wctxt, &globals.option_subtitles);
    sum += amy;
    xVALIDATE_L(4381, amy==1);

    return sum + 1;
}

S32 xSGT_LoadLoadCB(void*, st_XSAVEGAME_DATA* xsgdata, st_XSAVEGAME_READCONTEXT* rctxt, U32, S32)
{
    char bigbuf[32] = {};
    S32 amy = 0, sum = 0, compdiff = 0;

    DBprintf(DBML_TEST, "SaveGame Test - Process callback called\n");

    amy = xSGReadData(xsgdata, rctxt, bigbuf, 1, strlen(currSceneStr));
    sum += amy;
    xVALIDATE_L(4405, amy == (S32)strlen(currSceneStr));

    if (strlen(currSceneStr) != strlen(bigbuf))
        compdiff++;
    if (compdiff) DBprintf(DBML_TEST, "GameData Load Comparison Failed\n");
    else DBprintf(DBML_TEST, "GameData Loaded Compared OK\n");

    if (!compdiff)
        strcpy(sceneRead, bigbuf);

    return !compdiff;
}

S32 xSGT_LoadPrefsCB(void*, st_XSAVEGAME_DATA* xsgdata, st_XSAVEGAME_READCONTEXT* rctxt, U32, S32)
{
    S32 amy = 0, sum = 0, compdiff = 0;
    xSndMode tempSndMode;
    F32 fMusicVol, f3DVol;

    DBprintf(DBML_TEST, "SaveGame Test - Process callback called\n");

    amy = xSGReadData(xsgdata, rctxt, (S32*)&tempSndMode);
    if (gSnd.sndMode && tempSndMode)
        gSnd.sndMode = tempSndMode;

    sum += amy;
    xVALIDATE_L(4453, amy==1);

    amy = xSGReadData(xsgdata, rctxt, &fMusicVol);
    sum += amy;
    xVALIDATE_L(4457, amy==1);
    amy = xSGReadData(xsgdata, rctxt, &f3DVol);
    sum += amy;
    xVALIDATE_L(4460, amy==1);
    amy = xSGReadData(xsgdata, rctxt, &globals.option_vibration_p1);
    sum += amy;
    xVALIDATE_L(4463, amy==1);
    amy = xSGReadData(xsgdata, rctxt, &globals.option_vibration_p2);
    sum += amy;
    xVALIDATE_L(4466, amy==1);
    amy = xSGReadData(xsgdata, rctxt, &globals.option_subtitles);
    sum += amy;
    xVALIDATE_L(4469, amy==1);

    xSndMixerSetVolume(xSndMixerFader_MUSIC_GROUP, fMusicVol);
    xSndMixerSetVolume(xSndMixerFader_SFX_GROUP, f3DVol);

    for (S32 i = 0; i < 4; i++)
        xPadRumbleEnable(i, 0);
    if (globals.option_vibration_p1) {
        S32 padPort = xTRCPadGetPort_Player1();
        if (padPort != -1 && xTRCPadIsPort(padPort, TRC_PadActive))
            xPadRumbleEnable(padPort, 1);
    }
    if (globals.option_vibration_p2) {
        S32 padPort = xTRCPadGetPort_Player2();
        if (padPort != -1 && xTRCPadIsPort(padPort, TRC_PadActive))
            xPadRumbleEnable(padPort, 1);
    }
    return !compdiff;
}

#if DEBUG || RELEASE
DECOMP_FORCEACTIVE("i < 3", "i < MAX_GAMESLOTS")
#endif

void zSaveLoad_TriggerAutoSave()
{
    if (!zSaveLoadGetPreAutoSave())
        return;
    S32 result = zSaveLoad_DoAutoSave();
    if (result < 0)
        zUI_SysMessageID(k_ZUISAVELOAD_MSG_CONFIRM_TRIANGLE, xStrHash("AUTO SAVE FAILED TXT"), false);
    zSaveLoadPreAutoSave(false);
}

#if DEBUG
DECOMP_FORCEACTIVE(
    "\n \n",
    "THIS DM OPERATES ON ONE CARD ONLY.\n IF 2 CARDS ARE INSERTED, WE USE THE FIRST SLOT\n\n",
    "[TRI], [O] - SCROLL\n",
    "CARD STATUS...\n",
    "NO CARD IN EITHER SLOT\n",
    "IS",
    "IS NOT",
    "CARD %s FORMATTED\n",
    "[X] - FORMAT CARD\n",
    "[X] - UNFORMAT CARD\n",
    "NO MODE - ???\n")
#endif
