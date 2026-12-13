#ifndef XOUTPUTMGR_H
#define XOUTPUTMGR_H

#include "iDebug.h"

enum xOutSeverity
{
    xOutSevIgnore = -1,
    xOutSevCrit = 1,
    xOutSevErr,
    xOutSevWarn,
    xOutSevInfo,
    xOutSevBabble,
    xOutSevForce = FORCEENUMSIZEINT
};

#if DEBUG || RELEASE
// GUESSED NAME
#define _xWARN_INVALID(line, name, cond, condstr)                                                                                                   \
do {                                                                                                                                                \
    if (!(cond) && (xOutTrumps((name), xOutSevWarn) || xOutEnabled((name)) && xOutGetSev() >= xOutSevWarn)) {                                       \
        iprintf(">>> INVALID:" condstr);                                                                                                            \
        iprintf(" in %s in %s(%d)", __FUNCTION__, __FILE__, (line));                                                                                \
        iprintf("\n");                                                                                                                              \
    }                                                                                                                                               \
} while (0)

// GUESSED NAMES
#define xWARN_INVALID(name, cond) _xWARN_INVALID(__LINE__, name, cond, #cond)
#define xWARN_INVALID_L(line, name, cond) _xWARN_INVALID(line, name, cond, #cond)

#define xFUNCTION_FMT(fmt) "%s: " fmt, __FUNCTION__ // GUESSED NAME

// GUESSED NAME
#define xTRACE_FUNCTION_L(line, name)                                                                                                               \
do {                                                                                                                                                \
    if (xOutTrumps((name), xOutSevInfo) || (xOutEnabled((name)) && xOutGetSev() >= xOutSevInfo)) {                                                  \
        iprintf("~~ entering %s in %s(%d)", __FUNCTION__, __FILE__, (line));                                                                        \
        iprintf("\n");                                                                                                                              \
    }                                                                                                                                               \
} while (0)

// GUESSED NAME
#define xTRACE_FUNCTION_TIME_L(line, name)                                                                                                          \
{                                                                                                                                                   \
    if (xOutTrumps((name), xOutSevInfo) || (xOutEnabled((name)) && xOutGetSev() >= xOutSevInfo)) {                                                  \
        iTime t = iTimeGet();                                                                                                                       \
        iprintf("~~ entering %s in %s(%d)", __FUNCTION__, __FILE__, (line));                                                                        \
        iprintf(" at %f (%ld)", iTimeDiffSec(t), t);                                                                                                \
        iprintf("\n");                                                                                                                              \
    }                                                                                                                                               \
}

// GUESSED NAME
#define xTRACE_INFO_L(line, name, ...)                                                                                                              \
{                                                                                                                                                   \
    if (xOutTrumps((name), xOutSevInfo) || (xOutEnabled((name)) && xOutGetSev() >= xOutSevInfo)) {                                                  \
        iprintf("-- " __VA_ARGS__);                                                                                                                 \
        iprintf(" in %s in %s(%d)", __FUNCTION__, __FILE__, (line));                                                                                \
        iprintf("\n");                                                                                                                              \
    }                                                                                                                                               \
}

void xOutputMgrInit(); // UNUSED
void xOutputMgrExit(); // UNUSED
S32 xOutputMgrInited(); // UNUSED
S32 xOutputMgrExited(); // UNUSED
void xOutSetSev(S32 sev);
S32 xOutGetSev();
void xOutEnable(char* name, xOutSeverity trumpsev = xOutSevIgnore);
void xOutDisable(char* name); // UNUSED
S32 xOutEnabled(char* name);
S32 xOutTrumps(char* name, xOutSeverity usersev);
void xOutEnable(U32 hval, xOutSeverity trumpsev); // UNUSED
void xOutDisable(U32 hval); // UNUSED
S32 xOutEnabled(U32 hval);
S32 xOutTrumps(U32 hval, xOutSeverity usersev);
void xOutputMgrDump(); // UNUSED
void xOutCrit(const char* fmt, ...);
void xOutErr(char* name, const char* fmt, ...);
void xOutWarn(char* name, const char* fmt, ...);
void xOutInfo(char* name, const char* fmt, ...);
void xOutBabble(char* name, const char* fmt, ...);
void xOutMsg(xOutSeverity sev, char* name, const char* fmt, ...); // UNUSED
void xOutMsg(xOutSeverity sev, U32 hval, const char* fmt, ...); // UNUSED
void xOutErr(U32 hval, const char* fmt, ...); // UNUSED
void xOutWarn(U32 hval, const char* fmt, ...); // UNUSED
void xOutInfo(U32 hval, const char* fmt, ...); // UNUSED
void xOutBabble(U32 hval, const char* fmt, ...); // UNUSED
#else
// GUESSED NAMES
#define xWARN_INVALID(name, cond)
#define xWARN_INVALID_L(line, name, cond)

#define xFUNCTION_FMT(fmt) "%s: " fmt // GUESSED NAME

// GUESSED NAMES
#define xTRACE_FUNCTION_L(line, name)
#define xTRACE_FUNCTION_TIME_L(line, name)
#define xTRACE_INFO_L(line, name, ...)

#define xOutSetSev(sev)
#define xOutGetSev 0
#define xOutEnable
#define xOutEnabled 0
#define xOutTrumps 0
#define xOutCrit
#define xOutErr
#define xOutWarn
#define xOutInfo
#define xOutBabble
#endif

// GUESSED NAMES
#define xTRACE_FUNCTION(name) xTRACE_FUNCTION_L(__LINE__, name)
#define xTRACE_FUNCTION_TIME(name) xTRACE_FUNCTION_TIME_L(__LINE__, name)
#define xTRACE_INFO(name, ...) xTRACE_INFO_L(__LINE__, name, __VA_ARGS__)

#endif
