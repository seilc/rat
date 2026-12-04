#include "xCommon.h"
#include "zCam2Player.h"

#include "xClumpColl.h"
#include "xDebugGraph.h"
#include "xDebugTweak.h"
#include "xDraw.h"
#include "xEnt.h"
#include "xFont.h"
#include "xGlobals.h"
#include "xMath.h"
#include "zAutoTweak.h"
#include "zCam.h"
#include "zPlayer.h"
#include "zPlayerConstrainer.h"
#include "zScene.h"

namespace tweak {
    namespace spring {
        xTWEAKABLE F32 enable = 1.0f;
        xTWEAKABLE F32 mountY = 17.5f;
        xTWEAKABLE F32 thetaRestore = 15.0f;
        xTWEAKABLE F32 phiRestore = 10.0f;
        xTWEAKABLE F32 distRestore = 10.0f;
        xTWEAKABLE F32 maxspeed_theta = 2.0f;
        xTWEAKABLE F32 maxspeed_yaw = 2.0f;
        xTWEAKABLE F32 maxspeed_dist = 2.0f;
    } // namespace spring

    namespace debug {
        xTWEAKABLE bool render = false;
        xTWEAKABLE bool lock_enable = true;

        void AddTweaks(const char* prefix)
        {
            zAUTOTWEAK(prefix, "Render", &render, 0, 1, NULL, NULL, 2);
            zAUTOTWEAK(prefix, "Enable Locking", &lock_enable, 0, 1, NULL, NULL, 2);
        }
    } // namespace debug

    xTWEAKABLE F32 cPlayerMarginAngleNormal = DEG2RAD(6);
    xTWEAKABLE F32 cPlayerMarginAngleLocking = DEG2RAD(4);
    xTWEAKABLE F32 cNearWallMaxPushDistance = 15.0f;
    xTWEAKABLE bool lock_yaw_to_theta = false;

    void AddTweaks(const char* prefix)
    {
        xAUTOTWEAK_VAR(prefix, cPlayerMarginAngleNormal, 0.0f, 20.0f, &cb_tweak_convert_degrees, NULL, 0, true);
        xAUTOTWEAK_VAR(prefix, cPlayerMarginAngleLocking, 0.0f, 15.0f, &cb_tweak_convert_degrees, NULL, 0, true);
        xAUTOTWEAK_VAR(prefix, lock_yaw_to_theta, 0, 1, NULL, NULL, 0, true);
        xAUTOTWEAK_VAR(prefix, spring::enable, 0, 1, NULL, NULL, 0, true);
        xAUTOTWEAK_VAR(prefix, spring::distRestore, 1.0f, 50.0f, NULL, NULL, 0, true);
        xAUTOTWEAK_VAR(prefix, spring::thetaRestore, 1.0f, 50.0f, NULL, NULL, 0, true);
        xAUTOTWEAK_VAR(prefix, spring::phiRestore, 1.0f, 50.0f, NULL, NULL, 0, true);
        xAUTOTWEAK_VAR(prefix, spring::mountY, 1.0f, 50.0f, NULL, NULL, 0, true);

        xAUTOTWEAK_VAR(prefix, spring::maxspeed_theta, 1.0f, 50.0f, NULL, NULL, 0, true);
        xAUTOTWEAK_VAR(prefix, spring::maxspeed_yaw, 1.0f, 50.0f, NULL, NULL, 0, true);
        xAUTOTWEAK_VAR(prefix, spring::maxspeed_dist, 1.0f, 50.0f, NULL, NULL, 0, true);
    }
} // namespace tweak

void zCam2Player::get_rest_default(rest_config& cfg) const
{
    cfg.dist = 9.0f;
    cfg.input_center_phi = DEG2RAD(15);
    cfg.pitch_offset = 0.0f;
    cfg.yaw_offset = 0.0f;
}

void zCam2Player::set_secondary_target(const xVec3& targetPos, F32 radius, F32 marginAngle)
{
    mHaveSecondary = true;
    mSecondary.ent = NULL;
    mSecondary.position = targetPos;
    mSecondary.radius = radius;
    mSecondary.marginAngle = marginAngle;
}

void zCam2Player::set_secondary_target(const xEnt& ent, F32 radius, F32 marginAngle)
{
    mHaveSecondary = true;
    mSecondary.ent = &ent;
    mSecondary.radius = radius;
    mSecondary.marginAngle = marginAngle;
}

// UNUSED: needed to match (speculative code)
void zCam2Player::snap_springs()
{
    mMountY.SnapGoal();
    mYawOffset.SnapGoal();
    mTargetPos.SnapGoal();
    mBasis.snap_springs();
}

void zCam2Player::reset_springs()
{
    mMountY.SetTension(tweak::spring::mountY);
    mYawOffset.SnapTo(rest.yaw_offset);
    reset_target_info();
    reset_basis();
}

void zCam2Player::update_springs(F32 dt)
{
#if DEBUG || RELEASE
    mMountY.SetTension(tweak::spring::mountY);
    mBasis.thetaRestore.SetTension(tweak::spring::thetaRestore);
    mBasis.phiRestore.SetTension(tweak::spring::phiRestore);
    mBasis.distRestore.SetTension(tweak::spring::distRestore);

    mBasis.yaw.SetMaxVelocity(tweak::spring::maxspeed_yaw);
    mBasis.theta.SetMaxVelocity(tweak::spring::maxspeed_theta);
    mBasis.dist.SetMaxVelocity(tweak::spring::maxspeed_dist);
#endif

    mBasis.update_springs(dt);
    mMountY.Update(dt);
    mYawOffset.Update(dt);
}

void zCam2Player::reset_basis()
{
    F32 yaw = 0.0f;

    if (mHaveSecondary) {
        xVec3* center = &mSecondary.position;

        if (mSecondary.ent) {
            *center = *xEntGetCenter(mSecondary.ent);
        }
        yaw = xClampAngle0_2PI(xatan2(center->x - mBasis.origin.Goal().x, center->z - mBasis.origin.Goal().z));
    } else {
        yaw = xClampAngle0_2PI(xatan2(mat.at.x, mat.at.z));
    }

    mBasis.theta.SnapTo(yaw_to_theta_goal(yaw));
    mBasis.yaw.SnapTo(yaw);
    mBasis.thetaRestore.SnapTo(mBasis.theta.Goal());
    mBasis.dist.SnapTo(rest.dist);
    mBasis.distRestore.SnapTo(rest.dist);
    mBasis.phi.SnapTo(rest.input_center_phi);
    mBasis.phiRestore.SnapTo(rest.input_center_phi);
    mPreCollideThetaRestoreGoal = mBasis.thetaRestore.Goal();

    calc_goal_position(mBasis.location, mBasis);

    mBasis.thetaRestore.SetTension(tweak::spring::thetaRestore);
    mBasis.phiRestore.SetTension(tweak::spring::phiRestore);
    mBasis.distRestore.SetTension(tweak::spring::distRestore);

    mBasis.yaw.SetMaxVelocity(tweak::spring::maxspeed_yaw);
    mBasis.theta.SetMaxVelocity(tweak::spring::maxspeed_theta);
    mBasis.dist.SetMaxVelocity(tweak::spring::maxspeed_dist);
}

void zCam2Player::inherit_basis()
{
    const zCam2Player* srcCam = get_blender()->get_zCam2Player();
    if (srcCam) {
        mBasis = srcCam->mBasis;
    } else {
        mBasis.location = coll_mat.pos;
        mBasis.sync_polar_goals();
        mBasis.yaw = xatan2(coll_mat.at.x, coll_mat.at.z);
    }

    mBasis.snap_springs();
}

void zCam2Player::clamp_secondary(F32)
{
    if (!mHaveSecondary) {
        return;
    }

    const xEnt* ent = mSecondary.ent;
    xVec3* center = &mSecondary.position;
    F32 radius = mSecondary.radius;
    F32 margin_angle = mSecondary.marginAngle;
    if (mHaveSecondary && ent) {
        *center = *xEntGetCenter(ent);
    }

    xVec3 camToTarget = { center->x - mBasis.origin.Goal().x, 0.0f, center->z - mBasis.origin.Goal().z };
    F32 xzDistanceCam = xsqrt(xsqr(camToTarget.x) + xsqr(camToTarget.z)) +
                        mBasis.dist.Goal() * xabs(icos(mBasis.phi.Goal()));

    F32 arc = xatan2(radius, xzDistanceCam) - mSecondary.marginAngle;
    if (arc < 0.0f) {
        arc = 0.0f;
    }

    F32 dist2;
    F32 dx__ = center->x - mBasis.origin.Goal().x; F32 dz__ = center->z - mBasis.origin.Goal().z;
    dist2 = xsqr(dx__) + xsqr(dz__);

    if (dist2 > xsqr(0.75f)) {
        F32 theta = mBasis.theta.Goal();

        if (arc >= 0.5f * fov) {
            theta = xrmod(xatan2(mBasis.origin.Goal().x - center->x, mBasis.origin.Goal().z - center->z) -
                          mYawOffset.Goal());
            mBasis.yaw = theta_to_yaw_goal(theta);
        } else {
            F32 yawFromOrigin = xatan2(center->x - mBasis.origin.Goal().x, center->z - mBasis.origin.Goal().z);
            F32 deltaMax = 0.5f * fov - arc;
            F32 startYaw = theta_to_yaw_goal(mBasis.theta.Goal());
            F32 deltaYaw = xClampAngle0_2PI(M_PI + (startYaw - yawFromOrigin)) - M_PI;
            F32 endYaw = startYaw;

            if (deltaYaw > deltaMax) {
                endYaw = startYaw - (deltaYaw - deltaMax);
            }
            else if (deltaYaw < -deltaMax) {
                endYaw = startYaw - (deltaYaw + deltaMax);
            }

            theta = yaw_to_theta_goal(endYaw);
            mBasis.yaw = endYaw;
        }

        mBasis.thetaRestore.SetGoal(theta);
    } else {
#if DEBUG || RELEASE
        static S32 count = 0;
        count++;
#endif
    }

    mBasis.theta.SetGoal(mBasis.thetaRestore.Sprung());
}

void zCam2Player::update_target_info(F32 dt)
{
    mTargetPos = zCamLookPlayer();
    mTargetPos.Update(dt);
    mMountY = zCamFloorMountY();
    mBasis.origin.SetGoal(mTargetPos.Goal().x, mPivotYOffset + mMountY.Sprung(), mTargetPos.Goal().z);
}

void zCam2Player::reset_target_info()
{
    mTargetPos.SnapTo(zCamLookPlayer());
    mMountY.SnapTo(zCamFloorMountY());
    mBasis.origin.SetGoal(mTargetPos.Goal().x, mPivotYOffset + mMountY.Goal(), mTargetPos.Goal().z);
    mBasis.origin.SnapGoal();
}

static inline zPlayer* GetPlayer(S32 player)
{
    if (CURPLAYERS.size() < 2) {
        return CURPLAYERS[0];
    }

    if (CURPLAYERS[player]->GetCameraFocus()) {
        return CURPLAYERS[player];
    }

    return CURPLAYERS[1 - player];
}

S32 zCam2Player::yaw_past_limit(F32& pastLimit, F32 guardBandYaw)
{
    xVec3 camPos;
    calc_goal_position(camPos, mBasis);
    F32 camGoalYaw = mBasis.yaw.Goal();

    const zPlayer* player0 = GetPlayer(0);
    const zPlayer* player1 = GetPlayer(1);

    xVec3 player0Pos = player0->frame->mat.pos;
    xVec3 camGoalToPlayer0 = { player0Pos.x - camPos.x, player0Pos.y - camPos.y, player0Pos.z - camPos.z };
    F32 player0Arc = xatan2(0.65f, camGoalToPlayer0.length());
    F32 toPlayer0Yaw = xClampAngle0_2PI(xatan2(camGoalToPlayer0.x, camGoalToPlayer0.z));
    F32 dYawFromPlayer0 = xClampAnglePI_PI(camGoalYaw - toPlayer0Yaw);

    xVec3 player1Pos, camGoalToPlayer1;
    F32 player1Arc, toPlayer1Yaw, dYawFromPlayer1;

    if (player0 == player1) {
        player1Pos = player0Pos;
        camGoalToPlayer1 = camGoalToPlayer0;
        player1Arc = player0Arc;
        toPlayer1Yaw = toPlayer0Yaw;
        dYawFromPlayer1 = dYawFromPlayer0;
    } else {
        player1Pos = player1->frame->mat.pos;
        camGoalToPlayer1.Sub(player1Pos, camPos);
        player1Arc = xatan2(0.65f, camGoalToPlayer1.length());
        toPlayer1Yaw = xClampAngle0_2PI(xatan2(camGoalToPlayer1.x, camGoalToPlayer1.z));
        dYawFromPlayer1 = xClampAnglePI_PI(camGoalYaw - toPlayer1Yaw);
    }

    F32 dYawMax = 0.5f * fov - guardBandYaw;
    F32 dAbsYawFromPlayer0 = xabs(dYawFromPlayer0);
    F32 dAbsYawFromPlayer1 = xabs(dYawFromPlayer1);

    if (dAbsYawFromPlayer0 + player0Arc > dYawMax || dAbsYawFromPlayer1 + player1Arc > dYawMax) {
        if (!xsamesign(dYawFromPlayer0, dYawFromPlayer1)) {
            if (0.5f * (player1Arc + (player0Arc + (dAbsYawFromPlayer0 + dAbsYawFromPlayer1))) > dYawMax) {
#if DEBUG || RELEASE
                if (tweak::debug::render) {
                    xDrawSetColor(0, 0, 0);
                    xDrawSphere(&mBasis.origin.Goal(), 0.22f);
                }
#endif

                F32 adjustedDYawP0 = dYawFromPlayer0;
                F32 adjustedDYawP1 = dYawFromPlayer1;
                if (dYawFromPlayer0 > dYawFromPlayer1) {
                    adjustedDYawP0 += player0Arc;
                    adjustedDYawP1 -= player1Arc;
                } else {
                    adjustedDYawP0 -= player0Arc;
                    adjustedDYawP1 += player1Arc;
                }

                pastLimit = 0.5f * (adjustedDYawP0 + adjustedDYawP1);
                return 2;
            }
        }

#if DEBUG || RELEASE
        if (tweak::debug::render) {
            xDrawSetColor(255, 255, 255);
            xDrawSphere(&mBasis.origin.Goal(), 0.22f);
        }
#endif

        F32 dYawMostOut = 0.0f, radiusArcOfMostOut = 0.0f;
        if (dAbsYawFromPlayer0 > dAbsYawFromPlayer1) {
            radiusArcOfMostOut = player0Arc;
            dYawMostOut = dYawFromPlayer0;
        } else {
            radiusArcOfMostOut = player1Arc;
            dYawMostOut = dYawFromPlayer1;
        }

        F32 dYawPastLimit = xabs(dYawMostOut) + radiusArcOfMostOut - dYawMax;

        xMATCH_SIGN(dYawPastLimit, dYawMostOut);
        pastLimit = dYawPastLimit;
        return 1;
    }

    pastLimit = 0.0f;
    return 0;
}

void zCam2Player::clamp_players_yawoffset()
{
    if (xabs(mYawOffset.Goal()) >= EPSILON) {
        F32 overLimit = 0.0f;
        if (yaw_past_limit(overLimit, tweak::cPlayerMarginAngleNormal)) {
            F32 newTheta = xClampAngle0_2PI(overLimit + mBasis.theta.Goal());
            mBasis.thetaRestore.SnapTo(newTheta);
            mBasis.theta.SetGoal(newTheta);
        }
    }

    F32 overLimit = 0.0f;
    if (yaw_past_limit(overLimit, tweak::cPlayerMarginAngleNormal)) {
        F32 newYaw = xClampAngle0_2PI(mBasis.yaw.Goal() - overLimit);
        mBasis.yaw.SetGoal(newYaw);
    }
}

static inline void MinPlanarDistanceXZ(F32& minDistance, S32 playerIndex, const xVec3& camPos, const xVec3& atXZ)
{
    if (playerIndex < CURPLAYERS.size() && CURPLAYERS[playerIndex]->GetCameraFocus()) {
        const xVec3& playerPos = CURPLAYERS[playerIndex]->frame->mat.pos;
        xVec3 camToPlayer = { playerPos.x - camPos.x, playerPos.y - camPos.y, playerPos.z - camPos.z };
        F32 distance = atXZ.x * camToPlayer.x + atXZ.z * camToPlayer.z;
        if (distance < minDistance)
            minDistance = distance;
    }
}

static inline F32 MinPlanarPlayerDistanceXZ(const xVec3& camPos, const xVec3& atXZ)
{
    F32 planarDistance = zPlayerConstrainer::GetFarWall();
    MinPlanarDistanceXZ(planarDistance, 0, camPos, atXZ);
    MinPlanarDistanceXZ(planarDistance, 1, camPos, atXZ);
    return planarDistance;
}

void zCam2Player::clamp_players_nearwall()
{
    F32 camGoalYaw = mBasis.yaw.Goal();

    xVec3 camPos;
    calc_goal_position(camPos, mBasis);

    xVec3 atXZ = { isin(camGoalYaw), 0.0f, icos(camGoalYaw) };
    F32 planarDistance = MinPlanarPlayerDistanceXZ(camPos, atXZ);
    F32 deltaD = planarDistance - zPlayerConstrainer::GetNearWall();
    if (deltaD < 0.0f) {
        const xVec3& origin = mBasis.origin.Goal();
        xVec3 camGoalToOriginN = { origin.x - camPos.x, 0.0f, origin.z - camPos.z };
        camGoalToOriginN.normalize();
        F32 dot = atXZ.x * camGoalToOriginN.x + atXZ.z * camGoalToOriginN.z;
        if (xabs(dot) > EPSILON) {
            F32 xzDDistToOrigin = -deltaD / dot;
            F32 cosPhi = icos(mBasis.phi.Goal());
            F32 finalDist;
            if (xabs(cosPhi) > EPSILON) {
                F32 finalDDist = xzDDistToOrigin / icos(mBasis.phi.Goal());

                finalDist = finalDDist + mBasis.dist.Goal();

                if (finalDist > tweak::cNearWallMaxPushDistance)
                    finalDist = tweak::cNearWallMaxPushDistance;
                else if (finalDist < rest.dist)
                    finalDist = rest.dist;
            } else {
                finalDist = tweak::cNearWallMaxPushDistance;
            }

            mBasis.dist.SetGoal(finalDist);
            mBasis.distRestore.SnapTo(finalDist);
        } else {
            mBasis.dist.SetGoal(tweak::cNearWallMaxPushDistance);
        }
    } else {
#if DEBUG || RELEASE
        static S32 i = 0;
        i++;
#endif
    }
}

void zCam2Player::post_collide_adjust_yaw()
{
    F32 guardYaw = tweak::cPlayerMarginAngleNormal;

    F32 overLimit = 0.0f;
    if (yaw_past_limit(overLimit, guardYaw)) {
        F32 newYaw = xClampAngle0_2PI(mBasis.yaw.Goal() - overLimit);
        mBasis.yaw.SetGoal(newYaw);
    }
}

void zCam2Player::clamp_players(F32)
{
    if (!CURPLAYERS[0]->GetCameraFocus() && (CURPLAYERS.size() == 1 || !CURPLAYERS[1]->GetCameraFocus()))
        return;
    if (zCamIsChangingFocus())
        return;

    clamp_players_nearwall();
    clamp_players_yawoffset();
}

void zCam2Player::update_precollide(F32)
{
    mLOSBar.begin_update(mBasis.origin.Goal());
    mLOSBar.precollide();
    mPreCollideThetaRestoreGoal = mBasis.thetaRestore.Goal();
}

void zCam2Player::update_pivot(F32)
{
    calc_goal_position(mBasis.location, mBasis);
    mLOSBar.stern_loc = mBasis.location;
    if (!mLOSBar.collide_pivot()) {
        return;
    }

    mBasis.location = mLOSBar.stern_loc;
    mBasis.sync_polar_goals();
    post_collide_adjust_yaw();
}

void zCam2Player::update_compress(F32)
{
    calc_goal_position(mBasis.location, mBasis);
    mLOSBar.stern_loc = mBasis.location;
    if (!mLOSBar.collide_compress()) {
        return;
    }

    mBasis.location = mLOSBar.stern_loc;
    mBasis.sync_polar_goals();
    post_collide_adjust_yaw();
}

void zCam2Player::update_phi(F32)
{
#if DEBUG || RELEASE
    zPlayerConstrainer::OOBExtent extent;
    U32 flags = zPlayerConstrainer::PlayersOOB(extent, *this, coll_mat.at, 0);
#endif
}

void zCam2Player::update_theta(F32)
{
    if (tweak::lock_yaw_to_theta)
        mBasis.yaw = theta_to_yaw_goal(mBasis.theta.Goal());
}

void zCam2Player::update_distance(F32)
{
}

void zCam2Player::apply_basis()
{
    if (tweak::spring::enable) {
        calc_goal_position(coll_spatial.coord.cart, mBasis);
        mBasis.location = coll_spatial.coord.cart;
        xMat3x3Euler(&coll_mat, mBasis.yaw.Goal(), mBasis.phi.Goal(), 0.0f);
        xQuatFromMat(&coll_spatial.orient.quat, &coll_mat);

        calc_sprung_position(spatial.coord.cart, mBasis);
        xMat3x3Euler(&mat, mBasis.yaw, mBasis.phi, 0.0f);
        xQuatFromMat(&spatial.orient.quat, &mat);
    } else {
        calc_goal_position(coll_spatial.coord.cart, mBasis);
        mBasis.location = coll_spatial.coord.cart;
        xMat3x3Euler(&coll_mat, mBasis.yaw.Goal(), mBasis.phi.Goal(), 0.0f);
        xQuatFromMat(&coll_spatial.orient.quat, &coll_mat);

        mat = coll_mat;
        spatial = coll_spatial;
    }
}

void zCam2Player::create()
{
    xCam::create();

    flags |= 0x80;
    coord_type = XCAM_COORD_CART;
    orient_type = XCAM_ORIENT_QUAT;

    mHaveSecondary = false;
    mPivotYOffset = 2.0f;

#if DEBUG || RELEASE
    const char* prefix = "Camera|LOSBar|";
    mLOSBar.add_tweaks(prefix, NULL);
    tweak::AddTweaks(prefix);
    tweak::debug::AddTweaks("Camera|Debug|");
#endif
}

void zCam2Player::reset()
{
    mIsLocked = false;
#if DEBUG || RELEASE
    mLockedBasisIsValid = false;
    mLockWasEnabled = tweak::debug::lock_enable;
#endif
    reset_springs();
    mBasis.origin = mTargetPos.Goal();
    calc_sprung_position(mBasis.location, mBasis);
    mLOSBar.cfg.rail_ymin = -1.6f;
    mLOSBar.cfg.rail_ymax = 0.0f;
    mLOSBar.cfg.pivot_bar_radius = 0.5f;
    mLOSBar.cfg.compress_bar_radius = 0.2f;
    mLOSBar.cfg.compress_ball_radius = 0.495f;
    mLOSBar.cfg.compress_dist_min = 1.0f;
    mLOSBar.reset(mBasis.origin, mBasis.location);
}

void zCam2Player::start()
{
    xCam::start();

    rest_config cfg;
    get_rest_default(cfg);
    set_rest(cfg, true, 0.0f);
}

void zCam2Player::start_position_aim()
{
    reset();
    apply_basis();
    refresh_mat();
    mFirstFrame = true;
}

void zCam2Player::stop()
{
    xCam::stop();
}

void zCam2Player::update_camera_goals(F32 dt)
{
    mBasis.phi.SetGoal(mBasis.phiRestore);
    mBasis.dist.SetGoal(mBasis.distRestore);

    update_phi(dt);
    clamp_secondary(dt);
    clamp_players(dt);
    update_precollide(dt);
    update_pivot(dt);
    update_compress(dt);
    update_theta(dt);
    update_distance(dt);
    calc_goal_position(mBasis.location, mBasis);
}

void zCam2Player::update(xScene&, F32 dt)
{
    U32 savedClumpFilter = xClumpColl_SetFilterFlags(0x40, 0, 0xFF);

    mLastBasis = mBasis;
    mYawOffset = rest.yaw_offset;
    update_target_info(dt);

    if (mFirstFrame) {
        reset_target_info();
        reset_basis();

        F32 pastLimit;
        if (yaw_past_limit(pastLimit, tweak::cPlayerMarginAngleLocking) == 2) {
            if (blending()) {
                xFAIL_MSG_L(789, "DESIGNER WARNING: Players out of view of newly activated camera.\nStarting new camera at position of current camera to attempt to mitigate the problem.");
                inherit_basis();
            } else {
                xFAIL_MSG_L(794, "DESIGNER WARNING: Players out of view of newly activated camera. This is a SERIOUS problem with the setup");
            }
        }

        mLastBasis = mBasis;
        mFirstFrame = false;
    }

    update_camera_goals(dt);

    F32 pastLimit = 0.0f;
    if (yaw_past_limit(pastLimit, tweak::cPlayerMarginAngleLocking) == 2) {
#if DEBUG || RELEASE
        F32 lockIntensity = 0.0f;
        if (!mIsLocked) {
            if (tweak::debug::lock_enable) {
                mLockedBasis = mLastBasis;
                mLockedBasisIsValid = true;
            }
        }

        if (!mLockWasEnabled && tweak::debug::lock_enable && mLockedBasisIsValid)
            mLastBasis = mLockedBasis;
#endif

        if (tweak::debug::lock_enable) {
            mLastBasis.location.y = mBasis.location.y;
            xVec3 origin = mLastBasis.origin.Goal();
            origin.y = mBasis.origin.Goal().y;
            mLastBasis.origin.SetGoal(origin);

            basis_traits& start = mLastBasis;
            basis_traits end = mBasis;
            basis_traits last_good = start;

            xVec3 diffOrigin;
            diffOrigin.Sub(end.origin.Goal(), start.origin.Goal());

            F32 lo = 0.0f;
            xVec3 loLoc = start.location;
            F32 hi = 1.0f;
            xVec3 hiLoc = end.location;
            xVec3 range;
            range.Sub(hiLoc, loLoc);
            F32 rangeLen2 = range.length2();
            for (S32 i = 0; i < 8 && rangeLen2 > xsqr(0.5f); i++) {
                mBasis = mLastBasis;
                F32 test = 0.5f * (lo + hi);

                xVec3 newOrigin;
                newOrigin.AddScale(start.origin.Goal(), diffOrigin, test);
                mBasis.origin.SetGoal(newOrigin);

                update_camera_goals(dt);

                if (yaw_past_limit(pastLimit, tweak::cPlayerMarginAngleLocking) == 2) {
                    hi = test;
                    hiLoc = mBasis.location;
                } else {
                    last_good = mBasis;
                    lo = test;
                    loLoc = mBasis.location;
                }

                range.Sub(hiLoc, loLoc);
                rangeLen2 = range.length2();

#if DEBUG || RELEASE
                if (i == 7) {
                    static U32 i = 0;
                    i++;
                }
#endif
            }

            mBasis = last_good;

#if DEBUG || RELEASE
            lockIntensity = 1.0f - 0.1f * lo;

            if (tweak::debug::render) {
                xDrawSetColor(255, 255, 255);
                xDrawLine(&start.location, &end.location);
                xDrawSetColor(0, 0, 0);
                xDrawArrow(&mBasis.location, &g_Y3, false, 1.0f);
            }
#endif
        }

        mIsLocked = true;

#if DEBUG || RELEASE
        mLockWasEnabled = tweak::debug::lock_enable;

        if (tweak::debug::render) {
            xDrawSetColor(255, 255, 255);
            xDrawArrow(&mBasis.origin.Goal(), &g_Y3, false, 1.0f + lockIntensity);
        }
#endif
    }

    mBasis.phiRestore.SetGoal(rest.input_center_phi);
    mBasis.distRestore.SetGoal(rest.dist);

    update_springs(dt);
    apply_basis();

    xClumpColl_RestoreFilterFlags(savedClumpFilter);
}

void zCam2Player::debug_render()
{
#if DEBUG || RELEASE
    xCam::debug_render();
    if (!tweak::debug::render)
        return;

    xDrawSetColor(255, 0, 255);
    xDrawSphere(&mBasis.origin.Sprung(), 0.2f);

    xDrawSetColor(255, 255, 0);
    xDrawSphere(&mBasis.origin.Goal(), 0.18f);

    xDrawSetColor(0, 0, 255);
    xDrawSphere(&mTargetPos.Sprung(), 0.15f);

    mLOSBar.debug_render();

    xDebugGraphAdd("MountY", mMountY.Goal());
#endif
}
