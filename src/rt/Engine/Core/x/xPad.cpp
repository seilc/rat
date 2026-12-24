#include "xCommon.h"
#include "xPad.h"

#include "containers.h"
#include "xTRC.h"
#include "zScene.h"
#include "zMenu.h"
#include "zGame.h"
#include "zGlobals.h"

#include "decomp.h"

xPad mPad[k_XPAD_MAX];

S32 xPadInit()
{
    memset(mPad, 0, sizeof(mPad));
    for (S32 i = 0; i < k_XPAD_MAX; i++) {
        mPad[i].port = i;
        mPad[i].flags |= k_XPAD_FLAG_ANALOG1 | k_XPAD_FLAG_ANALOG2;
    }

    xTRCInit();

    if (!iPadInit())
        return 0;
    return 1;
}

DECOMP_FORCEACTIVE(
    "xPad.cpp",
    "i > -1 && i < 4",
    "%s",
    "i > -1 && i < k_XPAD_MAX"
)
#if DEBUG || RELEASE
DECOMP_FORCEACTIVE(iDebugBreak)
#endif

xPad* xPadEnable(S32 idx)
{
    xPad* p = &mPad[idx];
    return iPadEnable(p, idx);
}

void xPadRumbleEnable(S32 idx, S32 enable)
{
    xPad* p = &mPad[idx];

    if (p->state != ePad_Enabled)
        enable = FALSE;
    if (enable) {
        if (p->flags & k_XPAD_FLAG_CAN_RUMBLE)
            p->flags |= k_XPAD_FLAG_RUMBLE_ENABLED;
    } else {
        if (p->flags & k_XPAD_FLAG_RUMBLE_ENABLED)
            p->flags ^= k_XPAD_FLAG_RUMBLE_ENABLED;
    }
}

void xPadClear()
{
    for (S32 i = 0; i < k_XPAD_MAX; i++)
        xPadClear(i);
}

void xPadClear(S32 idx)
{
    xPad* p = &mPad[idx];
    p->pressed = 0;
    p->released = 0;
}

S32 xPadUpdate(S32 idx, F32 time_passed)
{
    U32 new_on = 0;

    xASSERT_L(206, idx >= 0 && idx < k_XPAD_MAX);

    if (zScene_ScreenAdjustMode()) {
        xPadAnalogIsDigital(idx, FALSE);
    }
    else if (zMenuRunning() || zGameIsPaused() || globals.mgManager->IsMiniGamePaused()) {
        xPadAnalogIsDigital(idx, TRUE);
    } else {
        xPadAnalogIsDigital(idx, FALSE);
    }

    xPad* p = &mPad[idx];
    if (!iPadUpdate(p, &new_on)) {
        p->pressed = 0;
        p->released = 0;
        return 1;
    }

    if (p->flags & k_XPAD_FLAG_ANALOG_IS_DIGITAL) {
        if (p->flags & k_XPAD_FLAG_ANALOG1) {
            U32 fake_dpad = 0;
            if (p->analog1.x >= 50) {
                fake_dpad |= k_XPAD_RIGHT;
            }
            else if (p->analog1.x <= -50) {
                fake_dpad |= k_XPAD_LEFT;
            }
            if (p->analog1.y >= 50) {
                fake_dpad |= k_XPAD_DOWN;
            }
            else if (p->analog1.y <= -50) {
                fake_dpad |= k_XPAD_UP;
            }
            if (fake_dpad == 0) {
                p->al2d_timer = 0.0f;
            } else {
                p->al2d_timer -= time_passed;
                if (p->al2d_timer <= 0.0f) {
                    new_on |= fake_dpad;
                    p->al2d_timer = 0.35f;
                }
            }
        }
    }

#if DEBUG || RELEASE
    static S32 submap = FALSE;
    if (submap) SubMapAll((S32*)&new_on, p);
#endif

    p->pressed = new_on & ~p->on;
    p->released = p->on & ~new_on;
    p->on = new_on;

    for (S32 i = 0; i < k_XPAD_BUTTON_MAX; i++) {
        if (p->pressed & (1<<i)) {
            p->down_tmr[i] = 0.0f;
        } else if (p->released & (1<<i)) {
            p->up_tmr[i] = 0.0f;
        }
        if (p->on & (1<<i)) {
            p->down_tmr[i] += time_passed;
        } else {
            p->up_tmr[i] += time_passed;
        }
    }

    if (p->flags & k_XPAD_FLAG_ANALOG_IS_DIGITAL) {
        if (!(p->on & k_XPAD_UP) && !(p->on & k_XPAD_DOWN) && !(p->on & k_XPAD_LEFT) && !(p->on & k_XPAD_RIGHT)) {
            p->d_timer = 0.0f;
        } else {
            p->d_timer -= time_passed;
            if (p->d_timer <= 0.0f) {
                p->d_timer = 0.35f;
                if (p->on & k_XPAD_UP) {
                    p->pressed |= k_XPAD_UP;
                }
                else if (p->on & k_XPAD_DOWN) {
                    p->pressed |= k_XPAD_DOWN;
                }
                if (p->on & k_XPAD_LEFT) {
                    p->pressed |= k_XPAD_LEFT;
                }
                else if (p->on & k_XPAD_RIGHT) {
                    p->pressed |= k_XPAD_RIGHT;
                }
            }
        }
    }

    return 1;
}

void xPadUpdateAllPads(F32 time_passed)
{
    iPadUpdateDataAll();

    for (S32 j = 0; j < k_XPAD_MAX; j++)
        xPadUpdate(j, time_passed);
}

void SubMapAll(S32* neuon, xPad* xp)
{
    S32 old = *neuon;
    S32 keys = 0;

    *neuon &= 0xFFF0880F;

    if (old & k_XPAD_UP) keys |= k_XPAD_DOWN;
    if (old & k_XPAD_DOWN) keys |= k_XPAD_UP;
    if (old & k_XPAD_LEFT) keys |= k_XPAD_RIGHT;
    if (old & k_XPAD_RIGHT) keys |= k_XPAD_LEFT;
    if (old & k_XPAD_A) keys |= k_XPAD_D;
    if (old & k_XPAD_B) keys |= k_XPAD_A;
    if (old & k_XPAD_C) keys |= k_XPAD_B;
    if (old & k_XPAD_D) keys |= k_XPAD_C;
    if (old & k_XPAD_L1) keys |= k_XPAD_R1;
    if (old & k_XPAD_L2) keys |= k_XPAD_R2;
    if (old & k_XPAD_L3) keys |= k_XPAD_R3;
    if (old & 0x800) keys |= 0x8000;
    if (old & k_XPAD_R1) keys |= k_XPAD_L1;
    if (old & k_XPAD_R2) keys |= k_XPAD_L2;
    if (old & k_XPAD_R3) keys |= k_XPAD_L3;
    if (old & 0x8000) keys |= 0x800;

    xp->analog1.x = -xp->analog1.x;
    xp->analog1.y = -xp->analog1.y;
    xp->analog2.x = -xp->analog2.x;
    xp->analog2.y = -xp->analog2.y;

    *neuon |= keys;
}

void xPadNormalizeAnalog(xPad& pad, S32 inner_zone, S32 outer_zone)
{
    const PadAnalog* src = &pad.analog1;
    for (S32 i = 0; i < k_XPAD_ANALOG_MAX; i++) {
        pad.analog[i].offset.x = normalize_analog(src[i].x, -outer_zone, outer_zone, 0, -inner_zone, inner_zone);
        pad.analog[i].offset.y = normalize_analog(src[i].y, -outer_zone, outer_zone, 0, -inner_zone, inner_zone);
        if (pad.analog[i].offset.x == 0.0f && pad.analog[i].offset.y == 0.0f) {
            pad.analog[i].mag = 0.0f;
            pad.analog[i].dir.assign(1.0f, 0.0f);
            pad.analog[i].ang = 0.0f;
        } else {
            if (pad.analog[i].offset.x > 1.0f) pad.analog[i].offset.x = 1.0f;
            else if (pad.analog[i].offset.x < -1.0f) pad.analog[i].offset.x = -1.0f;
            if (pad.analog[i].offset.y > 1.0f) pad.analog[i].offset.y = 1.0f;
            else if (pad.analog[i].offset.y < -1.0f) pad.analog[i].offset.y = -1.0f;
            pad.analog[i].mag = pad.analog[i].offset.length();
            pad.analog[i].dir = pad.analog[i].offset;
            pad.analog[i].dir /= pad.analog[i].mag;
            pad.analog[i].ang = xatan2(pad.analog[i].dir.y, pad.analog[i].dir.x);
        }
    }
}

void xPadKill()
{
    iPadKill();
}

void xPadAnalogIsDigital(S32 idx, S32 enable)
{
    xPad* pad = &mPad[idx];
    if (enable)
        pad->flags |= k_XPAD_FLAG_ANALOG_IS_DIGITAL;
    else
        pad->flags &= ~k_XPAD_FLAG_ANALOG_IS_DIGITAL;

    if (pad->al2d_timer >= 0.35f)
        pad->al2d_timer = 0.35f;
    if (pad->ar2d_timer >= 0.35f)
        pad->ar2d_timer = 0.35f;
    if (pad->d_timer >= 0.35f)
        pad->d_timer = 0.35f;
}
