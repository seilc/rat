#ifndef ZVAR_H
#define ZVAR_H

#include "types.h"

struct substr;
struct xSerial;

// zVarEntry::entry
// GUESSED NAMES
enum
{
    eVarEntrySndMode,
    eVarEntrySndMusicVol,
    eVarEntrySndFXVol,
    eVarEntryMCAvailable,
    eVarEntryVibrationOnP1,
    eVarEntrySubtitlesOn,
    eVarEntryCurrentSceneLetter,
    eVarEntryCurrentRoom,
    eVarEntryDate,
    eVarEntryHour,
    eVarEntryMinute,
    eVarEntryCounterValue,
    eVarEntryIsEnabled,
    eVarEntryIsVisible,
    eVarEntryTimerSecondsLeftValue,
    eVarEntryTimerMilliSecondsLeftValue,
    eVarEntryIsMNUS,
    eVarEntryDemoType,
    eVarEntryIsReferenceNULL,
    eVarEntryHitCheckpoints,
    eVarEntryTotalCheckpoints,
    eVarEntryPauseType,
    eVarEntryUserSelectsYes,
    eVarEntryUserSelectsNo,
    eVarEntryUserSelectsBack,
    eVarEntryPlayerType,
    eVarEntryIsSignedIn,
    eVarEntryPendingFriendRequest,
    eVarEntryPendingGameInvite,
    eVarEntryStriaghtToMainMenuOnXbox,
    eVarEntryShowEnglishVideos,
    eVarEntryIsSceneUnlocked,
    eVarEntryIsSceneCompleted,
    eVarEntryShowHints,
    eVarEntryVibrationOnP2,
    eVarEntryCount
};

struct zVarEntry
{
    U32 entry;
    U32 varNameID;
    char* varName;
    U32 (*varCB)(void*);
};

extern zVarEntry zVarEntryTable[];
extern S32 bad_card_needed;
extern S32 bad_card_available;

U32 zVarEntryCB_IsSignedIn(void*);
U32 zVarEntryCB_PendingFriendRequest(void*);
U32 zVarEntryCB_PendingGameInvite(void*);
void var_init();
const char* var_text(const substr& name);
void zVarMagicInit(); // UNUSED
void zVarMagicProcessText(char* src, char* dst); // UNUSED
char* zVarName(U32 varEnum); // UNUSED
U32 zVarNameID(char* name); // UNUSED
void zVarInit(zVarEntry* table);
void zVarNewGame();
void zVarSave(xSerial*); // UNUSED
void zVarLoad(xSerial*); // UNUSED
U32 zVarEntryCB_SndMode(void* = NULL);
U32 zVarEntryCB_SndMusicVol(void* = NULL);
U32 zVarEntryCB_SndFXVol(void* = NULL);
U32 zVarEntryCB_MCAvailable(void*);
U32 zVarEntryCB_VibrationOnP1(void*);
U32 zVarEntryCB_VibrationOnP2(void*);
U32 zVarEntryCB_SubtitlesOn(void*);
void zVarSetArea(U32 sceneID); // UNUSED
char* zVMCB_SoundMusicVolume(char* dst); // UNUSED
char* zVMCB_SoundFXVolume(char* dst); // UNUSED
char* zVMCB_Scene(char* dst); // UNUSED
char* zVMCB_GameSlot0(char* dst); // UNUSED
char* zVMCB_GameSlot1(char* dst); // UNUSED
char* zVMCB_GameSlot2(char* dst); // UNUSED
char* zVMCB_GameSlot3(char* dst); // UNUSED
char* zVMCB_GameSlot4(char* dst); // UNUSED
char* zVMCB_GameSlot5(char* dst); // UNUSED
char* zVMCB_GameSlot6(char* dst); // UNUSED
char* zVMCB_GameSlot7(char* dst); // UNUSED
char* zVMCB_UpgradePoints0(char* dst); // UNUSED
char* zVMCB_UpgradePoints1(char* dst); // UNUSED
char* zVMCB_Health0(char* dst); // UNUSED
char* zVMCB_Health1(char* dst); // UNUSED
char* zVMCB_Experience0(char* dst); // UNUSED
char* zVMCB_Experience1(char* dst); // UNUSED
char* zVMCB_XPtoUpgrade0(char* dst); // UNUSED
char* zVMCB_XPtoUpgrade1(char* dst); // UNUSED
char* zVMCB_SceneBonus(char* dst); // UNUSED
char* zVMCB_MCSelectedGame(char* dst); // UNUSED
char* zVMCB_MCSelectedCard(char* dst); // UNUSED
char* zVMCB_CurrentPosition(char* dst); // UNUSED
char* zVMCB_CurrentArea(char* dst); // UNUSED
char* zVMCB_SelectedArea(char* dst); // UNUSED
char* zVMCB_CurrentDate(char* dst); // UNUSED
char* zVMCB_CurrentTime(char* dst); // UNUSED
char* zVMCB_SpaceAvailable(char* dst); // UNUSED
char* zVMCB_SpaceAvailableString(char* dst); // UNUSED
char* zVMCB_SpaceNeeded(char* dst); // UNUSED
char* zVMCB_MCAccessType(char* dst); // UNUSED
U32 zVarEntryCB_CurrentSceneLetter(void*);
U32 zVarEntryCB_CurrentRoom(void*);
U32 zVarEntryCB_Date(void*);
U32 zVarEntryCB_Hour(void*);
U32 zVarEntryCB_Minute(void*);
U32 zVarEntryCB_CounterValue(void* context);
U32 zVarEntryCB_ShowHints(void*);
U32 zVarEntryCB_IsSceneUnlocked(void*);
U32 zVarEntryCB_IsSceneCompleted(void*);
U32 zVarEntryCB_IsEnabled(void* context);
U32 zVarEntryCB_IsVisible(void* context);
U32 zVarEntryCB_TimerSecondsLeftValue(void* context);
U32 zVarEntryCB_TimerMilliSecondsLeftValue(void* context);
U32 zVarEntryCB_IsMNUS(void*);
U32 zVarEntryCB_UserSelectsYes(void*);
U32 zVarEntryCB_UserSelectsNo(void*);
U32 zVarEntryCB_UserSelectsBack(void*);
U32 zVarEntryCB_PlayerType(void*);
U32 zVarEntryCB_DemoType(void*);
U32 zVarEntryCB_IsReferenceNULL(void* context);
U32 zVarEntryCB_StriaghtToMainMenuOnXbox(void*);
U32 zVarEntryCB_HitCheckpoints(void*);
U32 zVarEntryCB_TotalCheckpoints(void*);
U32 zVarEntryCB_PauseType(void*);
U32 zVarEntryCB_ShowEnglishVideos(void*);

#endif
