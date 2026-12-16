#ifndef XSND_H
#define XSND_H

#include "iSnd.h"
#include "xDebugTweak.h"
#include "xRand.h"
#include "xMath3.h"
#include "xSpringy.h"

struct xEnt;
struct xSndGroup;

typedef iSndGroupHandle xSndGroupHandle;

#define XSND_MAX_VOICES (ISND_MAX_VOICES) // GUESSED NAME
#define XSND_MAX_VIRTUAL_VOICES (208) // GUESSED NAME
#define XSND_TOTAL_VOICES (XSND_MAX_VOICES +XSND_MAX_VIRTUAL_VOICES )
#define XSND_TOTAL_REFS (XSND_TOTAL_VOICES)

// xSndVoiceInfo::flags
enum
{
    xSnd_ACTIVE = 0x1,
    xSnd_CALC3D = 0x2,
    xSnd_INAUDIBLE = 0x8,
    xSnd_SAMPLE = 0x10, // GUESSED NAME
    xSnd_EFFECTS = 0x20, // GUESSED NAME
    xSnd_STREAMED = 0x40, // GUESSED NAME
    xSnd_PAUSED = 0x200, // GUESSED NAME
    xSnd_CUTSCENE = 0x400, // GUESSED NAME
    xSnd_FOLLOW = 0x800,
    xSnd_NOEFFECTS = 0x2000, // GUESSED NAME
    xSnd_PANLEFT = 0x4000, // GUESSED NAME
    xSnd_PANRIGHT = 0x8000, // GUESSED NAME
    xSnd_LOOP = 0x200000, // GUESSED NAME
    xSnd_DOPPLER = 0x400000,
    xSnd_UNIQUE = 0x800000, // GUESSED NAME
    xSnd_RELATIVEVOLUME = 0x1000000, // GUESSED NAME
    xSnd_RELATIVEPITCH = 0x2000000, // GUESSED NAME
    xSnd_STATICPOS = 0x4000000 // GUESSED NAME
};

struct xSndVoiceInfo
{
    S32 flags;
    union
    {
        xSndGroup* soundGroup;
        xSndGroupHandle soundGroupHandle;
    };
    U32 assetID;
    union
    {
        xSndHandle sndUniqueID;
        iSndHandle sndID;
    };
    xEnt* pParent;
    const xVec3* pPosition;
    F32 vol;
    F32 assetVol;
    F32 xpitch;
    F32 dopplerFreqCoef;
    S16 category;
    U8 bformerlyAPartOfPriority;
    U8 priority;
    xVec3 actualPos;
    xVec3 playPos;
    const xVec3* pVelocity;
    xVec3 actualVelocity;
    F32 distToListener;
    F32 innerRadius;
    F32 outerRadius;
    iSndInfo ps;
    iSndFileInfo* pSndFileInfo;
};

struct xSndVoiceRefInfo
{
    void SetVoiceIndex(S32 index) { voiceIndex = index; }
    S32 GetVoiceIndex() const { return voiceIndex; }
    void SetID(U32 ID) { uniqueId = ID; }
    S32 GetID() { return uniqueId; }

private:
    U32 voiceIndex : 8;
    U32 uniqueId : 24;
};

enum eSndListenerSpringType
{
    eListenerSpringType_None,
    eListenerSpringType_Soft,
    eListenerSpringType_Hard
};

enum xSndMode
{
    xSndMode_Mono,
    xSndMode_Stereo,
    xSndMode_Dolby,
    xSndMode_Count
};

enum xSndListener
{
    xSndListener_CAMERA,
    xSndListener_PLAYER,
    xSndListener_MAX_TYPES
};

// xSndGlobals::m_uSndMgrFlags
// GUESSED NAMES
#define k_XSNDMGR_INITED 0x1
#define k_XSNDMGR_DIALOG_PLAYING 0x2
#define k_XSNDMGR_PAUSED_GAME_3D 0x4
#define k_XSNDMGR_PAUSED_GAME_2D 0x8
#define k_XSNDMGR_PAUSED_DIALOG 0x10
#define k_XSNDMGR_PAUSED_DIALOG_3D 0x20
#define k_XSNDMGR_PAUSED_MUSIC 0x40
#define k_XSNDMGR_PAUSED_CUTSCENE 0x80
#define k_XSNDMGR_PAUSED_UI 0x100
#define k_XSNDMGR_PAUSED_ALL                    \
    (k_XSNDMGR_PAUSED_GAME_3D |                 \
     k_XSNDMGR_PAUSED_GAME_2D |                 \
     k_XSNDMGR_PAUSED_DIALOG |                  \
     k_XSNDMGR_PAUSED_DIALOG_3D |               \
     k_XSNDMGR_PAUSED_MUSIC |                   \
     k_XSNDMGR_PAUSED_CUTSCENE |                \
     k_XSNDMGR_PAUSED_UI)
#define k_XSNDMGR_PAUSED_ALL_BUT_MUSIC (k_XSNDMGR_PAUSED_ALL & ~k_XSNDMGR_PAUSED_MUSIC)

struct xSndGlobals
{
    static xTWEAKABLE F32 speedOfSound;

    xSndVoiceInfo voice[XSND_TOTAL_VOICES];
    xSndVoiceRefInfo voiceRefs[XSND_TOTAL_REFS];
    xMat4x3 listenerMat[2];
    xVec3 listenerVel[2];
    xVec3 right;
    xVec3 up;
    xVec3 at;
    xVec3 pos;
    xVec3 velocity;
    xSpringyVec3 springyPos;
    eSndListenerSpringType sndListenerSpringType;
    U32 m_uSndMgrFlags;
    xSndMode sndMode;
    U32 SndCount;
    xSndListener listenerMode;
};

extern xSndGlobals gSnd;

inline void xSndSetListenerData(xSndListener listenerType, const xMat4x3* pMat, const xVec3& velocity)
{
    xASSERT_L(220, listenerType < xSndListener_MAX_TYPES);
    gSnd.listenerMat[listenerType] = *pMat;
    if (velocity.length2() >= xsqr(xSndGlobals::speedOfSound)) {
        gSnd.listenerVel[listenerType] = xVec3::m_Null;
    } else {
        gSnd.listenerVel[listenerType] = velocity;
    }
}

inline void xSndSelectListenerMode(xSndListener listenerMode)
{
    gSnd.listenerMode = listenerMode;
}

inline F32 xSndFreqFromXPitch(F32 xpitch, U32 sample_rate)
{
    F32 upitch = sample_rate * std::powf(2.0f, xpitch / 12.0f);
    return upitch;
}

inline void xSndSetMode(xSndMode mode)
{
    gSnd.sndMode = mode;
    iSndSetMode();
}

inline S32 xSndGetMode()
{
    return gSnd.sndMode;
}

#endif
