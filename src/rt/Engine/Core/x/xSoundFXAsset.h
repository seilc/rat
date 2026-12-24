#ifndef XSOUNDFXASSET_H
#define XSOUNDFXASSET_H

#include "xBaseAsset.h"
#include "xSnd.h"

// xSoundFXAsset::uFlags
// GUESSED NAMES
#define k_XSOUNDFXASSET_SENDS_DONE 0x1
#define k_XSOUNDFXASSET_PLAYING 0x2
#define k_XSOUNDFXASSET_ATTACHED 0x4
#define k_XSOUNDFXASSET_HANDLE_SET 0x8

struct xSoundFXAsset : xBaseAsset
{
    union
    {
        U32 soundAssetID;
        xSndGroupHandle soundAsset;
    };
    U32 attachID;
    xVec3 pos;
    U32 uFlags;
};

inline void xSoundFXSetSendsDone(xSoundFXAsset* pSoundFX, bool bIsSet)
{
    if (bIsSet)
        pSoundFX->uFlags |= k_XSOUNDFXASSET_SENDS_DONE;
    else
        pSoundFX->uFlags &= ~k_XSOUNDFXASSET_SENDS_DONE;
}
inline void xSoundFXSetSoundFXPlaying(xSoundFXAsset* pSoundFX, bool bIsSet)
{
    if (bIsSet)
        pSoundFX->uFlags |= k_XSOUNDFXASSET_PLAYING;
    else
        pSoundFX->uFlags &= ~k_XSOUNDFXASSET_PLAYING;
}
inline void xSoundFXSetHandleSet(xSoundFXAsset* pSoundFX, bool bIsSet)
{
    if (bIsSet)
        pSoundFX->uFlags |= k_XSOUNDFXASSET_HANDLE_SET;
    else
        pSoundFX->uFlags &= ~k_XSOUNDFXASSET_HANDLE_SET;
}

inline bool xSoundFXIsAttached(xSoundFXAsset* pSoundFX)
{
    return pSoundFX->uFlags & k_XSOUNDFXASSET_ATTACHED;
}
inline bool xSoundFXSendsDone(xSoundFXAsset* pSoundFX)
{
    return pSoundFX->uFlags & k_XSOUNDFXASSET_SENDS_DONE;
}
inline bool xSoundFXIsSoundFXPlaying(xSoundFXAsset* pSoundFX)
{
    return pSoundFX->uFlags & k_XSOUNDFXASSET_PLAYING;
}
inline bool xSoundFXIsHandleSet(xSoundFXAsset* pSoundFX)
{
    return pSoundFX->uFlags & k_XSOUNDFXASSET_HANDLE_SET;
}

#endif
