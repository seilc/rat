#include "xCommon.h"
#include "zMiniME.h"

#include "xDraw.h"
#include "xFile.h"
#include "xIni.h"
#include "xPtankPool.h"
#include "xRenderState.h"
#include "zEvent.h"
#include "zHashes.h"
#include "zMain.h"
#include "zPourStream.h"
#include "zRenderState.h"
#include "zScene.h"

#include "decomp.h"

// GUESSED NAMES
#define zMINIME_PRINT
#define SMOOTHING_WINDOW 15
#define MAX_GOOD_FX 8

namespace {
    char curveCmds[1][16] = { "curvepoint" };
    char actionCmds[3][16] = { "event", "input", "text" };
    char minigameCmds[1][16] = { "type" };

    struct {
        char* string;
        U32 value;
    } inputData[9] = {
        { "pressA", k_ZMINIGAMEINPUT_PRESS_A },
        { "pressB", k_ZMINIGAMEINPUT_PRESS_B },
        { "pressC", k_ZMINIGAMEINPUT_PRESS_C },
        { "pressD", k_ZMINIGAMEINPUT_PRESS_D },
        { "pressL1", k_ZMINIGAMEINPUT_PRESS_L1 },
        { "pressR1", k_ZMINIGAMEINPUT_PRESS_R1 },
        { "pressL2", k_ZMINIGAMEINPUT_PRESS_L2 },
        { "pressR2", k_ZMINIGAMEINPUT_PRESS_R2 },
        { "stir", k_ZMINIGAMEINPUT_STIR }
    };

    inline void U8_COLOR_CLAMP(U8& destu8, F32 srcf32)
    {
        if (srcf32 < 0.0f)
            destu8 = 0;
        else if (srcf32 > 255.0f)
            destu8 = 255;
        else
            destu8 = srcf32;
    }

    xResponseCurve alphaCurve;

    struct {
        U32 hash;
        U32 event;
    } eventData[1067] = {
        { 0xD0A9A7A6, eEventUnknown },
        { 0x2C9D0683, eEventEnable },
        { 0x71E42988, eEventDisable },
        { 0x27858BA2, eEventVisible },
        { 0xAE72E9E5, eEventInvisible },
        { 0x6435E41D, eEventEnterPlayer },
        { 0xE59F2F77, eEventExitPlayer },
        { 0x389E01C0, eEventDebugReset },
        { 0xDE7BABDE, eEventControlOff },
        { 0xA7CE2290, eEventControlOn },
        { 0xA8B93047, eEventReset },
        { 0x27A20803, eEventIncrement },
        { 0x77B7EB7B, eEventDecrement },
        { 0x0AAB0942, UNUSED_eEventOpen },
        { 0xA25A9BBC, UNUSED_eEventClose },
        { 0xFBBA4960, eEventToggle },
        { 0x369498B4, eEventTeleportPlayer },
        { 0xDB14898E, eEventOutOfBounds },
        { 0x0015A4AF, eEventRun },
        { 0x0B3550F2, eEventStop },
        { 0xAFC4A7FD, eEventExpired },
        { 0x0A6633AD, UNUSED_eEventMove },
        { 0x8662F06A, eEventDestroy },
        { 0x85151A66, eEventPause },
        { 0x0ACC48B8, eEventPlay },
        { 0xA414375E, UNUSED_eEventPlayOne },
        { 0xEA5F8D8C, eEventPlayMaybe },
        { 0x061C1D37, UNUSED_eEventRoomStart },
        { 0xBEDC8307, UNUSED_eEventInvalidate },
        { 0x0B54BBA5, UNUSED_eEventTilt },
        { 0xE76F5582, eEventUntilt },
        { 0x870BB3A3, eEventArrive },
        { 0x524C336D, eEventMount },
        { 0x1C261D83, eEventDismount },
        { 0x91980F83, UNUSED_eEventBreak },
        { 0xA3CEB00C, eEventPickup },
        { 0xB2F488D8, eEventKilled },
        { 0x0A20012A, eEventKill },
        { 0x000028BB, eEventOn },
        { 0x0014D3DF, eEventOff },
        { 0x5777FB41, eEventNPCPatrol },
        { 0x6AEE813A, eEventNPCPatrolOff },
        { 0x3F279C45, eEventLeverSwitchTurnedOn },
        { 0x5144F37D, eEventLeverSwitchTurnedOff },
        { 0xCE33A2CB, eEventNPCDetectOn },
        { 0x846C4A0F, eEventNPCDetectOff },
        { 0x288CE178, eEventNPCChaseOn },
        { 0xC0175C96, eEventNPCChaseOff },
        { 0xB8404FCC, eEventNPCAttackOn },
        { 0x48E8D192, eEventNPCAttackOff },
        { 0x080601AB, UNUSED_eEventNPCRespawn },
        { 0xDD61D513, eEventPlayerDeath },
        { 0x830B6C15, UNUSED_eEventGiveChance },
        { 0xBB131782, UNUSED_eEventGiveShinyObjects },
        { 0x37F74505, UNUSED_eEventGiveHealth },
        { 0x8758112F, eEventPress },
        { 0x28F4CD46, eEventUnpress },
        { 0x26E73755, eEventArriveHalfway },
        { 0x00130037, eEventHit },
        { 0xA0E247B0, eEventAttachTo },
        { 0x008B5B1D, eEventEvaluate },
        { 0x0B571B82, eEventTrue },
        { 0xD5899FEB, eEventFalse },
        { 0x67BDB624, eEventPadPressX },
        { 0x14DB8889, eEventPadPressSquare },
        { 0x67BDB61B, eEventPadPressO },
        { 0x91CFF120, eEventPadPressTriangle },
        { 0x16142E79, eEventPadPressL1 },
        { 0x16142E7A, eEventPadPressL2 },
        { 0x1614318B, eEventPadPressR1 },
        { 0x1614318C, eEventPadPressR2 },
        { 0x1BE6503E, eEventPadPressStart },
        { 0x410346D0, eEventPadPressSelect },
        { 0x16143333, eEventPadPressUp },
        { 0x0DD4E84A, eEventPadPressDown },
        { 0x08E0D15C, eEventPadPressRight },
        { 0x0EE4AE1B, eEventPadPressLeft },
        { 0x39A97AB8, eEventFontBackdropOn },
        { 0x81B9C856, eEventFontBackdropOff },
        { 0x7D0F0CB4, eEventUISelect },
        { 0x80BC88B9, eEventUIUnselect },
        { 0x08FA27BB, eEventUIFocusOn },
        { 0x980250DF, eEventUIFocusOff },
        { 0x4B1B1469, eEventCollisionOn },
        { 0x6EDB6DE9, eEventCollisionOff },
        { 0x34716A29, eEventCollision_Visible_On },
        { 0xD6094F29, eEventCollision_Visible_Off },
        { 0xD576CA21, eEventSceneBegin },
        { 0x2DE3146B, eEventSceneEnd },
        { 0xD9B20356, eEventRoomBegin },
        { 0xF4280838, eEventRoomEnd },
        { 0xE448E136, UNUSED_eEventLobMasterShoot },
        { 0xD255491A, UNUSED_eEventLobMasterReset },
        { 0x665889F2, eEventFallToDeath },
        { 0xF9F2A2BC, eEventUIFocusOn_Select },
        { 0xF72073ED, eEventUIFocusOff_Unselect },
        { 0x64780140, eEventDispatcher_PadCfg_PresetA },
        { 0x64780141, eEventDispatcher_PadCfg_PresetB },
        { 0x64780142, eEventDispatcher_PadCfg_PresetC },
        { 0x64780143, eEventDispatcher_PadCfg_PresetD },
        { 0x23278E3D, eEventDispatcher_PadVibrateOn_P1 },
        { 0x6D7A8021, eEventDispatcher_PadVibrateOff_P1 },
        { 0xB780E6BE, eEventDispatcher_SoundMono },
        { 0x6B965D3B, eEventDispatcher_SoundStereo },
        { 0x3DF52A4F, eEventDispatcher_SoundMasterIncrease },
        { 0x8EB0EF77, eEventDispatcher_SoundMasterDecrease },
        { 0x6EE61694, eEventDispatcher_SoundMusicIncrease },
        { 0xBFA1DBBC, eEventDispatcher_SoundMusicDecrease },
        { 0x9A0833A4, eEventDispatcher_SoundSFXIncrease },
        { 0xEAC3F8CC, eEventDispatcher_SoundSFXDecrease },
        { 0x3B3ADEBD, eEventDispatcher_IntroState_Sony },
        { 0x52DA1EC6, eEventDispatcher_IntroState_Publisher },
        { 0x2126FC28, eEventDispatcher_IntroState_Developer },
        { 0x8D115FB3, eEventDispatcher_IntroState_License },
        { 0x36466599, eEventDispatcher_IntroState_Count },
        { 0xBCAFF050, eEventDispatcher_TitleState_Start },
        { 0x47051E83, eEventDispatcher_TitleState_Attract },
        { 0xA32E41E1, eEventDispatcher_TitleState_Count },
        { 0x53FBCAF9, eEventDispatcher_LoadState_SelectMemCard },
        { 0xC6F5CCBA, eEventDispatcher_LoadState_SelectSlot },
        { 0xF5A3DEC8, eEventDispatcher_LoadState_Loading },
        { 0x44D44DA3, UNUSED_eEventDispatcher_LoadState_Count },
        { 0xFF5DA82A, eEventDispatcher_OptionsState_Options },
        { 0x727C86FB, UNUSED_eEventDispatcher_OptionsState_Count },
        { 0xDE5D741E, eEventDispatcher_SaveState_SelectMemCard },
        { 0x81187CF9, eEventDispatcher_SaveState_SelectSlot },
        { 0xC18A7E5D, eEventDispatcher_SaveState_Saving },
        { 0x59E27AA8, UNUSED_eEventDispatcher_SaveState_Count },
        { 0x6A49307A, eEventDispatcher_PauseState_Pause },
        { 0xD96E7A66, eEventDispatcher_PauseState_Options },
        { 0x87F72A57, UNUSED_eEventDispatcher_PauseState_Count },
        { 0xAA1034E1, eEventDispatcher_GameState_FirstTime },
        { 0xF08AA478, eEventDispatcher_GameState_Play },
        { 0xA1DBFA69, eEventDispatcher_GameState_LoseChance },
        { 0xBA70CDCE, eEventDispatcher_GameState_GameOver },
        { 0x428EABB8, eEventDispatcher_GameState_SceneSwitch },
        { 0xEEED2BE0, eEventDispatcher_GameState_Dead },
        { 0x33B4234F, eEventDispatcher_SetIntroState_Sony },
        { 0xF9B2B25C, eEventDispatcher_SetIntroState_Publisher },
        { 0xC7FF8FBE, eEventDispatcher_SetIntroState_Developer },
        { 0x9381CE19, eEventDispatcher_SetIntroState_License },
        { 0x5C547C4F, eEventDispatcher_SetIntroState_Count },
        { 0xE2BE0706, eEventDispatcher_SetTitleState_Start },
        { 0x4D758CE9, eEventDispatcher_SetTitleState_Attract },
        { 0xC93C5897, eEventDispatcher_SetTitleState_Count },
        { 0x176D44CB, eEventDispatcher_SetLoadState_SelectMemCard },
        { 0x6DCE6050, eEventDispatcher_SetLoadState_SelectSlot },
        { 0x6ED97DEA, eEventDispatcher_SetLoadState_Loading },
        { 0x3D4D9235, eEventDispatcher_SetLoadState_Count },
        { 0xA6363BC0, eEventDispatcher_SetOptionsState_Options },
        { 0x78ECF561, eEventDispatcher_SetOptionsState_Count },
        { 0xA1CEEDF0, eEventDispatcher_SetSaveState_SelectMemCard },
        { 0x27F1108F, eEventDispatcher_SetSaveState_SelectSlot },
        { 0xE7989513, eEventDispatcher_SetSaveState_Saving },
        { 0x525BBF3A, eEventDispatcher_SetSaveState_Count },
        { 0x90574730, eEventDispatcher_SetPauseState_Pause },
        { 0xDFDEE8CC, eEventDispatcher_SetPauseState_Options },
        { 0xAE05410D, eEventDispatcher_SetPauseState_Count },
        { 0xF598B313, eEventDispatcher_SetGameState_FirstTime },
        { 0x8ADDA4FE, eEventDispatcher_SetGameState_Play },
        { 0x48B48DFF, eEventDispatcher_SetGameState_LoseChance },
        { 0xC0E13C34, eEventDispatcher_SetGameState_GameOver },
        { 0xA362317A, eEventDispatcher_SetGameState_SceneSwitch },
        { 0x89402C66, eEventDispatcher_SetGameState_Dead },
        { 0xB37F5205, UNUSED_eEventDigup },
        { 0xEF14774E, eEventDispatcher_GameState_Exit },
        { 0x896777D4, eEventDispatcher_SetGameState_Exit },
        { 0xCECEA670, UNUSED_eEventLobMasterShootFromWidget },
        { 0x14C189AC, eEventDispatcher_SLBack },
        { 0x5ED1877B, eEventDispatcher_SLCancel },
        { 0xB8728607, eEventDispatcher_SLRetry },
        { 0x7B15CEF1, eEventDispatcher_SLSelectCard },
        { 0x7D3D888B, eEventDispatcher_SLSelectSlot },
        { 0x168217ED, eEventDispatcher_SLOkay },
        { 0x547793E5, UNUSED_eEventVilHurtBoss },
        { 0xAA699980, UNUSED_eEventAttack },
        { 0xA0E30E3B, UNUSED_eEventAttackOn },
        { 0x5430445F, UNUSED_eEventAttackOff },
        { 0x09323ECB, eEventDrop },
        { 0xC1EF376F, eEventUIAddChar },
        { 0x67F908F5, eEventUIDelChar },
        { 0x406AFEB0, eEventUIStringEmpty },
        { 0x43139E6C, eEventUIStringFull },
        { 0xA0AC81D4, eEventUISendStringAsCheat },
        { 0x497D4EB3, eEventUISetMaxChars },
        { 0x2AB1E397, eEventUICheatOK },
        { 0xD90409F6, eEventUICheatBad },
        { 0xFE67D680, UNUSED_eEventVilReport_StartingChase },
        { 0x0D45C38A, UNUSED_eEventVilReport_StartingAttack },
        { 0x1016A5DD, UNUSED_eEventVilReport_StartingRetreat },
        { 0xCDA6DDCD, eEventPreload },
        { 0x09317522, eEventDone },
        { 0x8009DCDD, eEventArcto },
        { 0x96410FB6, UNUSED_eEventDigupReaction },
        { 0xF8F4DD6D, eEventDispatcher_StoreCheckPoint },
        { 0x6A66E1C9, eEventAnimPlay },
        { 0x8E0B3921, eEventAnimPlayLoop },
        { 0x6ACFEA03, eEventAnimStop },
        { 0x71316E19, eEventAnimPause },
        { 0x2946B62E, eEventAnimResume },
        { 0x7BE98441, eEventAnimTogglePause },
        { 0xDD8D2820, eEventAnimPlayRandom },
        { 0xBF6E4B2F, eEventAnimPlayMaybe },
        { 0xAD46987D, eEventSetSpeed },
        { 0xBE500DCD, eEventAccelerate },
        { 0x61A5DF75, eEventMoveToTarget },
        { 0x081B7750, eEventSwingerFollow },
        { 0x0B22C27E, eEventImpact },
        { 0x0980E844, eEventEffectTurnedOn },
        { 0xDCF6D6FA, eEventEffectTurnedOff },
        { 0x60C0731F, eEventUIReset },
        { 0xA09CE7D7, eEventSetScaleFactor },
        { 0xBB29AC73, eEventEnterEntity },
        { 0x3C92F7CD, eEventExitEntity },
        { 0x809592FB, eEventEnterEntityFLAG },
        { 0xC90A6675, eEventExitEntityFLAG },
        { 0x3FE52B13, eEventDrivenby },
        { 0xC3D88132, UNUSED_eEventFollowTarget },
        { 0x454BB666, UNUSED_eEventFaceTarget },
        { 0x0EB96A64, UNUSED_eEventWatchTarget },
        { 0xC58CC310, UNUSED_eEventCarChangeLaneRight },
        { 0x720B1F57, UNUSED_eEventCarChangeLaneLeft },
        { 0x6D9FC282, UNUSED_eEventCarStart },
        { 0x64457EC5, UNUSED_eEventCarSetSwerveMode },
        { 0xC3334861, eEventIncreaseSpeed },
        { 0xEAEF9159, eEventDecreaseSpeed },
        { 0xDD0E1B4C, eEventStartMoving },
        { 0x55976F8C, eEventStopMoving },
        { 0x8DB8392D, eEventSwoosh },
        { 0x4253F631, eEventTurretDestroyed },
        { 0x25930833, eEventNPCSpeakStop },
        { 0xFFE0E5B0, eEventStartRumbleEffect },
        { 0xCDE4B9A8, UNUSED_eEventNavigateTo },
        { 0x3A3988F5, eEventNPCSpeakStart },
        { 0x2BAD868F, eEventNPCAlert },
        { 0x6CFD49C6, eEventNPCPatrolDelay },
        { 0x4498D31F, eEventNPCScrambleActionEnd },
        { 0xBE972CD3, UNUSED_eEventVilFakeChaseOff },
        { 0x0C3CBCE1, UNUSED_eEventBossMMPushButton },
        { 0xD2E8E889, UNUSED_eEventVilReport_DecayComplete },
        { 0x54955A64, UNUSED_eEventVilGuardWidget },
        { 0x5529F245, eEventTextureAnimateOn },
        { 0x9476F57D, eEventTextureAnimateOff },
        { 0xCE3D2A0A, eEventTextureAnimateToggle },
        { 0xFA863D27, eEventColorEffectOn },
        { 0x32B14723, eEventColorEffectOff },
        { 0xFE27878C, eEventColorEffectToggle },
        { 0x1B4F1371, eEventSetTextureAnimGroup },
        { 0xEDAC5D71, eEventSetTextureAnimSpeed },
        { 0xF96C7FAE, eEventTextureAnimateStep },
        { 0x09533A2B, eEventEmit },
        { 0x67AF4990, eEventEmitted },
        { 0xE51065E8, UNUSED_eEventTranslucentOn },
        { 0x376421E6, UNUSED_eEventTranslucentOff },
        { 0xB024A29D, UNUSED_eEventTranslucentToggle },
        { 0xB288B71F, eEventZipLineEnvDamage },
        { 0xCFB8A3F7, UNUSED_eEventVilGangTalkOff },
        { 0x9D852F73, eEventGivePowerUp },
        { 0xA4FDFDD3, UNUSED_eEventRaceTimerReset },
        { 0x80B65473, UNUSED_eEventFireCruiseBubble },
        { 0xB52BC100, UNUSED_eEventCarSuccessAnimPlay },
        { 0x416F6BB7, UNUSED_eEventCarFailureAnimPlay },
        { 0x6CDC0AF5, eEventDisableGroupContents },
        { 0x0A145C01, UNUSED_eEventNPCCharge },
        { 0xCF374FB8, eEventOccludeOn },
        { 0x094DC756, eEventOccludeOff },
        { 0x8159E7F2, UNUSED_eEventRaceTimerPause },
        { 0x6DFD1039, UNUSED_eEventRaceTimerResume },
        { 0x59A76743, UNUSED_eEventRaceTimerSetBestTime },
        { 0x246BCF95, UNUSED_eEventRaceTimerWarning1 },
        { 0x246BCF96, UNUSED_eEventRaceTimerWarning2 },
        { 0x246BCF97, UNUSED_eEventRaceTimerWarning3 },
        { 0x5F4A0713, UNUSED_eEventRingChallengeStart },
        { 0xD1EFA8E2, UNUSED_eEventCarStop },
        { 0x16523948, UNUSED_eEventRingChallengeRun },
        { 0x4BBE74A8, UNUSED_eEventRingChallengeReset },
        { 0xD60DA1F0, UNUSED_eEventRingChallengeSuccess },
        { 0xB0B61518, UNUSED_eEventRingChallengeFailed },
        { 0x7803D59F, UNUSED_eEventFormationChanged },
        { 0x7374A48D, UNUSED_eEventChargeResume },
        { 0x87416A0E, UNUSED_eEventChargePause },
        { 0x729C2343, UNUSED_eEventNPCChargeStop },
        { 0x09F5537A, UNUSED_eEventNPCChargeCompleted },
        { 0xDADFF6A9, UNUSED_eEventFormationChargeStart },
        { 0x43E7E990, UNUSED_eEventSituationPlayerSuccess },
        { 0xDB0B4AE7, UNUSED_eEventSituationPlayerFailure },
        { 0x981E8736, eEventDispatcher_ShowHud },
        { 0x0C75D5F5, eEventDispatcher_HideHud },
        { 0xC6F017FA, eEventDispatcher_FadeOut },
        { 0x2E1EB686, eEventSetRain },
        { 0x2E446EB1, eEventSetSnow },
        { 0x6A0164E5, eEventScriptNoop },
        { 0x8397793C, eEventScriptReset },
        { 0xB946318A, UNUSED_eEventWaitForInput },
        { 0xEC3F0680, eEventPlayMovie },
        { 0x49361EB7, UNUSED_eEventCelebrationAnimPlay },
        { 0xF93301DF, eEventDispatcher_SetGameState_GameStats },
        { 0xD67FE0DC, eEventMusicNewSong },
        { 0xB1C7DAF5, eEventForward },
        { 0x9ACE0F1E, eEventReverse },
        { 0x8B9B374A, UNUSED_eEventDeprecatedRumbleTest },
        { 0xE485A486, UNUSED_eEventDeprecatedRumbleLight },
        { 0xA549FDC9, UNUSED_eEventDeprecatedRumbleMedium },
        { 0x9DC409CF, UNUSED_eEventDeprecatedRumbleHeavy },
        { 0x8D53030D, eEventDispatcherScreenAdjustON },
        { 0x517A8BD5, eEventDispatcherScreenAdjustOFF },
        { 0x06C193EE, eEventSetSkyDome },
        { 0x5047E5B3, eEventConnectToChild },
        { 0x3BAAE772, UNUSED_eEventDuploWaveBegin },
        { 0x2B62A4EC, UNUSED_eEventDuploWaveComplete },
        { 0x173D672C, UNUSED_eEventDuploNPCBorn },
        { 0x50AF5190, UNUSED_eEventDuploNPCKilled },
        { 0x94F69330, UNUSED_eEventDuploExpiredMaxNPC },
        { 0xAF79A780, UNUSED_eEventDuploPause },
        { 0x083C15E3, UNUSED_eEventDuploResume },
        { 0x526AD135, eEventSetGoo },
        { 0xE6E3FAAB, UNUSED_eEventNPCScript_ScriptBegin },
        { 0xBCEEB125, UNUSED_eEventNPCScript_ScriptEnd },
        { 0xFFBDCB01, UNUSED_eEventNPCScript_ScriptReady },
        { 0x4F9D40E8, UNUSED_eEventNPCScript_Halt },
        { 0x0A7BA0D1, UNUSED_eEventNPCScript_SetPos },
        { 0x0A787952, UNUSED_eEventNPCScript_SetDir },
        { 0xC639FD75, UNUSED_eEventNPCScript_LookNormal },
        { 0x76CB7422, UNUSED_eEventNPCScript_LookAlert },
        { 0x07BE5144, UNUSED_eEventNPCScript_FaceWidget },
        { 0x10A383A6, UNUSED_eEventNPCScript_FaceWidgetDone },
        { 0x374298AA, UNUSED_eEventNPCScript_GotoWidget },
        { 0x3D6E9EEC, UNUSED_eEventNPCScript_GotoWidgetDone },
        { 0x2D07242B, UNUSED_eEventNPCScript_AttackWidget },
        { 0x22D978BD, UNUSED_eEventNPCScript_AttackWidgetDone },
        { 0xCAF864C8, UNUSED_eEventNPCScript_FollowWidget },
        { 0x3568C478, UNUSED_eEventNPCScript_PlayAnim },
        { 0x991CEF1A, UNUSED_eEventNPCScript_PlayAnimDone },
        { 0x1335F4C8, UNUSED_eEventNPCScript_LeadPlayer },
        { 0x2E646593, eEventSetText },
        { 0x66F73EA5, eEventStartConversation },
        { 0xFBB7F4FE, eEventEndConversation },
        { 0x8CEBAE88, eEventSwitch },
        { 0x6575BFCE, eEventAddText },
        { 0x3D2D81AE, eEventClearText },
        { 0x7F5FC1D5, UNUSED_eEventOpenTBox },
        { 0x1741D66F, UNUSED_eEventCloseTBox },
        { 0x0FC7B865, eEventTalkBox_OnSignal0 },
        { 0x0FC7B866, eEventTalkBox_OnSignal1 },
        { 0x0FC7B867, eEventTalkBox_OnSignal2 },
        { 0x0FC7B868, eEventTalkBox_OnSignal3 },
        { 0x0FC7B869, eEventTalkBox_OnSignal4 },
        { 0x0FC7B86A, eEventTalkBox_OnSignal5 },
        { 0x0FC7B86B, eEventTalkBox_OnSignal6 },
        { 0x0FC7B86C, eEventTalkBox_OnSignal7 },
        { 0x0FC7B86D, eEventTalkBox_OnSignal8 },
        { 0x0FC7B86E, eEventTalkBox_OnSignal9 },
        { 0x954B02EF, eEventTalkBox_StopWait },
        { 0xEBD2CB9B, eEventTalkBox_OnStart },
        { 0xC14FCE15, eEventTalkBox_OnStop },
        { 0x0A8546B0, eEventHit_Melee },
        { 0x6B7E2548, eEventHit_BubbleBounce },
        { 0x1BD7CDE0, eEventHit_BubbleBash },
        { 0x1BDB7A6E, eEventHit_BubbleBowl },
        { 0x171F6DEB, eEventHit_PatrickSlam },
        { 0x85CDC31E, eEventHit_Throw },
        { 0x15C3F615, eEventHit_PaddleLeft },
        { 0x8D22A64A, eEventHit_PaddleRight },
        { 0x9B95D75A, eEventTaskBox_Initiate },
        { 0x6C1C9986, eEventTaskBox_SetSuccess },
        { 0x033FFADD, eEventTaskBox_SetFailure },
        { 0x60A01928, eEventTaskBox_OnAccept },
        { 0x87FB911A, eEventTaskBox_OnDecline },
        { 0x4715F7F1, eEventTaskBox_OnComplete },
        { 0x14DB9CF0, eEventGenerateBoulder },
        { 0x2700F1E1, eEventLaunchBoulderAtWidget },
        { 0x0158B0EB, eEventLaunchBoulderAtPoint },
        { 0x7AA9D27E, eEventLaunchBoulderAtPlayer },
        { 0x6D8BB2FD, UNUSED_eEventDuploSuperDuperDone },
        { 0x49B884A4, UNUSED_eEventDuploDuperIsDoner },
        { 0xF3B6741F, UNUSED_eEventBusStopSwitchChr },
        { 0x6AF4C342, eEventGroupUpdateTogether },
        { 0x6A2568C4, eEventSetUpdateDistance },
        { 0xF0BBDAE5, eEventTranslLocalX },
        { 0xF0BBDAE6, eEventTranslLocalY },
        { 0xF0BBDAE7, eEventTranslLocalZ },
        { 0xC1708236, eEventTranslWorldX },
        { 0xC1708237, eEventTranslWorldY },
        { 0xC1708238, eEventTranslWorldZ },
        { 0x4996D964, eEventRotLocalX },
        { 0x4996D965, eEventRotLocalY },
        { 0x4996D966, eEventRotLocalZ },
        { 0x1A4B80B5, eEventRotWorldX },
        { 0x1A4B80B6, eEventRotWorldY },
        { 0x1A4B80B7, eEventRotWorldZ },
        { 0x87618597, eEventTranslLocalXDone },
        { 0x98EF3BE8, eEventTranslLocalYDone },
        { 0xAA7CF239, eEventTranslLocalZDone },
        { 0x881B0C38, eEventTranslWorldXDone },
        { 0x99A8C289, eEventTranslWorldYDone },
        { 0xAB3678DA, eEventTranslWorldZDone },
        { 0xF08D55C6, eEventRotLocalXDone },
        { 0x021B0C17, eEventRotLocalYDone },
        { 0x13A8C268, eEventRotLocalZDone },
        { 0xF146DC67, eEventRotWorldXDone },
        { 0x02D492B8, eEventRotWorldYDone },
        { 0x14624909, eEventRotWorldZDone },
        { 0x49D35E7A, eEventCount1 },
        { 0x49D35E7B, eEventCount2 },
        { 0x49D35E7C, eEventCount3 },
        { 0x49D35E7D, eEventCount4 },
        { 0x49D35E7E, eEventCount5 },
        { 0x49D35E7F, eEventCount6 },
        { 0x49D35E80, eEventCount7 },
        { 0x49D35E81, eEventCount8 },
        { 0x49D35E82, eEventCount9 },
        { 0xC729589E, eEventCount10 },
        { 0xC729589F, eEventCount11 },
        { 0xC72958A0, eEventCount12 },
        { 0xC72958A1, eEventCount13 },
        { 0xC72958A2, eEventCount14 },
        { 0xC72958A3, eEventCount15 },
        { 0xC72958A4, eEventCount16 },
        { 0xC72958A5, eEventCount17 },
        { 0xC72958A6, eEventCount18 },
        { 0xC72958A7, eEventCount19 },
        { 0xC7295921, eEventCount20 },
        { 0xADCECA73, UNUSED_eEventSetState },
        { 0x8A845440, eEventEnterMrI },
        { 0x13984BAB, eEventEnterFrozone },
        { 0x8A84D842, eEventEnterOne },
        { 0x8A812CC5, eEventEnterAll },
        { 0x365CB8EE, eEventExitMrI },
        { 0x4C79DAB9, eEventExitFrozone },
        { 0x365D3CF0, eEventExitOne },
        { 0x36599173, eEventExitAll },
        { 0x840BC1A5, eEventGooSetWarb },
        { 0x388443E2, eEventGooSetFreezeDuration },
        { 0x307B54EF, eEventGooMelt },
        { 0x75AF4E4E, UNUSED_eEventSetStateRange },
        { 0x8078033C, UNUSED_eEventSetStateDelay },
        { 0x6A2DF5E0, UNUSED_eEventSetTransitionDelay },
        { 0xAA05DE3A, UNUSED_eEventNPCFightOn },
        { 0x0100B3DC, UNUSED_eEventNPCFightOff },
        { 0x1FBAAAB9, UNUSED_eEventNPCSplineOKOn },
        { 0x3C8558D9, UNUSED_eEventNPCSplineOKOff },
        { 0x0D714782, UNUSED_eEventNPCKillQuietly },
        { 0x572D31F3, UNUSED_eEventHitHead },
        { 0x0AC812CD, UNUSED_eEventHitUpperBody },
        { 0x2F6E5D56, UNUSED_eEventHitLeftArm },
        { 0x100DC413, UNUSED_eEventHitRightArm },
        { 0x2F71380C, UNUSED_eEventHitLeftLeg },
        { 0x10109EC9, UNUSED_eEventHitRightLeg },
        { 0xA2A92308, UNUSED_eEventHitLowerBody },
        { 0xD172A436, UNUSED_eEventGiveCurrLevelSocks },
        { 0xD1CAE0B9, UNUSED_eEventGiveCurrLevelPickup },
        { 0xC8AB92A7, UNUSED_eEventSetCurrLevelSocks },
        { 0x53ECE48C, UNUSED_eEventSetCurrLevelPickup },
        { 0x558320A4, eEventTalkBox_OnYes },
        { 0x00A71604, eEventTalkBox_OnNo },
        { 0x747049B5, eEventHit_Cruise },
        { 0x13FC7821, UNUSED_eEventDuploKillKids },
        { 0x13335C62, eEventTalkBox_OnSignal10 },
        { 0x13335C63, eEventTalkBox_OnSignal11 },
        { 0x13335C64, eEventTalkBox_OnSignal12 },
        { 0x13335C65, eEventTalkBox_OnSignal13 },
        { 0x13335C66, eEventTalkBox_OnSignal14 },
        { 0x13335C67, eEventTalkBox_OnSignal15 },
        { 0x13335C68, eEventTalkBox_OnSignal16 },
        { 0x13335C69, eEventTalkBox_OnSignal17 },
        { 0x13335C6A, eEventTalkBox_OnSignal18 },
        { 0x13335C6B, eEventTalkBox_OnSignal19 },
        { 0xC8AC5C78, UNUSED_eEventSpongeballOn },
        { 0xB0334D96, UNUSED_eEventSpongeballOff },
        { 0x8ABE5724, eEventLaunchShrapnel },
        { 0xB5529835, eEventSetIntensity },
        { 0xF4733362, eEventSetFrequency },
        { 0xC0E0C5BE, eEventNPCSetActiveOn },
        { 0xB3052C68, eEventNPCSetActiveOff },
        { 0xFBF80DFB, UNUSED_eEventPlrSwitchCharacter },
        { 0xB0D341ED, eEventLevelBegin },
        { 0xEE555197, eEventSceneReset },
        { 0x0B580CF4, eEventSceneEnter },
        { 0x73E7696A, UNUSED_eEventSituationDestroyedTiki },
        { 0x2D1AFE53, UNUSED_eEventSituationDestroyedRobot },
        { 0xC2606171, UNUSED_eEventSituationSeeWoodTiki },
        { 0xA937CDC5, UNUSED_eEventSituationSeeLoveyTiki },
        { 0x597FE775, UNUSED_eEventSituationSeeShhhTiki },
        { 0x22E29EAE, UNUSED_eEventSituationSeeThunderTiki },
        { 0x355F9B2B, UNUSED_eEventSituationSeeStoneTiki },
        { 0x9098935F, UNUSED_eEventSituationSeeFodder },
        { 0x9318479B, UNUSED_eEventSituationSeeHammer },
        { 0x5DF92839, UNUSED_eEventSituationSeeTarTar },
        { 0x68406148, UNUSED_eEventSituationSeeGLove },
        { 0xA083F4EA, UNUSED_eEventSituationSeeMonsoon },
        { 0xAB0DDE58, UNUSED_eEventSituationSeeSleepyTime },
        { 0x7E8F790C, UNUSED_eEventSituationSeeArf },
        { 0xE3213589, UNUSED_eEventSituationSeeTubelets },
        { 0x3AE3512B, UNUSED_eEventSituationSeeSlick },
        { 0xDE166FAE, UNUSED_eEventSituationSeeKingJellyfish },
        { 0x0705F1D1, UNUSED_eEventSituationSeePrawn },
        { 0xF86FEE6B, UNUSED_eEventSituationSeeDutchman },
        { 0xB8C50E33, UNUSED_eEventSituationSeeSandyBossUNUSED },
        { 0x94643272, UNUSED_eEventSituationSeePatrickBoss },
        { 0x70856A7B, UNUSED_eEventSituationSeeSpongeBobBoss },
        { 0xB4FBB20E, UNUSED_eEventSituationSeeRobotPlankton },
        { 0xC04C8953, eEventUIChangeTexture },
        { 0x02D4701D, UNUSED_eEventNPCCheerForMe },
        { 0x5D2208CA, eEventFastVisible },
        { 0x85B4C84D, eEventFastInvisible },
        { 0x00BA1DD8, eEventZipLineMount },
        { 0xEA6B3B4C, eEventZipLineDismount },
        { 0x0773A315, eEventTarget },
        { 0x0974802E, eEventFire },
        { 0x341D26D7, eEventCameraFXShake },
        { 0x9FC9E657, eEventBulletTime },
        { 0x8255C0C4, eEventThrown },
        { 0x5777FB41, UNUSED_eEventNPCPatrol },
        { 0x0A7A3BD5, UNUSED_eEventEnterCruise },
        { 0x8BE3872F, UNUSED_eEventExitCruise },
        { 0x5A5133B1, UNUSED_eEventCruiseFired },
        { 0xF4B23771, UNUSED_eEventCruiseDied },
        { 0x078139D0, UNUSED_eEventCruiseAddLife },
        { 0xD06FDF95, UNUSED_eEventCruiseSetLife },
        { 0xAEF6C0F6, UNUSED_eEventCruiseResetLife },
        { 0x0E1D3AB2, eEventCameraCollideOff },
        { 0x8115B82C, eEventCameraCollideOn },
        { 0x691CCD8F, UNUSED_eEventOnSliding },
        { 0x2B8F281B, UNUSED_eEventOffSliding },
        { 0x2161051D, eEventTimerSet },
        { 0x215C4DE8, eEventTimerAdd },
        { 0x476BFE29, UNUSED_eEventNPCForceConverseStart },
        { 0x31B362DA, UNUSED_eEventMakeASplash },
        { 0xDECF2D18, eEventCreditsStart },
        { 0x07904414, eEventCreditsStop },
        { 0xE842256C, eEventCreditsEnded },
        { 0xC08D9B2F, UNUSED_eEventBubbleWipe },
        { 0x5F75C64E, eEventSetLightKit },
        { 0x781FAA09, eEventSetOpacity },
        { 0xB2D6569A, eEventDispatcher_SetSoundEffect },
        { 0xB9FD9846, eEventScale },
        { 0xC6EDA5CD, eEventSetReference },
        { 0xB5A8CFEC, eEventWarpSetWorld },
        { 0x41757E6B, eEventWarpSetTask },
        { 0xFA02E1C0, eEventWarpGo },
        { 0x944D1B0D, eEventSetCount },
        { 0x4BA1531B, UNUSED_eEventGetDashSpeed },
        { 0x1F77677F, eEventDashTrip },
        { 0xDE8C6A4A, UNUSED_eEventDashBurst },
        { 0x1D92BA8E, UNUSED_eEventDashFast },
        { 0x42BA0BB9, UNUSED_eEventDashNormal },
        { 0x1F538AC7, UNUSED_eEventDashSlow },
        { 0x01165B58, UNUSED_eEventTakeSocks },
        { 0xC815BAED, eEventDispatcherAssert },
        { 0x08ECDC01, UNUSED_eEventBorn },
        { 0x357233CF, eEventPlatPause },
        { 0xB79E362E, eEventPlatUnpause },
        { 0xF6CCE81D, UNUSED_eEventStoreOptions },
        { 0xD95F78A8, UNUSED_eEventRestoreOptions },
        { 0x4345E174, eEventUISetMotion },
        { 0xF323C568, eEventUIMotionFinished },
        { 0x34B182AE, eEventUIMotionLoop },
        { 0x33616D6F, eEventDestructibleLaunch },
        { 0x5244852C, eEventDestructibleRespawn },
        { 0x5ECE95CD, UNUSED_eEventKaboomStart },
        { 0xE946007B, UNUSED_eEventKaboomStop },
        { 0xE8379DC9, UNUSED_eEventNPCAttack },
        { 0xD197A4A7, UNUSED_eEventNPCDefend },
        { 0xA6C2022F, UNUSED_eEventTrainCarSpeed },
        { 0x1535F9FF, UNUSED_eEventTrainJunctOut1 },
        { 0x1535FA00, UNUSED_eEventTrainJunctOut2 },
        { 0xEF101888, UNUSED_eEventTrainJunctSwitch },
        { 0x7BAC5140, UNUSED_eEventTrainJunctPassed },
        { 0xD9715C8B, UNUSED_eEventTrainCarDetach },
        { 0x5FCC2F8D, UNUSED_eEventTrainCarExplode },
        { 0x9F7F462F, eEventNet_InitNetAPI },
        { 0xB66F33E9, eEventNet_UpdateConnection },
        { 0x0FE4F107, eEventNet_UpdateOnlineTask },
        { 0x6E44EA9C, eEventNet_UpdateUserList },
        { 0x3544837C, eEventNet_CheckForNewContent },
        { 0x888D1FC0, eEventNet_SelectDevice },
        { 0x73BBC407, eEventNet_SelectContent },
        { 0x8E2FD676, eEventNet_VerifyContent },
        { 0xBDA013EB, eEventNet_RemoveContent },
        { 0xB5392BE0, eEventNet_SelectDeviceAfterRemove },
        { 0x4E64A13D, eEventNet_ConfirmUseContentIdx },
        { 0xEAB202E8, eEventNet_ConfirmNoUseContentIdx },
        { 0x46A7D890, eEventNet_NoContentInstalled },
        { 0x75A85DBB, eEventNet_NoContentAvailable },
        { 0x193393CA, eEventNet_NewContentAvailable },
        { 0xB2CED00B, eEventSceneEnableDraw },
        { 0x22F5B880, eEventSceneDisableDraw },
        { 0x1F9A8164, eEventLightningStart },
        { 0x3EC694D8, eEventLightningStop },
        { 0x0AD5ADD9, UNUSED_eEventChangeBossUIStage },
        { 0xDF6D7E37, eEventStaticCameraStart },
        { 0x66A1A138, eEventStaticCameraEnd },
        { 0x7B0657E1, eEventSetCameraStartOrientation },
        { 0x81705C0C, UNUSED_eEventNMESetMovepointPath },
        { 0xF669E553, UNUSED_eEventNMEScareBegin },
        { 0x0041B865, UNUSED_eEventNMEScareSkip },
        { 0xA0C99060, UNUSED_eEventNMESetMovepointGroup },
        { 0x3CFB7D10, eEventVentSetStateIdle },
        { 0x3EDAF58A, eEventVentSetStateWarn },
        { 0xD8755F6F, eEventVentSetStateDamage },
        { 0x5A5D634F, eEventVentSetStateOff },
        { 0xF2D361BE, eEventWaterhoseStart },
        { 0xD0FFAFF6, eEventWaterhoseStop },
        { 0x186F4620, eEventWaterhoseSetLength },
        { 0xD1CA74BA, eEventCarried },
        { 0xB02AC731, eEventExplode },
        { 0x92B1CDDD, eEventJumpTo },
        { 0x0ADD7166, eEventJumpOnSpawn },
        { 0x6034925A, eEventPlayerHit },
        { 0x8BA8870E, eEventStartFade },
        { 0xE3F74304, eEventFadeDownDone },
        { 0xBDA54EFD, eEventFadeUpDone },
        { 0x4E4F0A68, eEventBounce },
        { 0x05644B6A, eEventLaunchNPC },
        { 0x96867348, eEventUpgradePowerUp },
        { 0x3BA00DAC, UNUSED_eEventBulletStreak },
        { 0xC8465BB8, eEventSetFollowCameraOrientation },
        { 0x4A36A642, eEventHDRFade },
        { 0xBC44C2B2, eEventStart },
        { 0xB9F8D787, eEventSuccess },
        { 0x511C38DE, eEventFailure },
        { 0x8E773643, eEventEnableRestore },
        { 0x06C2777A, eEventDisableRestore },
        { 0x682C8512, UNUSED_eEventNPCSpawn },
        { 0x2E13CEA1, eEventSpawnDone },
        { 0xA67F7DA4, eEventSpawnedNPCKilled },
        { 0x71462118, eEventSpawnedNPCNoHealth },
        { 0x8F20F30B, eEventSpawnedNPCAllKilled },
        { 0xE0AD36B7, eEventSpawnedNPCAllNoHealth },
        { 0x2614A213, eEventDashTimerSet },
        { 0xB8AE7F39, UNUSED_eEventDashNotOutOfTime },
        { 0x89899428, eEventDashOutOfTime },
        { 0xC29F873A, eEventForceSceneReset },
        { 0xBDD0A463, UNUSED_eEventNPCActive },
        { 0xB1CF20EC, UNUSED_eEventNPCInactive },
        { 0xA276A55B, eEventDuplicatorActive },
        { 0x2DE611A4, eEventDuplicatorInactive },
        { 0xA99F912A, eEventDashEnterTunnel },
        { 0x9FCBBC38, eEventDashExitTunnel },
        { 0xE6CC0FF0, eEventStopRumbleEffect },
        { 0xA1EA9C5B, eEventDashChaseLasersOn },
        { 0xDB0DFEBF, eEventDashChaseLasersOff },
        { 0x6386BD2B, eEventJumpRandomOnSpawn },
        { 0x19B7B25F, UNUSED_eEventHit_Cartwheel },
        { 0xBE78B459, eEventUIVisible_FocusOn_Select },
        { 0xC1424617, eEventUIFocusOff_Unselect_Invisible },
        { 0xC52BDB26, eEventCopyReference },
        { 0xE8EC4E51, eEventUIMotionFinishedIn },
        { 0x30EDA992, eEventUIMotionFinishedOut },
        { 0xBF9AD3AF, eEventUISignalActivateScreen },
        { 0xE20C4758, eEventUISignalDeactivateScreen },
        { 0x287825D9, eEventUISignalActivatedScreen },
        { 0x447C7D8B, eEventUISignalSwitchScreens },
        { 0x7E5C6808, eEventUISignalStartFadeOut },
        { 0xDFBE4023, eEventUISignalStartFadeIn },
        { 0x2FBBD7E9, eEventUISignalScreenMotionInDone },
        { 0xA14F8AC6, eEventUISignalScreenMotionOutDone },
        { 0x75542B09, UNUSED_eEventUISignalMainBoxInDone },
        { 0x3E421426, UNUSED_eEventUISignalMainBoxOutDone },
        { 0x7D3E0C05, eEventUIResetMotion },
        { 0xA84B0C4F, eEventUIEnableHDR },
        { 0x24FE5A06, eEventUIDisableHDR },
        { 0xC664E98B, eEventUIBrighten },
        { 0x4EF394B8, eEventUIUnbrighten },
        { 0xC8865554, eEventUISignalDeactivatedScreen },
        { 0x4043DA23, UNUSED_eEventNPCDetectAlways },
        { 0xED84D7CC, UNUSED_eEventNPCDetectNever },
        { 0x39FC6603, UNUSED_eEventNPCDetectNormal },
        { 0xC6DE7066, UNUSED_eEventNPCFightDefault },
        { 0x0E1A82B4, eEventCameraCollidePartial },
        { 0x8887F8B6, eEventMusicTempSong },
        { 0x1BB77497, eEvaluateCounterValue },
        { 0x49D35E79, eEventCount0 },
        { 0x3AB378FF, eEventRotToAbsoluteX },
        { 0x3AB37900, eEventRotToAbsoluteY },
        { 0x3AB37901, eEventRotToAbsoluteZ },
        { 0x6C062701, eEventTriggerAnim },
        { 0x7543E2E6, eEventTriggeredAnimDone },
        { 0x286EB615, eEventUISignalMore },
        { 0x606775BE, eEventUISignalNoMore },
        { 0x2849CAB1, eEventUISignalLess },
        { 0x60428A5A, eEventUISignalNoLess },
        { 0xDCC465A3, eEventUISignalUp },
        { 0x2739FE3A, eEventUISignalDown },
        { 0xC6C33E9F, eEventUISignalSyncToCurrent },
        { 0xE9D2A0A5, eEventUISignalEffect },
        { 0xBB92734C, UNUSED_eEventFreezePlayer },
        { 0x2072C849, UNUSED_eEventUnfreezePlayer },
        { 0x57510CBE, eEventUISignalMapStart },
        { 0x6F877A47, eEventUISignalMapEnd },
        { 0x39F245EE, eEventTransToAbsoluteX },
        { 0x39F245EF, eEventTransToAbsoluteY },
        { 0x39F245F0, eEventTransToAbsoluteZ },
        { 0x5912EE46, eEventJSPVisibilityIncrement },
        { 0xA928D1BE, eEventJSPVisibilityDecrement },
        { 0xDEFDA6F1, eEventEnterCamera },
        { 0x6066F24B, eEventExitCamera },
        { 0x67BDB611, eEventPadPressE },
        { 0xDEC47844, eEventSetDashJumpParameters },
        { 0x924A4554, UNUSED_eEventViperFacePlayer },
        { 0x907F1F1A, UNUSED_eEventViperFaceMovement },
        { 0xF534357B, eEventRequestStart },
        { 0xCB274F31, eEventUIAutoMenuRun },
        { 0x6E1BC788, eEventUIAutoMenuRunUp },
        { 0x21EB5E47, eEventUIAutoMenuRunDown },
        { 0x22FB2418, eEventUIAutoMenuRunLeft },
        { 0x505F31D3, eEventUIAutoMenuRunRight },
        { 0x82206FA8, eEventIncrementSuccess },
        { 0xE40335D0, eEventDecrementSuccess },
        { 0xA64CB300, eEventIncrementFailed },
        { 0x53042BB8, eEventDecrementFailed },
        { 0xFB4A6688, eEventMusicTempSongStop },
        { 0x32C39A75, eEventNPCScrambleActionBegin },
        { 0x49A16CB6, eEventNPCScrambleAlert },
        { 0xB264F303, eEventNPCSetTurretAttackRadius },
        { 0x81A9BB9C, eEventGooFreezeStart },
        { 0xC5C9EF0F, eEventGooMeltStart },
        { 0x562CFB4D, eEventNPCNotice },
        { 0x3F5288ED, UNUSED_eEventBossStageSet },
        { 0xA9507610, UNUSED_eEventBossStageBegan },
        { 0xDF2D8C5D, UNUSED_eEventBossStageEnded },
        { 0xA42C6A71, eEventBossStageBeganA },
        { 0x344ED3D8, eEventBossStageEndedA },
        { 0xA42C6A72, eEventBossStageBeganB },
        { 0x344ED3D9, eEventBossStageEndedB },
        { 0xA42C6A73, eEventBossStageBeganC },
        { 0x344ED3DA, eEventBossStageEndedC },
        { 0xF29AF8BF, eEventVisibilityCullOn },
        { 0x254D45EB, eEventVisibilityCullOff },
        { 0x3F41BFCE, eEventRBandCameraStart },
        { 0xB84408D7, eEventRBandCameraEnd },
        { 0x6B304C5B, UNUSED_eEventMindyStart },
        { 0xC87BD33C, UNUSED_eEventMindyEnd },
        { 0x5854C63A, eEventFlamethrowerStart },
        { 0xE93958CA, eEventFlamethrowerStop },
        { 0xC81C395C, eEventFlamethrowerSetLength },
        { 0x1970F817, eEventNPCTakeNoDamageOn },
        { 0x04CEEFF3, eEventNPCTakeNoDamageOff },
        { 0x53ACD9BA, UNUSED_eEventStaticCameraStartFOVFilter },
        { 0xB559270E, UNUSED_eEventStaticCameraRestoreFOV },
        { 0xE6E35BD3, eEventUIXboxDemoExitToLauncher },
        { 0xBBBB8ECF, eEventSpawn },
        { 0xAFF855DA, eEventSpawned },
        { 0x9CF5F8EA, eEventCreditsSetDest },
        { 0x45A19663, eEventAllowAttractMode },
        { 0x8BC3DCF5, eEventDisallowAttractMode },
        { 0x8487334C, UNUSED_eEventRocketAttack },
        { 0x880538A1, eEventCollisionReset },
        { 0x4D77E164, eEventAutoSave },
        { 0xF3C70AED, eEventOpenBonus },
        { 0x2F603FBC, UNUSED_eEventFlagLevel },
        { 0x6A3DC4D7, UNUSED_eEventLevelEnd },
        { 0xF3B6EA70, eEventNet_GetLocalContentDevice },
        { 0x6FE3EEDC, eEventDispatcher_PauseGame_Safe },
        { 0x0E3E0B4F, eEventOverrideFreqency },
        { 0xD705C3ED, eEventResetFrequency },
        { 0x6777927B, UNUSED_eEventSetShotDelay },
        { 0x420AF8A7, UNUSED_eEventSetShotsInGroup },
        { 0x46C1893C, eEventDispatcher_UserSelectYes },
        { 0x4CC0F78C, eEventDispatcher_UserSelectNo },
        { 0x31F32CBE, eEventDispatcher_UserSelectBack },
        { 0x9A02AD2D, UNUSED_eEventLaunchFireWorks },
        { 0x6AD706C6, eEventDispatcher_UserSelectionReset },
        { 0xC62BA96F, eEventSetAsBounceBack },
        { 0x039A62AE, eEventUIResetUnlockables },
        { 0xC19E38A8, eEventUISysMessageWaitResponse },
        { 0x35304B95, eEventUISysMessageWaitConfirm },
        { 0x07DAE2DE, eEventUISysMessageConfirm },
        { 0xC96D848E, eEventUISysMessageAccept },
        { 0x2919864C, eEventUISysMessageDecline },
        { 0x1626BB26, UNUSED_eEventSetAsBounceBack_Cancel },
        { 0xDF0E4824, eEventDispatcher_PauseGame },
        { 0x311465B4, UNUSED_eEventPattyWagonStartEngine },
        { 0x22038B04, UNUSED_eEventPattyWagonStopEngine },
        { 0x552DB147, UNUSED_eEventSpawnBubblesOn },
        { 0x9661B383, UNUSED_eEventSpawnBubblesOff },
        { 0x65E71C9E, eEventNet_XBLiveToggleSignIn },
        { 0xD9BAB348, eEventNet_XBLiveManageFriends },
        { 0xA19412AD, eEventApplyOnResetOn },
        { 0xAEC58AB5, eEventApplyOnResetOff },
        { 0xEDDCD56D, eEventSnapTo },
        { 0xCC3B47D2, eEventThrow },
        { 0xAC436C81, eEventFirstZipLine },
        { 0xCE238D9D, eEventFirstLedgeGrab },
        { 0x7B16CAC7, eEventFirstIncredimeterPickup },
        { 0x3E900699, eEventUISparkTrail },
        { 0xD5CCA1ED, UNUSED_eEventUIGetBattleScenes },
        { 0x40370B4A, UNUSED_eEventUIBattleScenesAvailable },
        { 0xAA702E61, UNUSED_eEventUIBattleScenesNotAvailable },
        { 0x9C9C4EB4, eEventNet_XBLiveToggleAppearOnline },
        { 0x2482344D, eEventSys_ReturnPrevScreen },
        { 0xA2190E90, eEventSys_Nope },
        { 0x494C672A, eEventDispatcher_SubtitlesOn },
        { 0x8218C6AC, eEventDispatcher_SubtitlesOff },
        { 0xDB1C208D, eEventUISetBoxMapping },
        { 0xB65EEF84, UNUSED_eEventTBoxPlayerEjected },
        { 0x07C60BE0, eEventDamagePlayer },
        { 0x1FED2E4C, eEventFirstHealthPickup },
        { 0x0DB63BDE, UNUSED_eEventTokenPickupComplete },
        { 0x8CB782CF, eEventDispatcher_LoadSavePromptDead },
        { 0x33C046EF, eEventUIFlipVisibility },
        { 0x0519E918, eEventNet_XBLiveRebootToDashboard },
        { 0x5A3A29A0, UNUSED_eEventFirstPowerupPoint },
        { 0x00E64E72, UNUSED_eEventUIIsBattleScene },
        { 0xEC7C474B, UNUSED_eEventUIBattleSceneYes },
        { 0x443F7611, UNUSED_eEventUIBattleSceneNo },
        { 0x8E99E6A7, eEventUILock },
        { 0x1215AAC4, eEventUIUnlock },
        { 0x56509F60, eEventDrivenbyOff },
        { 0x3954A566, eEventDrivenbyOn },
        { 0x70EDAE32, eEventUISignalCreditCode },
        { 0x11D917F4, eEventUISignalHILogo },
        { 0x499499F8, eEventDispatcher_DisableAutoSave },
        { 0xCA67E246, eEventUISignalEnlargeWindow },
        { 0x1CDF0FF8, eEventDispatcher_PromptExiting },
        { 0xAA9A7A85, eEventDispatcher_PromptForceExit },
        { 0x4F9BA5FB, eEventUISysMessageActionConfirmed },
        { 0x19283906, eEventUISysMessageActionDeclined },
        { 0x26B1D67D, eEventUnpause },
        { 0x565D8AE2, eEventSetColorIntensity },
        { 0xD49AAB71, eEventStartLightEffect },
        { 0x66FA4431, eEventStopLightEffect },
        { 0xCB8788C9, eEventNPCHasTakenDamage },
        { 0x886D15E4, eEventNPCHalfHealth },
        { 0xB8BBC59F, eEventNPCQuarterHealth },
        { 0xB51B0775, eEventNPCHitWithoutDamage },
        { 0xFD2A8310, eEventNPCHasArrived },
        { 0xC1623E0D, eEventNPCKillsPlayer },
        { 0x7CCB2018, eEventNPCCeaseToExist },
        { 0x0BD55A8A, eEventNPCPlayAnim },
        { 0xEADDDB7E, eEventNPCRetreatToCover },
        { 0x65A64C7A, eEventNPCAttackPlayer },
        { 0xACB03634, eEventNPCFreeze },
        { 0x4B2E3A3F, eEventNPCThaw },
        { 0x5AEC47A9, eEventNPCMoveTo },
        { 0x7C2B3753, eEventCameraTransitionBegin },
        { 0x6CB500F8, eEventCameraTransitionDone },
        { 0x242FB694, eEventNPCEnterSpawn },
        { 0x2271C31D, eEventNPCEnterScare },
        { 0xA265E403, eEventNPCStartCustomAV },
        { 0xC9B9AC7A, eEventCustomAVAnimStarted },
        { 0x8DC6B7D1, eEventCustomAVAnimFinished },
        { 0x9E9225C4, eEventCustomAVSoundStarted },
        { 0x788CC8AF, eEventCustomAVSoundFinished },
        { 0x1DD45910, eEventCustomAVFinished },
        { 0x11FD6BDD, eEventNPCAttackWidget },
        { 0xCF5E41B2, eEventNPCAttackWidgetForever },
        { 0xD6468A80, eEventNPCAttackedWidget },
        { 0xE6FEA57F, eEventNPCFinishedAttackingWidget },
        { 0x5BC833B5, eEventNPCFindCover },
        { 0xADFB96D1, eEventNPCEnterDriller },
        { 0x36A830B8, eEventDeactivate },
        { 0x2FFD8E07, eEventActivate },
        { 0xFF0A9760, eEventNPCLeverOn },
        { 0x826B724E, eEventNPCLeverOff },
        { 0xA466E3B3, eEventNPCLeverIgnore },
        { 0xA5E42627, eEventNPCEnterRunningSpawn },
        { 0xDAA5F396, eEventNPCRespawned },
        { 0xC163078B, eEventLaunchGrub },
        { 0xD8650975, eEventLaunchTGrub },
        { 0x3FB50047, eEventNPCEnterDefaultJumpSpawn },
        { 0xFC45ED82, eEventNPCDeathDamage },
        { 0xF3B1B810, eEventNPCGotoIdle },
        { 0x862BE930, eEventNPCGotoCombatIdle },
        { 0x4B2546C2, eEventNPCGotoChase },
        { 0x6FE94B46, eEventDispatcher_SetPauseType },
        { 0x8AA46373, eEventUIJoinDropGame },
        { 0xA4E62DEA, eEventNPCFinishedSpawning },
        { 0xB83FA603, eEventNPCScientistScared },
        { 0xCDF4373A, eEventNPCScientistComputer },
        { 0xB8DD9FB1, eEventNPCScientistPoint },
        { 0xADF87154, eEventNPCScientistInvestigate },
        { 0x6BDC90E4, eEventNPCScientistWalk },
        { 0x1E21A2C4, eEventNPCScientistRun },
        { 0x6A4305E9, eEventNPCScientistKill },
        { 0x69FD1B7F, eEventNPCScientistIdle },
        { 0x340C3EDE, eEventNPCTakeDamageOn },
        { 0xA24427C8, eEventNPCTakeDamageOff },
        { 0x8F4B0B81, eEventSetActiveNavigationMesh },
        { 0x6F891035, eEventNPCIsStuck },
        { 0x7765E03C, eEventStopIceGlide },
        { 0x8A812DD8, eEventEnterAny },
        { 0x36599286, eEventExitAny },
        { 0xFE8307F5, eEventPlayerCameraFocusOff },
        { 0x3C919C6D, eEventPlayerCameraFocusOn },
        { 0xA5E5AA64, eEventNPCEnterIdleSpawn },
        { 0x281C105E, eEventEnterCameraTarget },
        { 0x47906DA8, eEventExitCameraTarget },
        { 0xAD727CDC, eEventSetCounterToCurrentLevel },
        { 0xA9DAA27D, eEventSetCounterToLevelStatus },
        { 0xFAAD7E6E, eEventCameraFocusOnAI },
        { 0x236B35B1, eEventCameraFocusOnAIReset },
        { 0x196CB995, eEventRotSetOrientation },
        { 0x7DC5D926, eEventRotGotoOrientation },
        { 0xFA1ECA29, eEventNPCRangerSetFiringPattern },
        { 0x9D1A2E28, eEventRotGotoOrientationDone },
        { 0xB13E6748, eEventScaleDone },
        { 0x2CC4EC2A, eEventScaleX },
        { 0x2CC4EC2B, eEventScaleY },
        { 0x2CC4EC2C, eEventScaleZ },
        { 0x10880A6C, eEventScaleXDone },
        { 0x2215C0BD, eEventScaleYDone },
        { 0x33A3770E, eEventScaleZDone },
        { 0xA8A9B1B9, eEventNPCDrillOff },
        { 0x3BE9D859, eEventNPCDrillOn },
        { 0xCABC33F6, eEventCameraTransitionToADone },
        { 0xDC49EA47, eEventCameraTransitionToBDone },
        { 0x6E962DCD, eEventSmashMePleaseOn },
        { 0x96D96C15, eEventSmashMePleaseOff },
        { 0xABD9BBC2, eEventChangeVolume },
        { 0xA8AFE2AA, eEventFadeVolume },
        { 0xA9315616, eEventNPCSetMovementRadius },
        { 0xCE9DF407, eEventNPCNoMovementRadius },
        { 0xF97E8AE8, eEventNPCDrillDownAndWait },
        { 0x81BBFD36, eEventNPCEnterCustomAnimSpawn },
        { 0xD3BA2D96, eEventNPCScientistCheer },
        { 0xE0577656, eEventEnableGroupContents },
        { 0x1B6D6B98, eEventStartMovingHalfway },
        { 0x09926852, eEventSetLightEffectSpeed },
        { 0x807F9077, eEventBlastDoorsOpening },
        { 0xB0DBD5FA, eEventBlastDoorsOpened },
        { 0xB3584536, eEventUIHUDOn },
        { 0xC62B66D0, eEventUIHUDOff },
        { 0xABD48F7F, eEventUIHUDHealthChange },
        { 0xBE384617, eEventUIHUDMRIExpPointsChange },
        { 0x2D136BE2, eEventUIHUDMRIExpPointsToUpgradeChange },
        { 0xE4B0038A, eEventUIHUDMRIPowerUpAdd },
        { 0x8540020D, eEventUIHUDHumanPlayerPauseGame },
        { 0x74A3BD50, eEventUIHUDAIPlayerPauseGame },
        { 0x26C1610F, eEventUIHUDSwitchPlayers },
        { 0x1573BED7, eEventNPCBrokeCover },
        { 0xA9E10A81, eEventUIHUDPauseGame },
        { 0x2E861172, eEventUIHUDResumeGame },
        { 0xBB64987A, eEventUIHUDPlayerMRIActive },
        { 0x768CF645, eEventUIHUDPlayerMRIFollow },
        { 0xC1428761, eEventUIHUDPlayerMRICloseFollow },
        { 0x5F0920A7, eEventUIHUDPlayerMRIStunned },
        { 0xF7E47C91, eEventUIHUDPlayerMRIGuard },
        { 0x481B5829, eEventUIHUDPlayerFROActive },
        { 0x0343B5F4, eEventUIHUDPlayerFROFollow },
        { 0xECBEE7FE, eEventUIHUDPlayerFROCloseFollow },
        { 0x608D3734, eEventUIHUDPlayerFROStunned },
        { 0x993600F6, eEventUIHUDPlayerFROGuard },
        { 0x90BB75C4, eEventUIHUDFROExpPointsChange },
        { 0x8868A8C9, eEventUIHUDFROExpPointsToUpgradeChange },
        { 0x892C13E9, eEventUIHUDFROPowerUpAdd },
        { 0xA696F603, eEventUIHUDMRIPowerUpRemove },
        { 0xBB3F7288, eEventUIHUDFROPowerUpRemove },
        { 0x59F71105, eEventNPCPlayTaunt },
        { 0x899F441A, eEventNPCFinishedTakingDamage },
        { 0xBE4980C9, eEventNPCNukeOn },
        { 0x5F9CE309, eEventNPCNukeOff },
        { 0xF49617CA, eEventNPCArrivedAtPointer },
        { 0x5FFFE432, eEventNPCMoveToReset },
        { 0x527D8B59, eEventAvailable },
        { 0x027868A0, eEventUnavailable },
        { 0xC31617F5, eEventUIHUDMRIPowerUpUpgrade },
        { 0x554DD004, eEventUIHUDFROPowerUpUpgrade },
        { 0xBD08709F, eEventCheckpointActivate },
        { 0x7F818A33, eEventObjectNPCCollisionOn },
        { 0x3F49B447, eEventObjectNPCCollisionOff },
        { 0xC77DFCA1, eEventUIQuitGame },
        { 0xC48C1FCC, eEventNPCEnterFallingDirtSpawn },
        { 0xBFAE7104, eEventNPCEnterFallingIceSpawn },
        { 0xA42C6A74, eEventBossStageBeganD },
        { 0x344ED3DB, eEventBossStageEndedD },
        { 0x91F6AA82, eEventCameraYTrackingOn },
        { 0x6A709EC4, eEventCameraYTrackingReset },
        { 0xB5DB98F2, eEventUIHUDPlayerMRIHealthIncrease },
        { 0x06975E1A, eEventUIHUDPlayerMRIHealthDecrease },
        { 0x48135101, eEventUIHUDPlayerFROHealthIncrease },
        { 0x98CF1629, eEventUIHUDPlayerFROHealthDecrease },
        { 0x42F7CAFE, eEventUIHUDGenericIncrease },
        { 0x93B39026, eEventUIHUDGenericDecrease },
        { 0xFF222231, eEventUISysMessageActionCanceled },
        { 0x47FD5683, eEventUI_StartNewGame },
        { 0x960A9B02, eEventUI_StartNewGameNoCreateGame },
        { 0xB3047342, eEventUI_StartNewGameYesCreateGame },
        { 0x62207809, eEventNPCTankSetAttackPattern },
        { 0x6A6642BB, eEventNPCThreeQuarterHealth },
        { 0x36C25173, eEventNPCPoolCreated },
        { 0x835A025D, eEventUISysMessageWaitInfo },
        { 0xB9A2414A, eEventNPCPoolReset },
        { 0xDB14A9F0, eEventUIModelBarOffsetNext },
        { 0x298E9EF0, eEventUIModelBarOffsetPrevious },
        { 0x242BB778, eEventBossMinionsDead },
        { 0x08C628B1, eEventNPCOneLiner },
        { 0xE68D09F3, eEventNPCEnterFallingNoFX },
        { 0xAA2283AE, eEventCreditsEndedBackToMainMenu },
        { 0x41731704, eEventDestroyAllRubbles },
        { 0xFD78699D, eEventNPCSetCloseEnoughToTargetDist },
        { 0x02BA7804, eEventBossStageBeganA1 },
        { 0xC45667B9, eEventBossStageEndedA1 },
        { 0x02BA7887, eEventBossStageBeganB1 },
        { 0xC456683C, eEventBossStageEndedB1 },
        { 0x02BA790A, eEventBossStageBeganC1 },
        { 0xC45668BF, eEventBossStageEndedC1 },
        { 0x02BA7805, eEventBossStageBeganA2 },
        { 0xC45667BA, eEventBossStageEndedA2 },
        { 0x02BA7888, eEventBossStageBeganB2 },
        { 0xC456683D, eEventBossStageEndedB2 },
        { 0x02BA790B, eEventBossStageBeganC2 },
        { 0xC45668C0, eEventBossStageEndedC2 },
        { 0x02BA7806, eEventBossStageBeganA3 },
        { 0xC45667BB, eEventBossStageEndedA3 },
        { 0x02BA7889, eEventBossStageBeganB3 },
        { 0xC456683E, eEventBossStageEndedB3 },
        { 0x02BA790C, eEventBossStageBeganC3 },
        { 0xC45668C1, eEventBossStageEndedC3 },
        { 0x05BC3F27, eEventNPCScientistInDanger },
        { 0x5F55A608, eEventNPCIgnoreAllDamageOn },
        { 0xC8D3F246, eEventNPCIgnoreAllDamageOff },
        { 0x68065FD2, eEventUIEnterControlsScreen },
        { 0xAF228048, eEventSwitchLeverStart },
        { 0xA728C32E, eEventUIHUDLeftPlayerDrop },
        { 0x663F78FB, eEventPlayerWalkOnDisable },
        { 0xAD8068D4, eEventPlayerWalkOnEnable },
        { 0x7E67DD24, eEventSwitchLeverStop },
        { 0xA125865F, eEventUIMainMenuSecondPlayerJoin },
        { 0xA05880EC, eEventUIMainMenuSecondPlayerDrop },
        { 0x8FB7DB5F, eEventUIHUDRecoveryFRO },
        { 0x8FB9B098, eEventUIHUDRecoveryMRI },
        { 0x23278E3E, eEventDispatcher_PadVibrateOn_P2 },
        { 0x6D7A8022, eEventDispatcher_PadVibrateOff_P2 },
        { 0x3184A96E, eEventHitFiltered },
        { 0x23EB7881, eEventDestroyFiltered },
        { 0xF0DAA928, eEventUISignalCreditCodeStart },
        { 0xF19F52ED, eEventSuperMoveStarted },
        { 0xF84AE4AA, eEventSuperMoveFinished },
        { 0xDCDB1177, eEventNPCAttackWidgetSmashMe },
        { 0x388A7DD4, eEventDispatcher_SLContinue },
        { 0x0A5FA5C0, eEventUISysMessageWaitResponseExtra },
        { 0x03C7CED8, eEventHeistExecute },
        { 0xB6D65C12, eEventDetected },
        { 0x79F40779, eEventDistracted },
        { 0x85E849A7, eEventCookingMinigameStart },
        { 0x83A4CCCB, eEventCookingMinigameScore },
        { 0x52E51A3F, eEventAlerted },
        { 0x0FA2CB41, eEventPacified },
        { 0x730F631F, eEventAlertedFromDetected },
        { 0x8CB1243F, eEventTaskWasCompleted },
        { 0x9E56206D, eEventTaskWasFailed },
        { 0xAD4F044C, eEventTaskWasMadeAvailable },
        { 0xC897D90B, eEventTaskFail },
        { 0x6C8511FA, eEventTaskComplete },
        { 0xAC3298CE, eEventTaskMakeAvailable },
        { 0x46ED939A, eEventTaskMakeRequired },
        { 0x14EC542C, eEventTaskMakeBonus },
        { 0x71BE0A14, eEventMissionWasUnlocked },
        { 0x35D66FC6, eEventMissionWasCompleted },
        { 0xA71BAEF2, eEventMissionWasFailed },
        { 0xB14C6B1C, eEventMissionUnlock },
        { 0xB4EF023F, eEventMissionLock },
        { 0x120A4E64, eEventDetectionEnable },
        { 0xD8CFF1AB, eEventDetectionDisable },
        { 0xD5FFCB60, eEventHeistLookoutStart },
        { 0x6934CA2C, eEventHeistLookoutStop },
        { 0x7207FD9E, eEventHeistLookoutXCentered },
        { 0x8B19433F, eEventHeistLookoutYCentered },
        { 0xC2FA4C7E, eEventHeistLookoutRight },
        { 0x6840B8D1, eEventHeistLookoutLeft },
        { 0x6BFE87B9, eEventHeistLookoutUp },
        { 0x6730F300, eEventHeistLookoutDown },
        { 0x5082137F, eEventMiniGameWin },
        { 0x3118395E, eEventMiniGameLose },
        { 0x50814A5B, eEventMiniGameTie },
        { 0x3FFD5DF0, eEventMiniGameStageFinish },
    };
} // namespace

zMiniME& zMiniME::GetMgr()
{
    static zMiniME singleMM;
    return singleMM;
}

void zMiniME::Init(xIniFile*)
{
    zPourStreamManager::Init();
}

void zMiniME::SceneEnter(zScene* zsc)
{
    zMiniME& mgr = GetMgr();
    mgr.minigame_count = 0;
    mgr.curves = NULL;
    mgr.curveIDs = NULL;
    mgr.curve_count = 0;
    mgr.curvepoints = NULL;
    mgr.minigames = NULL;
    mgr.actions = NULL;

    char str[16];
    SCENEIDSTR(xglobals->sceneCur->sceneID, str + 3);
    str[0] = str[3];
    str[1] = str[4];
    str[2] = '/';
    str[7] = '.';
    str[8] = 'm';
    str[9] = 'g';
    str[10] = 'd';
    str[11] = '\0';

    if (iFileExists(str, 0)) {
        iprintf("Reading minigame data file %s...\n", str);
        U32 size;
        U32* buf = iFileLoad(str, NULL, &size);
        ParseMGD(buf, size);
        iFileFree(buf);
        iprintf("Done.\n");
    }

    static const struct {
        F32 t, a;
    } alphas[4] = {
        { 0.0f, 0.0f },
        { 0.07f, 255.0f },
        { 0.93f, 255.0f },
        { 1.0f, 0.0f }
    };
    alphaCurve.reset(1, alphas, 4);

    zAnalogInput::SceneEnter(zsc);
}

static F32 get_F32(char* in, char** out)
{
    F32 val = atof(in);
    if (out)
        xStrTok(in, " \t", out);
    return val;
}

static U32 get_U32(char* in, char** out)
{
    U32 val = 0;
    while (*in == '\t' || *in == ' ')
        in++;
    if (*in == '"') {
        in++;
        char* p = in;
        while (*p != '"' && *p)
            p++;
        if (*p == '"')
            *p = '\0';
        val = xStrHash(in);
    } else {
        val = strtoul(in, NULL, 16);
    }
    if (out)
        xStrTok(in, " \t", out);
    return val;
}

static U32 get_input(char* in, char** out)
{
    if (out)
        xStrTok(in, " \t", out);
    for (S32 i = 0; i < ARRAY_LENGTH(inputData); i++) {
        if (!xStricmp(in, inputData[i].string))
            return inputData[i].value;
    }
    xASSERT_FMT_L(1289, 0, "ERROR:  unknown input type '%s'\n", in);
    return 0;
}

static U32 get_event(char* in, char** out)
{
    if (out)
        xStrTok(in, " \t", out);
    U32 hash = xStrHash(in);
    for (S32 i = 0; i < ARRAY_LENGTH(eventData); i++) {
        if (hash == eventData[i].hash)
            return eventData[i].event;
    }
    xASSERT_FMT_L(1303, 0, "ERROR:  unknown event '%s'\n", in);
    return 0;
}

static S32 get_group_type(char* in, char** out)
{
    if (out)
        xStrTok(in, " \t", out);
    if (strnicmp(in, "and", 3) == 0)
        return k_ZMINIGAMEINPUT_GROUP_AND;
    if (strnicmp(in, "or", 2) == 0)
        return k_ZMINIGAMEINPUT_GROUP_OR;
    return k_ZMINIGAMEINPUT_GROUP_AND;
}

void zMiniME::ParseMGD(U32* buffer, U32 size)
{
    zMiniME& mgr = GetMgr();
    xIniFile* ini = xIniParse((char*)buffer, size);

    bool isCurve, isMinigame;
    S32 numCurves = 0, numCurvepoints = 0, numMinigames = 0, numActions = 0;

    xIniSection* isec = ini->Sections;
    xIniSection* end_sec = isec + ini->NumSections;
    while (isec != end_sec) {
        isCurve = isMinigame = true;
        for (S32 i = isec->first; i < isec->first + isec->count; i++) {
            if (xStristr(ini->Values[i].tok, "curvepoint")) {
                numCurvepoints++;
                isMinigame = false;
            }
            if (xStristr(ini->Values[i].tok, "event") || xStristr(ini->Values[i].tok, "input") ||
                xStristr(ini->Values[i].tok, "text")) {
                numActions++;
                isCurve = false;
            }
            if (xStristr(ini->Values[i].tok, "type") || xStristr(ini->Values[i].tok, "camera"))
                isCurve = false;
        }
        if (isCurve)
            numCurves++;
        if (isMinigame)
            numMinigames++;
        isec++;
    }
    iprintf("%d curves\n", numCurves);
    iprintf("%d curvepoints\n", numCurvepoints);
    iprintf("%d minigames\n", numMinigames);
    iprintf("%d actions\n", numActions);

    // BUG: one curve ID per point, not per curve
    U32 amt = numCurves * sizeof(xResponseCurve) + numCurvepoints * (sizeof(curve_node) + sizeof(U32)) +
              numMinigames * sizeof(zMinigame) + numActions * sizeof(zMinigameActions);
    mgr.curves = (xResponseCurve*)xMEMALLOC_L(amt, 0, eMemMgrTag_CookingMinigame, 0, 1379);
    mgr.curveIDs = (U32*)(mgr.curves + numCurves);
    mgr.curvepoints = (curve_node*)(mgr.curveIDs + numCurves);
    mgr.minigames = (zMinigame*)(mgr.curvepoints + numCurvepoints);
    mgr.actions = (zMinigameActions*)(mgr.minigames + numMinigames);
    memset(mgr.curves, 0, amt);
    iprintf("Allocated %d bytes (%6.2f KB) for cooking minigames.\n", amt, amt / 1024.0f);

    bool groupStart = false;
    S32 groupType = 0;
    zMinigameInput* lastInput = NULL;

    char* idxs = (char*)RwMalloc_L((numCurves + numActions) * sizeof(S32), rwMEMHINTDUR_NADURATION, 1393);
    S32* curveIdx = (S32*)idxs;
    S32* actionIdx = curveIdx + numCurves;

    numCurves = 0;
    numCurvepoints = 0;
    numMinigames = 0;
    numActions = 0;
    isec = ini->Sections;
    end_sec = isec + ini->NumSections;
    while (isec != end_sec) {
        isCurve = isMinigame = true;
        bool isAction = true;
        bool isDDR = true;
        for (S32 i = isec->first; i < isec->first + isec->count; i++) {
            char* s;
            bool cmd_ok = false;
            for (S32 j = 0; j < ARRAY_LENGTH(curveCmds); j++) {
                if (xStristr(ini->Values[i].tok, curveCmds[j])) {
                    isMinigame = false;
                    isAction = false;
                    if (!xStricmp(ini->Values[i].tok, "curvepoint")) {
                        mgr.curvepoints[numCurvepoints].t = get_F32((char*)ini->Values[i].val, &s);
                        mgr.curvepoints[numCurvepoints].val = get_F32(s, NULL);
                        numCurvepoints++;
                        cmd_ok = true;
                    }
                }
            }
            for (S32 j = 0; j < ARRAY_LENGTH(actionCmds); j++) {
                char* s = (char*)ini->Values[i].val;
                char* t = xStristr(ini->Values[i].tok, actionCmds[j]);
                if (t) {
                    F32 time = 0.0f;
                    if (t != ini->Values[i].tok)
                        time = get_F32((char*)ini->Values[i].tok, NULL);
                    if (j == k_ZMINIGAMEACTION_TYPE_EVENT) {
                        zMinigameEvent* event = &mgr.actions[numActions].event;
                        event->type = j;
                        event->time = time;
                        event->event = get_event(s, &s);
                        event->toWidgetID = get_U32(s, &s);
                        event->params[0] = get_F32(s, &s);
                        event->params[1] = get_F32(s, &s);
                        event->params[2] = get_F32(s, &s);
                        event->params[3] = get_F32(s, NULL);
                        zMINIME_PRINT("event = %d %08X %6.4f %6.4f %6.4f %6.4f\n", event->event,
                                      event->toWidgetID, event->params[0], event->params[1], event->params[2], event->params[3]);
                    } else if (j == k_ZMINIGAMEACTION_TYPE_INPUT) {
                        zMinigameInput* input = &mgr.actions[numActions].input;
                        input->type = j;
                        input->time = time;
                        input->input = get_input(s, &s);
                        input->frequency = get_F32(s, &s);
                        input->duration = get_F32(s, &s);
                        input->curveID = get_U32(s, NULL);
                        zMINIME_PRINT("input = %d, %6.4f %6.4f %08X\n", input->input,
                                      input->frequency, input->duration, input->curveID);
                        if (groupStart) {
                            input->flags |= groupType;
                            groupStart = false;
                        }
                        lastInput = input;
                    } else if (j == k_ZMINIGAMEACTION_TYPE_TEXT) {
                        zMinigameText* text = &mgr.actions[numActions].text;
                        text->type = j;
                        text->time = time;
                        text->hintTextID = get_U32(s, &s);
                        text->textBoxID = get_U32(s, NULL);
                        zMINIME_PRINT(" text = %08X %08X\n", text->hintTextID, text->textBoxID);
                    }

                    cmd_ok = true;
                    isCurve = false;
                    numActions++;
                    break;
                }
            }
            for (S32 j = 0; j < ARRAY_LENGTH(minigameCmds); j++) {
                char* s = (char*)ini->Values[i].val;
                if (xStristr(ini->Values[i].tok, minigameCmds[j])) {
                    if (j == 0) {
                        mgr.minigames[numMinigames].type = get_U32(s, NULL);
                    } else if (j == 1) {
                        mgr.minigames[numMinigames].cameraID = get_U32(s, NULL);
                    }
                    cmd_ok = true;
                    isCurve = false;
                    isAction = false;
                }
            }
            if (xStristr(ini->Values[i].tok, "group")) {
                char* s = (char*)ini->Values[i].val;
                if (xStristr(s, "start")) {
                    xASSERT_L(1501, groupStart == false);
                    groupStart = true;
                    lastInput = NULL;
                    cmd_ok = true;
                    s += 5;
                    while (*s == ' ' || *s == '\t')
                        s++;
                    groupType = get_group_type(s, NULL);
                } else if (xStristr(s, "stop")) {
                    if (lastInput)
                        lastInput->flags |= k_ZMINIGAMEINPUT_GROUP_STOP;
                    cmd_ok = true;
                }
            }
            if (i == isec->first) {
                if (isCurve)
                    curveIdx[numCurves] = numCurvepoints - 1;
                if (isMinigame)
                    actionIdx[numMinigames] = numActions - (isAction ? 1 : 0);
            }
            xASSERT_FMT_L(1529, cmd_ok, "ERROR:  unknown command '%s = %s' in mgd file\n",
                          ini->Values[i].tok, ini->Values[i].val);
        }
        if (isCurve) {
            S32 num = numCurvepoints - curveIdx[numCurves];
            xResponseCurve* curve = &mgr.curves[numCurves];
            curve->reset(1, &mgr.curvepoints[curveIdx[numCurves]], num);
            mgr.curveIDs[numCurves] = xStrHash(isec->sec);
            mgr.curve_count++;
            numCurves++;
        }
        if (isMinigame) {
            S32 num = numActions - actionIdx[numMinigames];
            mgr.minigames[numMinigames].action_count = num;
            mgr.minigames[numMinigames].actions = &mgr.actions[actionIdx[numMinigames]];
            mgr.minigames[numMinigames].minigameID = numMinigames;
            char* q = xStristr(isec->sec, "=");
            if (q) {
                mgr.minigames[numMinigames].minigameID = atoi(q + 1);
                iprintf("Minigame %s (ID = %d)\n", isec->sec, mgr.minigames[numMinigames].minigameID);
            }
            mgr.minigame_count++;
            numMinigames++;
        }
        isec++;
    }

    for (S32 i = 0; i < mgr.minigame_count; i++) {
        zMinigame* mg = &mgr.minigames[i];
        iprintf("\nminigame %d\n", i);
        iprintf("type %d\n", mg->type);
        iprintf("%d actions\n", mg->action_count);
        for (U32 j = 0; j < mg->action_count; j++) {
            iprintf("action event %d type: %d\n", j, mg->actions[j].event.type);
            switch (mg->actions[j].event.type) {
            case k_ZMINIGAMEACTION_TYPE_EVENT:
                zMinigameEvent* event = &mg->actions[j].event;
                iprintf("action %d:  %6.2f event %08X %08X %6.2f %6.2f %6.2f %6.2f\n", j,
                        event->time, event->event, event->toWidgetID, event->params[0], event->params[1], event->params[2], event->params[3]);
                break;
            case k_ZMINIGAMEACTION_TYPE_INPUT:
                zMinigameInput* input = &mg->actions[j].input;
                char flags[32];
                flags[0] = '\0';
                if (input->flags & k_ZMINIGAMEINPUT_GROUP_MASK)
                    strcat(flags, "GroupStart ");
                if (input->flags & k_ZMINIGAMEINPUT_GROUP_STOP)
                    strcat(flags, "GroupStop ");
                iprintf("action %d:  %6.2f input %08X %6.2f %6.2f %08X  %s\n", j, input->time,
                        input->input, input->frequency, input->duration, input->curveID, flags);
                break;
            case k_ZMINIGAMEACTION_TYPE_TEXT:
                zMinigameText* text = &mg->actions[j].text;
                iprintf("action %d:  %6.2f text  %08X %08X\n", j, text->time, text->hintTextID,
                        text->textBoxID);
                break;
            default:
                iprintf("ERROR unknown action type %d\n", mg->actions[j].event.type);
            }
        }
    }

    RwFree(idxs);

    xIniDestroy(ini);
}

void zMiniME::SceneExit()
{
    zAnalogInput::SceneExit();
    zPourStreamManager::ShutDown();
}

void PadHistory::Reset()
{
    input = value;
    memset(value, 0, sizeof(value));
    for (S32 i = 0; i < PAD_HISTORY_SIZE; i++)
        value[i].t = 9.99e9f;
}

void PadHistory::Update(F32)
{
    xPad* pad = mPad;

    if (!input)
        Reset();
    input->t = iTimeGetGame();
    input->on = pad->on;
    input->stick[0].offset = pad->analog[0].offset;
    input->stick[0].dir = pad->analog[0].dir;
    input->stick[0].mag = pad->analog[0].mag;
    input->stick[0].ang = pad->analog[0].ang;

    input->stick[1].offset = pad->analog[1].offset;
    input->stick[1].dir = pad->analog[1].dir;
    input->stick[1].mag = pad->analog[1].mag;
    input->stick[1].ang = pad->analog[1].ang;

    input++;
    if (input >= value + PAD_HISTORY_SIZE)
        input -= PAD_HISTORY_SIZE;
}

void PadHistory::Render()
{
    return;

    // FAKEMATCH: dead code after return
    PadValue* val;
    F32 lx, ly;
    DECOMP_FORCEREGISTER(val);
    DECOMP_FORCEREGISTER(lx);
    DECOMP_FORCEREGISTER(ly);
    val = (val + 1 >= value + PAD_HISTORY_SIZE) ? value : val + 1;
    for (S32 i = 0; ; ) {
        F32 x, y;
        DECOMP_FORCEREGISTER(i);
        DECOMP_FORCEREGISTER(x);
        DECOMP_FORCEREGISTER(y);
        val = (val + 1 >= value + PAD_HISTORY_SIZE) ? value : val + 1;
        break;
    }
    for (S32 i = 0; ; ) {
        F32 x, y;
        DECOMP_FORCEREGISTER(i);
        DECOMP_FORCEREGISTER(x);
        DECOMP_FORCEREGISTER(y);
        val = (val + 1 >= value + PAD_HISTORY_SIZE) ? value : val + 1;
        break;
    }
}

// UNUSED (reconstruction)
static F32 calc_y(F32 val)
{
    return FB_YRES * (0.75f - 0.2f * val);
}

// UNUSED (reconstruction)
static F32 calc_x(F32 val)
{
    return FB_XRES * (0.25f + 0.15f * val);
}

void PadHistory::DetectStirring(F32, xPad*, S32 stick)
{
    F32 prev_delta[SMOOTHING_WINDOW];
    for (S32 j = 0; j < SMOOTHING_WINDOW; j++)
        prev_delta[j] = 0.0f;

    F32 now = iTimeGetGame();

    PadValue* val = input;

    S32 n = 0;
    while (val->t < now - 1.0f) {
        val++;
        if (val >= value + PAD_HISTORY_SIZE)
            val -= PAD_HISTORY_SIZE;
        n++;
        if (n >= PAD_HISTORY_SIZE) {
            xprintf("bite me!\n");
            return;
        }
    }

    PadValue* start = val;
    bool dumpStirring = false;

    if (dumpStirring)
        iprintf("time\tangle\tdelta\tsmooth\tincst\tdecst\n");

    S32 maxInc = 0, inc = 0;
    F32 inc_dur;
    S32 maxDec = 0, dec = 0;
    F32 dec_dur, incTime, decTime, dinc, ddec;
    static F32 maxRot = M_PI_2;
    incTime = 0.0f;
    decTime = 0.0f;
    dinc = 0.0f;
    ddec = 0.0f;
    F32 last = val->stick[stick].ang;
    F32 delta;
    F32 smoothed_delta = 0.0f;
    inc_dur = dec_dur = val->t;
    if (++val >= value + PAD_HISTORY_SIZE)
        val -= PAD_HISTORY_SIZE;
    n = 0;
    while (val->t <= now) {
        F32 ang = val->stick[stick].ang;
        delta = ang - last;
        if (delta > maxRot)
            delta -= 2 * M_PI;
        else if (delta < -maxRot)
            delta += 2 * M_PI;

        if (delta > 0.0f) {
            dinc += delta; inc++;
        } else {
            inc = 0;
            dinc = 0.0f;
        }
        if (delta < 0.0f) {
            ddec += delta; dec++;
        } else {
            dec = 0;
            ddec = 0.0f;
        }
        if (inc > maxInc) {
            maxInc = inc;
            incTime = val->t - inc_dur;
        }
        if (dec > maxDec) {
            maxDec = dec;
            decTime = val->t - dec_dur;
        }

        if (inc == 0)
            inc_dur = val->t;
        if (dec == 0)
            dec_dur = val->t;
        last = ang;

        F32 sum = 0.0f;
        for (S32 j = 0; j < SMOOTHING_WINDOW - 1; j++) {
            prev_delta[j] = prev_delta[j + 1];
            sum += prev_delta[j];
        }
        prev_delta[SMOOTHING_WINDOW - 1] = delta;
        smoothed_delta = sum / SMOOTHING_WINDOW;

        val++;
        if (val >= value + PAD_HISTORY_SIZE)
            val -= PAD_HISTORY_SIZE;
        if (dumpStirring) {
            iprintf("%6.4f\t%6.4f\t%6.4f\t%6.4f\t%6.4f\t%6.4f\n", val->t, ang, delta,
                    smoothed_delta, val->t - inc_dur, val->t - dec_dur);
        }

        n++;
        if (n >= PAD_HISTORY_SIZE)
            break;
    }

    F32 smoothed_freq = xabs(VBLANKS_PER_SEC * smoothed_delta / (2 * M_PI));

    isStirring = smoothed_freq > 0.1f;
    stirringFrequency = smoothed_freq;
    stirringDuration = MAX(incTime, decTime);
}

static void DetectChopping(xPad*, F32); // UNUSED

bool PadHistory::IsStirring(F32& frequency, F32& duration)
{
    if (isStirring) {
        frequency = stirringFrequency;
        duration = stirringDuration;
    }
    return isStirring;
}

void zMiniME::HandleInput(F32 dt)
{
    xPad* pad = mPad;

    history.Update(dt);

    history.DetectStirring(dt, pad, 0);
}

void zMiniME::Update(F32 dt)
{
    zMiniME& mgr = GetMgr();

    mgr.HandleInput(dt);

    zMinigame* mg = mgr.minigames;
    zMinigame* mgend = mg + mgr.minigame_count;
    while (mg != mgend) {
        if (mg->active)
            mg->Update(dt);
        mg++;
    }
    zAnalogInput::Update(dt);
    zPourStreamManager::UpdateAll(dt);
}

void zMiniME::Render()
{
    zMiniME& mgr = GetMgr();

    zMinigame* mg = mgr.minigames;
    zMinigame* mgend = mg + mgr.minigame_count;
    while (mg != mgend) {
        if (mg->active)
            mg->Render();
        mg++;
    }
    if (mgr.minigame_count > 0)
        mgr.history.Render();

    zCMGPourWidget::RenderAll();
    RenderGoodFX();
}

void zMiniME::StartMinigame(U32 replyWidgetID, U32 minigameID, const F32* params)
{
    zMiniME& mgr = GetMgr();
    zMinigame* mg = mgr.minigames;
    zMinigame* mgend = mg + mgr.minigame_count;
    while (mg != mgend) {
        if (!mg->active && mg->minigameID == minigameID) {
            iprintf("Start Minigame %08X %6.2f %6.2f %6.2f %6.2f\n", minigameID, params[0],
                    params[1], params[2], params[3]);
            mg->Start(replyWidgetID);
        }
        mg++;
    }
}

void zMinigame::Start(U32 ID)
{
    replyToID = ID;
    time = 0.0f;
    score = 0.0f;
    current_action = actions;
    active = 1;
}

void zMinigame::Stop()
{
    active = 0;
}

void zMinigame::Update(F32 dt)
{
    if (!active)
        return;
    time += dt;

    xPad* pad = mPad;

    zMiniME& mgr = zMiniME::GetMgr();
    F32 frequency, duration;
    bool isStirring = mgr.history.IsStirring(frequency, duration);

    zMinigameActions* action = actions;
    zMinigameActions* end_action = action + action_count;
    F32 t = time - 0.15f;

    if (type == k_ZMINIGAME_TYPE_DDR) {
        while (action != end_action) {
            if (action->event.type == k_ZMINIGAMEACTION_TYPE_EVENT) {
                zMinigameEvent* event = &action->event;
                if (t >= event->time && t - event->time < dt) {
                    zEntEvent(event->toWidgetID, event->event, event->params[0], event->params[1],
                              event->params[2], event->params[3]);
                }
            }

            if (action->event.type == k_ZMINIGAMEACTION_TYPE_INPUT) {
                zMinigameInput* input = &action->input;
                if (t <= input->time && t + dt > input->time) {
                    if (input->flags & k_ZMINIGAMEINPUT_GROUP_MASK) {
                        groupAnd = true;
                        groupOr = false;
                        groupType = input->flags & k_ZMINIGAMEINPUT_GROUP_MASK;
                        zMINIME_PRINT("group start (type %d)\n", groupType);
                    }
                }
                bool hit = (input->input == k_ZMINIGAMEINPUT_PRESS_A && (pad->pressed & k_XPAD_A)) ||
                           (input->input == k_ZMINIGAMEINPUT_PRESS_B && (pad->pressed & k_XPAD_B)) ||
                           (input->input == k_ZMINIGAMEINPUT_PRESS_C && (pad->pressed & k_XPAD_C)) ||
                           (input->input == k_ZMINIGAMEINPUT_PRESS_D && (pad->pressed & k_XPAD_D)) ||
                           (input->input == k_ZMINIGAMEINPUT_PRESS_L1 && (pad->pressed & k_XPAD_L1)) ||
                           (input->input == k_ZMINIGAMEINPUT_PRESS_R1 && (pad->pressed & k_XPAD_R1)) ||
                           (input->input == k_ZMINIGAMEINPUT_PRESS_L2 && (pad->pressed & k_XPAD_L2)) ||
                           (input->input == k_ZMINIGAMEINPUT_PRESS_R2 && (pad->pressed & k_XPAD_R2)) ||
                           (input->input == k_ZMINIGAMEINPUT_STIR && isStirring);
                static F32 last_hit[10];
                F32 delta = xabs(t - input->time);
                if (hit) {
                    last_hit[input->input] = t;
                    if (delta <= 0.15f) {
                        zMINIME_PRINT("%6.2f good input %d %6.3f\n", t, input->input, input->time);

                        U32 eventMap[10] = {
                            0,
                            eEventPadPressX,
                            eEventPadPressSquare,
                            eEventPadPressTriangle,
                            eEventPadPressO,
                            eEventPadPressL1,
                            eEventPadPressR1,
                            eEventPadPressL2,
                            eEventPadPressR2,
                            eEventPadPressStart
                        };
                        zEntEvent(replyToID, eEventCMG_DDRSuccess, 0.0f);
                        zEntEvent(replyToID, eventMap[input->input], 0.0f);
                        zMiniME::NewGoodFX();

                        groupOr = true;
                    } else if (delta > 0.15f && delta <= 0.3f) {
                        zMINIME_PRINT("%6.2f bad input1 %d %6.3f delta %6.3f\n", t, input->input, input->time, delta);
                        zEntEvent(replyToID, eEventCMG_DDRFailure, 0.0f);
                        groupAnd = false;
                    }
                } else {
                    if (t - 0.15f <= input->time && dt + (t - 0.15f) > input->time) {
                        if (t - last_hit[input->input] > 0.3f) {
                            zMINIME_PRINT("%6.2f bad input2 %d %6.3f delta %6.3f\n", t, input->input, input->time, delta);
                            zEntEvent(replyToID, eEventCMG_DDRFailure, 0.0f);
                            groupAnd = false;
                        }
                    }
                }
                if (t - 0.15f <= input->time && t + dt - 0.15f > input->time) {
                    if (input->flags & k_ZMINIGAMEINPUT_GROUP_STOP) {
                        zMINIME_PRINT("group stop (type %d)\n", groupType);

                        if (((groupType & k_ZMINIGAMEINPUT_GROUP_AND) && groupAnd) || ((groupType & k_ZMINIGAMEINPUT_GROUP_OR) && groupOr)) {
                            zEntEvent(replyToID, eEventCMG_DDRGroupSuccess, 0.0f);
                            zMINIME_PRINT("group success\n");
                        } else {
                            zEntEvent(replyToID, eEventCMG_DDRGroupFailure, 0.0f);
                            zMINIME_PRINT("group failure\n");
                        }
                    }
                }
            }
            action++;
        }

        if (t >= actions[action_count - 1].input.time + 4.0f)
            Stop();
    } else {
        bool done = false;
        while (!done && current_action != end_action) {
            switch (current_action->event.type) {
            case k_ZMINIGAMEACTION_TYPE_EVENT:
                zMinigameEvent* event = &current_action->event;
                zEntEvent(event->toWidgetID, event->event, event->params[0], event->params[1],
                          event->params[2], event->params[3]);
                current_action++;
                break;
            case k_ZMINIGAMEACTION_TYPE_INPUT:
                zMinigameActions* stall_action = current_action;
                zMinigameInput* input = &current_action->input;
                if ((input->input == k_ZMINIGAMEINPUT_PRESS_A && (pad->pressed & k_XPAD_A)) || (input->input == k_ZMINIGAMEINPUT_PRESS_B && (pad->pressed & k_XPAD_B)) ||
                    (input->input == k_ZMINIGAMEINPUT_PRESS_C && (pad->pressed & k_XPAD_C)) || (input->input == k_ZMINIGAMEINPUT_PRESS_D && (pad->pressed & k_XPAD_D))) {
                    current_action++;
                }
                if (stall_action == current_action) {
                    xprintf("stalled waiting for %d\n", input->input);
                    stalled = 1;
                    done = true;
                } else {
                    stalled = 0;
                }
                break;
            case k_ZMINIGAMEACTION_TYPE_TEXT:
                current_action++;
                break;
            }
        }

        if (current_action == end_action)
            Stop();
    }
}

static inline void set_vert(RwIm2DVertex& vert, F32 x, F32 y, F32 u, F32 v, F32, F32 nsz, U8 alpha)
{
    RwIm2DVertexSetScreenX(&vert, x);
    RwIm2DVertexSetScreenY(&vert, y);
    RwIm2DVertexSetScreenZ(&vert, nsz);
    RwIm2DVertexSetU(&vert, u, 0);
    RwIm2DVertexSetV(&vert, v, 0);
    RwIm2DVertexSetIntRGBA(&vert, 255, 255, 255, alpha);
}

static void render_card(RwRaster* raster, F32 x, F32 y, F32 w, F32 h, U8 alpha)
{
    zRenderState(eRenderStateFill);
    xRenderStateBlendModesSet(rwBLENDSRCALPHA, rwBLENDINVSRCALPHA);
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, raster);

    F32 rcz = 1.0f / RwCameraGetNearClipPlane(RwCameraGetCurrentCamera());
    RwReal nsz = RwIm2DGetNearScreenZ();
    RwIm2DVertex vert[4];
    set_vert(vert[0], x, y, 0.0f, 0.0f, rcz, nsz, alpha);
    set_vert(vert[1], x, y + h, 0.0f, 1.0f, rcz, nsz, alpha);
    set_vert(vert[2], x + w, y, 1.0f, 0.0f, rcz, nsz, alpha);
    set_vert(vert[3], x + w, y + h, 1.0f, 1.0f, rcz, nsz, alpha);
    RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, vert, 4);
}

static void render_card_centered(RwRaster* raster, F32 cx, F32 cy, F32 dx, F32 dy, U8 alpha)
{
    render_card(raster, cx - 0.5f * dx, cy - 0.5f * dy, dx, dy, alpha);
}

void zMinigame::Render()
{
    static struct {
        U32 id;
        RwTexture* texture;
    } textures[5] = {
        { 0, NULL },
        { HASH_button_gc_a, NULL },
        { HASH_button_gc_x, NULL },
        { HASH_button_gc_b, NULL },
        { HASH_button_gc_y, NULL }
    };

    for (S32 i = 1; i < ARRAY_LENGTH(textures); i++) {
        if (!textures[i].texture) {
            textures[i].texture = (RwTexture*)xSTFindAsset(textures[i].id);
        }
    }

    if (!active)
        return;
    zMinigameActions* action = actions;
    zMinigameActions* end_action = action + action_count;
    if (type == k_ZMINIGAME_TYPE_DDR) {
        F32 total = 3.0f;

        while (action != end_action) {
            if (action->event.type == k_ZMINIGAMEACTION_TYPE_INPUT) {
                F32 start = action->input.time - 2.725f;
                F32 end = action->input.time + (1.0f - 0.725f);
                if (time >= start && time <= end) {
                    F32 pct = (time - start) / total;
                    F32 x = FB_XRES * (0.75f + (0.25f - 0.75f) * pct);
                    F32 y = 0.125f * FB_YRES;
                    F32 w = 0.075f * FB_XRES;
                    F32 h = 0.1f * FB_YRES;
                    F32 fa;
                    U8 alpha;
                    alphaCurve.eval_smooth(pct, &fa);
                    U8_COLOR_CLAMP(alpha, fa);

                    RwTexture* tex = textures[action->input.input].texture;
                    if (tex) {
                        render_card(tex->raster, x, y, w, h, alpha);
                    }
                }
            }
            action++;
        }
    } else {
        if (stalled) {
            F32 x = 0.5f * FB_XRES;
            F32 y = 0.25f * FB_XRES;
            F32 w = 0.075f * FB_XRES;
            F32 h = 0.1f * FB_YRES;
            render_card(textures[current_action->input.input].texture->raster, x, y, w, h, 255);
        }
    }
}

namespace {
    xTWEAKABLE F32 GX1 = 0.333f;
    xTWEAKABLE F32 GY1 = 0.15f;
    xTWEAKABLE F32 GDX = 0.16f;
    xTWEAKABLE F32 GDY = 0.2f;

    struct {
        F32 time;
    } sGoodFX[MAX_GOOD_FX];
    S32 sNumGoodFX;
    RwTexture* sGoodFXTex;
} // namespace

void zMiniME::NewGoodFX()
{
    if (!sGoodFXTex)
        sGoodFXTex = (RwTexture*)xSTFindAsset(HASH_ui_cake_reticle);

    if (sNumGoodFX < MAX_GOOD_FX) {
        sGoodFX[sNumGoodFX].time = iTimeGetGame();
        sNumGoodFX++;
    }
}

void zMiniME::RenderGoodFX()
{
    if (!sGoodFXTex)
        return;
    F32 time = iTimeGetGame();
    for (S32 i = 0; i < sNumGoodFX; i++) {
        F32 frac = (time - sGoodFX[i].time) / 0.5f;
        if (frac > 1.0f) {
            sGoodFX[i] = sGoodFX[sNumGoodFX - 1];
            sNumGoodFX--;
            i--;
        } else if (frac >= 0.0f) {
            F32 sizex = FB_XRES * (0.333f * GDX * frac + GDX);
            F32 sizey = FB_YRES * (0.333f * GDY * frac + GDY);
            U8 alpha = 128.0f - 128.0f * frac;
            render_card_centered(sGoodFXTex->raster, GX1 * FB_XRES, GY1 * FB_YRES, sizex, sizey, alpha);
        }
    }
}

namespace {
    const U32 maxWidgets = 16;

    S32 numDeflectors;
    zAnalogInputDeflection* deflectors[maxWidgets];
    S32 numDirectors;
    zAnalogInputDirection* directors[maxWidgets];
    S32 numTwiddlers;
    zAnalogInputTwiddler* twiddlers[maxWidgets];
    S32 numPours;
    zCMGPourWidget* pours[maxWidgets];
} // namespace

void zAnalogInput::Update(F32 dt)
{
    for (S32 i = 0; i < numDeflectors; i++) {
        zAnalogInputDeflection* input = deflectors[i];
        if (input->baseFlags & k_XBASE_IS_ENABLED)
            input->Update(dt);
    }
    for (S32 i = 0; i < numDirectors; i++) {
        zAnalogInputDirection* input = directors[i];
        if (input->baseFlags & k_XBASE_IS_ENABLED)
            input->Update(dt);
    }
    for (S32 i = 0; i < numTwiddlers; i++) {
        zAnalogInputTwiddler* twiddle = twiddlers[i];
        if (twiddle->baseFlags & k_XBASE_IS_ENABLED)
            twiddle->Update(dt);
    }

    for (S32 i = 0; i < numPours; i++) {
        zCMGPourWidget* pour = pours[i];
        if (pour->baseFlags & k_XBASE_IS_ENABLED)
            pour->Update(dt);
    }
}

void zAnalogInput::SceneEnter(zScene*)
{
    S32 numDyns = xSTAssetCountByType('DYNA');
    for (S32 i = 0; i < numDyns; i++) {
        xDynAsset* dyn = (xDynAsset*)xSTFindAssetByType('DYNA', i, NULL);
        if (dyn->type == HASH_Analog_Deflection) {
            xASSERT_FMT_L(2470, dyn->version == zAnalogInputDeflectionAsset::VERSION,
                          "WARNING:  skipping incompatible analog input widget %s\n(version %d, current is %d)\n", xSTAssetName(dyn->id), dyn->version, zAnalogInputDeflectionAsset::VERSION);
        }
        if (dyn->type == HASH_Analog_Direction) {
            xASSERT_FMT_L(2475, dyn->version == zAnalogInputDirectionAsset::VERSION,
                          "WARNING:  skipping incompatible analog input widget %s\n(version %d, current is %d)\n", xSTAssetName(dyn->id), dyn->version, zAnalogInputDirectionAsset::VERSION);
        }
    }
}

void zAnalogInput::SceneExit()
{
    numDeflectors = 0;
    numDirectors = 0;
    numTwiddlers = 0;
    numPours = 0;
}

zAnalogInputDeflection::zAnalogInputDeflection(zAnalogInputDeflectionAsset* theAsset)
{
    xBaseInit(this, theAsset);

    if (linkCount)
        link = (xLinkAsset*)(theAsset + 1);
    else
        link = NULL;

    eventFunc = EventCB;
    asset = theAsset;

    deflectors[numDeflectors++] = this;
    xASSERT_L(2502, numDeflectors < maxWidgets);
}

void zAnalogInputDeflection::Init(xBase& data, xDynAsset& asset, size_t asset_size)
{
    xDynAssetValidate_L(2507, asset, asset_size, zAnalogInputDeflectionAsset, "Analog Deflection");
    new (&data) zAnalogInputDeflection((zAnalogInputDeflectionAsset*)&asset);
}

void zAnalogInputDeflection::EventCB(xBase* from, xBase* to, U32 toEvent, const F32* toParam, xBase* toParamWidget,
                                     U32 toParamWidgetID)
{
    xASSERT_L(2514, to);

    zAnalogInputDeflection* input = (zAnalogInputDeflection*)to;

    xASSERT_L(2518, input->baseType == eBaseTypeAnalogInputDeflection);
    input->EventCB(from, toEvent, toParam, toParamWidget, toParamWidgetID);
}

void zAnalogInputDeflection::EventCB(xBase*, U32 toEvent, const F32*, xBase*, U32)
{
    switch (toEvent) {
    case eEventSceneEnter:
        for (S32 i = 0; i < MAX_DEFLECTION_OUTPUTS; i++) {
            if (asset->outputID[i]) {
                output[i] = zSceneFindObject(asset->outputID[i]);
            }
        }
        break;
    case eEventEnable:
        xBaseEnable(this);
        break;
    case eEventDisable:
        xBaseDisable(this);
        break;
    }
}

void zAnalogInputDeflection::Update(F32)
{
    xPad* pad = mPad;
    F32* data = (F32*)&pad->analog[asset->stick];
    F32 val = data[asset->axis];

    F32 deflection = 0.5f * (1.0f + val);
    bool centered = xabs(val) > 0.0f;

    for (S32 i = 0; i < MAX_DEFLECTION_OUTPUTS; i++) {
        if (output[i]) {
            F32 params[4] = { deflection, centered ? 1.0f : 0.0f };
            zEntEvent(this, output[i], eEventAnalogDeflection, params);
        }
    }
}

zAnalogInputDirection::zAnalogInputDirection(zAnalogInputDirectionAsset* theAsset)
{
    xBaseInit(this, theAsset);

    if (linkCount)
        link = (xLinkAsset*)(theAsset + 1);
    else
        link = NULL;

    eventFunc = EventCB;
    asset = theAsset;

    directors[numDirectors++] = this;
    xASSERT_L(2582, numDirectors < maxWidgets);
}

void zAnalogInputDirection::Init(xBase& data, xDynAsset& asset, size_t asset_size)
{
    xDynAssetValidate_L(2587, asset, asset_size, zAnalogInputDirectionAsset, "Analog Direction");
    new (&data) zAnalogInputDirection((zAnalogInputDirectionAsset*)&asset);
}

void zAnalogInputDirection::EventCB(xBase* from, xBase* to, U32 toEvent, const F32* toParam, xBase* toParamWidget,
                                    U32 toParamWidgetID)
{
    xASSERT_L(2594, to);

    zAnalogInputDirection* input = (zAnalogInputDirection*)to;

    xASSERT_L(2598, input->baseType == eBaseTypeAnalogInputDirection);
    input->EventCB(from, toEvent, toParam, toParamWidget, toParamWidgetID);
}

void zAnalogInputDirection::EventCB(xBase*, U32 toEvent, const F32*, xBase*, U32)
{
    switch (toEvent) {
    case eEventSceneEnter:
        for (S32 i = 0; i < MAX_DIRECTION_OUTPUTS; i++) {
            if (asset->outputID[i]) {
                output[i] = zSceneFindObject(asset->outputID[i]);
            }
        }
        break;
    case eEventEnable:
        xBaseEnable(this);
        break;
    case eEventDisable:
        xBaseDisable(this);
        break;
    }
}

void zAnalogInputDirection::Update(F32)
{
    xPad* pad = mPad;
    F32 ang = pad->analog[asset->stick].ang;
    bool centered = pad->analog[asset->stick].mag < 0.1f;
    F32 direction = 0.0f;
    if (!centered)
        direction = M_1_PI * (0.5f * ang) + 0.25f;
    if (direction >= 1.0f)
        direction -= 1.0f;
    direction = range_limit(direction, 0.0f, 0.999f);

    if (direction > 0.8f)
        direction = 0.0f;

    for (S32 i = 0; i < MAX_DIRECTION_OUTPUTS; i++) {
        if (output[i]) {
            F32 params[4] = { direction, centered ? 1.0f : 0.0f };
            zEntEvent(this, output[i], eEventAnalogDirection, params);
        }
    }
}

zAnalogInputTwiddler::zAnalogInputTwiddler(zAnalogInputTwiddlerAsset* theAsset)
{
    xBaseInit(this, theAsset);

    if (linkCount)
        link = (xLinkAsset*)(theAsset + 1);
    else
        link = NULL;

    eventFunc = EventCB;
    asset = theAsset;

    twiddlers[numTwiddlers++] = this;
    xASSERT_L(2669, numTwiddlers < maxWidgets);

    twiddlee = (xEnt*)zSceneFindObject(asset->twiddleeID);
    xASSERT_L(2672, twiddlee != NULL);

    if (asset->inputMax - asset->inputMin < EPSILON)
        asset->inputMax = 0.01f + asset->inputMin;
    inputNorm = 1.0f / (asset->inputMax - asset->inputMin);
}

void zAnalogInputTwiddler::Init(xBase& data, xDynAsset& asset, size_t asset_size)
{
    xDynAssetValidate_L(2681, asset, asset_size, zAnalogInputTwiddlerAsset, "Twiddler");
    new (&data) zAnalogInputTwiddler((zAnalogInputTwiddlerAsset*)&asset);
}

void zAnalogInputTwiddler::EventCB(xBase* from, xBase* to, U32 toEvent, const F32* toParam, xBase* toParamWidget,
                                   U32 toParamWidgetID)
{
    xASSERT_L(2688, to);

    zAnalogInputTwiddler* input = (zAnalogInputTwiddler*)to;

    xASSERT_L(2692, input->baseType == eBaseTypeAnalogInputTwiddler);
    input->EventCB(from, toEvent, toParam, toParamWidget, toParamWidgetID);
}

void zAnalogInputTwiddler::EventCB(xBase*, U32 toEvent, const F32* toParam, xBase*, U32)
{
    switch (toEvent) {
    case eEventAnalogDeflection:
    case eEventAnalogDirection:
    case eEventAnalogValue:
        if (0.0f == toParam[1])
            value = toParam[0];
        else
            value = asset->defaultValue;
        break;
    case eEventEnable:
        xBaseEnable(this);
        break;
    case eEventDisable:
        xBaseDisable(this);
        break;
    }
}

void zAnalogInputTwiddler::Update(F32)
{
    F32 val = inputNorm * (range_limit(value, asset->inputMin, asset->inputMax) - asset->inputMin);
    val = val * (asset->outputMax - asset->outputMin) + asset->outputMin;

    switch (asset->type) {
    case k_ZANALOGINPUTTWIDDLER_TYPE_ROTATE:
        switch (asset->axis) {
        case k_ZANALOGINPUTTWIDDLER_AXIS_X:
            zEntEvent(twiddlee, eEventRotToAbsoluteX, val, 0.015f);
            break;
        case k_ZANALOGINPUTTWIDDLER_AXIS_Y:
            zEntEvent(twiddlee, eEventRotToAbsoluteY, val, 0.015f);
            break;
        case k_ZANALOGINPUTTWIDDLER_AXIS_Z:
            zEntEvent(twiddlee, eEventRotToAbsoluteZ, val, 0.015f);
            break;
        }
        break;
    case k_ZANALOGINPUTTWIDDLER_TYPE_TRANSLATE:
        switch (asset->axis) {
        case k_ZANALOGINPUTTWIDDLER_AXIS_X:
            zEntEvent(twiddlee, eEventTransToAbsoluteX, val, 0.015f);
            break;
        case k_ZANALOGINPUTTWIDDLER_AXIS_Y:
            zEntEvent(twiddlee, eEventTransToAbsoluteY, val, 0.015f);
            break;
        case k_ZANALOGINPUTTWIDDLER_AXIS_Z:
            zEntEvent(twiddlee, eEventTransToAbsoluteZ, val, 0.015f);
            break;
        }
        break;
    }
}

zCMGPourWidget::zCMGPourWidget(zCMGPourWidgetAsset* theAsset)
{
    xBaseInit(this, theAsset);

    if (linkCount)
        link = (xLinkAsset*)(theAsset + 1);
    else
        link = NULL;

    eventFunc = EventCB;
    asset = theAsset;

    fill = spill = foam = 0.0f;
    currentVolume = asset->volume;

    pours[numPours++] = this;
    xASSERT_L(2787, numPours < maxWidgets);
}

void zCMGPourWidget::Init(xBase& data, xDynAsset& asset, size_t asset_size)
{
    xDynAssetValidate_L(2792, asset, asset_size, zCMGPourWidgetAsset, "Pour Widget");
    new (&data) zCMGPourWidget((zCMGPourWidgetAsset*)&asset);
}

void zCMGPourWidget::EventCB(xBase* from, xBase* to, U32 toEvent, const F32* toParam, xBase* toParamWidget,
                             U32 toParamWidgetID)
{
    xASSERT_L(2799, to);

    zCMGPourWidget* pour = (zCMGPourWidget*)to;

    xASSERT_L(2803, pour->baseType == eBaseTypeCMGPourWidget);
    pour->EventCB(from, toEvent, toParam, toParamWidget, toParamWidgetID);
}

void zCMGPourWidget::EventCB(xBase* from, U32 toEvent, const F32* toParam, xBase*, U32)
{
    switch (toEvent) {
    case eEventStart:
        if (!started) {
            started = true;
            pouring = false;
            fill = spill = foam = 0.0f;
        }

        flowOutput = zSceneFindObject(asset->flowOutputID);
        fillOutput = zSceneFindObject(asset->fillOutputID);

        if (flowOutput) {
            F32 params[4] = { 0.0f };
            zEntEvent(this, flowOutput, eEventAnalogValue, params);
        }

        if (fillOutput) {
            F32 params[4] = { 0.0f };
            zEntEvent(this, fillOutput, eEventAnalogValue, params);
        }
        break;
    case eEventStop:
        started = false;
        pouring = false;
        fill = spill = foam = 0.0f;
        break;
    case eEventAnalogDeflection:
    case eEventAnalogDirection:
        if (started && from && from->id == asset->fillInputID)
            fillInput = toParam[0];
        if (started && from && from->id == asset->tiltInputID)
            tiltInput = toParam[0];
        break;
    case eEventEnable:
        xBaseEnable(this);
        break;
    case eEventDisable:
        xBaseDisable(this);
        break;
    }
}

void zCMGPourWidget::Update(F32 dt)
{
    if (!started) return;
    if (!pouring) {
        xprintf("Start pouring!\n");
        if (fillInput >= asset->fillInputMin)
            pouring = true;
    }
    if (pouring) {
        xprintf("fill  = %6.3f\n", fill);
        xprintf("spill = %6.3f\n", spill);
        xprintf("foam  = %6.3f\n", foam);

        if (fillInput < asset->fillInputMin) {
            pouring = false;
            started = false;
            score = fill * asset->fillWeight + spill * asset->spillWeight + foam * asset->foamWeight;
            S16 count = range_limit(0.5f + score, 0.0f, 10.0f);
            zEntEvent(asset->scoreCounterID, eEventSetCount, count);
            iprintf("Pour widget score:  %6.3f  (%d)\n", score, count);
        } else {
            F32 rate = 1.0f;
            if (asset->fillInputType == 1) {
                rate = range_limit(fillInput, asset->fillInputMin, asset->fillInputMax);
                rate = (rate - asset->fillInputMin) / (asset->fillInputMax - asset->fillInputMin);
            }
            fill += asset->fillFlowRate * (rate * dt);

            if (flowOutput) {
                F32 params[4] = { rate };
                zEntEvent(this, flowOutput, eEventAnalogValue, params);
            }

            currentVolume = asset->volume;

            if (fill >= asset->volume) {
                F32 spillage = fill - currentVolume;
                spill += spillage;
                fill = currentVolume;
            }
            if (fillOutput) {
                F32 amt = fill / currentVolume;
                F32 params[4] = { amt };
                zEntEvent(this, fillOutput, eEventAnalogValue, params);
            }
        }
    }
}

U32 pourBarTexID = 0xD0E52711;

void zCMGPourWidget::Render()
{
    RwTexture* tex = (RwTexture*)xSTFindAsset(pourBarTexID);
    if (!tex)
        return;

    RwRaster* ras = tex->raster;

    F32 val = fill / currentVolume, bar_x = 0.1f * FB_XRES, bar_dx = 0.05f * FB_XRES, bar_y = 0.75f * FB_YRES, bar_w = 0.03f * FB_XRES, bar_h = -0.25f * FB_YRES;
    render_card(ras, bar_x, bar_y, bar_w, val * bar_h, 255);

    xDrawSetColor(g_WHITE);
    xDrawLine2D(bar_x - bar_dx, bar_y, bar_x + 3.0f * bar_dx, bar_y);
    xDrawLine2D(bar_x - bar_dx, bar_y + bar_h, bar_x + 3.0f * bar_dx, bar_y + bar_h);
}

void zCMGPourWidget::RenderAll()
{
    for (S32 i = 0; i < numPours; i++) {
        zCMGPourWidget* pour = pours[i];
        if (pour->baseFlags & k_XBASE_IS_ENABLED)
            pour->Render();
    }
}
