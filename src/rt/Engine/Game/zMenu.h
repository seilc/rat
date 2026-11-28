#ifndef ZMENU_H
#define ZMENU_H

#include "types.h"

extern S32 sFirstBoot;

S32 zMenuRunning();
void zMenuInit(U32 theSceneID); // UNUSED
void zMenuInitLoad(U32 theSceneID);
void zMenuInitSetMode(U32);
void zMenuExit();
void zMenuSetup();
U32 zMenuLoop(S32 force_draw_black);
S32 zMenuIsPaused(); // UNUSED
S32 zMenuGetCorruptFile(char (*fileName)[64]); // UNUSED
S32 zMenuCardCheckStartup(S32* bytesNeeded, S32* availOnDisk, S32* neededFiles); // UNUSED
void zMenu_DispatcherInput(U32 dispatchEvent, F32*); // UNUSED
U32 zMenuGetBadCard();
U32 zMenuFMVPlay(const char* filename, U32 buttons, F32 time, U32 uSubtitlesAID, bool skippable,
                 bool lockController, bool displayDemoBlink);
S32 zMenuIsFirstBoot();
void zMenuFirstBootSet(S32 val);
void zMenuPause(bool bPause);
void zMenuAllowAtract(bool allowAttract);

#endif
