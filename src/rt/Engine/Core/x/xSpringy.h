#ifndef XSPRINGY_H
#define XSPRINGY_H

#include "xVec3.h"
#include "xutil.h"

class xSpringy
{
public:
    void SetResponsiveness(F32 response) { mResponse = response; }
    void SetTension(F32 tension) { mResponse = tension; }

protected:
    F32 mResponse;
};

class xSpringyVec3 : public xSpringy
{
public:
    xSpringyVec3()
    {
        mResponse = 10.0f;
        mGoal.x = mGoal.y = mGoal.z = 0.0f;
        Reset();
    }

    void SetGoal(const xVec3& pos) { mGoal = pos; }
    void SetGoal(F32 x, F32 y, F32 z) { mGoal.x = x; mGoal.y = y; mGoal.z = z; }

    void Reset()
    {
        mCurrent = mGoal;
        mVelocity.x = mVelocity.y = mVelocity.z = 0.0f;
    }

    void SnapGoal()
    {
        Reset();
    }

    void SnapTo(const xVec3& pos)
    {
        SetGoal(pos);
        SnapGoal();
    }

    const xVec3& Sprung() const { return mCurrent; }
    const xVec3& Goal() const { return mGoal; }

    void operator=(const xVec3& v) { SetGoal(v); }

    void operator=(const xSpringyVec3& sp)
    {
        mResponse = sp.mResponse;
        mVelocity = sp.mVelocity;
        mGoal = sp.mGoal;
        mCurrent = sp.mCurrent;
    }

    void Update(F32 dt);

    operator const xVec3&() const { return Sprung(); }

protected:
    xVec3 mVelocity;
    xVec3 mGoal;
    xVec3 mCurrent;
};

class xSpringyF32 : public xSpringy
{
public:
    xSpringyF32()
    {
        mResponse = 10.0f;
        mGoal = 0.0f;
        mVelocityMax = 0.0f;
        mVelocitySaveMax = 0.0f;
        Reset();
    }

    void SetGoal(F32 target) { mGoal = target; }

    F32 Goal() const
    {
        return mGoal;
    }

    void SetMaxVelocity(F32 maxVelocity) { mVelocityMax = maxVelocity; }

    void Reset() { mCurrent = mGoal; mVelocity = 0.0f; }

    void SnapGoal()
    {
        Reset();
    }

    void SnapTo(F32 target)
    {
        SetGoal(target);
        SnapGoal();
    }

    void Update(F32 dt)
    {
        F32 delta = mGoal - mCurrent;
        if (xabs(mVelocity) > mVelocitySaveMax) {
            mVelocitySaveMax = xabs(mVelocity);
        }
        if (mVelocityMax != 0.0f && xabs(mVelocity) > mVelocityMax) {
            if (mVelocity < 0.0f)
                mVelocity = -mVelocityMax;
            else
                mVelocity = mVelocityMax;
        }
        xDampSpring(delta, mVelocity, dt, mResponse);
        mCurrent = mGoal - delta;
    }

    F32 Sprung() const
    {
        return mCurrent;
    }

    void operator=(F32 value) { SetGoal(value); }

    void operator=(const xSpringyF32& sv)
    {
        mResponse = sv.mResponse;
        mVelocityMax = sv.mVelocityMax;
        mVelocity = sv.mVelocity;
        mGoal = sv.mGoal;
        mCurrent = sv.mCurrent;
    }

    operator const F32() const { return Sprung(); }

protected:
    F32 mVelocitySaveMax;
    F32 mVelocityMax;
    F32 mVelocity;
    F32 mGoal;
    F32 mCurrent;
};

class xSpringyAngle : public xSpringyF32
{
public:
    void Update(F32 dt)
    {
        F32 delta = xClampAnglePI_PI(mGoal - mCurrent);
        if (xabs(mVelocity) > mVelocitySaveMax) {
            mVelocitySaveMax = xabs(mVelocity);
        }
        if (mVelocityMax != 0.0f && xabs(mVelocity) > mVelocityMax) {
            if (mVelocity < 0.0f)
                mVelocity = -mVelocityMax;
            else
                mVelocity = mVelocityMax;
        }
        xDampSpring(delta, mVelocity, dt, mResponse);
        mCurrent = xClampAngle0_2PI(mGoal - delta);
    }

    void operator=(F32 angle) { SetGoal(angle); }

    void operator=(const xSpringyAngle& sa)
    {
        xSpringyF32::operator=(sa);
    }
};

#endif
