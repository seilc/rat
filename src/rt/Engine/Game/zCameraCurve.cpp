#include "xCommon.h"
#include "zCameraCurve.h"

#include "xCam.h"
#include "xDebugTweak.h"
#include "xDraw.h"
#include "xEnt.h"
#include "xGlobals.h"
#include "xSplineAsset.h"
#include "xstransvc.h"
#include "zAutoTweak.h"
#include "zCam.h"
#include "zCamPool.h"
#include "zCamSpline.h"
#include "zCamTargetSpline.h"
#include "zEvent.h"
#include "zGlobals.h"
#include "zPlayer.h"

void zCameraCurve::Follower::Init(const zCameraCurve& curveInfo, const xVec3& playerPos)
{
    mCurves = &curveInfo;
    Reset();
    UpdatePosition(playerPos);
}

void zCameraCurve::Follower::Reset()
{
    mInfo.mCurveU[eCamCurve_Player] = HUGE;
}

F32 zCameraCurve::Follower::InterpVal(F32 frac, F32 start, F32 end, F32 defaultValue)
{
    if (start == 0.0f)
        start = defaultValue;
    if (end == 0.0f)
        end = defaultValue;
    if (start == end)
        return start;
    return frac * (end - start) + start;
}

void zCameraCurve::Follower::UpdatePosition(F32 playerU)
{
    xASSERT_L(45, mCurves != NULL);

    mInfo.mCurveU[eCamCurve_Player] = playerU;
    mInfo.mCurveU[eCamCurve_Camera] = CameraUFromPlayerU(playerU, mInfo.mBeadIndex, mInfo.mBeadIndexFrac);
    mCurves->Curve(eCamCurve_Camera)->evaluate(mInfo.mCurveU[eCamCurve_Camera], mInfo.mCurvePos[eCamCurve_Camera]);

    mValidPlayerPathPos = false;

    const zCameraCurveBead* const b0 = mCurves->Bead(mInfo.mBeadIndex);
    const zCameraCurveBead* const b1 = mCurves->Bead(mInfo.mBeadIndex + 1);
    mInfo.mDistanceScale = InterpVal(mInfo.mBeadIndexFrac, b0->mDistanceAdjust, b1->mDistanceAdjust, 1.0f);
    mInfo.mLeadOffset = InterpVal(mInfo.mBeadIndexFrac, b0->mLeadOffset, b1->mLeadOffset, 0.0f);
    mInfo.mYOffset = InterpVal(mInfo.mBeadIndexFrac, b0->mYOffset, b1->mYOffset, 0.0f);
    mInfo.mPitchOffset = InterpVal(mInfo.mBeadIndexFrac, b0->mPitchOffset, b1->mPitchOffset, 0.0f);
    mInfo.mTargetMarginAngle = InterpVal(mInfo.mBeadIndexFrac, b0->mTargetMarginAngle, b1->mTargetMarginAngle, -20.0f);
    mInfo.mTargetRadius = InterpVal(mInfo.mBeadIndexFrac, b0->mTargetRadius, b1->mTargetRadius, 2.0f);
    mInfo.mNearWallScale = InterpVal(mInfo.mBeadIndexFrac, b0->mNearWallAdjust, b1->mNearWallAdjust, 1.0f);
    mInfo.mFarWallScale = InterpVal(mInfo.mBeadIndexFrac, b0->mFarWallAdjust, b1->mFarWallAdjust, 1.0f);

#if DEBUG || RELEASE
    if (sTweakedBeadActive) {
        sTweakedBead.mCurveU[eCamCurve_Camera] = mInfo.mCurveU[eCamCurve_Camera];
        sTweakedBead.mCurveU[eCamCurve_Player] = mInfo.mCurveU[eCamCurve_Player];
        sTweakedBead.mCurvePos[eCamCurve_Camera] = mInfo.mCurvePos[eCamCurve_Camera];
        sTweakedBead.mCurvePos[eCamCurve_Player] = mInfo.mCurvePos[eCamCurve_Player];
    } else {
        sTweakedBead = mInfo;
    }
#endif
}

void zCameraCurve::Follower::UpdatePosition(const xVec3& playerPos)
{
    xASSERT_L(82, mCurves != NULL);

    F32 newPlayerU;
    mCurves->Curve(eCamCurve_Player)->project_point(playerPos, &newPlayerU, NULL, mInfo.mCurveU[eCamCurve_Player]);
    UpdatePosition(newPlayerU);
}

xVec3& zCameraCurve::Follower::PlayerPathPos()
{
    if (!mValidPlayerPathPos) {
        mCurves->Curve(eCamCurve_Player)->evaluate(PlayerU(), mInfo.mCurvePos[eCamCurve_Player]);
        mValidPlayerPathPos = true;
    }
    return mInfo.mCurvePos[eCamCurve_Player];
}

const zCameraCurve::BeadInfo& zCameraCurve::Follower::InterpBeadInfo(bool wantPlayerPathPosition)
{
    if (wantPlayerPathPosition) {
        const xVec3& forcePlayerPathPosUpdate = PlayerPathPos();
#if DEBUG || RELEASE
        if (!sTweakedBeadActive)
            sTweakedBead.mCurvePos[eCamCurve_Player] = mInfo.mCurvePos[eCamCurve_Player];
#endif
    }

#if DEBUG || RELEASE
    if (sTweakedBeadActive)
        return sTweakedBead;
#endif
    return mInfo;
}

// UNUSED: needed to match (speculative code)
void zCameraCurve::Follower::GetPathDirection(xVec3& direction, eCamCurve whichCurve)
{
    mCurves->Curve(whichCurve)->evaluate(mInfo.mCurveU[whichCurve], 1, direction);
}

// UNUSED: needed to match (speculative code)
F32 zCameraCurve::Follower::CamPerpToPlayer()
{
    xVec3 tangent, toCamera;
    GetPlayerPathDirection(tangent);
    const xVec3& camPathPos = CameraPathPos();
    const xVec3& playerPathPos = PlayerPathPos();
    xVec3SubMacro(&toCamera, &camPathPos, &playerPathPos);
    F32 temp;
    xVec3NormalizeXZMacro(&tangent, &tangent, &temp);
    xVec3NormalizeXZMacro(&toCamera, &toCamera, &temp);
    return tangent.x * toCamera.z - tangent.z * toCamera.x;
}

F32 zCameraCurve::Follower::CameraUFromPlayerU(F32 playerU, S32& outBeadIndex, F32& outBeadIndexFrac) const
{
    S32 index = mCurves->FindBeadPlayerU(playerU);
    const zCameraCurveBead* result = mCurves->Bead(index);
    playerU = CLAMP(playerU, 0.0f, 1.0f);
    F32 frac;
    F32 diffPlayerU = result[1].CurveU(eCamCurve_Player) - result->CurveU(eCamCurve_Player);
    if (diffPlayerU == 0.0f)
        frac = 0.0f;
    else
        frac = (playerU - result->CurveU(eCamCurve_Player)) / diffPlayerU;
    F32 cameraU = frac * (result[1].CurveU(eCamCurve_Camera) - result->CurveU(eCamCurve_Camera)) + result->CurveU(eCamCurve_Camera);
    outBeadIndex = index;
    outBeadIndexFrac = frac;
    return cameraU;
}

static zCamPool<zCamTargetSpline> sCamCurvePOIPool;
static zCamPool<zCamSpline> sCamCurveRailPool;
#if DEBUG || RELEASE
static S32 sForceBlendCompletion = 1;
#endif
xCam* zCameraCurve::sLastAddedCam;

void zCameraCurve_Init(void* base, void* asset)
{
    ((zCameraCurve*)base)->Init((zCameraCurveAsset*)asset);
}

void zCameraCurve::Init(zCameraCurveAsset* asset)
{
    asset->Validate();
    xBaseInit(this, asset);
    if (linkCount)
        link = asset->Links();
    eventFunc = zCameraCurve_EventCB;

    mAsset = asset;
    InitOneCurve(eCamCurve_Player);
    InitOneCurve(eCamCurve_Camera);

    switch (asset->mCameraType) {
    case eCamCurveCam_POI:
        if (sCamCurvePOIPool.NumCameras() == 0) {
            sCamCurvePOIPool.AddCamera("Camera|Curve:POI_0|");
            sCamCurvePOIPool.AddCamera("Camera|Curve:POI_1|");
            sCamCurvePOIPool.AddCamera("Camera|Curve:POI_2|");
            sCamCurvePOIPool.AddCamera("Camera|Curve:POI_3|");
        }
        mCamPool = &sCamCurvePOIPool;
        break;
    case eCamCurveCam_Rail:
        if (sCamCurveRailPool.NumCameras() == 0) {
            sCamCurveRailPool.AddCamera("Camera|Curve:Rail_0|");
            sCamCurveRailPool.AddCamera("Camera|Curve:Rail_1|");
            sCamCurveRailPool.AddCamera("Camera|Curve:Rail_2|");
            sCamCurveRailPool.AddCamera("Camera|Curve:Rail_3|");
        }
        mCamPool = &sCamCurveRailPool;
        break;
    default:
        xASSERT_FMT_L(211, 0, "Unknown CameraCurve Type %d", asset->mCameraType);
    }

#if DEBUG || RELEASE
    mUsageLevel = 0;

    static bool DMInited = false;
    if (!DMInited) {
        DMInited = true;
        xDebugModeAdd("DM_CAMERA", DM_CameraCurveCB);
        AddTweaks("Camera|CurveCamera Settings|");
        Follower::AddTweaks();
    }
#endif
}

void zCameraCurve::SceneExit()
{
    sCamCurveRailPool.SceneExit();
    sCamCurvePOIPool.SceneExit();
    sLastAddedCam = NULL;
}

void zCameraCurve::DM_CameraCurveCB()
{
#if DEBUG || RELEASE
    if (globals.cam->primary)
        globals.cam->primary->debug_mode_draw();
#endif
}

void zCameraCurve::InitOneCurve(eCamCurve whichCurve)
{
    const xNurbs* pCurve = (const xNurbs*)xSTFindAsset(mAsset->mCurveID[whichCurve]);
    xASSERT_FMT_L(254, pCurve, "Missing Curve Asset: %x", mAsset->mCurveID[whichCurve]);
    mCurve[whichCurve] = (xNurbs*)pCurve;
    if (pCurve) {
        mCurveLength[whichCurve] = pCurve->approximate_length(pCurve->numKnots() * 4);
        mRenderIncU[whichCurve] = 2.0f / mCurveLength[whichCurve];
    }
}

xColor zCameraCurve::CurveColor(eCamCurve whichCurve) const
{
    if (whichCurve == eCamCurve_Player)
        return g_RED;
    return g_BLUE;
}

void zCameraCurve::RenderOneCurve(eCamCurve whichCurve) const
{
    const xNurbs* pCurve = mCurve[whichCurve];
    if (pCurve) {
        xDrawSetColor(CurveColor(whichCurve));

        F32 step = mRenderIncU[whichCurve];
        F32 end = pCurve->end();
        F32 u = pCurve->start();
        xVec3 p0, p1;
        pCurve->evaluate(u, p0);
        while (u < end) {
            u += step;
            u = MIN(u, end);
            pCurve->evaluate(u, p1);
            xDrawLine(&p0, &p1);
            p0 = p1;
        }
    }
}

S32 zCameraCurve::FindBeadPlayerU(F32 playerU) const
{
    xASSERT_ONCE_L(299, playerU >= 0.f);
    xASSERT_ONCE_L(300, playerU <= 1.f);
    xASSERT_ONCE_L(301, mAsset->mNumBeads >= 2);

    playerU = CLAMP(playerU, 0.0f, 1.0f);

    const zCameraCurveBead* search = mAsset->Beads();

    S32 lo = 0;
    S32 hi = mAsset->mNumBeads - 1;
    S32 test = 0;
    while (hi > lo) {
        test = (lo + hi) >> 1;
        F32 testU = search[test].mCurveU[eCamCurve_Player];
        if (playerU > testU)
            lo = test + 1;
        else if (playerU < testU)
            hi = test;
        else
            return test;
    }
    if (test < lo)
        return test;
    return lo - 1;
}

void zCameraCurve::Start(xCam&)
{
#if DEBUG || RELEASE
    mUsageLevel++;
    if (gxCamShowDebugMessages)
        iprintf("Start Curve:%s Camera (level %d): %x %s\n", mAsset->mCameraType == eCamCurveCam_POI ? "POI" : "RAIL", mUsageLevel, id, xSTAssetName(id));
#endif
}

void zCameraCurve::Stop(xCam&)
{
    mCamera = NULL;
#if DEBUG || RELEASE
    mCamPool->CheckCameraFlags();
    if (gxCamShowDebugMessages)
        iprintf("Stop Curve:%s Camera (level %d): %x %s\n", mAsset->mCameraType == eCamCurveCam_POI ? "POI" : "RAIL", mUsageLevel, id, xSTAssetName(id));
    mUsageLevel--;
#endif
}

bool zCameraCurve::Activate(const xCamTransitionParams* transition, bool forceRestart)
{
    xASSERT_L(357, mCamPool);
    xCam* theCam = mCamPool->GetNextCamera();
    xASSERT_FMT_L(359, theCam, "Camera Pool Exhausted: Too many simultaneous blends!");
    if (theCam) {
        zCamSplineCommonMix* splineHelper = theCam->get_common_mix();
        xASSERT_L(363, splineHelper);
        splineHelper->SetCurves(this);
        theCam->owner = id;
        globals.cam->transition_to(*theCam, transition, forceRestart, false);
        sLastAddedCam = theCam;
        return true;
    }
    return false;
}

void zCameraCurve_EventCB(xBase*, xBase* to, U32 toEvent, const F32* toParam, xBase*, U32)
{
    xASSERT_L(376, to);
    switch (toEvent) {
    case eEventSwitch:
        DBprintf(DBML_DBG, "CAMERA: Camera Curve Activating\n");
        ((zCameraCurve*)to)->Activate(NULL, toParam && toParam[0] != 0.0f);
        break;
    case eEventEnable:
    case eEventDisable:
        break;
    case eEventDebugReset:
        ((zCameraCurve*)to)->Reset();
        break;
    }
}

void zCameraCurve::GetBeadInfo(S32 beadIndex, BeadInfo& info) const
{
    const zCameraCurveBead* bead = Bead(beadIndex);
    info.mBeadIndex = beadIndex;
    info.mBeadIndexFrac = 0.0f;
    info.mCurveU[eCamCurve_Player] = bead->mCurveU[eCamCurve_Player];
    info.mCurveU[eCamCurve_Camera] = bead->mCurveU[eCamCurve_Camera];
    mCurve[eCamCurve_Player]->evaluate(info.mCurveU[eCamCurve_Player], info.mCurvePos[eCamCurve_Player]);
    mCurve[eCamCurve_Camera]->evaluate(info.mCurveU[eCamCurve_Camera], info.mCurvePos[eCamCurve_Camera]);
    info.mDistanceScale = bead->mDistanceAdjust;
    info.mLeadOffset = bead->mLeadOffset;
    info.mPitchOffset = bead->mPitchOffset;
    info.mYOffset = bead->mYOffset;
    info.mTargetMarginAngle = bead->mTargetMarginAngle;
    info.mTargetRadius = bead->mTargetRadius;
    info.mNearWallScale = bead->mNearWallAdjust;
    info.mFarWallScale = bead->mFarWallAdjust;
}

void zCameraCurve::Follower::DebugRender()
{
#if DEBUG || RELEASE
    const BeadInfo& curBeadInfo = InterpBeadInfo(true);

    mCurves->RenderOneCurve(eCamCurve_Player);
    mCurves->RenderOneCurve(eCamCurve_Camera);

    xDrawSetColor(g_GRAY50);
    if (CURPLAYERS.size() == 2) {
        xVec3 p0 = xEntGetFrame(CURPLAYERS[0])->pos;
        xVec3 p1 = xEntGetFrame(CURPLAYERS[1])->pos;
        xVec3 mid = globals.cameraPlayersMidpoint;
        mid.y += 0.1f;
        p0.y += 0.1f;
        p1.y += 0.1f;
        xDrawLine(&mid, &curBeadInfo.mCurvePos[eCamCurve_Player]);
        xDrawLine(&p0, &p1);
        xDrawSphere(&mid, 0.0625f);
    } else {
        xDrawLine(&xEntGetFrame(CURPLAYERS[0])->pos, &curBeadInfo.mCurvePos[eCamCurve_Player]);
    }

    xDrawSetColor(g_GREEN);
    xDrawSphere(&curBeadInfo.mCurvePos[eCamCurve_Player], 0.125f);

    if (mCurves->mAsset->CameraType() == eCamCurveCam_POI || zCamGetDebugMode(NULL)) {
        xDrawSphere(&curBeadInfo.mCurvePos[eCamCurve_Camera], 0.125f);
        xDrawLine(&curBeadInfo.mCurvePos[eCamCurve_Player], &CameraPathPos());
    }

    S32 curBead = mCurves->FindBeadPlayerU(PlayerU());
    BeadInfo b0, b1;
    mCurves->GetBeadInfo(curBead, b0);
    mCurves->GetBeadInfo(curBead + 1, b1);

    xDrawSetColor(mCurves->CurveColor(eCamCurve_Player));
    xDrawSphere(&b0.mCurvePos[eCamCurve_Player], 0.125f);
    xDrawSphere(&b1.mCurvePos[eCamCurve_Player], 0.125f);

    if (mCurves->mAsset->CameraType() == eCamCurveCam_POI || zCamGetDebugMode(NULL)) {
        xDrawSetColor(g_WHITE);
        xDrawSphere(&b0.mCurvePos[eCamCurve_Camera], 0.125f);
        xDrawSphere(&b1.mCurvePos[eCamCurve_Camera], 0.125f);
    }
#endif
}

void zCameraCurve::AddTweaks(const char* prefix)
{
    zAUTOTWEAK(prefix, "Force Blend Completion", &sForceBlendCompletion, 0, 1, NULL, NULL, 2);
}

#if DEBUG || RELEASE
zCameraCurve::BeadInfo zCameraCurve::Follower::sTweakedBead;
bool zCameraCurve::Follower::sTweakedBeadActive;

void zCameraCurve::Follower::bead_tweak_open(const tweak_info&)
{
    sTweakedBeadActive = true;
}

void zCameraCurve::Follower::bead_tweak_close(const tweak_info&)
{
    sTweakedBeadActive = false;
}

void zCameraCurve::Follower::AddTweaks()
{
    static tweak_callback bead_tweak_cb = tweak_callback::create_expand(bead_tweak_open, bead_tweak_close);
    xTWEAK_BRANCH("Camera|Bead", &bead_tweak_cb, NULL, 4);
    static char* prefix = "Camera|";
    BeadInfo& Bead = sTweakedBead;

    xAUTOTWEAK_VAR(prefix, Bead.mDistanceScale, 0.0f, 4.0f, NULL, NULL, 4, true);
    xAUTOTWEAK_VAR(prefix, Bead.mFarWallScale, 0.0f, 4.0f, NULL, NULL, 4, true);
    xAUTOTWEAK_VAR(prefix, Bead.mNearWallScale, 0.0f, 4.0f, NULL, NULL, 4, true);
    xAUTOTWEAK_VAR(prefix, Bead.mPitchOffset, -90.0f, 90.0f, NULL, NULL, 4, true);
    xAUTOTWEAK_VAR(prefix, Bead.mLeadOffset, -50.0f, 50.0f, NULL, NULL, 4, true);
    xAUTOTWEAK_VAR(prefix, Bead.mYOffset, -20.0f, 20.0f, NULL, NULL, 4, true);
    xAUTOTWEAK_VAR(prefix, Bead.mTargetRadius, 0.5f, 100.0f, NULL, NULL, 4, true);
    xAUTOTWEAK_VAR(prefix, Bead.mTargetMarginAngle, -90.0f, 90.0f, NULL, NULL, 4, true);
}
#endif

void zCameraCurve::Reset()
{
    Init(mAsset);
}
