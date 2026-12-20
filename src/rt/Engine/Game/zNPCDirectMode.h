#ifndef ZNPCDIRECTMODE_H
#define ZNPCDIRECTMODE_H

#include "xCam.h"
#include "xCamSupport.h"
#include "zNPCBehavior.h"
#include "zPad.h"

namespace zNPC {
class invis_walk;
}

class zDirectModeCam : public xCam
{
public:
    void set(zPad* pad_, xVec3 direction_, xVec3* object_position_); // UNUSED
    virtual void create(); // UNUSED
    virtual void start(); // UNUSED
    void updatePath(F32 dt); // UNUSED
    void updateLosbar(F32); // UNUSED
    void updatePosition(); // UNUSED
    void setCamera(); // UNUSED
    void updateTarget(F32 dt); // UNUSED
    void updateInput(F32 dt); // UNUSED
    void updateDirection(F32 dt); // UNUSED
    virtual void update(xScene&, F32 dt); // UNUSED
    void add_tweaks(const char* prefix); // UNUSED
    void debug_render(); // UNUSED

private:
    zPad* pad;
    xVec3 direction;
    F32 x;
    F32 x_v;
    F32 y;
    F32 y_v;
    xVec3 target;
    F32 target_v;
    xVec3* object_position;
    F32 path_v;
    xVec3 lastCameraPosition;
    xCamSupportLOSBar losbar;
    xCamSupportPath path;
};

class zDirectMode : public zBehaviorImplementation<zNPC::zNPCCommon>
{
public:
    void updateRotation(F32 dt); // UNUSED
    void renderTarget(); // UNUSED
    virtual void init(); // UNUSED
    virtual bool runnable(F32); // UNUSED
    virtual void enter_state(const behavior*); // UNUSED
    virtual void exit_state(); // UNUSED
    // UNUSED (reconstruction)
    virtual bool exclusive() { return true; }
    void add_tweaks(const char* prefix); // UNUSED
    void updateControl(F32 dt); // UNUSED
    void updateMovement(F32 dt); // UNUSED
    void updateInput(); // UNUSED
    virtual void update(F32 dt); // UNUSED

private:
    zDirectModeCam cam;
    zPad* pad;
    xVec3 target;
    F32 rotation;
    F32 analog_x;
    F32 analog_x_v;
    F32 analog_y;
    F32 analog_y_v;
    F32 growEffectTime;
    zNPC::invis_walk& controlBehavior;
};

#endif
