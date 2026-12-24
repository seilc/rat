#include "xCommon.h"
#include "zCombo.h"

#include "containers.h"
#include "xEnt.h"
#include "xHudText.h"
#include "xPad.h"
#include "xPtankPool.h"
#include "xTextAsset.h"
#include "zPlayerContainer.h"

#include "decomp.h"

zComboReward* comboReward; // UNUSED
static F32 comboMaxTime = 1.5f; // UNUSED (code from Incredibles GC, Incredibles PS2)
static F32 comboInputMult = 0.8f; // UNUSED (code from Incredibles GC, Incredibles PS2)
static xhud::text_widget::widget_chunk* comboHUD = NULL;
static F32 comboCounter; // UNUSED
static F32 comboMult; // UNUSED
static zComboType comboLastType; // UNUSED
static S32 comboLevel; // UNUSED
static F32 comboTimer; // UNUSED
static bool sComboIsPaused = false;

void zCombo_Add(F32 points, zComboType type)
{
    return;

    if (comboHUD) {
        if (type != eComboType_CrouchRoll || comboLastType != eComboType_CrouchRoll) {
            comboTimer = comboMaxTime;
            comboHUD->w.clear_motives();
            comboHUD->w.rc.a = 1.0f;
            comboHUD->w.enable();

            S32 rewardLevel = comboLevel;
            if (rewardLevel < 0) {
                rewardLevel = 0;
            }

            comboHUD->w.add_motive(xhud::motive(
                NULL, comboTimer, comboReward[rewardLevel].minScale, comboReward[rewardLevel].maxScale,
                255.0f * comboHUD->w.rc.a, 0.0f, xhud::scale_text_motive_update, xhud::scale_text_motive_reset));
            comboHUD->w.tb.font.color.a = 0;
            comboHUD->w.tb.font.shadowColor.a = 0;
        }

        if (type != comboLastType || type == eComboType_NonDecreasing) {
            comboMult = 1.0f;
        } else {
            comboMult *= comboInputMult;
        }

        comboLastType = type;
        comboCounter += comboMult * points;
    }
}

DECOMP_FORCEACTIVE(
    "NumCombos",
    "ComboTimer",
    "ComboDisplayTime",
    "ComboFadeDir",
    "leftright",
    "updown",
    DEBUG ? "zCombo.cpp" : 0,
    "Combo%02d",
    "HUD_TEXT_COMBOMESSAGE"
)

void zCombo_Paused()
{
    if (sComboIsPaused) {
        return;
    }
    sComboIsPaused = true;
    if (comboHUD) {
        comboHUD->w.set_text("");
        comboHUD->w.clear_motives();
    }
}

#if DEBUG || RELEASE
DECOMP_FORCEACTIVE(
    "zCombo.cpp",
    "comboReward[i].textAsset",
    "You need to get latest MNUI and in.ini",
    "Player|Combo|\2combo add points",
    "Player|Combo|\2comboInputMult",
    "Player|Combo|\2comboMaxTime",
    "Player|Combo|\3combo add type",
    "Player|Combo|Add Combo Point",
    "Go!",
    "Player|Combo|comboTimer",
    "Player|Combo|comboCounter",
    "Player|Combo|comboLevel",
    "Player|Combo|comboHitsNextLevel",
    "Player|Combo|\1comboCounterGraph|",
    "rewardLevel < comboNumRewards",
    "%s",
    "rewardLevel > -1"
)
#endif
