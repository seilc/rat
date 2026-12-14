#include "xCommon.h"
#include "zUI.h"

#include "iPad.h"
#include "xDebugTweak.h"
#include "xEvent.h"
#include "xFont.h"
#include "xMath.h"
#include "xMemory.h"
#include "xPad.h"
#include "xScene.h"
#include "xTRC.h"
#include "xstransvc.h"
#include "zBase.h"
#include "zEvent.h"
#include "zGame.h"
#include "zGameState.h"
#include "zGlobals.h"
#include "zPlayer.h"
#include "zScene.h"
#include "zUICustomControllerManager.h"
#include "zUICustomSysMessage.h"
#include "zUIIncredibles.h"
#include "zUIMgr.h"
#include "zUIMotionAsset.h"
#include "zUIMotionCmdAsset.h"

#include <stdio.h>

bool zUI::bAllowInput = true;
bool zUI::bAllowSelectInput = true;

namespace
{
    void UIEventHandler(xBase* from, xBase* to, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32 toParamWidgetID)
    {
        ((zUI*)to)->HandleEvent(from, toEvent, toParam, toParamWidget, toParamWidgetID);
    }

#if DEBUG || RELEASE
    void OnChangeZ(const tweak_info&)
    {
        zUIMgrUpdateOrder();
    }

    void OnCurrentMotion(const tweak_info& info, void* value)
    {
        const char** str = (const char**)value;
        zUI* ui = (zUI*)info.context;
        zUIMotionAsset* motion = ui->GetMotion();
        *str = motion ? xSceneID2Name(xglobals->sceneCur, motion->id) : "< none >";
        if (!*str)
            *str = "< none >";
    }

    void OnStopMotion(const tweak_info& info)
    {
        zUI* ui = (zUI*)info.context;
        ui->StopMotion();
    }
#endif

    zUICustomStaticAllocator staticAllocator;
    void* staticUser;
    zUICustomSignalHandler signalHandler;
    void* signalUser;
    S32 padPortInitiatedPause = -1;
    S32 playersActiveAtInitiatedPause;
} // namespace

void zUISetActivePlayersAtInitiatedPause(S32 value)
{
    playersActiveAtInitiatedPause = value;
}

S32 zUIGetActivePlayersAtInitiatedPause()
{
    return playersActiveAtInitiatedPause;
}

void zUISetPadPortInitiatedPause(S32 port)
{
    padPortInitiatedPause = port;
}

S32 zUIGetPadPortInitiatedPause()
{
    return padPortInitiatedPause;
}

void zUI_Init(zUI* text, zUIAsset* asset)
{
    xBaseInit(text, asset);

    text->asset = asset;
    text->eventFunc = UIEventHandler;

    if (asset->custom) {
        text->custom = zUICustomAllocate(asset->custom, text);
    }
    text->Init();
    text->Reset();
}

bool zUI::Blends() const
{
    return true;
}

void zUI::Signal(xBase* from, U32 event)
{
    if (gSysMessageManager_active &&
        ((pSysMessageManager != this && !pSysMessageManager_Custom->IsSystem(this)) ||
         (pSysMessageManager == this && !pSysMessageManager_Custom->IsSignalAllowed(event)))) {
        return;
    }

    if (custom && (!custom->IsSignalAllowed(event) || !custom->HandleEvent(from, event, NULL, NULL, 0))) {
        return;
    }
    if (!signalHandler) {
        for (S32 i = 0; i < linkCount; i++)
            if (link[i].srcEvent == (U16)event) {
                xBase* dest = zSceneFindObject(link[i].dstAssetID);
                if (dest) {
                    xBase* base = NULL;
                    if (link[i].paramWidgetAssetID) {
                        base = zSceneFindObject(link[i].paramWidgetAssetID);
                        if (!base)
                            base = (xBase*)xSTFindAsset(link[i].paramWidgetAssetID);
                    }
                    zEntEvent(from, dest, link[i].dstEvent, link[i].param, base, link[i].paramWidgetAssetID);
                }
            }
    } else {
        for (S32 i = 0; i < linkCount; i++)
            if (event == link[i].srcEvent) {
                xBase* base = NULL;
                if (link[i].paramWidgetAssetID)
                    base = (xBase*)xSTFindAsset(link[i].paramWidgetAssetID);
                zUI* uiFrom = (zUI*)from;
                signalHandler(uiFrom, link[i].dstAssetID, link[i].dstEvent, link[i].param, base, link[i].paramWidgetAssetID, signalUser);
            }
    }
}

void zUI::DoInit()
{
    selectedMotion = GetAsset()->selectedMotion == 0 ? NULL : (zUIMotionAsset*)xSTFindAsset(GetAsset()->selectedMotion);
    unselectedMotion = GetAsset()->unselectedMotion == 0 ? NULL : (zUIMotionAsset*)xSTFindAsset(GetAsset()->unselectedMotion);
    hdrPass = false;
    locked = false;
    forcepreupdate = false;
    padport = -1;
    restoreFocus = true;
}

void zUI::DoSetup()
{
}

void zUI::DoReset()
{
    ResetMotion();
    z = asset->z;
    visible = GetAsset()->flags & k_ZUIASSET_VISIBLE;
    focus = GetAsset()->flags & k_ZUIASSET_FOCUS;
    selected = GetAsset()->flags & k_ZUIASSET_SELECTED;
    brighten = GetAsset()->flags & k_ZUIASSET_BRIGHTEN;
}

void zUI::DoResetMotion()
{
    current.x = asset->x;
    current.y = asset->y;
    current.width = asset->width;
    current.height = asset->height;
    current.color = *(xColor*)&asset->color;
    current.brightness = asset->brightness;
    motion = NULL;
    motionTime = 0.0f;
    motionFiredEvent = false;
}

void zUI::DoHandleEvent(xBase*, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32)
{
    switch (toEvent) {
    case eEventEnable:
        xBaseEnable(this);
        break;
    case eEventDisable:
        xBaseDisable(this);
        break;
    case eEventUIFocusOn:
        FocusOn();
        break;
    case eEventUIFocusOn_Select:
        FocusOn();
        Select();
        Signal(eEventUIFocusOn);
        Signal(eEventUISelect);
        break;
    case eEventUIFocusOff:
        FocusOff();
        break;
    case eEventUIFocusOff_Unselect:
        FocusOff();
        Unselect();
        Signal(eEventUIFocusOff);
        Signal(eEventUIUnselect);
        break;
    case eEventUIVisible_FocusOn_Select:
        Visible();
        FocusOn();
        Select();
        Signal(eEventVisible);
        Signal(eEventUIFocusOn);
        Signal(eEventUISelect);
        break;
    case eEventUIFocusOff_Unselect_Invisible:
        FocusOff();
        Unselect();
        Invisible();
        Signal(eEventUIFocusOff);
        Signal(eEventUIUnselect);
        Signal(eEventInvisible);
        break;
    case eEventVisible:
        Visible();
        break;
    case eEventInvisible:
        Invisible();
        break;
    case eEventUIFlipVisibility:
        if (visible) {
            Invisible();
            Signal(eEventInvisible);
        } else {
            Visible();
            Signal(eEventVisible);
        }
        break;
    case eEventUIReset:
    case eEventDebugReset:
        Reset();
        break;
    case eEventUIResetMotion:
        ResetMotion();
        break;
    case eEventUISelect:
        Select();
        break;
    case eEventUIUnselect:
        Unselect();
        break;
    case eEventUISetMotion:
        if (toParamWidget)
            RunMotion((zUIMotionAsset*)toParamWidget, toParam && toParam[0] != 0.0f, toParam && toParam[1] != 0.0f);
        else
            StopMotion();
        break;
    case eEventUIBrighten:
        brighten = true;
        break;
    case eEventUIUnbrighten:
        brighten = false;
        break;
    }
}

void zUI::DoUpdate(F32 dt)
{
    if (bAllowInput) {
        xPad* pad;
        S32 startidx, port;
        TRCState state = TRC_Unknown;
        ePauseType pausetype;
        S32 oldstartidx;
        xRegion region;
        S32 portInitiatedSysMsg;
        bool pressedDirection;

        if (lastFocus || GetAsset()->flags & k_ZUIASSET_ALWAYS_INPUT) {
            startidx = 0;
            while (xTRCPadFindFirstPadState(startidx, TRC_PadStatePresent)) {
                port = xTRCPadGetPadPort(startidx);
                state = xTRCPadGetStateIdx(startidx);
                pad = &mPad[port];

                if (pad && pad->pressed && focus && pad->pressed & k_XPAD_START) {
                    switch (state) {
                    case TRC_PadActive:
                        break;
                    case TRC_PadInserted:
                        if (!globals.firstStartPressed && zGameModeGet() == eGameMode_Title) {
                            globals.firstStartPressed = true;
                            xTRCPadSetStatePadPort(pad->port, TRC_PadActive);
                            xTRCPadReOrder();
                            xTRCReset();
                            iPadEnable(pad, pad->port);
                            xPadRumbleEnable(pad->port, globals.option_vibration_p1);
                            if (xTRCMemCardCheck()) {
                                pad->pressed |= k_XPAD_START;
                            }
                            Signal(eEventPadPressStart);
                        }
                        break;
                    default:
                        xASSERT_L(387, 0);
                    }
                }

                startidx++;
            }

            startidx = 0;
            pausetype = zUIIncrediblesGetPauseType();
            while (((pausetype == PAUSE_NORMAL || pausetype == PAUSE_STATS || pausetype == PAUSE_UPGRADE) &&
                    xTRCPadFindFirst(startidx, TRC_PadActive)) ||
                   (zGameIsPaused() && pausetype == PAUSE_JOIN && xTRCPadFindFirstPadState(startidx, TRC_PadStatePresent)) ||
                   (pausetype == PAUSE_MAINMENU && xTRCPadFindFirstPadState(startidx, TRC_PadStatePresent))) {
                oldstartidx = startidx;
                port = xTRCPadGetPadPort(startidx);
                state = xTRCPadGetStateIdx(startidx);
                pad = &mPad[port];
                region = xSTGetLocalizationEnum();

                if (!pSysMessageManager_Custom) {
                    return;
                }

                portInitiatedSysMsg = ((zUICustomSysMessageManager*)pSysMessageManager_Custom)->GetPortInititatedSystemMessage();

                if ((padport != -1 && padport != port) ||
                    (pausetype == PAUSE_JOIN && port != padPortInitiatedPause) ||
                    (pausetype == PAUSE_UPGRADE && !gSysMessageManager_active && port != padPortInitiatedPause) ||
                    (pausetype == PAUSE_UPGRADE && gSysMessageManager_active && port != portInitiatedSysMsg) ||
                    (pausetype == PAUSE_NORMAL && gSysMessageManager_active && port != portInitiatedSysMsg) ||
                    (pausetype == PAUSE_STATS && gSysMessageManager_active && port != portInitiatedSysMsg && !gPassAnyActveController) ||
                    (pausetype == PAUSE_MAINMENU && gSysMessageManager_active && port != portInitiatedSysMsg) ||
                    (pausetype == PAUSE_MAINMENU && !gSysMessageManager_active && state == TRC_PadActive && pad->pressed & k_XPAD_START &&
                     xTRCPadCountWereActiveTotal() == 1) ||
                    (pausetype == PAUSE_MAINMENU && !gSysMessageManager_active && state != TRC_PadActive &&
                     (!(pad->pressed & k_XPAD_START) || xTRCPadCountWereActiveTotal() == 2))) {
                    startidx++;
                    continue;
                }

                pressedDirection = false;
                if (pad->pressed & k_XPAD_UP) {
                    Signal(eEventPadPressUp);
                    pressedDirection = true;
                }
                else if (pad->pressed & k_XPAD_DOWN) {
                    Signal(eEventPadPressDown);
                    pressedDirection = true;
                }

                if (pad->pressed & k_XPAD_LEFT) {
                    Signal(eEventPadPressLeft);
                    pressedDirection = true;
                }
                else if (pad->pressed & k_XPAD_RIGHT) {
                    Signal(eEventPadPressRight);
                    pressedDirection = true;
                }

                if (!pressedDirection) {
                    if (pad->pressed & k_XPAD_START) {
                        if (zUIGetTimer() || pausetype == PAUSE_UPGRADE) {
                            break;
                        }

                        if (globals.sceneCur->sceneID == IDTAG('M','N','U','S')) {
                            if (pUICustomControllerManager) {
                                pUICustomControllerManager->portPressedStart = pad->port;
                            }
                        }

                        Signal(eEventPadPressStart);
                        xTRCClearPadMsg();
                        break;
                    } else if (pad->pressed & k_XPAD_A) {
                        ((zUICustomSysMessageManager*)pSysMessageManager_Custom)->SetPortInititatedSystemMessage(pad->port);
                        if (zUIGetTimer()) {
                            break;
                        }

                        Signal(eEventPadPressX);
                        break;
                    } else if (pad->pressed & k_XPAD_B) {
                        Signal(eEventPadPressO); break;
                    } else if (pad->pressed & k_XPAD_D) {
                        ((zUICustomSysMessageManager*)pSysMessageManager_Custom)->SetPortInititatedSystemMessage(pad->port);
                        if (zUIGetTimer()) {
                            break;
                        }

                        Signal(eEventPadPressTriangle);
                        break;
                    } else if (pad->pressed & k_XPAD_C) {
                        Signal(eEventPadPressSquare); break;
                    } else if (pad->pressed & k_XPAD_E) {
                        Signal(eEventPadPressE); break;
                    } else if (pad->pressed & k_XPAD_SELECT) {
                        if (bAllowSelectInput) {
                            Signal(eEventPadPressSelect);
                        }
                        break;
                    } else if (pad->pressed & k_XPAD_L1) {
                        Signal(eEventPadPressL1); break;
                    } else if (pad->pressed & k_XPAD_L2) {
                        Signal(eEventPadPressL2); break;
                    } else if (pad->pressed & k_XPAD_R1) {
                        Signal(eEventPadPressR1); break;
                    } else if (pad->pressed & k_XPAD_R2) {
                        Signal(eEventPadPressR2); break;
                    }
                }

                if (GetAsset()->flags & k_ZUIASSET_AUTO_MENU) {
                    if (pad->pressed & k_XPAD_UP) {
                        AutoMenu(&zUIAsset::autoMenuUp, eEventUIAutoMenuRunUp);
                        break;
                    } else if (pad->pressed & k_XPAD_DOWN) {
                        AutoMenu(&zUIAsset::autoMenuDown, eEventUIAutoMenuRunDown);
                        break;
                    } else if (pad->pressed & k_XPAD_LEFT) {
                        AutoMenu(&zUIAsset::autoMenuLeft, eEventUIAutoMenuRunLeft);
                        break;
                    } else if (pad->pressed & k_XPAD_RIGHT) {
                        AutoMenu(&zUIAsset::autoMenuRight, eEventUIAutoMenuRunRight);
                        break;
                    }
                }

                pausetype = zUIIncrediblesGetPauseType();
                startidx++;
            }
        }
    }

    if (visible && motion) {
        motionTime += dt;
        ApplyMotion();
    }
}

void zUI::DoExit()
{
}

#if DEBUG || RELEASE
void zUI::DoAddTweaks(const char* baseName)
{
    char buffer[128];
    sprintf(buffer, "%s|X", baseName);
    xTWEAK(buffer, &current.x, -SCREEN_WIDTH, SCREEN_WIDTH, NULL, NULL, 0x2);
    sprintf(buffer, "%s|Y", baseName);
    xTWEAK(buffer, &current.y, -640.0f, 640.0f, NULL, NULL, 0x2);

    sprintf(buffer, "%s|Z", baseName);
    static tweak_callback cbChangeZ = tweak_callback::create_change(OnChangeZ);
    xTWEAK(buffer, &z, 0.0f, 1000.0f, &cbChangeZ, NULL, 0x2);

    sprintf(buffer, "%s|Width", baseName);
    xTWEAK(buffer, &current.width, 0.0f, SCREEN_WIDTH, NULL, NULL, 0x2);
    sprintf(buffer, "%s|Height", baseName);
    xTWEAK(buffer, &current.height, 0.0f, SCREEN_HEIGHT, NULL, NULL, 0x2);

    sprintf(buffer, "%s|Brightness", baseName);
    xTWEAK(buffer, &current.brightness, 0, 255, NULL, NULL, 0x2);

    sprintf(buffer, "%s|Color", baseName);
    xTWEAK_COLOR(buffer, &current.color, NULL, NULL, 0x2);

    sprintf(buffer, "%s|Visible", baseName);
    xTWEAK_BOOL(buffer, &visible, NULL, NULL, 0x2);
    sprintf(buffer, "%s|Focus", baseName);
    xTWEAK_BOOL(buffer, &focus, NULL, NULL, 0x2);
    sprintf(buffer, "%s|Selected", baseName);
    xTWEAK_BOOL(buffer, &selected, NULL, NULL, 0x2);
    sprintf(buffer, "%s|Brighten", baseName);
    xTWEAK_BOOL(buffer, &brighten, NULL, NULL, 0x2);

    static tweak_callback cbCurrentMotion = tweak_callback::create_converter(OnCurrentMotion, NULL);
    sprintf(buffer, "%s|Current Motion", baseName);
    xTWEAK_MESSAGE(buffer, (const char*)NULL, &cbCurrentMotion, this, 0x2);

    static tweak_callback cbStopMotion = tweak_callback::create_change(OnStopMotion);
    sprintf(buffer, "%s|Stop Motion", baseName);
    xTWEAK_MESSAGE(buffer, "Go!", &cbStopMotion, this, 0x2);
}
#endif

void zUI::StopMotion()
{
    if (motion) {
        motionTime = motion->totalTime;
        ApplyMotion();
    }

    motionTime = 0.0f;
    motion = NULL;
}

void zUI::RunMotion(zUIMotionAsset* asset, bool loop, bool reset)
{
    if (reset)
        ResetMotion();
    else if (motion) {
        motionLoop = false;
        motionTime = motion->totalTime;
        ApplyMotion();
    }

    InitMotion();

    motionTime = 0.0f;
    motion = asset;
    motionFiredEvent = false;
    motionLoop = loop;

    ApplyMotion();
}

F32 zUI::CalcAcceleratedDistance(F32, F32 totalDistance, F32 startTime, F32 endTime, F32 accelTime, F32 decelTime)
{
    F32 timePassed = motionTime - startTime;
    F32 timeLength = endTime - startTime;
    xASSERT_L(772, startTime <= endTime);
    xASSERT_L(773, accelTime + decelTime <= timeLength);
    xASSERT_L(774, timeLength > 0);

    F32 topVelocity = totalDistance / (timeLength - 0.5f * (accelTime + decelTime));
    F32 curDistance;
    if (motionTime < startTime + accelTime) {
        curDistance = timePassed * (0.5f * topVelocity * timePassed) / accelTime;
    }
    else if (motionTime <= endTime - decelTime) {
        curDistance = topVelocity * (timePassed - 0.5f * accelTime);
    }
    else if (motionTime <= endTime) {
        F32 timeToEnd = timeLength - timePassed;
        curDistance = totalDistance - timeToEnd * (0.5f * topVelocity * timeToEnd) / decelTime;
    }

    return curDistance;
}

void zUI::ApplyMotion()
{
    if (locked) {
        return;
    }

    zUIMotionFrame frame;
    xMemorySetV32A32(&frame, 0, sizeof(frame));
    frame.scaleX = 1.0f;
    frame.scaleY = 1.0f;
    frame.centerScaleX = 1.0f;
    frame.centerScaleY = 1.0f;
    frame.textScaleX = 1.0f;
    frame.textScaleY = 1.0f;
    frame.color = current.color;
    frame.brightness = current.brightness;

    F32 timeCompensation = 0.0f;
    bool fireEndEvent = false;
    if (motionTime > motion->totalTime) {
        if (motionLoop) {
            timeCompensation = motionTime - motion->totalTime;
            if (timeCompensation > motion->totalTime)
                timeCompensation -= motion->totalTime * (S32)(timeCompensation / motion->totalTime);
        }
        motionTime = motion->totalTime;

        fireEndEvent = true;
    }

    const char* entity = (const char*)(motion + 1);
    for (S32 i = 0; i < motion->cmdCount; i++) {
        S32 size = 0;
        switch (((const zUIMotionCmdAsset*)entity)->type) {
        case k_ZUIMOTIONCMD_MOVE:
        {
            const zUIMotionCmdMove* cmd = (const zUIMotionCmdMove*)entity;
            size = sizeof(zUIMotionCmdMove);

            if (cmd->enabled && motionTime >= cmd->startTime) {
                if (motionTime >= cmd->endTime) {
                    frame.offsetX += cmd->distX;
                    frame.offsetY += cmd->distY;
                } else {
                    frame.offsetX += CalcAcceleratedDistance(motionTime, cmd->distX, cmd->startTime,
                                                             cmd->endTime, cmd->accelTime, cmd->decelTime);
                    frame.offsetY += CalcAcceleratedDistance(motionTime, cmd->distY, cmd->startTime,
                                                             cmd->endTime, cmd->accelTime, cmd->decelTime);
                }
            }
            break;
        }
        case k_ZUIMOTIONCMD_SCALE:
        {
            const zUIMotionCmdScale* cmd = (const zUIMotionCmdScale*)entity;
            size = sizeof(zUIMotionCmdScale);

            if (cmd->enabled && motionTime >= cmd->startTime) {
                F32 scaleX = 1.0f, scaleY = 1.0f;
                if (motionTime >= cmd->endTime) {
                    scaleX *= cmd->amountX;
                    scaleY *= cmd->amountY;
                } else {
                    scaleX *= 1.0f + CalcAcceleratedDistance(motionTime, cmd->amountX - 1.0f, cmd->startTime, cmd->endTime, cmd->accelTime, cmd->decelTime);
                    scaleY *= 1.0f + CalcAcceleratedDistance(motionTime, cmd->amountY - 1.0f, cmd->startTime, cmd->endTime, cmd->accelTime, cmd->decelTime);
                }

                if (cmd->centerPivot) {
                    if (cmd->centerOffsetX || cmd->centerOffsetY) {
                        frame.offsetX += (scaleX - 1.0f) * cmd->centerOffsetX;
                        frame.offsetY += (scaleY - 1.0f) * cmd->centerOffsetY;
                    }
                    frame.centerScaleX = scaleX;
                    frame.centerScaleY = scaleY;
                } else {
                    frame.scaleX = scaleX;
                    frame.scaleY = scaleY;
                }
            }
            break;
        }
        case k_ZUIMOTIONCMD_ROTATE:
        {
            const zUIMotionCmdRotate* cmd = (const zUIMotionCmdRotate*)entity;
            size = sizeof(zUIMotionCmdRotate);

            if (cmd->enabled && motionTime >= cmd->startTime) {
                if (motionTime >= cmd->endTime) {
                    frame.rotation += cmd->rotation;
                } else {
                    frame.rotation += CalcAcceleratedDistance(motionTime, cmd->rotation,
                                                              cmd->startTime, cmd->endTime, cmd->accelTime, cmd->decelTime);
                }

                if (frame.rotation && (cmd->centerOffsetX || cmd->centerOffsetY)) {
                    F32 rotation = frame.rotation;

                    if (rotation > 0.0f)
                        rotation -= (S32)rotation / 360 * 360;
                    else
                        rotation += 360.0f - (S32)rotation / 360 * 360;
                    rotation = DEG2RAD(360.0f - rotation);

                    F32 sinA = isin(rotation);
                    F32 cosA = icos(rotation);

                    frame.offsetX += cmd->centerOffsetX * cosA + cmd->centerOffsetY * sinA - cmd->centerOffsetX;
                    frame.offsetY += -cmd->centerOffsetX * sinA + cmd->centerOffsetY * cosA - cmd->centerOffsetY;
                }
            }
            break;
        }
        case k_ZUIMOTIONCMD_OPACITY:
        {
            const zUIMotionCmdOpacity* cmd = (const zUIMotionCmdOpacity*)entity;
            size = sizeof(zUIMotionCmdOpacity);

            if (cmd->enabled && motionTime >= cmd->startTime) {
                if (motionTime >= cmd->endTime) {
                    frame.color.a = cmd->endOpacity;
                } else {
                    F32 opacityChange = CalcAcceleratedDistance(motionTime, cmd->endOpacity - cmd->startOpacity, cmd->startTime, cmd->endTime, cmd->accelTime, cmd->decelTime);

                    frame.color.a = cmd->startOpacity + opacityChange;
                }
            }
            break;
        }
        case k_ZUIMOTIONCMD_ABSOLUTE_SCALE:
        {
            const zUIMotionCmdAbsoluteScale* cmd = (const zUIMotionCmdAbsoluteScale*)entity;
            size = sizeof(zUIMotionCmdAbsoluteScale);

            if (cmd->enabled && motionTime >= cmd->startTime) {
                F32 scaleX, scaleY;

                if (motionTime >= cmd->endTime) {
                    scaleX = cmd->endX;
                    scaleY = cmd->endY;
                } else {
                    F32 timePassed = motionTime - cmd->startTime;
                    F32 timeLength = cmd->endTime - cmd->startTime;
                    F32 percent = timePassed / timeLength;

                    scaleX = cmd->startX + percent * (cmd->endX - cmd->startX);
                    scaleY = cmd->startY + percent * (cmd->endY - cmd->startY);
                }

                if (cmd->textScale) {
                    frame.textScaleX = scaleX;
                    frame.textScaleY = scaleY;
                }
                else if (cmd->centerPivot) {
                    frame.centerScaleX = scaleX;
                    frame.centerScaleY = scaleY;
                } else {
                    frame.scaleX = scaleX;
                    frame.scaleY = scaleY;
                }
            }
            break;
        }
        case k_ZUIMOTIONCMD_BRIGHTNESS:
        {
            const zUIMotionCmdBrightness* cmd = (const zUIMotionCmdBrightness*)entity;
            size = sizeof(zUIMotionCmdBrightness);

            if (cmd->enabled && motionTime >= cmd->startTime) {
                if (motionTime >= cmd->endTime) {
                    frame.brightness = cmd->endBrightness;
                } else {
                    F32 brightnessChange = CalcAcceleratedDistance(motionTime,
                                                                   cmd->endBrightness - cmd->startBrightness, cmd->startTime, cmd->endTime, cmd->accelTime, cmd->decelTime);

                    frame.brightness = cmd->startBrightness + brightnessChange;
                }
            }
            break;
        }
        case k_ZUIMOTIONCMD_COLOR:
        {
            const zUIMotionCmdColor* cmd = (const zUIMotionCmdColor*)entity;
            size = sizeof(zUIMotionCmdColor);

            if (cmd->enabled && motionTime >= cmd->startTime) {
                if (motionTime >= cmd->endTime) {
                    frame.color.r = cmd->endRed;
                    frame.color.g = cmd->endGreen;
                    frame.color.b = cmd->endBlue;
                } else {
                    F32 redChange = CalcAcceleratedDistance(motionTime, cmd->endRed - cmd->startRed,
                                                            cmd->startTime, cmd->endTime, cmd->accelTime, cmd->decelTime);
                    F32 greenChange = CalcAcceleratedDistance(motionTime,
                                                              cmd->endGreen - cmd->startGreen, cmd->startTime, cmd->endTime, cmd->accelTime, cmd->decelTime);
                    F32 blueChange = CalcAcceleratedDistance(motionTime,
                                                             cmd->endBlue - cmd->startBlue, cmd->startTime, cmd->endTime, cmd->accelTime, cmd->decelTime);

                    frame.color.r = cmd->startRed + redChange;
                    frame.color.g = cmd->startGreen + greenChange;
                    frame.color.b = cmd->startBlue + blueChange;
                }
            }
            break;
        }
        case k_ZUIMOTIONCMD_UV_SCROLL:
        {
            const zUIMotionCmdUVScroll* cmd = (const zUIMotionCmdUVScroll*)entity;
            size = sizeof(zUIMotionCmdUVScroll);

            if (cmd->enabled && motionTime >= cmd->startTime) {
                if (motionTime >= cmd->endTime) {
                    frame.offsetU = cmd->amountU;
                    frame.offsetV = cmd->amountV;
                } else {
                    frame.offsetU = CalcAcceleratedDistance(motionTime, cmd->amountU, cmd->startTime, cmd->endTime, cmd->accelTime, cmd->decelTime);
                    frame.offsetV = CalcAcceleratedDistance(motionTime, cmd->amountV,
                                                            cmd->startTime, cmd->endTime, cmd->accelTime, cmd->decelTime);
                }
            }
            break;
        }
        default:
            xFAIL_MSG_L(1077, "Invalid UI Motion.  Try repacking your menu files.");
        }
        entity += size;
    }

    ApplyMotionFrame(&frame);

    if (fireEndEvent) {
        if (!motionFiredEvent && !motionLoop) {
            motionFiredEvent = true;

            bool in = motion->in != 0;
            xBase uiMotionBase;
            uiMotionBase.id = motion->id;
            uiMotionBase.baseType = eBaseTypeUIMotion;
            uiMotionBase.linkCount = 0;
            uiMotionBase.baseFlags = 0;
            uiMotionBase.link = NULL;
            motion = NULL;

            Signal(&uiMotionBase, eEventUIMotionFinished);
            Signal(&uiMotionBase, in ? eEventUIMotionFinishedIn : eEventUIMotionFinishedOut);
            return;
        } else if (motionLoop) {
            zUIMotionAsset* oldMotion = motion;
            Signal(eEventUIMotionLoop);

            if (oldMotion != motion) {
                timeCompensation = 0.0f;
            }
        }
    }

    if (motion && timeCompensation > 0.0f) {
        motionTime = motion->loopTime + timeCompensation;
        if (motionTime > motion->totalTime)
            motionTime = 0.0f;
        ApplyMotion();
    }
}

void zUI::DoInitMotion()
{
    startMovement = current;
}

void zUI::DoApplyMotionFrame(const zUIMotionFrame* frame)
{
    current.x = startMovement.x + frame->offsetX;
    current.y = startMovement.y + frame->offsetY;
    current.width = startMovement.width * frame->scaleX;
    current.height = startMovement.height * frame->scaleY;

    current.x -= (frame->centerScaleX - 1.0f) * current.width / 2.0f; current.width *= frame->centerScaleX;
    current.y -= (frame->centerScaleY - 1.0f) * current.height / 2.0f; current.height *= frame->centerScaleY;

    current.color = frame->color;

    current.brightness = frame->brightness;
}

#if DEBUG || RELEASE
void zUI_ExpandMotionTweaks(const tweak_info& info)
{
    char base[128];
    zUIMotionAsset* asset = (zUIMotionAsset*)info.context;
    sprintf(base, "Widgets|UI Motion|%s", xSceneID2Name(xglobals->sceneCur, asset->id));

    char buffer[128];
    sprintf(buffer, "%s|\001Count", base);
    xTWEAK(buffer, &asset->cmdCount, 0, 0, NULL, NULL, 0x3);

    sprintf(buffer, "%s|\001Time", base);
    xTWEAK(buffer, &asset->totalTime, 0.0f, 1000.0f, NULL, NULL, 0x2);

    char* start = (char*)(asset + 1);
    for (S32 i = 0; i < asset->cmdCount; i++) {
        static char* TYPES[8] = {
            "Move",
            "Scale",
            "Rotate",
            "Opacity",
            "AbsoluteScale",
            "Brightness",
            "Color",
            "UVScroll"
        };

        zUIMotionCmdAsset* cmd = (zUIMotionCmdAsset*)start;

        sprintf(buffer, "%s|Cmd %d|Type", base, i);
        xTWEAK_MESSAGE(buffer, TYPES[cmd->type], NULL, NULL, 0x2);

        sprintf(buffer, "%s|Cmd %d|Start Time", base, i);
        xTWEAK(buffer, &cmd->startTime, 0.0f, 1000.0f, NULL, NULL, 0x2);

        sprintf(buffer, "%s|Cmd %d|End Time", base, i);
        xTWEAK(buffer, &cmd->endTime, 0.0f, 1000.0f, NULL, NULL, 0x2);

        sprintf(buffer, "%s|Cmd %d|Accel Time", base, i);
        xTWEAK(buffer, &cmd->accelTime, 0.0f, 1000.0f, NULL, NULL, 0x2);

        sprintf(buffer, "%s|Cmd %d|Decel Time", base, i);
        xTWEAK(buffer, &cmd->decelTime, 0.0f, 1000.0f, NULL, NULL, 0x2);

        sprintf(buffer, "%s|Cmd %d|Enable", base, i);
        xTWEAK(buffer, &cmd->enabled, 0, 1, NULL, NULL, 0x2);

        switch (cmd->type) {
        case k_ZUIMOTIONCMD_MOVE:
        {
            zUIMotionCmdMove* derived = (zUIMotionCmdMove*)cmd;
            sprintf(buffer, "%s|Cmd %d|Distance X", base, i);
            xTWEAK(buffer, &derived->distX, -10000.0f, 10000.0f, NULL, NULL, 0x2);

            sprintf(buffer, "%s|Cmd %d|Distance Y", base, i);
            xTWEAK(buffer, &derived->distY, -10000.0f, 10000.0f, NULL, NULL, 0x2);

            start += sizeof(zUIMotionCmdMove);
            break;
        }
        case k_ZUIMOTIONCMD_SCALE:
        {
            zUIMotionCmdScale* derived = (zUIMotionCmdScale*)cmd;
            sprintf(buffer, "%s|Cmd %d|Amount X", base, i);
            xTWEAK(buffer, &derived->amountX, -10000.0f, 10000.0f, NULL, NULL, 0x2);

            sprintf(buffer, "%s|Cmd %d|Amount Y", base, i);
            xTWEAK(buffer, &derived->amountY, -10000.0f, 10000.0f, NULL, NULL, 0x2);

            sprintf(buffer, "%s|Cmd %d|Center Pivot Offset X", base, i);
            xTWEAK(buffer, &derived->centerOffsetX, -10000.0f, 10000.0f, NULL, NULL, 0x2);

            sprintf(buffer, "%s|Cmd %d|Center Pivot Offset Y", base, i);
            xTWEAK(buffer, &derived->centerOffsetY, -10000.0f, 10000.0f, NULL, NULL, 0x2);

            start += sizeof(zUIMotionCmdScale);
            break;
        }
        case k_ZUIMOTIONCMD_ROTATE:
        {
            zUIMotionCmdRotate* derived = (zUIMotionCmdRotate*)cmd;
            sprintf(buffer, "%s|Cmd %d|Rotation", base, i);
            xTWEAK(buffer, &derived->rotation, -10000.0f, 10000.0f, NULL, NULL, 0x2);

            sprintf(buffer, "%s|Cmd %d|Center Pivot Offset X", base, i);
            xTWEAK(buffer, &derived->centerOffsetX, -10000.0f, 10000.0f, NULL, NULL, 0x2);

            sprintf(buffer, "%s|Cmd %d|Center Pivot Offset Y", base, i);
            xTWEAK(buffer, &derived->centerOffsetY, -10000.0f, 10000.0f, NULL, NULL, 0x2);

            start += sizeof(zUIMotionCmdRotate);
            break;
        }
        case k_ZUIMOTIONCMD_OPACITY:
        {
            zUIMotionCmdOpacity* derived = (zUIMotionCmdOpacity*)cmd;
            sprintf(buffer, "%s|Cmd %d|Start Opacity", base, i);
            xTWEAK(buffer, &derived->startOpacity, 0, 255, NULL, NULL, 0x2);
            sprintf(buffer, "%s|Cmd %d|End Opacity", base, i);
            xTWEAK(buffer, &derived->endOpacity, 0, 255, NULL, NULL, 0x2);

            start += sizeof(zUIMotionCmdOpacity);
            break;
        }
        case k_ZUIMOTIONCMD_ABSOLUTE_SCALE:
        {
            zUIMotionCmdAbsoluteScale* derived = (zUIMotionCmdAbsoluteScale*)cmd;
            sprintf(buffer, "%s|Cmd %d|Start X", base, i);
            xTWEAK(buffer, &derived->startX, -10000.0f, 10000.0f, NULL, NULL, 0x2);

            sprintf(buffer, "%s|Cmd %d|Start Y", base, i);
            xTWEAK(buffer, &derived->startY, -10000.0f, 10000.0f, NULL, NULL, 0x2);

            sprintf(buffer, "%s|Cmd %d|End X", base, i);
            xTWEAK(buffer, &derived->endX, -10000.0f, 10000.0f, NULL, NULL, 0x2);

            sprintf(buffer, "%s|Cmd %d|End Y", base, i);
            xTWEAK(buffer, &derived->endY, -10000.0f, 10000.0f, NULL, NULL, 0x2);

            sprintf(buffer, "%s|Cmd %d|Center Pivot", base, i);
            xTWEAK_BOOL(buffer, &derived->centerPivot, NULL, NULL, 0x2);

            start += sizeof(zUIMotionCmdAbsoluteScale);
            break;
        }
        case k_ZUIMOTIONCMD_BRIGHTNESS:
        {
            zUIMotionCmdBrightness* derived = (zUIMotionCmdBrightness*)cmd;
            sprintf(buffer, "%s|Cmd %d|Start Brightness", base, i);
            xTWEAK(buffer, &derived->startBrightness, 0, 255, NULL, NULL, 0x2);
            sprintf(buffer, "%s|Cmd %d|End Brightness", base, i);
            xTWEAK(buffer, &derived->endBrightness, 0, 255, NULL, NULL, 0x2);

            start += sizeof(zUIMotionCmdBrightness);
            break;
        }
        case k_ZUIMOTIONCMD_COLOR:
        {
            zUIMotionCmdColor* derived = (zUIMotionCmdColor*)cmd;
            sprintf(buffer, "%s|Cmd %d|Start Red", base, i);
            xTWEAK(buffer, &derived->startRed, 0, 255, NULL, NULL, 0x2);
            sprintf(buffer, "%s|Cmd %d|Start Green", base, i);
            xTWEAK(buffer, &derived->startGreen, 0, 255, NULL, NULL, 0x2);
            sprintf(buffer, "%s|Cmd %d|Start Blue", base, i);
            xTWEAK(buffer, &derived->startBlue, 0, 255, NULL, NULL, 0x2);
            sprintf(buffer, "%s|Cmd %d|End Red", base, i);
            xTWEAK(buffer, &derived->endRed, 0, 255, NULL, NULL, 0x2);
            sprintf(buffer, "%s|Cmd %d|End Green", base, i);
            xTWEAK(buffer, &derived->endGreen, 0, 255, NULL, NULL, 0x2);
            sprintf(buffer, "%s|Cmd %d|End Blue", base, i);
            xTWEAK(buffer, &derived->endBlue, 0, 255, NULL, NULL, 0x2);

            start += sizeof(zUIMotionCmdColor);
            break;
        }
        case k_ZUIMOTIONCMD_UV_SCROLL:
        {
            zUIMotionCmdUVScroll* derived = (zUIMotionCmdUVScroll*)cmd;
            sprintf(buffer, "%s|Cmd %d|Amount U", base, i);
            xTWEAK(buffer, &derived->amountU, -15.0f, 15.0f, NULL, NULL, 0x2);
            sprintf(buffer, "%s|Cmd %d|Amount V", base, i);
            xTWEAK(buffer, &derived->amountV, -15.0f, 15.0f, NULL, NULL, 0x2);

            start += sizeof(zUIMotionCmdUVScroll);
            break;
        }
        default:
            xFAIL_MSG_L(1319, "unknown motion type");
        }
    }
}
#endif

void zUI::AutoMenu(U32 zUIAsset::*item, U32 event)
{
    zUI* ui;
    const zUIAsset* asset = GetAsset();
    U32 id = asset->*item;
    U32 autoMenuLimit = 0;
    for (; autoMenuLimit++ < 32;) {
        if (!id)
            return;
        ui = (zUI*)zSceneFindObject(id);
        if (!ui)
            return;
        if (ui == this) {
            return;
        }
        bool bAllowAutoMenu = ui->visible;
        if (ui->custom) {
            bAllowAutoMenu &= ui->custom->PreAutoMenu();
        }
        if (bAllowAutoMenu)
            break;
        id = ui->GetAsset()->*item;
    }

    if (gSysMessageManager_active && (!pSysMessageManager_Custom->IsSystem(this) || gDontAutoMenu)) {
        return;
    }
    if (ui && ui->locked) {
        switch (event) {
        case eEventUIAutoMenuRunUp:
            ui->AutoMenu(&zUIAsset::autoMenuUp, eEventUIAutoMenuRunUp);
            break;
        case eEventUIAutoMenuRunDown:
            ui->AutoMenu(&zUIAsset::autoMenuDown, eEventUIAutoMenuRunDown);
            break;
        }
        Signal(eEventUIAutoMenuRun);
        Signal(event);

        HandleEvent(this, eEventUIFocusOff_Unselect);
        Signal(eEventUIFocusOff_Unselect);
        return;
    }

    Signal(eEventUIAutoMenuRun);
    Signal(event);

    HandleEvent(this, eEventUIFocusOff_Unselect);
    Signal(eEventUIFocusOff_Unselect);

    ui->HandleEvent(this, eEventUIFocusOn_Select);
    ui->Signal(this, eEventUIFocusOn_Select);
}

void zUI::FocusOn()
{
    focus = true;
    if (GetAsset()->flags & k_ZUIASSET_VISIBLE_WITH_FOCUS) {
        Visible();
        Signal(eEventVisible);
    }
}

void zUI::FocusOff()
{
    focus = false;
    if (GetAsset()->flags & k_ZUIASSET_VISIBLE_WITH_FOCUS) {
        Invisible();
        Signal(eEventInvisible);
    }
}

void zUI::Visible()
{
    zUIMgrSignalActive();
    visible = true;
    if (GetAsset()->flags & k_ZUIASSET_FOCUS_ON_VISIBLE)
        focus = true;
}

void zUI::Invisible()
{
    visible = false;
    if (GetAsset()->flags & k_ZUIASSET_UNFOCUS_ON_INVISIBLE)
        focus = false;
}

void zUI::Select()
{
    selected = true;
    if (GetAsset()->flags & k_ZUIASSET_SELECTED_MOTION) {
        if (selectedMotion)
            RunMotion(selectedMotion, (GetAsset()->flags & k_ZUIASSET_SELECTED_MOTION_LOOP) != 0, (GetAsset()->flags & k_ZUIASSET_SELECTED_MOTION_RESET) != 0);
    } else if (GetAsset()->flags & k_ZUIASSET_UNSELECTED_MOTION)
        StopMotion();
}

void zUI::Unselect()
{
    selected = false;
    if (GetAsset()->flags & k_ZUIASSET_UNSELECTED_MOTION) {
        if (unselectedMotion)
            RunMotion(unselectedMotion, (GetAsset()->flags & k_ZUIASSET_UNSELECTED_MOTION_LOOP) != 0, (GetAsset()->flags & k_ZUIASSET_UNSELECTED_MOTION_RESET) != 0);
    } else if (GetAsset()->flags & k_ZUIASSET_SELECTED_MOTION)
        StopMotion();
}

void* zUIAllocStaticMemory(U32 size)
{
    return staticAllocator ? staticAllocator(size, staticUser) : xMEMALLOC_L(size, 0, eMemMgrTag_UI, 0, 1448);
}

void zUISetCustomStaticAllocator(zUICustomStaticAllocator allocator, void* user)
{
    staticAllocator = allocator;
    staticUser = user;
}

void zUISetCustomSignalHandler(zUICustomSignalHandler handler, void* user)
{
    signalHandler = handler;
    signalUser = user;
}
