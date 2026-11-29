#ifndef ZCAM_H
#define ZCAM_H

#include "zCamPlayer.h"

struct zScene;

void zCamSceneEnter(zScene& scene);
void zCamSceneExit();
void zCamReset(bool refreshCameraTarget = true);
void zCamSetCamera(U32 cameraID, bool forceRestart);
void zCamSceneSetup();
void zCamHalfAngleIntercept(xVec3& o, const xVec3& A, const xVec3& B, const xVec3& C);
xVec3& zCamLookPlayer();
xVec3& zCamCurveTarget(); // UNUSED
xVec3& zCamTransitionTarget();
void zCamSetYTracking(bool enable);
bool zCamIsChangingFocus();
F32 zCamFloorMountY();
void zCamUpdate(F32 dt);
void zCamPrepareRender();
void zCamBeginRender();
void zCamEndRender();
zCamPlayer* zCamGetDefault();
xCam* zCamGetPrimary();
void zCamAdd(xCam& cam, bool force_cut);
void zCamRemove(xCam& cam, bool force_cut);
void zCamInputEnable(U32 owner); // UNUSED
void zCamInputDisable(U32 owner); // UNUSED
U32 zCamInputIsDisabled(); // UNUSED
void zCamSetStartOrientation(U32 pointer_id);
void zCamSetStartOrientation(F32 yaw, F32 pitch, F32 roll);
F32 zCamGetCameraPlayerAudioBias();
bool zCamGetDebugMode(xMat4x3** ppDebugCamMtx);
xMat4x3& zCamGetMatrix();
void zCamExitDebugCam();

inline void zCamTrackGround(bool);

#endif
