#ifndef ZCAM2PLAYER_H
#define ZCAM2PLAYER_H

#include "xCam.h"
#include "xCamSupport.h"
#include "xSpringy.h"

struct xEnt;

class zCam2Player : public xCam
{
public:
    struct rest_config
    {
        F32 dist;
        F32 input_center_phi;
        F32 yaw_offset;
        F32 pitch_offset;
    };

    virtual void create();
    virtual void start();
    virtual void stop();
    virtual void update(xScene& scene, F32 dt);
    virtual void debug_render();
    virtual zCam2Player* get_zCam2Player() const { return (zCam2Player*)this; }

    void set_secondary_target(const xVec3& targetPos, F32 radius, F32 marginAngle);
    void set_secondary_target(const xEnt& ent, F32 radius, F32 marginAngle);
    void start_position_aim();
    void get_rest_default(rest_config& cfg) const;

    void set_rest(const rest_config& cfg, bool, F32)
    {
        rest = cfg;
    }

protected:
    struct basis_traits
    {
        xVec3 location;
        xSpringyVec3 origin;
        xSpringyAngle theta;
        xSpringyAngle phi;
        xSpringyF32 dist;
        xSpringyAngle yaw;
        xSpringyAngle thetaRestore;
        xSpringyF32 phiRestore;
        xSpringyF32 distRestore;

        void update_springs(F32 dt)
        {
            origin.Update(dt);
            theta.Update(dt);
            phi.Update(dt);
            dist.Update(dt);
            yaw.Update(dt);
            thetaRestore.Update(dt);
            phiRestore.Update(dt);
            distRestore.Update(dt);
        }

        void snap_springs()
        {
            origin.SnapGoal();
            theta.SnapGoal();
            phi.SnapGoal();
            dist.SnapGoal();
            yaw.SnapGoal();
            thetaRestore.SnapGoal();
            phiRestore.SnapGoal();
            distRestore.SnapGoal();
        }

        void sync_polar_goals(const xVec3& thisOrigin)
        {
            F32 lTheta, lPhi, lDist;
            cart_to_polar(location, thisOrigin, lTheta, lPhi, lDist);

            theta.SetGoal(lTheta);
            phi.SetGoal(lPhi);
            dist.SetGoal(lDist);

            thetaRestore.SnapTo(lTheta);
            phiRestore.SnapTo(lPhi);
            distRestore.SnapTo(lDist);
        }

        void sync_polar_goals()
        {
            sync_polar_goals(origin.Goal());
        }
    };

    void reset_springs();
    void update_springs(F32 dt);
    void snap_springs(); // UNUSED
    void reset_basis();
    void inherit_basis();
    void clamp_secondary(F32 dt);
    void update_target_info(F32 dt);
    void reset_target_info();
    S32 yaw_past_limit(F32& pastLimit, F32 guardBandYaw);
    void clamp_players_yawoffset();
    void clamp_players_nearwall();
    void post_collide_adjust_yaw();
    void clamp_players(F32 dt);
    void update_precollide(F32 dt);
    void update_pivot(F32 dt);
    void update_compress(F32 dt);
    void update_restore_phi(); // UNUSED
    void update_phi(F32 dt);
    void update_theta(F32 dt);
    void update_distance(F32 dt);
    void apply_basis();
    void reset();
    void update_camera_goals(F32 dt);

    static void cart_to_polar(const xVec3& loc, const xVec3& origin, F32& theta, F32& phi, F32& dist)
    {
        F32 dx = loc.x - origin.x, dy = loc.y - origin.y, dz = loc.z - origin.z;
        dist = xsqrt(dx * dx + dy * dy + dz * dz);
        theta = xatan2(dx, dz);
        if (dist > 0.001f) {
            phi = xasin(dy / dist);
        }
    }

    static void polar_to_cart(xVec3& loc, const xVec3& origin, F32 theta, F32 phi, F32 dist)
    {
        F32 cp = dist * icos(phi);
        loc.x = origin.x + cp * isin(theta);
        loc.y = origin.y + dist * isin(phi);
        loc.z = origin.z + cp * icos(theta);
    }

    static void calc_sprung_position(xVec3& position, const basis_traits& polar_basis)
    {
        polar_to_cart(position, polar_basis.origin, polar_basis.theta, polar_basis.phi, polar_basis.dist);
    }

    static void calc_goal_position(xVec3& position, const basis_traits& polar_basis)
    {
        polar_to_cart(position, polar_basis.origin.Goal(), polar_basis.theta.Goal(), polar_basis.phi.Goal(),
                      polar_basis.dist.Goal());
    }

    F32 theta_to_yaw_goal(F32 basisTheta)
    {
        return xClampAngle0_2PI(M_PI + basisTheta + mYawOffset.Goal());
    }

    F32 yaw_to_theta_goal(F32 yaw)
    {
        return xClampAngle0_2PI(yaw - mYawOffset.Goal() - M_PI);
    }

    struct
    {
        const xEnt* ent;
        xVec3 position;
        F32 radius;
        F32 marginAngle;
    } mSecondary;
    bool mHaveSecondary;
    rest_config rest;
    F32 mPivotYOffset;
    bool mFirstFrame;
    bool mIsLocked;
    xCamSupportLOSBar mLOSBar;
    F32 mPreCollideThetaRestoreGoal;
    xSpringyVec3 mTargetPos;
    basis_traits mBasis;
    basis_traits mLastBasis;
    xSpringyF32 mMountY;
    xSpringyAngle mPitchOffset;
    xSpringyAngle mYawOffset;
#if DEBUG || RELEASE
    basis_traits mLockedBasis;
    bool mLockedBasisIsValid;
    bool mLockWasEnabled;
#endif
};

#endif
