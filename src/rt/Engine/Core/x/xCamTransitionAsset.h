#ifndef XCAMTRANSITIONASSET_H
#define XCAMTRANSITIONASSET_H

#include "xDynAsset.h"

struct xLinkAsset;

// xCamTransitionAsset::mType; xCamTransition::mType
// GUESSED NAMES
#define k_XCAMTRANSITION_TYPE_TIME 0
#define k_XCAMTRANSITION_TYPE_CURVE 1

struct xCamTransitionAsset : xDynAsset
{
    enum { VERSION = 1 };

    U32 mVersion;
    S32 mType;
    U32 mFlags;
    U32 mDestCameraID;
    union
    {
        struct
        {
            F32 mTime;
            F32 mAccel;
            F32 mDecel;
        };
        struct
        {
            U32 mSrcCameraID;
            U32 mCurveID;
            U32 mTriggerID;
        };
    };

    void Validate() const { xASSERT_FMT_L(58, mVersion == VERSION, "Camera Transition Asset version is %d, wanting %d. Repack.", mVersion, VERSION); }
    xLinkAsset* Links() const { return linkCount ? (xLinkAsset*)(this + 1) : NULL; }
};

#endif
