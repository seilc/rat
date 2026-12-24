#ifndef XPARSYSASSET_H
#define XPARSYSASSET_H

#include "xBaseAsset.h"

// xParSysAsset::parFlags
// GUESSED NAMES
#define k_XPARSYSASSET_VISIBLE 0x1
#define k_XPARSYSASSET_NO_AGING 0x2
#define k_XPARSYSASSET_NO_BACK2LIFE 0x4
#define k_XPARSYSASSET_PIVOT_LEFT 0x8
#define k_XPARSYSASSET_PIVOT_TOP 0x10
#define k_XPARSYSASSET_PIVOT_RIGHT 0x20
#define k_XPARSYSASSET_PIVOT_BOTTOM 0x40
#define k_XPARSYSASSET_PTANK_RENDER 0x80
#define k_XPARSYSASSET_BRIGHT 0x100

struct xParSysAsset : xBaseAsset
{
    U32 type;
    U32 parentParSysID;
    U32 textureID;
    U8 pad;
    U8 priority;
    U16 maxPar;
    U8 renderFunc;
    U8 renderSrcBlendMode;
    U8 renderDstBlendMode;
    U8 cmdCount;
    U32 cmdSize;
    U32 parFlags;
};

#endif
