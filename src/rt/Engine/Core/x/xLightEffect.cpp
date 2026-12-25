#include "xCommon.h"
#include "xLightEffect.h"

#include "xLight.h"
#include "xPad.h"
#include "zBase.h"
#include "xGlobals.h"

bool xLightEffectIsValid(xBase* base)
{
    if (!base) {
        return false;
    }
    switch (base->baseType) {
    case eBaseTypeLightEffectFlicker:
    case eBaseTypeLightEffectStrobe:
        return true;
    default:
        return false;
    }
}

void xLightEffectFlicker::Init(xBase& data, xDynAsset& asset, size_t asset_size)
{
    xDynAssetValidate_L(48, asset, asset_size, xLightEffectFlickerAsset, "effect:Light Effect Flicker");

    xLightEffectFlicker* flickerEffect = (xLightEffectFlicker*)&data;
    new (flickerEffect) xLightEffectFlicker();

    xBaseInit(&data, &asset);
    flickerEffect->tasset = (xLightEffectFlickerAsset*)&asset;

#if DEBUG || RELEASE
    flickerEffect->InitDebugTweak();
#endif
}

#if DEBUG || RELEASE
void xLightEffectFlicker::InitDebugTweak()
{
    strcpy(effectName, xSceneID2Name((xScene*)xglobals->sceneCur, tasset->id));

    char name[128], buffer[128];
    sprintf(name, "Widgets|Light Effects|%s", effectName);
    xTWEAK_BRANCH(name, NULL, NULL, DTF_BUFFER);

    sprintf(buffer, "%s|Max Color Variation R", name);
    xTWEAK(buffer, &tasset->maxColorVariation.r, 0.0f, 1.0f, NULL, NULL, DTF_BUFFER);
    sprintf(buffer, "%s|Max Color Variation G", name);
    xTWEAK(buffer, &tasset->maxColorVariation.g, 0.0f, 1.0f, NULL, NULL, DTF_BUFFER);
    sprintf(buffer, "%s|Max Color Variation B", name);
    xTWEAK(buffer, &tasset->maxColorVariation.b, 0.0f, 1.0f, NULL, NULL, DTF_BUFFER);
    sprintf(buffer, "%s|Flicker Color Channels Together", name);
    xTWEAK_FLAG(buffer, &tasset->flags, 0x1, NULL, NULL, DTF_BUFFER);
    sprintf(buffer, "%s|Constant Flicker Time", name);
    xTWEAK(buffer, &tasset->flickerRate, 0.0f, 1000.0f, NULL, NULL, DTF_BUFFER);
    sprintf(buffer, "%s|Random Flicker Time", name);
    xTWEAK(buffer, &tasset->randomFlickerRate, 0.0f, 1000.0f, NULL, NULL, DTF_BUFFER);
    sprintf(buffer, "%s|Blend Time", name);
    xTWEAK(buffer, &tasset->blendTime, 0.0f, 1000.0f, NULL, NULL, DTF_BUFFER);
}
#endif

void xLightEffectFlicker::StartEffect(xLight& light, bool resetEffect)
{
    if (resetEffect) {
        xLightGetColor(&light, light.flickerData.initialColor);
        light.flickerData.time = 0.0f;
    }
    light.lightEffectRunning = true;
}

void xLightEffectFlicker::StopEffect(xLight& light, bool resetColor)
{
    light.lightEffectRunning = false;

    if (resetColor)
        xLightSetColor(&light, light.flickerData.initialColor, 0.0f);
}

void xLightEffectFlicker::UpdateEffect(xLight& light, F32 dt)
{
    xLightEffectFlickerData& flickerData = light.flickerData;

    flickerData.time -= dt;
    if (flickerData.time <= 0.0f) {
        flickerData.time = tasset->flickerRate + tasset->randomFlickerRate * xrand_GenRandFloat();

        xFColor newColor;
        newColor.a = 1.0f;
        if (tasset->flags & 0x1) {
            F32 randomNum = xrand_GenRandFloat();
            newColor.r = flickerData.initialColor.r * (1.0f - tasset->maxColorVariation.r * randomNum);
            newColor.g = flickerData.initialColor.g * (1.0f - tasset->maxColorVariation.g * randomNum);
            newColor.b = flickerData.initialColor.b * (1.0f - tasset->maxColorVariation.b * randomNum);
        } else {
            newColor.r = flickerData.initialColor.r * (1.0f - tasset->maxColorVariation.r * xrand_GenRandFloat());
            newColor.g = flickerData.initialColor.g * (1.0f - tasset->maxColorVariation.g * xrand_GenRandFloat());
            newColor.b = flickerData.initialColor.b * (1.0f - tasset->maxColorVariation.b * xrand_GenRandFloat());
        }

        F32 blendtime = MIN(tasset->blendTime, flickerData.time);
        xLightSetColor(&light, newColor, blendtime);
    }
}

void xLightEffectStrobe::Init(xBase& data, xDynAsset& asset, size_t asset_size)
{
    xDynAssetValidate_L(153, asset, asset_size, xLightEffectStrobeAsset, "effect:Light Effect Strobe");

    xLightEffectStrobe* strobeEffect = (xLightEffectStrobe*)&data;
    new (strobeEffect) xLightEffectStrobe();

    xBaseInit(&data, &asset);
    strobeEffect->tasset = (xLightEffectStrobeAsset*)&asset;
    strobeEffect->tasset->minColor.a = 1.0f;

#if DEBUG || RELEASE
    strobeEffect->InitDebugTweak();
#endif
}

#if DEBUG || RELEASE
void xLightEffectStrobe::InitDebugTweak()
{
    strcpy(effectName, xSceneID2Name((xScene*)xglobals->sceneCur, tasset->id));

    char name[128], buffer[128];
    sprintf(name, "Widgets|Light Effects|%s", effectName);
    xTWEAK_BRANCH(name, NULL, NULL, DTF_BUFFER);

    sprintf(buffer, "%s|Min Color R", name);
    xTWEAK(buffer, &tasset->minColor.r, 0.0f, 1.0f, NULL, NULL, DTF_BUFFER);
    sprintf(buffer, "%s|Min Color G", name);
    xTWEAK(buffer, &tasset->minColor.g, 0.0f, 1.0f, NULL, NULL, DTF_BUFFER);
    sprintf(buffer, "%s|Min Color B", name);
    xTWEAK(buffer, &tasset->minColor.b, 0.0f, 1.0f, NULL, NULL, DTF_BUFFER);
    sprintf(buffer, "%s|Fade Up Time", name);
    xTWEAK(buffer, &tasset->fadeUpTime, 0.0f, 1000.0f, NULL, NULL, DTF_BUFFER);
    sprintf(buffer, "%s|Fade Down Time", name);
    xTWEAK(buffer, &tasset->fadeDownTime, 0.0f, 1000.0f, NULL, NULL, DTF_BUFFER);
    sprintf(buffer, "%s|Constant Time At Max", name);
    xTWEAK(buffer, &tasset->timeMax, 0.0f, 1000.0f, NULL, NULL, DTF_BUFFER);
    sprintf(buffer, "%s|Constant Time At Min", name);
    xTWEAK(buffer, &tasset->timeMin, 0.0f, 1000.0f, NULL, NULL, DTF_BUFFER);
    sprintf(buffer, "%s|Random Time At Max", name);
    xTWEAK(buffer, &tasset->randomTimeMax, 0.0f, 1000.0f, NULL, NULL, DTF_BUFFER);
    sprintf(buffer, "%s|Random Time At Min", name);
    xTWEAK(buffer, &tasset->randomTimeMin, 0.0f, 1000.0f, NULL, NULL, DTF_BUFFER);
}
#endif

void xLightEffectStrobe::StartEffect(xLight& light, bool resetEffect)
{
    if (resetEffect) {
        xLightGetColor(&light, light.strobeData.maxColor);
        light.strobeData.time = 0.0f;
        light.strobeData.stage = k_XLIGHTSTROBE_STAGE_BRIGHT;
    }
    light.lightEffectRunning = true;
}

void xLightEffectStrobe::StopEffect(xLight& light, bool resetColor)
{
    light.lightEffectRunning = false;

    if (resetColor)
        xLightSetColor(&light, light.strobeData.maxColor, 0.0f);
}

void xLightEffectStrobe::UpdateEffect(xLight& light, F32 dt)
{
    xLightEffectStrobeData& strobeData = light.strobeData;

    strobeData.time -= dt;
    if (strobeData.time <= 0.0f)
        switch (strobeData.stage) {
        case k_XLIGHTSTROBE_STAGE_DIM:
            strobeData.stage = k_XLIGHTSTROBE_STAGE_BRIGHT;
            strobeData.time = tasset->fadeUpTime + tasset->timeMax + tasset->randomTimeMax * xrand_GenRandFloat();
            xLightSetColor(&light, strobeData.maxColor, tasset->fadeUpTime);
            break;
        case k_XLIGHTSTROBE_STAGE_BRIGHT:
            strobeData.stage = k_XLIGHTSTROBE_STAGE_DIM;
            strobeData.time = tasset->fadeDownTime + tasset->timeMin + tasset->randomTimeMin * xrand_GenRandFloat();
            xLightSetColor(&light, tasset->minColor, tasset->fadeDownTime);
            break;
        default:
            xFAIL_MSG_L(244, "Unknown Strobe Stage");
            break;
        }
}
