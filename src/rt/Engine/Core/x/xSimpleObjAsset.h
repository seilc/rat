#ifndef XSIMPLEOBJASSET_H
#define XSIMPLEOBJASSET_H

#include "types.h"

// xSimpleObjAsset::flags
// GUESSED NAMES
#define k_XSIMPLEOBJASSET_FAST_ANIM 0x1
#define k_XSIMPLEOBJASSET_FACE_CAMERA 0x2
#define k_XSIMPLEOBJASSET_FACE_PLAYER 0x4
#define k_XSIMPLEOBJASSET_WORLD_UP 0x10
#define k_XSIMPLEOBJASSET_INHIBIT 0x20

struct xSimpleObjAsset
{
    F32 animSpeed;
    U32 initAnimState;
    U8 collType;
    U8 flags;
};

#endif
