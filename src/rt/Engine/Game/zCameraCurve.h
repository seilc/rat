#ifndef ZCAMERACURVE_H
#define ZCAMERACURVE_H

#include "xBase.h"
#include "xColor.h"
#include "xVec3.h"
#include "zCameraCurveAsset.h"

struct xCam;
struct xCamTransitionParams;
struct tweak_info;
class xNurbs;
class zCamPoolBase;

class zCameraCurve : public xBase
{
public:
    struct BeadInfo
    {
        S32 mBeadIndex;
        F32 mBeadIndexFrac;
        F32 mCurveU[2];
        xVec3 mCurvePos[2];
        F32 mDistanceScale;
        F32 mPitchOffset;
        F32 mTargetRadius;
        F32 mTargetMarginAngle;
        F32 mLeadOffset;
        F32 mYOffset;
        F32 mNearWallScale;
        F32 mFarWallScale;
    };

    class Follower
    {
    public:
        void Init(const zCameraCurve& curveInfo, const xVec3& playerPos);
        void Reset();
        void UpdatePosition(F32 playerU);
        void UpdatePosition(const xVec3& playerPos);
        const xVec3& CameraPathPos() const { return mInfo.mCurvePos[eCamCurve_Camera]; }
        xVec3& PlayerPathPos();
        F32 PlayerU() const { return mInfo.mCurveU[eCamCurve_Player]; }
        const BeadInfo& InterpBeadInfo(bool wantPlayerPathPosition = false);
        void GetPathDirection(xVec3& direction, eCamCurve whichCurve); // UNUSED
        // UNUSED: needed to match (speculative code)
        void GetPlayerPathDirection(xVec3& direction) { GetPathDirection(direction, eCamCurve_Player); }
        F32 CamPerpToPlayer(); // UNUSED
        void DebugRender();
#if DEBUG || RELEASE
        static void AddTweaks();
#endif

    private:
        F32 InterpVal(F32 frac, F32 start, F32 end, F32 defaultValue);
        F32 CameraUFromPlayerU(F32 playerU, S32& outBeadIndex, F32& outBeadIndexFrac) const;
#if DEBUG || RELEASE
        static void bead_tweak_open(const tweak_info&);
        static void bead_tweak_close(const tweak_info&);

        static BeadInfo sTweakedBead;
        static bool sTweakedBeadActive;
#endif

        bool mValidPlayerPathPos;
        const zCameraCurve* mCurves;
        BeadInfo mInfo;
    };

    void Init(zCameraCurveAsset* asset);
    static void SceneExit();
    void Start(xCam&);
    void Stop(xCam&);
    bool Activate(const xCamTransitionParams* transition, bool forceRestart);
    void Reset();
    xColor CurveColor(eCamCurve whichCurve) const;
    void RenderOneCurve(eCamCurve whichCurve) const;
    S32 FindBeadPlayerU(F32 playerU) const;
    void GetBeadInfo(S32 beadIndex, BeadInfo& info) const;
    const zCameraCurveBead* Bead(S32 beadIndex) const { return mAsset->Bead(beadIndex); }
    const xNurbs* Curve(eCamCurve whichCurve) const { return mCurve[whichCurve]; }

private:
    friend class Follower;

    static void DM_CameraCurveCB();
    void InitOneCurve(eCamCurve whichCurve);
    static void AddTweaks(const char* prefix);

    static xCam* sLastAddedCam;

    zCameraCurveAsset* mAsset;
    xNurbs* mCurve[2];
    F32 mCurveLength[2];
    F32 mRenderIncU[2];
    zCamPoolBase* mCamPool;
    const xCam* mCamera;

#if DEBUG || RELEASE
    S32 mUsageLevel;
#endif
};

void zCameraCurve_Init(void* base, void* asset);
void zCameraCurve_EventCB(xBase*, xBase* to, U32 toEvent, const F32* toParam, xBase*, U32);

#endif
