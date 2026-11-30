#ifndef ZDISPATCHER_H
#define ZDISPATCHER_H

#include "xBase.h"

struct xIniFile;
struct xSerial;
struct zScene;

struct st_ZDISPATCH_DATA : xBase
{
    const xBaseAsset* rawass;
    S32 placeholder;
    void* last_checkpoint_hit;
};

enum en_DISPATCH_COMMAND
{
    ZDSP_CMD_INITDFLT = -1,
    ZDSP_CMD_CTRL_CFGGET,
    ZDSP_CMD_CTRL_CFGSET,
    ZDSP_CMD_CTRL_VIBE_P1_GET,
    ZDSP_CMD_CTRL_VIBE_P1_SET,
    ZDSP_CMD_CTRL_SUBTGET,
    ZDSP_CMD_CTRL_SUBTSET,
    ZDSP_CMD_SNDMOD_GET,
    ZDSP_CMD_SNDMOD_SET,
    ZDSP_CMD_SNDVOL_GET,
    ZDSP_CMD_SNDVOL_SET,
    ZDSP_CMD_SNDVOL_INCR,
    ZDSP_CMD_SNDVOL_DECR,
    ZDSP_CMD_MUSVOL_GET,
    ZDSP_CMD_MUSVOL_SET,
    ZDSP_CMD_MUSVOL_INCR,
    ZDSP_CMD_MUSVOL_DECR,
    ZDSP_CMD_SFXVOL_GET,
    ZDSP_CMD_SFXVOL_SET,
    ZDSP_CMD_SFXVOL_INCR,
    ZDSP_CMD_SFXVOL_DECR,
    ZDSP_CMD_GSTATE_GET,
    ZDSP_CMD_GSTATE_SET,
    ZDSP_CMD_GMODE_GET,
    ZDSP_CMD_GMODE_SET,
    ZDSP_CHECKPNT_SET,
    ZDSP_CMD_CTRL_VIBE_P2_GET,
    ZDSP_CMD_CTRL_VIBE_P2_SET,
    ZDSP_CMD_NOMORE
};

void zDispatcherParseINI(xIniFile* ini);
void zDispatcher_Startup();
void zDispatcher_Shutdown();
void zDispatcher_scenePrepare();
void zDispatcher_sceneFinish();
st_ZDISPATCH_DATA* zDispatcher_memPool(S32 cnt);
S32 zDispatcher_poolCount(); // UNUSED
st_ZDISPATCH_DATA* zDispatcher_getInst(S32 idx); // UNUSED
st_ZDISPATCH_DATA* zDispatcher_getInst(st_ZDISPATCH_DATA* pool, S32 idx);
void zDispatcher_Init(st_ZDISPATCH_DATA* dspdata, xBaseAsset* bass);
void zDispatcher_InitDep(st_ZDISPATCH_DATA* dspdata, zScene* zscn);
void zDispatcher_Reset(st_ZDISPATCH_DATA* dspdata, zScene* zscn); // UNUSED
void zDispatcher_Save(st_ZDISPATCH_DATA* dspdata, xSerial* s);
void zDispatcher_Load(st_ZDISPATCH_DATA* dspdata, xSerial* s);
void ZDSP_injectCmd(st_ZDISPATCH_DATA* dspdata, en_DISPATCH_COMMAND cmd);
void ZDSP_injectCmd(st_ZDISPATCH_DATA* dspdata, en_DISPATCH_COMMAND cmd, char* indata); // UNUSED
void ZDSP_injectCmd(st_ZDISPATCH_DATA* dspdata, en_DISPATCH_COMMAND cmd, S8* indata); // UNUSED
void ZDSP_injectCmd(st_ZDISPATCH_DATA* dspdata, en_DISPATCH_COMMAND cmd, U8* indata); // UNUSED
void ZDSP_injectCmd(st_ZDISPATCH_DATA* dspdata, en_DISPATCH_COMMAND cmd, S32 indata);
void ZDSP_injectCmd(st_ZDISPATCH_DATA* dspdata, en_DISPATCH_COMMAND cmd, U32 indata); // UNUSED
void ZDSP_injectCmd(st_ZDISPATCH_DATA* dspdata, en_DISPATCH_COMMAND cmd, F32 indata); // UNUSED
void ZDSP_injectCmd(st_ZDISPATCH_DATA* dspdata, en_DISPATCH_COMMAND cmd, void* indata); // UNUSED
void ZDSP_injectCmd(st_ZDISPATCH_DATA* dspdata, en_DISPATCH_COMMAND cmd, S32 indata, S32* result); // UNUSED
void ZDSP_injectCmd(st_ZDISPATCH_DATA* dspdata, en_DISPATCH_COMMAND cmd, U32 indata, S32* result); // UNUSED
void ZDSP_injectCmd(st_ZDISPATCH_DATA* dspdata, en_DISPATCH_COMMAND cmd, F32 indata, S32* result); // UNUSED
void ZDSP_injectCmd(st_ZDISPATCH_DATA* dspdata, en_DISPATCH_COMMAND cmd, S32 indata, U32* result); // UNUSED
void ZDSP_injectCmd(st_ZDISPATCH_DATA* dspdata, en_DISPATCH_COMMAND cmd, U32 indata, U32* result); // UNUSED
void ZDSP_injectCmd(st_ZDISPATCH_DATA* dspdata, en_DISPATCH_COMMAND cmd, F32 indata, U32* result); // UNUSED
void ZDSP_injectCmd(st_ZDISPATCH_DATA* dspdata, en_DISPATCH_COMMAND cmd, S32 indata, void* result); // UNUSED
void ZDSP_injectCmd(st_ZDISPATCH_DATA* dspdata, en_DISPATCH_COMMAND cmd, U32 indata, void* result); // UNUSED
void ZDSP_injectCmd(st_ZDISPATCH_DATA* dspdata, en_DISPATCH_COMMAND cmd, F32 indata, void* result); // UNUSED
void ZDSP_injectCmd(st_ZDISPATCH_DATA* dspdata, en_DISPATCH_COMMAND cmd, char* indata, void* result); // UNUSED
void ZDSP_injectCmd(st_ZDISPATCH_DATA* dspdata, en_DISPATCH_COMMAND cmd, S8* indata, void* result); // UNUSED
void ZDSP_injectCmd(st_ZDISPATCH_DATA* dspdata, en_DISPATCH_COMMAND cmd, U8* indata, void* result); // UNUSED
void ZDSP_injectCmd(st_ZDISPATCH_DATA* dspdata, en_DISPATCH_COMMAND cmd, S32* indata, void* result); // UNUSED
void ZDSP_injectCmd(st_ZDISPATCH_DATA* dspdata, en_DISPATCH_COMMAND cmd, U32* indata, void* result); // UNUSED
void ZDSP_injectCmd(st_ZDISPATCH_DATA* dspdata, en_DISPATCH_COMMAND cmd, F32* indata, void* result); // UNUSED
void ZDSP_injectCmd(st_ZDISPATCH_DATA* dspdata, en_DISPATCH_COMMAND cmd, void* indata, void* result); // UNUSED
void ZDSP_injectCmd(st_ZDISPATCH_DATA* dspdata, en_DISPATCH_COMMAND cmd, void* indata, void* inxtra, void* result);
void ZDSP_elcb_event(xBase* from, xBase* xb, U32 toEvent, const F32* toParam = NULL, xBase* toParamWidget = NULL, U32 toParamWidgetID = 0);
U32 zDispatcher_FindTaskPointer(U32 sceneID, S32 task); // UNUSED
void zDispatcher_FindWorldTask(U32 sceneID, S32& world, S32& task);

#endif
