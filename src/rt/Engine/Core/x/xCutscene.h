#ifndef XCUTSCENE_H
#define XCUTSCENE_H

#include "xFile.h"
#include "xSndMgr.h"

#include <rpworld.h>

struct xModelPipe;

struct xCutsceneAudioTrack
{
    U32 uLeftSoundId;
    U32 uRightSoundId;
    char szLeftSound[60];
    char szRightSound[60];
};

struct xCutsceneInfo
{
    U32 Magic;
    U32 AssetID;
    U32 NumData;
    U32 NumTime;
    U32 MaxModel;
    U32 MaxBufEven;
    U32 MaxBufOdd;
    U32 HeaderSize;
    U32 VisCount;
    U32 VisSize;
    U32 BreakCount;
    U32 pad;
    xCutsceneAudioTrack AudioTracks[32];
};

// xCutsceneData::DataType
// GUESSED NAMES
#define k_XCUTSCENEDATA_TYPE_MODEL 1
#define k_XCUTSCENEDATA_TYPE_ANIM 2
#define k_XCUTSCENEDATA_TYPE_CAMERA 3
#define k_XCUTSCENEDATA_TYPE_MORPH 4
#define k_XCUTSCENEDATA_TYPE_SOUND 5
#define k_XCUTSCENEDATA_TYPE_DELTAMODEL 6
#define k_XCUTSCENEDATA_TYPE_DELTAANIM 7
#define k_XCUTSCENEDATA_TYPE_MASK 0x0FFFFFFF
#define k_XCUTSCENEDATA_NOSHADOW ((U32)(1 << 28))
#define k_XCUTSCENEDATA_TWOROOT ((U32)(1 << 29))
#define k_XCUTSCENEDATA_LOADED ((U32)(1 << 31))

struct xCutsceneData
{
    U32 DataType;
    U32 AssetID;
    U32 ChunkSize;
    union
    {
        U32 FileOffset;
        void* DataPtr;
    };
};

struct xCutsceneBreak
{
    F32 Time;
    S32 Index;
};

struct xCutsceneTime
{
    F32 StartTime;
    F32 EndTime;
    U32 NumData;
    U32 ChunkIndex;
};

struct xCutsceneModelHack
{
    xModelPipe* pipe;
};

struct XCSNNosey
{
    virtual void CanRenderNow() {}
    virtual void UpdatedAnimated(RpAtomic*, RwMatrix*, U32, U32, U32&) {}

    void* userdata;
    S32 flg_nosey;
};

struct xCutscene
{
    xCutsceneInfo* Info;
    xCutsceneData* Data;
    U32* TimeChunkOffs;
    U32* Visibility;
    xCutsceneBreak* BreakList;
    xCutsceneTime* Play;
    xCutsceneTime* Stream;
    U32 Waiting;
    U32 BadReadPause;
    F32 BadReadSpeed;
    void* RawBuf;
    void* AlignBuf;
    F32 Time;
    F32 CamTime;
    U32 PlayIndex;
    U32 Ready;
    S32 DataLoading;
    U32 GotData;
    U32 ShutDownWait;
    F32 PlaybackSpeed;
    U32 Opened;
    xFile File;
    S32 AsyncID;
    void* MemBuf;
    void* MemCurr;
    U32 SndStarted;
    U32 SndNumChannel;
    U32 SndChannelReq[2];
    U32 SndAssetID[2];
    xSndHandle SndHandle[2];
    U32 SubTitlesID;
    XCSNNosey* cb_nosey;
    xCutsceneModelHack* ModelHack;
    bool started;
    bool useDefaultTrack;
    U32 useDefaultTrackID;

    void NoseySet(XCSNNosey* noz) { cb_nosey = noz; }
    void NoseyClear() { NoseySet(NULL); }
};

void xCutscene_InitBegin();
void xCutscene_InitTOC(void* toc);
void xCutscene_InitEnd();
xCutscene* xCutscene_Create(U32 csnID, U32 subtitlesID);
S32 xCutscene_Destroy(xCutscene* csn);
S32 xCutscene_LoadStart(xCutscene* csn);
S32 xCutscene_Update(xCutscene* csn, F32 dt);
void xCutscene_SetSpeed(xCutscene* csn, F32 speed);
void xCutscene_SetCameraMatrix(xCutscene* csn, xMat4x3* mat); // UNUSED
void xCutscene_Render(xCutscene* csn, xEnt** alphaent, S32* alphacnt, F32* alphadist);
xCutscene* xCutscene_CurrentCutscene();

#endif
