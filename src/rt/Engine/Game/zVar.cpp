#include "xCommon.h"
#include "zVar.h"

#include "xCounter.h"
#include "xEnt.h"
#include "xEntMotion.h"
#include "xFont.h"
#include "xHud.h"
#include "xRegionSupport.h"
#include "xSnd.h"
#include "xSndMgr.h"
#include "xString.h"
#include "xTRC.h"
#include "xTextAsset.h"
#include "xTimer.h"
#include "xsavegame.h"
#include "xstransvc.h"
#include "xutil.h"
#include "iSystem.h"
#include "zCommonPlayer.h"
#include "zConfiguration.h"
#include "zCutsceneMgr.h"
#include "zEconomics.h"
#include "zGlobals.h"
#include "zHashes.h"
#include "zMain.h"
#include "zMenu.h"
#include "zReference.h"
#include "zSaveLoad.h"
#include "zScene.h"
#include "zSurface.h"
#include "zUIIncredibles.h"

#include "decomp.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

U32 zVarEntryCB_IsSignedIn(void*) { return 0; }
U32 zVarEntryCB_PendingFriendRequest(void*) { return 0; }
U32 zVarEntryCB_PendingGameInvite(void*) { return 0; }

S32 bad_card_available;
S32 bad_card_needed;

enum
{
    MAX_SL = 4
};

#define MAX_VAR_TEXT_SIZE 0xFC00 // GUESSED NAME

namespace
{
    const char* var_text_BadCard()
    {
        static char buffer[64];

        S32 card = zMenuGetBadCard();

        if (card == 1) {
            sprintf(buffer, "{i:UI TXT MC1}");
        }
        else if (card == 2) {
            sprintf(buffer, "{i:UI TXT MC2}");
        } else {
            sprintf(buffer, "{i:UI TXT MC12}");
        }

        return buffer;
    }

    const char* var_text_BadCardAvailable()
    {
        static char buffer[12];
        sprintf(buffer, "%d", bad_card_available);
        return buffer;
    }

    const char* var_text_BadCardNeeded()
    {
        static char buffer[12];
        sprintf(buffer, "%d", bad_card_needed);
        return buffer;
    }

    char* zVarGameSlotInfo(S32 i, char* buffer, size_t max_len)
    {
        char date[32] = "";
        char time[32] = "";
        S32 hour = 0;
        char ampm[32] = "";
        char biggerbuf[256] = "";

        strncpy(date, zSaveLoadGameTable[i].date, 5);
        date[2] = '/';
        sprintf(biggerbuf, "%s/%c%c", date, zSaveLoadGameTable[i].date[8], zSaveLoadGameTable[i].date[9]);
        strncpy(date, biggerbuf, sizeof(date));
        date[sizeof(date) - 1] = '\0';

        sprintf(time, "%c%c", zSaveLoadGameTable[i].date[11], zSaveLoadGameTable[i].date[12]);
        hour = atoi(time);
        if (hour >= 12) {
            strncpy(ampm, "PM", 3);
            if (hour != 12)
                hour -= 12;
        } else {
            strncpy(ampm, "AM", 3);
            if (hour == 0) {
                hour = 12;
            }
        }

        sprintf(time, "%d:%c%c %s", hour, zSaveLoadGameTable[i].date[14], zSaveLoadGameTable[i].date[15], ampm);
        sprintf(date, "%s %s", date, time);
        xASSERT_L(173, strlen(time)<32);
        xASSERT_L(174, strlen(date)<32);
        time[31] = '\0';
        date[31] = '\0';

        const char* empty_string = xTextFindString(xStrHash("UI TXT SAVE EMPTY SAVE NAME"));
        const char* damaged_save_name = xTextFindString(xStrHash("UI TXT SAVE DAMAGED SAVE NAME"));
        if (xStricmp(zSaveLoadGameTable[i].label, empty_string) == 0) {
            S32 size = sprintf(buffer, empty_string);
            xASSERT_L(187, (unsigned int)size <= max_len);
        }
        else if (xStricmp(zSaveLoadGameTable[i].label, damaged_save_name) == 0) {
            S32 size = sprintf(buffer, damaged_save_name);
            xASSERT_L(195, (unsigned int)size <= max_len);
        } else {
            zSaveLoad_BuildName(buffer, max_len, i);
        }

        return buffer;
    }

    char* zVarGameSlotInfo(S32 i); // UNUSED

    const char* var_text_GameSlot0() { static char buffer[128]; return zVarGameSlotInfo(0, buffer, sizeof(buffer) - 1); }
    const char* var_text_GameSlot1() { static char buffer[128]; return zVarGameSlotInfo(1, buffer, sizeof(buffer) - 1); }
    const char* var_text_GameSlot2() { static char buffer[128]; return zVarGameSlotInfo(2, buffer, sizeof(buffer) - 1); }
    const char* var_text_GameSlot3() { static char buffer[128]; return zVarGameSlotInfo(3, buffer, sizeof(buffer) - 1); }
    const char* var_text_GameSlot4() { static char buffer[128]; return zVarGameSlotInfo(4, buffer, sizeof(buffer) - 1); }
    const char* var_text_GameSlot5() { static char buffer[128]; return zVarGameSlotInfo(5, buffer, sizeof(buffer) - 1); }
    const char* var_text_GameSlot6() { static char buffer[128]; return zVarGameSlotInfo(6, buffer, sizeof(buffer) - 1); }
    const char* var_text_GameSlot7() { static char buffer[128]; return zVarGameSlotInfo(7, buffer, sizeof(buffer) - 1); }

    const char* var_text_MCAccessType()
    {
        static const U32 state_text[MAX_SL] = {
            HASH_UI_TXT_MCACCESSING,
            HASH_UI_TXT_LOADINGDATA,
            HASH_UI_TXT_SAVINGDATA,
            HASH_UI_TXT_MCFORMATTING
        };

        S32 i = zSaveLoad_getMCAccessType();
        xASSERT_L(244, (i >= 0) && (i < MAX_SL));
        return xTextFindString(state_text[i]);
    }

    const char* var_text_MCAutoSaveCard()
    {
        static char buffer[12];
        sprintf(buffer, "%c", zSaveLoadGetAutoSaveCard() + 'A');
        return buffer;
    }

    const char* var_text_MCSelectedCard()
    {
        static char buffer[32];

        S32 currCard = zSaveLoad_getcard();
        const char* text = "";

        if (currCard == -1)
            text = xTextFindString(HASH_UI_TXT_MC12);
        else if (currCard == 0)
            text = xTextFindString(HASH_UI_TXT_MC1);
        else
            text = xTextFindString(HASH_UI_TXT_MC2);

        strcpy(buffer, text);
        return buffer;
    }

    const char* var_text_MCSelectedGame()
    {
        static char buffer[12];
        sprintf(buffer, "%d", zSaveLoad_getgame() + 1);
        return buffer;
    }

    const char* var_text_SpaceAvailable()
    {
        static char buffer[12];
        sprintf(buffer, "%d", zSaveLoad_getMCavailable());
        return buffer;
    }

    const char* var_text_SpaceAvailableString()
    {
        static char buffer[64];
        char spaceStr[32];

        S32 spaceAvailable = zSaveLoad_getMCavailable();
        memset(spaceStr, 0, sizeof(spaceStr));
        memset(buffer, 0, sizeof(buffer));
        sprintf(spaceStr, "%d", spaceAvailable);
        sprintf(buffer, "%s", spaceStr);
        return buffer;
    }

    const char* var_text_SpaceNeeded()
    {
        static char buffer[12];
        sprintf(buffer, "%d", zSaveLoad_getMCneeded());
        return buffer;
    }

    const char* var_text_MCName()
    {
        static char buffer[32];

        switch (zSaveLoad_getcard()) {
        case 0:
            strcpy(buffer, "{i:LD MC1 TXT}");
            break;
        case 1:
            strcpy(buffer, "{i:LD MC2 TXT}");
            break;
        default:
            strcpy(buffer, "");
        }

        return buffer;
    }

    const char* var_text_MCMaxSpace()
    {
        static char buffer[32];
        sprintf(buffer, "%d", 30);
        return buffer;
    }

    const char* var_text_MCMinSpace()
    {
        static char buffer[32];
        sprintf(buffer, "%d", 10);
        return buffer;
    }

    const char* var_text_ActivePad()
    {
        static char buffer[12]; S32 i = -1;
        xTRCPadGetPadPort(i, TRC_PadActive);
        sprintf(buffer, "%d", i + 1);
        return buffer;
    }

    const char* var_text_MissingPad()
    {
        static char buffer[12];
        S32 startidx = 0;
        if (!xTRCPadFindFirstPadState(startidx, TRC_PadStateMissingDuringGameplay)) {
            xASSERT_FMT_L(397, (0), "if we are here we should have missing pad");
        }

        sprintf(buffer, "%d", xTRCPadGetPadPort(startidx) + 1);
        return buffer;
    }

    const char* var_text_CurrentArea()
    {
        return zSceneGetAreaName(globals.sceneCur->sceneID);
    }

    const char* var_text_CurrentDate()
    {
        static char buffer[32];
        U32 count = iGetCurrFormattedDate(buffer);
        xASSERT_L(427, count < (sizeof(buffer) - 1));
        return buffer;
    }

    const char* var_text_CurrentLevel()
    {
        return zSceneGetLevelName(globals.sceneCur->sceneID);
    }

    const char* var_text_CurrentScene()
    {
        static char buffer[32];
        sprintf(buffer, "%s", xUtil_idtag2string(globals.sceneCur->sceneID));
        return buffer;
    }

    const char* var_text_CurrentTime()
    {
        static char buffer[32];
        U32 count = iGetCurrFormattedTime(buffer);
        xASSERT_L(450, count < (sizeof(buffer) - 1));
        return buffer;
    }

    const char* var_text_PlayerPosition()
    {
        static char buffer[48];
        const xVec3& v = CURPLAYERS[0]->frame->mat.pos;
        sprintf(buffer, "%d,%d,%d", (S32)v.x, (S32)v.y, (S32)v.z);
        return buffer;
    }

    U32 selSceneID;

    const char* var_text_SelectedArea()
    {
        return zSceneGetAreaName(selSceneID);
    }

    const char* var_text_SoundFXVolume()
    {
        static char buffer[12];
        sprintf(buffer, "%d", zVarEntryCB_SndFXVol());
        return buffer;
    }

    const char* var_text_SoundMusicVolume()
    {
        static char buffer[12];
        sprintf(buffer, "%d", zVarEntryCB_SndMusicVol());
        return buffer;
    }

    const char* var_text_HitCheckpoints()
    {
        static char buffer[5];
        sprintf(buffer, "%d", zUIIncrediblesGetHitCheckpoints());
        return buffer;
    }

    const char* var_text_TotalCheckpoints()
    {
        static char buffer[5];
        sprintf(buffer, "%d", zUIIncrediblesGetTotalCheckpoints());
        return buffer;
    }

    const char* var_text_UpgradePoints0()
    {
        static char buffer[5];
        zCommonPlayer* play = (zCommonPlayer*)CURPLAYERS[0];
        if (play)
            sprintf(buffer, "%d", play->GetAvailableUpgradePoints());

        return buffer;
    }

    const char* var_text_UpgradePoints1()
    {
        static char buffer[5];
        return buffer;

        zCommonPlayer* play = (zCommonPlayer*)CURPLAYERS[1];
        if (play)
            sprintf(buffer, "%d", play->GetAvailableUpgradePoints());

        return buffer;
    }

    const char* var_text_Health0()
    {
        static char buffer[10];
        zCommonPlayer* play = (zCommonPlayer*)CURPLAYERS[0];
        if (play)
            sprintf(buffer, "%d/%d", play->GetCurrentHitPoints(), play->GetMaximumHitPoints());

        return buffer;
    }

    const char* var_text_Health1()
    {
        static char buffer[10];
        zCommonPlayer* play = (zCommonPlayer*)CURPLAYERS[1];
        if (play)
            sprintf(buffer, "%d/%d", play->GetCurrentHitPoints(), play->GetMaximumHitPoints());

        return buffer;
    }

    const char* var_text_Experience0()
    {
        static char buffer[10];
        zCommonPlayer* play = (zCommonPlayer*)CURPLAYERS[0];
        if (play)
            sprintf(buffer, "%d", play->GetExperiencePoints());

        return buffer;
    }

    const char* var_text_Experience1()
    {
        static char buffer[10];
        if (CURPLAYERS.size() > 1) {
            // BUG: reads player 0, not player 1
            zCommonPlayer* play = (zCommonPlayer*)CURPLAYERS[0];
            if (play)
                sprintf(buffer, "%d", play->GetExperiencePoints());

            return buffer;
        } else {
            return "Single player";
        }
    }

    const char* var_text_XPtoUpgrade0()
    {
        static char buffer[10];
        zCommonPlayer* play = (zCommonPlayer*)CURPLAYERS[0];
        if (play)
            sprintf(buffer, "%d", play->GetExperiencePointsToUpgrade());

        return buffer;
    }

    const char* var_text_XPtoUpgrade1()
    {
        if (CURPLAYERS.size() > 1) {
            static char buffer[10];
            zCommonPlayer* play = (zCommonPlayer*)CURPLAYERS[1];
            if (play)
                sprintf(buffer, "%d", play->GetExperiencePointsToUpgrade());

            return buffer;
        } else {
            return "Single player";
        }
    }

    const char* var_text_SceneBonus()
    {
        static char buffer[8];
        sprintf(buffer, "%d", globals.economics->GetLevelCompletionBonus());
        return buffer;
    }

    struct var_type
    {
        substr name;
        const char* (*get_text)();
    };

    var_type vars[] = {
        { { "ActivePad", 9 }, var_text_ActivePad },
        { { "BadCard", 7 }, var_text_BadCard },
        { { "BadCardAvailable", 16 }, var_text_BadCardAvailable },
        { { "BadCardNeeded", 13 }, var_text_BadCardNeeded },
        { { "CurrentArea", 11 }, var_text_CurrentArea },
        { { "CurrentDate", 11 }, var_text_CurrentDate },
        { { "CurrentLevel", 12 }, var_text_CurrentLevel },
        { { "CurrentScene", 12 }, var_text_CurrentScene },
        { { "CurrentTime", 11 }, var_text_CurrentTime },
        { { "Experience0", 11 }, var_text_Experience0 },
        { { "Experience1", 11 }, var_text_Experience1 },
        { { "GameSlot0", 9 }, var_text_GameSlot0 },
        { { "GameSlot1", 9 }, var_text_GameSlot1 },
        { { "GameSlot2", 9 }, var_text_GameSlot2 },
        { { "GameSlot3", 9 }, var_text_GameSlot3 },
        { { "GameSlot4", 9 }, var_text_GameSlot4 },
        { { "GameSlot5", 9 }, var_text_GameSlot5 },
        { { "GameSlot6", 9 }, var_text_GameSlot6 },
        { { "GameSlot7", 9 }, var_text_GameSlot7 },
        { { "Health0", 7 }, var_text_Health0 },
        { { "Health1", 7 }, var_text_Health1 },
        { { "HitCheckpoints", 14 }, var_text_HitCheckpoints },
        { { "MCAccessType", 12 }, var_text_MCAccessType },
        { { "MCAutoSaveCard", 14 }, var_text_MCAutoSaveCard },
        { { "MCMaxSpace", 10 }, var_text_MCMaxSpace },
        { { "MCMinSpace", 10 }, var_text_MCMinSpace },
        { { "MCName", 6 }, var_text_MCName },
        { { "MCSelectedCard", 14 }, var_text_MCSelectedCard },
        { { "MCSelectedGame", 14 }, var_text_MCSelectedGame },
        { { "MissingPad", 10 }, var_text_MissingPad },
        { { "PlayerPosition", 14 }, var_text_PlayerPosition },
        { { "SceneBonus", 10 }, var_text_SceneBonus },
        { { "SelectedArea", 12 }, var_text_SelectedArea },
        { { "SoundFXVolume", 13 }, var_text_SoundFXVolume },
        { { "SoundMusicVolume", 16 }, var_text_SoundMusicVolume },
        { { "SpaceAvailable", 14 }, var_text_SpaceAvailable },
        { { "SpaceAvailableString", 20 }, var_text_SpaceAvailableString },
        { { "SpaceNeeded", 11 }, var_text_SpaceNeeded },
        { { "TotalCheckpoints", 16 }, var_text_TotalCheckpoints },
        { { "UpgradePoints0", 14 }, var_text_UpgradePoints0 },
        { { "UpgradePoints1", 14 }, var_text_UpgradePoints1 },
        { { "XPtoUpgrade0", 12 }, var_text_XPtoUpgrade0 },
        { { "XPtoUpgrade1", 12 }, var_text_XPtoUpgrade1 }
    };

    var_type* find_var(const substr& s)
    {
        size_t start = 0, end = ARRAY_LENGTH(vars);
        while (start != end) {
            size_t i = (start + end) / 2;
            var_type& t = vars[i];
            S32 c = icompare(s, t.name);
            if (c < 0) end = i;
            else if (c > 0) start = i + 1;
            else return &t;
        }

        return NULL;
    }

    void parse_tag_var(xtextbox::jot& j, const xtextbox&, const xtextbox&, const xtextbox::split_tag& ti)
    {
        if (ti.action.size != 1 || ti.action.text[0] != ':' || ti.value.size <= 1)
            return;

        j.context = (void*)var_text(ti.value);
        j.context_size = 0;
        if (!j.context) return;
        j.context_size = MAX_VAR_TEXT_SIZE;
        j.flag.insert = j.flag.dynamic = true;
    }
} // namespace

void var_init()
{
    static xtextbox::tag_type var_tag = { { "var", 3 }, parse_tag_var, NULL, NULL };
    xtextbox::register_tags(&var_tag, 1);
}

const char* var_text(const substr& name)
{
    const var_type* var = find_var(name);
    if (var == NULL) return NULL;

    xASSERT_L(709, var->get_text != 0);
    return var->get_text();
}

zVarEntry zVarEntryTable[] = {
    { eVarEntrySndMode, 0, "Sound mode", zVarEntryCB_SndMode },
    { eVarEntrySndMusicVol, 0, "Music Volume", zVarEntryCB_SndMusicVol },
    { eVarEntrySndFXVol, 0, "SFX Volume", zVarEntryCB_SndFXVol },
    { eVarEntryMCAvailable, 0, "Memory Card Available", zVarEntryCB_MCAvailable },
    { eVarEntryVibrationOnP1, 0, "Vibration is on Player1", zVarEntryCB_VibrationOnP1 },
    { eVarEntrySubtitlesOn, 0, "Subtitles are enabled", zVarEntryCB_SubtitlesOn },
    { eVarEntryCurrentSceneLetter, 0, "Letter of scene", zVarEntryCB_CurrentSceneLetter },
    { eVarEntryCurrentRoom, 0, "Room", zVarEntryCB_CurrentRoom },
    { eVarEntryDate, 0, "Current Date", zVarEntryCB_Date },
    { eVarEntryHour, 0, "Current Hour", zVarEntryCB_Hour },
    { eVarEntryMinute, 0, "Current Minute", zVarEntryCB_Minute },
    { eVarEntryCounterValue, 0, "Counter Value", zVarEntryCB_CounterValue },
    { eVarEntryIsEnabled, 0, "Is Enabled (0=No, 1=Yes)", zVarEntryCB_IsEnabled },
    { eVarEntryIsVisible, 0, "Is Visible (0=No, 1=Yes)", zVarEntryCB_IsVisible },
    { eVarEntryTimerSecondsLeftValue, 0, "Timer Seconds Left", zVarEntryCB_TimerSecondsLeftValue },
    { eVarEntryTimerMilliSecondsLeftValue, 0, "Timer Milliseconds Left", zVarEntryCB_TimerMilliSecondsLeftValue },
    { eVarEntryIsMNUS, 0, "Is MNUS?", zVarEntryCB_IsMNUS },
    { eVarEntryDemoType, 0, "Demo Type", zVarEntryCB_DemoType },
    { eVarEntryIsReferenceNULL, 0, "Is Reference NULL?", zVarEntryCB_IsReferenceNULL },
    { eVarEntryHitCheckpoints, 0, "Hit Checkpoints", zVarEntryCB_HitCheckpoints },
    { eVarEntryTotalCheckpoints, 0, "Total Checkpoints", zVarEntryCB_TotalCheckpoints },
    { eVarEntryPauseType, 0, "Type of Pause Screen", zVarEntryCB_PauseType },
    { eVarEntryUserSelectsYes, 0, "User press Yes/Ok", zVarEntryCB_UserSelectsYes },
    { eVarEntryUserSelectsNo, 0, "User press no", zVarEntryCB_UserSelectsNo },
    { eVarEntryUserSelectsBack, 0, "User press back", zVarEntryCB_UserSelectsBack },
    { eVarEntryStriaghtToMainMenuOnXbox, 0, "Go Straight to Main Menu", zVarEntryCB_StriaghtToMainMenuOnXbox },
    { eVarEntryPlayerType, 0, "Player Type", zVarEntryCB_PlayerType },
    { eVarEntryIsSignedIn, 0, "Is Signed In(0=No, 1=Yes)", zVarEntryCB_IsSignedIn },
    { eVarEntryPendingFriendRequest, 0, "Friend Request Received", zVarEntryCB_PendingFriendRequest },
    { eVarEntryPendingGameInvite, 0, "Game Invite Received", zVarEntryCB_PendingGameInvite },
    { eVarEntryShowEnglishVideos, 0, "Show English Videos", zVarEntryCB_ShowEnglishVideos },
    { eVarEntryIsSceneUnlocked, 0, "Is Scene Unlocked?", zVarEntryCB_IsSceneUnlocked },
    { eVarEntryIsSceneCompleted, 0, "Is Scene Completed?", zVarEntryCB_IsSceneCompleted },
    { eVarEntryShowHints, 0, "Show Hints?", zVarEntryCB_ShowHints },
    { eVarEntryVibrationOnP2, 0, "Vibration is on Player2", zVarEntryCB_VibrationOnP2 },
    { 0, 0, NULL, NULL }
};

#if DEBUG || RELEASE
DECOMP_FORCEACTIVE(
    "src",
    "dst",
    "*src",
    !RT_FIRST_PLAYABLE ? "%s(%d) : (mvID) in '%s'\n" : 0,
    "e->varCB",
    "varEnum < eVarCount",
    "zVarEntryTable[varEnum].varName != 0L",
    "zVarEntryTable[varEnum].varName != NULL",
    "name")
#endif

void zVarInit(zVarEntry* table)
{
    for (S32 i = 0; i < eVarEntryCount; i++) {
        xASSERT_L(1018, table[i].varName);
        table[i].varNameID = xStrHash(table[i].varName);
    }
}

void zVarNewGame()
{
}

U32 zVarEntryCB_SndMode(void*)
{
    return gSnd.sndMode == xSndMode_Mono ? 0 : 1;
}

U32 zVarEntryCB_SndMusicVol(void*)
{
    U32 volume;
    F32 floatVol = xSndMixerGetVolume(xSndMixerFader_MUSIC_GROUP);
    floatVol *= 10.0f;
    volume = (U32)(0.5f + floatVol);
    return volume;
}

U32 zVarEntryCB_SndFXVol(void*)
{
    U32 volume;
    F32 floatVol = xSndMixerGetVolume(xSndMixerFader_SFX_GROUP);
    floatVol *= 10.0f;
    volume = (U32)(0.5f + floatVol);
    return volume;
}

U32 zVarEntryCB_MCAvailable(void*)
{
    st_XSAVEGAME_DATA* data = NULL;
    if (xSGGameIsEmpty(data, 0) == 1) {
        if (xSGGameIsEmpty(data, 1) == 1) {
            return 0;
        } else if (xSGGameIsEmpty(data, 1) == 0) {
            return 2;
        }
    } else if (xSGGameIsEmpty(data, 0) == 0) {
        if (xSGGameIsEmpty(data, 1) == 1) {
            return 1;
        } else if (xSGGameIsEmpty(data, 1) == 0) {
            return 3;
        }
    }

    return 0;
}

U32 zVarEntryCB_VibrationOnP1(void*)
{
    return globals.option_vibration_p1 & 1;
}

U32 zVarEntryCB_VibrationOnP2(void*)
{
    return globals.option_vibration_p2 & 1;
}

U32 zVarEntryCB_SubtitlesOn(void*)
{
    return globals.option_subtitles & 1;
}

DECOMP_FORCEACTIVE(
    "Accessing",
    "Saving data",
    "Loading data",
    "Formatting memory card.",
    (DEBUG || RELEASE) ? "*always*" : 0)

U32 zVarEntryCB_CurrentSceneLetter(void*)
{
    char s[16];
    sprintf(s, "%s", xUtil_idtag2string(globals.sceneCur->sceneID));
    return xToUpper(s[0]) - 'A' + 1;
}

U32 zVarEntryCB_CurrentRoom(void*)
{
    S32 level = 0, room = 0;
    char s[16];
    sprintf(s, "%s", xUtil_idtag2string(globals.sceneCur->sceneID));
    room = (s[2] - '0') * 10 + (s[3] - '0');
    level = xToUpper(s[0]) - 'A' + 1;
    return room + level * 100;
}

U32 zVarEntryCB_Date(void*)
{
    U32 date = iGetMonth() * 100 + iGetDay();
    return date;
}

U32 zVarEntryCB_Hour(void*)
{
    U32 hour = iGetHour();
    return hour;
}

U32 zVarEntryCB_Minute(void*)
{
    U32 minute = iGetMinute();
    return minute;
}

U32 zVarEntryCB_CounterValue(void* context)
{
    xBase* b = (xBase*)context;
    xASSERT_FMT_L(1467, (b != 0) && (b->baseType == eBaseTypeCounter), "Conditional (Counter Value): Could not find Counter widget");
    xCounter* counter = (xCounter*)b;
    return counter->count;
}

U32 zVarEntryCB_ShowHints(void*)
{
    return globals.enableHUD ? 1 : 0;
}

U32 zVarEntryCB_IsSceneUnlocked(void*)
{
    return 1;
}

U32 zVarEntryCB_IsSceneCompleted(void*)
{
    return 1;
}

U32 zVarEntryCB_IsEnabled(void* context)
{
    xBase* b = (xBase*)context;
    xASSERT_FMT_L(1511, (b != 0), "Conditional (Is Enabled): Could not find widget");
    return xBaseIsEnabled(b) ? 1 : 0;
}

U32 zVarEntryCB_IsVisible(void* context)
{
    xEnt* ent = (xEnt*)context;
    xASSERT_FMT_L(1519, (ent != 0) && xEntValidType(ent->baseType), "Conditional (Is Visible): Could not find entity.");
    return xEntIsVisible(ent) ? 1 : 0;
}

U32 zVarEntryCB_TimerSecondsLeftValue(void* context)
{
    xTimer* timer = (xTimer*)context;
    return timer->state == 1 ? (U32)timer->secondsLeft : 0;
}

U32 zVarEntryCB_TimerMilliSecondsLeftValue(void* context)
{
    xTimer* timer = (xTimer*)context;
    return timer->state == 1 ? (U32)(1000.0f * timer->secondsLeft) : 0;
}

U32 zVarEntryCB_IsMNUS(void*)
{
    return globals.sceneCur->sceneID == SCENE_ID_MNU_START ? 1 : 0;
}

U32 zVarEntryCB_UserSelectsYes(void*)
{
    U32 result = g_promptUserSelection == 0 ? 1U : 0U;
    if (result)
        g_promptUserSelection = -1;

    return result;
}

U32 zVarEntryCB_UserSelectsNo(void*)
{
    U32 result = g_promptUserSelection == 1 ? 1U : 0U;
    if (result)
        g_promptUserSelection = -1;

    return result;
}

U32 zVarEntryCB_UserSelectsBack(void*)
{
    U32 result = g_promptUserSelection == 2 ? 1U : 0U;
    if (result)
        g_promptUserSelection = -1;

    return result;
}

U32 zVarEntryCB_PlayerType(void*)
{
    return zConfig_getPlayerEnumIdx(globals.playerTag[0]);
}

U32 zVarEntryCB_DemoType(void*)
{
    return globals.demoType;
}

U32 zVarEntryCB_IsReferenceNULL(void* context)
{
    zReference* reference = (zReference*)context;
    return reference->current == NULL;
}

U32 zVarEntryCB_StriaghtToMainMenuOnXbox(void*)
{
    if (globals.demoType) {
        return 0;
    }

    return !globals.sceneFirst;
}

U32 zVarEntryCB_HitCheckpoints(void*)
{
    return zUIIncrediblesGetHitCheckpoints();
}

U32 zVarEntryCB_TotalCheckpoints(void*)
{
    return zUIIncrediblesGetTotalCheckpoints();
}

U32 zVarEntryCB_PauseType(void*)
{
    return zUIIncrediblesGetPauseType();
}

U32 zVarEntryCB_ShowEnglishVideos(void*)
{
    xRegion region = xSTGetLocalizationEnum();
    return region == eRegionUS || region == eRegionUK || region == eRegionJP || region == eRegionKR;
}
