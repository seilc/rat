#ifndef ZCAMPOOL_H
#define ZCAMPOOL_H

#include "xMemMgr.h"

struct xCam;

#define MAX_POOL_CAMERAS 4 // GUESSED NAME

class zCamPoolBase
{
public:
    zCamPoolBase();

    S32 NumCameras() { return mNumCameras; }
    void SceneExit();
    void AddCamera(xCam* newCam, const char* tweakPrefix);
    xCam* GetNextCamera();
#if DEBUG || RELEASE
    void CheckCameraFlags();
#endif

private:
    xCam* mCameras[MAX_POOL_CAMERAS];
    S32 mNumCameras;
    S32 mNextCamera;
};

template <class T>
class zCamPool : public zCamPoolBase
{
public:
    void AddCamera(const char* tweakPrefix) { zCamPoolBase::AddCamera(new (eMemStaticType_0, eMemMgrTag_Camera) T, tweakPrefix); }
    T* GetNextCamera() { return (T*)zCamPoolBase::GetNextCamera(); }
};

#endif
