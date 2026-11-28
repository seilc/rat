#ifndef ZCAM_H
#define ZCAM_H

#include "zCamPlayer.h"

struct zScene;

void zCamSceneEnter(zScene& scene);
void zCamSceneExit();
void zCamSetCamera(U32 cameraID, bool forceRestart);
xVec3& zCamLookPlayer();
xVec3& zCamTransitionTarget();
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
bool zCamGetDebugMode(xMat4x3** ppDebugCamMtx);
xMat4x3& zCamGetMatrix();
void zCamExitDebugCam();

inline void zCamTrackGround(bool);

#endif
