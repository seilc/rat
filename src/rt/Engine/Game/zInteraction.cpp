#include "xCommon.h"
#include "zInteraction.h"

#include "xAnim.h"
#include "xCutscene.h"
#include "xDebugTweak.h"
#include "xEnt.h"
#include "xEntMotion.h"
#include "xFX.h"
#include "xFXHighDynamicRange.h"
#include "xFont.h"
#include "xGrid.h"
#include "xGroup.h"
#include "xHud.h"
#include "xLight.h"
#include "xMemory.h"
#include "xRenderState.h"
#include "xScene.h"
#include "xSpacePartitionTree.h"
#include "xString.h"
#include "xstransvc.h"
#include "zCommonPlayer.h"
#include "zEntSimpleObj.h"
#include "zEntTrigger.h"
#include "zEvent.h"
#include "zGlobals.h"
#include "zHeistInteractionObject.h"
#include "zHeistLookoutPoint.h"
#include "zReticle.h"
#include "zScene.h"
#include "zSparkEmitter.h"
#include "zSurfAsset.h"

#include <string.h>

namespace {
    F32 sAlphaUpRate = 1.0f;
    F32 sAlphaDownRate = 2.0f;
    F32 sMaxDrawDist2 = xsqr(10.0f);
    F32 sMinDrawAlpha = 0.5f;
    F32 sMaxDrawAlpha = 0.6f;
    F32 sLogoAngle;
    S32 sLiftBoneIndex = 18;
    xVec3 sLiftBoneOffset = { 0.0f, 0.0f, 0.0f };
    F32 sLiftMoveBack = 0.75f;
    F32 sLaunchMaxDist2 = xsqr(1.5f);
    F32 sLaunchHalfYawRange = 1.1f * M_PI;
    F32 sLaunchFlipLength = 0.5f;
    F32 sLaunchThresholdY = 0.5f;
    F32 sLaunchReelInBeginPull = 1.0f;
    F32 sLaunchReelInBeginBounce;
    F32 sLaunchFlingBegin = 2.6f;
    xTWEAKABLE F32 sLaunchBlurLife = 0.05f;
    xTWEAKABLE F32 sLaunchBlurAlpha = 0.2f;
    xTWEAKABLE F32 sLaunchBlurFadeInTime = 0.1f;
    xTWEAKABLE F32 sLaunchBlurFadeOutTime = 0.1f;
    xTWEAKABLE F32 sLaunchBlurRadius = 1.0f;
    xTWEAKABLE S32 sLaunchBlurMaxCardRenders = 32;
    xTWEAKABLE F32 sLaunchBlurColorRed = 1.5f;
    xTWEAKABLE F32 sLaunchBlurColorGreen = 1.5f;
    xTWEAKABLE F32 sLaunchBlurColorBlue = 1.5f;
    xTWEAKABLE F32 sLaunchBlurColorAlpha = 1.0f;
    xTWEAKABLE F32 sLaunchBlurCardDist = 0.075f;
    xTWEAKABLE F32 sLaunchBlurZbias = 500.0f;
} // namespace

void zInteraction_SceneInit(zScene* zsc)
{
#if DEBUG || RELEASE
    zInteraction_AddTweaks();
#endif

    zLaunch_SceneInit(zsc);
}

void zInteraction_SceneReset(zScene* zsc)
{
    zSwitchLever::SceneReset(zsc);
    zLaunch_SceneReset(zsc);
}

void zInteraction_Update(F32 dt)
{
    S32 count;
    sLogoAngle = zReticle_RotateSwirl(sLogoAngle, dt);

    zScene* zsc = globals.sceneCur;

    count = zsc->baseCount[eBaseTypeSwitchLever];
    zSwitchLever* switchList = (zSwitchLever*)zsc->baseList[eBaseTypeSwitchLever];
    for (S32 i = 0; i < count; i++) {
        switchList[i].Update(dt);
    }

    count = zsc->baseCount[eBaseTypeHeistLookoutPoint];
    zHeistLookoutPoint* lookoutList = (zHeistLookoutPoint*)zsc->baseList[eBaseTypeHeistLookoutPoint];
    for (S32 i = 0; i < count; i++) {
        lookoutList[i].Update(dt);
    }

    count = zsc->baseCount[eBaseTypeDistractionPoint];
    zHeistDistractionObject* distractList = (zHeistDistractionObject*)zsc->baseList[eBaseTypeDistractionPoint];
    for (S32 i = 0; i < count; i++) {
        distractList[i].Update(dt);
    }

    zHeistLookoutPoint::UpdateHeistManager(dt);

    count = zsc->baseCount[eBaseTypeLaunch];
    zLaunch* launchList = (zLaunch*)zsc->baseList[eBaseTypeLaunch];
    for (S32 i = 0; i < count; i++) {
        launchList[i].Update(dt);
    }
}

void zInteraction_Render()
{
    S32 count;
    zScene* zsc = globals.sceneCur;

    bool wasBright = xFXHighDynamicRangeIsBright();
    xFXHighDynamicRangeBrighten(true, false);

    xRenderStateSetAlphaDiscard(1);

    count = zsc->baseCount[eBaseTypeSwitchLever];
    zSwitchLever* switchList = (zSwitchLever*)zsc->baseList[eBaseTypeSwitchLever];
    for (S32 i = 0; i < count; i++) {
        switchList[i].Render();
    }

    count = zsc->baseCount[eBaseTypeHeistLookoutPoint];
    zHeistLookoutPoint* lookoutList = (zHeistLookoutPoint*)zsc->baseList[eBaseTypeHeistLookoutPoint];
    for (S32 i = 0; i < count; i++) {
        lookoutList[i].Render();
    }

    count = zsc->baseCount[eBaseTypeDistractionPoint];
    zHeistDistractionObject* distractList = (zHeistDistractionObject*)zsc->baseList[eBaseTypeDistractionPoint];
    for (S32 i = 0; i < count; i++) {
        distractList[i].Render();
    }

    count = zsc->baseCount[eBaseTypeLaunch];
    zLaunch* launchList = (zLaunch*)zsc->baseList[eBaseTypeLaunch];
    for (S32 i = 0; i < count; i++) {
        launchList[i].Render();
    }

    xFXHighDynamicRangeBrighten(wasBright, false);

    xRenderStateResetAlphaDiscard();
}

#if DEBUG || RELEASE
void zInteraction_AddTweaks()
{
    xTWEAK("Player|Interaction|Lift|Bone Index", &sLiftBoneIndex, 1, 62, NULL, NULL, 0);
    xTWEAK_VEC3("Player|Interaction|Lift|Bone Offset|", &sLiftBoneOffset, NULL, NULL, 0);
    xTWEAK("Player|Interaction|Lift|MoveBack", &sLiftMoveBack, 0.0f, 10.0f, NULL, NULL, 0);
    xTWEAK("Player|Interaction|Launch|MaxDist2", &sLaunchMaxDist2, 0.0f, 1e9f, NULL, NULL, 0);
    xTWEAK("Player|Interaction|Launch|HalfYawRange", &sLaunchHalfYawRange, 0.0f, 1e9f, NULL, NULL, 0);
    xTWEAK("Player|Interaction|Launch|FlipLength", &sLaunchFlipLength, 0.0f, 1e9f, NULL, NULL, 0);
    xTWEAK("Player|Interaction|Launch|ThresholdY", &sLaunchThresholdY, -1e9f, 1e9f, NULL, NULL, 0);
    xTWEAK("Player|Interaction|Launch|Pull|ReelInBegin", &sLaunchReelInBeginPull, 0.0f, 1e9f, NULL, NULL, 0);
    xTWEAK("Player|Interaction|Launch|Bounce|ReelInBegin", &sLaunchReelInBeginBounce, 0.0f, 1e9f, NULL, NULL, 0);
    xTWEAK("Player|Interaction|Launch|FlingBegin", &sLaunchFlingBegin, 0.0f, 1e9f, NULL, NULL, 0);
    xTWEAK("Player|Interaction|Launch|Blur|Life", &sLaunchBlurLife, 0.0f, 1e9f, NULL, NULL, 0);
    xTWEAK("Player|Interaction|Launch|Blur|Alpha", &sLaunchBlurAlpha, 0.0f, 1e9f, NULL, NULL, 0);
    xTWEAK("Player|Interaction|Launch|Blur|FadeInTime", &sLaunchBlurFadeInTime, 0.0f, 1e9f, NULL, NULL, 0);
    xTWEAK("Player|Interaction|Launch|Blur|FadeOutTime", &sLaunchBlurFadeOutTime, 0.0f, 1e9f, NULL, NULL, 0);
    xTWEAK("Player|Interaction|Launch|Blur|Radius", &sLaunchBlurRadius, 0.0f, 1e9f, NULL, NULL, 0);
    xTWEAK("Player|Interaction|Launch|Blur|MaxCardRenders", &sLaunchBlurMaxCardRenders, 0, 32, NULL, NULL, 0);
    xTWEAK("Player|Interaction|Launch|Blur|ColorRed", &sLaunchBlurColorRed, 0.0f, 1e9f, NULL, NULL, 0);
    xTWEAK("Player|Interaction|Launch|Blur|ColorGreen", &sLaunchBlurColorGreen, 0.0f, 1e9f, NULL, NULL, 0);
    xTWEAK("Player|Interaction|Launch|Blur|ColorBlue", &sLaunchBlurColorBlue, 0.0f, 1e9f, NULL, NULL, 0);
    xTWEAK("Player|Interaction|Launch|Blur|ColorAlpha", &sLaunchBlurColorAlpha, 0.0f, 1e9f, NULL, NULL, 0);
    xTWEAK("Player|Interaction|Launch|Blur|CardDist", &sLaunchBlurCardDist, 0.01f, 1e9f, NULL, NULL, 0);
    xTWEAK("Player|Interaction|Launch|Blur|Zbias", &sLaunchBlurZbias, 0.0f, 1e9f, NULL, NULL, 0);
}
#endif

zInteraction::zInteraction(zInteractionAsset* theAsset)
{
    asset = theAsset;
    xBaseInit(this, asset);
}

void zInteraction::Reset()
{
    interactingPlayer = NULL;
    activated = asset->initiallyActive;
    available = asset->initiallyAvailable;
}

void zInteraction::Stop()
{
    if (interactingPlayer) {
        interactingPlayer->StopInteraction(this);
        interactingPlayer = NULL;
    }
}

zTriggerInteraction::zTriggerInteraction(zTriggerInteractionAsset* theAsset) : zInteraction(theAsset)
{
    xASSERT_FMT_L(277, theAsset->triggerID, "The interaction \"%s\" doesn't have a trigger specified", xSceneID2Name(xglobals->sceneCur, theAsset->id));
    trigger = (zEntTrigger*)zSceneFindObject(theAsset->triggerID);
    xASSERT_FMT_L(279, trigger, "The interaction \"%s\" can't find its trigger (ID=0x%08x)", xSceneID2Name(xglobals->sceneCur, theAsset->id), theAsset->triggerID);
    xASSERT_FMT_L(281, ((xTriggerAsset*)(((U8*)trigger->asset) + sizeof(xEntAsset)))->flags & eInteractionVolume, "The interaction \"%s\" trigger \"%s\" is not an interaction volume. Please change it", xSceneID2Name(xglobals->sceneCur, theAsset->id), xSceneID2Name(xglobals->sceneCur, theAsset->triggerID));
}

void zTriggerInteraction::Reset()
{
    zInteraction::Reset();
    logoAlpha = 0.0f;
}

void zTriggerInteraction::Render()
{
    const xMat4x3& triggerMat = trigger->frame->mat;
    xASSERT_FMT_L(293, triggerMat.up.dot( xVec3::m_UnitAxisY ) >= 0.9995f, "The y axis must point up for the interaction trigger %s\n", xSceneID2Name(xglobals->sceneCur, trigger->id));

    xMat4x3 mat;
    mat.at = triggerMat.up;
    mat.right = triggerMat.right;
    mat.up = triggerMat.at;

    mat.flags = triggerMat.flags;

    if (trigger->subType == eEntTriggerTypeBox) {
        mat.pos = trigger->frame->mat.pos;
        mat.pos.y += 0.1f + trigger->triggerBox.lower.y;
    }
    else if (trigger->subType == eEntTriggerTypeSphere) {
        xTriggerAsset* tasset = (xTriggerAsset*)(((U8*)trigger->asset) + sizeof(xEntAsset));
        mat.pos = tasset->p[0];
    } else {
        xFAIL_MSG_L(315, "Unsupported trigger type");
    }

    bool wasBright = xFXHighDynamicRangeIsBright();
    xFXHighDynamicRangeBrighten(true, false);
    xFXHighDynamicRangeSetGlowClamp(2, false);

    zIcon_Render(mat, logoAlpha, type);

    xFXHighDynamicRangeBrighten(wasBright, false);
    xFXHighDynamicRangeResetGlowClamp();
}

bool zTriggerInteraction::CheckTrigger(zCommonPlayer* player)
{
    if (!xEntIsEnabled(trigger)) {
        return false;
    }

    xVec3 playerPos;
    xBoundGetCenter(&player->bound, &playerPos);

    switch (trigger->subType) {
    case eEntTriggerTypeBox:
    {
        xVec3 pos;
        xMat4x3ToLocal(&pos, &trigger->frame->mat, &playerPos);
        return xPointInBox(&trigger->triggerBox, &pos) != 0;
    }
    case eEntTriggerTypeSphere:
    {
        xTriggerAsset* tasset = (xTriggerAsset*)(((U8*)trigger->asset) + sizeof(xEntAsset));
        const xVec3& center = tasset->p[0];
        F32 radius = tasset->p[1].x;

        return center.Distance2(playerPos) <= xsqr(radius);
    }
    default:
        xASSERT_FMT_L(357, false, "Unsupported trigger type for interaction %s trigger %s", xSceneID2Name(xglobals->sceneCur, id), xSceneID2Name(xglobals->sceneCur, trigger->id));
        return false;
    }
}

bool zTriggerInteraction::StartInteracting(zCommonPlayer* player)
{
    if (!activated || !available) {
        return false;
    }

    xASSERT_FMT_L(369, !interactingPlayer, "Sorry, you can't start an interaction when you are already interacting ");
    if (CheckTrigger(player)) {
        if (player->GetPlayerInput().pressed.contextMove) {
            Start(player);
            return true;
        }
    }

    return false;
}

// UNUSED: needed to match (speculative code)
void zTriggerInteraction::Update(F32 dt)
{
    logoAlpha = zIcon_GetNewAlpha(logoAlpha, dt, trigger->frame->mat.pos, activated && !interactingPlayer, 40.0f);
    if (!available) {
        logoAlpha *= 0.8f;
    }
}

namespace {
    xTWEAKABLE xFColor LIGHT_OFF_COLOR = { 1.0f, 0.0f, 0.0f, 1.0f };
    xTWEAKABLE xFColor LIGHT_ON_COLOR = { 0.0f, 1.0f, 0.0f, 1.0f };
    xTWEAKABLE F32 SWITCH_COMPLETE_PERCENT = 0.7f;

    struct SwitchObject : xEnt
    {
        zSwitchLever* lever;
    };

    void SetupEnt(xEnt* ent, zSwitchLeverAsset* asset)
    {
        static xEntAsset fakeAsset;
        xMemorySetV32A32(&fakeAsset, 0, sizeof(fakeAsset));
        fakeAsset.id = xStrHashCat(asset->id, "Ent");
        fakeAsset.baseType = eBaseTypeSwitchObject;
        fakeAsset.baseFlags = k_XBASE_IS_ENABLED | k_XBASE_IS_VISIBLE_IN_CUTSCENES;
        fakeAsset.flags = k_XENT_IS_VISIBLE | k_XENT_NO_SHADOW;
        fakeAsset.redMult = 1.0f;
        fakeAsset.greenMult = 1.0f;
        fakeAsset.blueMult = 1.0f;
        fakeAsset.scale.assign(1.0f);
        fakeAsset.seeThru = 1.0f;
        fakeAsset.modelInfoID = asset->modelID;

        xEntInit(ent, &fakeAsset);
        ent->miscflags |= 0x40;
        zEntParseModelInfo(ent, asset->modelID);
        xEntSetup(ent);
        ent->collType = k_XENT_COLLTYPE_STAT;
        ent->collLev = k_XENT_COLLLEV_MODEL;

        ent->bound.type = k_XBOUNDTYPE_OBB;
        ent->bound.mat = (xMat4x3*)ent->model->Mat;
        xEntInitForType(ent);
    }

    U32 SwitchingOnCheck(xAnimTransition*, xAnimSingle*, void* object)
    {
        return ((SwitchObject*)object)->lever->GetState() == eSwitchLeverSwitchingOn;
    }

    U32 SwitchingOffCheck(xAnimTransition*, xAnimSingle*, void* object)
    {
        return ((SwitchObject*)object)->lever->GetState() == eSwitchLeverSwitchingOff;
    }

    U32 SwitchedOffCB(xAnimTransition*, xAnimSingle*, void* object)
    {
        ((SwitchObject*)object)->lever->SwitchedOff();
        return 0;
    }

    U32 SwitchedOnCB(xAnimTransition*, xAnimSingle*, void* object)
    {
        ((SwitchObject*)object)->lever->SwitchedOn();
        return 0;
    }

    U32 SwitchChangeCB(xAnimTransition* tran, xAnimSingle* anim, void* object)
    {
        ((SwitchObject*)object)->lever->SwitchChangeCB(tran, anim);
        return 0;
    }

    void AddAnim(xAnimTable* table, const char* stateName, U32 assetID, U32 animID)
    {
        animID = xStrHashCat(animID, ".anm");
        xASSERT_FMT_L(470, animID, "The SwitchLever \"%s\"  doesn't have an %s animation specified", xSceneID2Name(xglobals->sceneCur, assetID), stateName);
        void* buffer = xSTFindAsset(animID);
        xASSERT_FMT_L(472, buffer, "The SwitchLever \"%s\"  cannot find it's %s animation (ID=0x%08x)", xSceneID2Name(xglobals->sceneCur, assetID), stateName, animID);

        xAnimFile* afile = xAnimFileNew(buffer, "");
        xASSERT_L(475, afile);
        xAnimTableAddFile(table, afile, stateName);
    }

    void SetupAnimTable(xEnt* ent, zSwitchLeverAsset* asset)
    {
        xAnimTransition* tran = NULL;
        xAnimTable* table = xAnimTableNew("SwitchLever");
        xASSERT_L(483, table);

        xAnimTableNewState(table, "OffIdle", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, xAnimDefaultBeforeEnter);
        xAnimTableNewState(table, "OnIdle", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, xAnimDefaultBeforeEnter);
        xAnimTableNewState(table, "SwitchingOff", AnimState_EndTransition, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, xAnimDefaultBeforeEnter);
        xAnimTableNewState(table, "SwitchingOn", AnimState_EndTransition, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, xAnimDefaultBeforeEnter);

        xAnimTableNewTransition(table, "SwitchingOff", "OffIdle", NULL, SwitchedOffCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1, 0, 0.0f);
        xAnimTableNewTransition(table, "SwitchingOn", "OnIdle", NULL, SwitchedOnCB, AnimTransition_Default, 0, 0.0f, 0.0f, 1, 0, 0.0f);
        xAnimTableNewTransition(table, "OnIdle", "SwitchingOff", SwitchingOffCheck, NULL, 0, 0, 0.0f, 0.0f, 1, 0, 0.1f);
        xAnimTableNewTransition(table, "OffIdle", "SwitchingOn", SwitchingOnCheck, NULL, 0, 0, 0.0f, 0.0f, 1, 0, 0.1f);
        xAnimTableNewTransition(table, "SwitchingOff", "SwitchingOn", SwitchingOnCheck, SwitchChangeCB, 0, 0, 0.0f, 0.0f, 1, 0, 0.1f);
        xAnimTableNewTransition(table, "SwitchingOn", "SwitchingOff", SwitchingOffCheck, SwitchChangeCB, 0, 0, 0.0f, 0.0f, 1, 0, 0.1f);

        AddAnim(table, "OffIdle", asset->id, asset->offIdleAnimID);
        AddAnim(table, "OnIdle", asset->id, asset->onIdleAnimID);
        AddAnim(table, "SwitchingOff", asset->id, asset->switchOffAnimID);
        AddAnim(table, "SwitchingOn", asset->id, asset->switchOnAnimID);

        xAnimPoolAlloc(&globals.sceneCur->mempool, ent, table, ent->model);

        xASSERT_L(508, ent->model->Anim);
    }
} // namespace

void zSwitchLever::Init(xBase& data, xDynAsset& asset, size_t asset_size)
{
    xDynAssetValidate_L(514, asset, asset_size, zSwitchLeverAsset, "interaction:SwitchLever");
    new (&data) zSwitchLever((zSwitchLeverAsset*)&asset);
}

zSwitchLever::zSwitchLever(zSwitchLeverAsset* theAsset) : zTriggerInteraction(theAsset)
{
    eventFunc = EventCB;
    type = eInteractionTypeSwitchLever;

    if (linkCount)
        link = (xLinkAsset*)(GetAsset() + 1);
    else
        link = NULL;

    SwitchObject* switchObject = (SwitchObject*)xMEMALLOC_L(sizeof(SwitchObject), 0, eMemMgrTag_SwitchLever, 0, 529);
    switchObject->lever = this;
    object = switchObject;
    SetupEnt(object, GetAsset());
    SetupAnimTable(object, GetAsset());

    playerLocation.loc = GetAsset()->location;
    playerLocation.yaw = RAD2DEG(GetAsset()->yaw);
    playerLocation.pitch = 0.0f;
    playerLocation.roll = 0.0f;

    light = NULL;
    if (GetAsset()->lightID) {
        light = (xLight*)zSceneFindObject(GetAsset()->lightID);
        xASSERT_FMT_L(546, light, "The switch lever interaction can't find its light (ID=0x%08x)", GetAsset()->lightID);
    }

    if (GetAsset()->sparkOffID) {
        sparksOff = zSceneFindObject(GetAsset()->sparkOffID);
        xASSERT_FMT_L(552, sparksOff, "The switch lever interaction can't find its sparksOff (ID=0x%08x)", GetAsset()->sparkOffID);
    }

    if (GetAsset()->sparkOnID) {
        sparksOn = zSceneFindObject(GetAsset()->sparkOnID);
        xASSERT_FMT_L(557, sparksOn, "The switch lever interaction can't find its sparksOn (ID=0x%08x)", GetAsset()->sparkOnID);
    }

    Reset();
}

void zSwitchLever::SwitchedOn()
{
    state = eSwitchLeverOn;
    if (light) {
        xLightSetColor(light, LIGHT_ON_COLOR, 0.0f);
    }

    if (sparksOn) {
        if (sparksOn->baseType == eBaseTypeGroup) {
            xGroup* sparkGroup = (xGroup*)sparksOn;
            U32 count = xGroupGetCount(sparkGroup);
            xASSERT_FMT_L(577, count, "The switch lever interaction spark group (ID=0x%08x) is empty", sparksOn->id);

            while (count) {
                count--;
                zSparkEmitter* sparkPtr = (zSparkEmitter*)xGroupGetItemPtr(sparkGroup, count);
                xASSERT_FMT_L(583, sparkPtr->baseType == eBaseTypeSparkEmitter, "The switch lever interaction spark group (ID=0x%08x) contains a widget that isn't a spark emitter (ID=0x%08x)", sparksOn->id, sparkPtr->id);

                sparkPtr->EmitOnce(object);
            }
        } else {
            zSparkEmitter* sparkPtr = (zSparkEmitter*)sparksOn;
            sparkPtr->EmitOnce(object);
        }
    }

    zEntEvent(this, eEventLeverSwitchTurnedOn);
    interactingPlayer = NULL;
}

void zSwitchLever::SwitchedOff()
{
    state = eSwitchLeverOff;
    if (light) {
        xLightSetColor(light, LIGHT_OFF_COLOR, 0.0f);
    }

    if (sparksOff) {
        if (sparksOff->baseType == eBaseTypeGroup) {
            xGroup* sparkGroup = (xGroup*)sparksOff;
            U32 count = xGroupGetCount(sparkGroup);
            // BUG: prints sparksOn's ID, not sparksOff's
            xASSERT_FMT_L(613, count, "The switch lever interaction spark group (ID=0x%08x) is empty", sparksOn->id);

            while (count) {
                count--;
                zSparkEmitter* sparkPtr = (zSparkEmitter*)xGroupGetItemPtr(sparkGroup, count);
                xASSERT_FMT_L(619, sparkPtr->baseType == eBaseTypeSparkEmitter, "The switch lever interaction spark group (ID=0x%08x) contains a widget that isn't a spark emitter (ID=0x%08x)", sparksOff->id, sparkPtr->id);

                sparkPtr->EmitOnce(object);
            }
        } else {
            zSparkEmitter* sparkPtr = (zSparkEmitter*)sparksOff;
            sparkPtr->EmitOnce(object);
        }
    }

    zEntEvent(this, eEventLeverSwitchTurnedOff);
    interactingPlayer = NULL;
}

void zSwitchLever::SwitchChangeCB(xAnimTransition*, xAnimSingle* anim)
{
    anim->Time = anim->State->Data->Duration * (1.0f - animPercent);
}

void zSwitchLever::Reset()
{
    zTriggerInteraction::Reset();

    lockedEntity = NULL;

    xVec3 ang = { GetAsset()->yaw, 0.0f, 0.0f };
    xEntReset(object, GetAsset()->location, ang);

    if (GetAsset()->initiallyOn) {
        SwitchedOn();
        xAnimPlaySetState(object->model->Anim->Single, xAnimTableGetState(object->model->Anim->Table, "OnIdle"));
    } else {
        SwitchedOff();
        xAnimPlaySetState(object->model->Anim->Single, xAnimTableGetState(object->model->Anim->Table, "OffIdle"));
    }

    Activate(GetAsset()->initiallyActive);

    collisionTempOffTimer = 0.0f;
}

void zSwitchLever::CollisionOn()
{
    object->collType = k_XENT_COLLTYPE_STAT;
    object->chkby |= k_XENT_COLLTYPE_NPC | k_XENT_COLLTYPE_PC;

    xGridRemove(&object->gridb);
    xEntDefaultBoundUpdate(object, (xVec3*)&object->model->Mat->pos);
}

void zSwitchLever::CollisionOff()
{
    object->collType = k_XENT_COLLTYPE_NONE;
    object->chkby = k_XENT_COLLTYPE_NONE;
    xEntDefaultBoundUpdate(object, (xVec3*)&object->model->Mat->pos);
}

void zSwitchLever::EventCB(xBase*, U32 toEvent, const F32*, xBase*, U32)
{
    switch (toEvent) {
    case eEventDeactivate:
    case eEventActivate:
        Activate(toEvent == eEventActivate);
        break;

    case eEventAvailable:
        available = true;
        break;

    case eEventUnavailable:
        available = false;
        break;

    case eEventStop:
        Stop();
        break;

    case eEventOn:
        if (activated && state == eSwitchLeverOff) {
            state = eSwitchLeverSwitchingOn;
        }
        break;

    case eEventOff:
        if (activated && state == eSwitchLeverOn) {
            state = eSwitchLeverSwitchingOff;
        }
        break;

    case eEventDebugReset:
        Reset();
        break;

    case eEventVisible:
    case eEventFastVisible:
        xEntShow(object);
        break;

    case eEventInvisible:
    case eEventFastInvisible:
        xEntHide(object);
        break;

    case eEventCollision_Visible_On:
        xEntShow(object);

    case eEventCollisionOn:
        CollisionOn();
        break;

    case eEventCollisionReset:
        CollisionOn();
        break;

    case eEventCollision_Visible_Off:
        xEntHide(object);

    case eEventCollisionOff:
        CollisionOff();
        collisionTempOffTimer = 0.0f;
        break;
    }
}

void zSwitchLever::Activate(bool active)
{
    activated = active;
    if (light && ((light->flags & f_XLIGHT_ON) != 0) != activated) {
        xLightOn(light, activated, 0.0f);
    }

    collisionTempOffTimer = 1.3f;
    CollisionOff();
}

void zSwitchLever::EventCB(xBase* from, xBase* to, U32 toEvent, const F32* toParam, xBase* toParamWidget,
                           U32 toParamWidgetID)
{
    ((zSwitchLever*)to)->EventCB(from, toEvent, toParam, toParamWidget, toParamWidgetID);
}

void zSwitchLever::SceneReset(zScene* zsc)
{
    S32 count = zsc->baseCount[eBaseTypeSwitchLever];
    zSwitchLever* switchList = (zSwitchLever*)zsc->baseList[eBaseTypeSwitchLever];
    for (S32 i = 0; i < count; i++) {
        switchList[i].Reset();
    }
}

void zSwitchLever::Start(zCommonPlayer* thePlayer)
{
    if (thePlayer->GotoInteraction(this, &playerLocation)) {
        interactingPlayer = thePlayer;
    }
}

void zSwitchLever::Stop()
{
    if (Switching()) {
        const xAnimSingle* single = object->model->Anim->Single;
        animPercent = single->Time / single->State->Data->Duration;
        if (animPercent < SWITCH_COMPLETE_PERCENT) {
            state = (state == eSwitchLeverSwitchingOn) ? eSwitchLeverSwitchingOff : eSwitchLeverSwitchingOn;
        }
    }

    zInteraction::Stop();
}

void zSwitchLever::Update(F32 dt)
{
    logoAlpha = zIcon_GetNewAlpha(logoAlpha, dt, trigger->frame->mat.pos,
                                  activated && !Switching() && !interactingPlayer && !lockedEntity, 40.0f);
    if (!available) {
        logoAlpha *= 0.8f;
    }

    if (Available()) {
        for (S32 i = 0; i < CURPLAYERS.size() && !interactingPlayer; i++) {
            StartInteracting((zCommonPlayer*)CURPLAYERS[i]);
        }
    }

    object->update(object, globals.sceneCur, dt);

    if (collisionTempOffTimer > 0.0f) {
        collisionTempOffTimer -= dt;
        if (collisionTempOffTimer < 0.0f) {
            CollisionOn();
        }
    }
}

void zSwitchLever::Render()
{
    zTriggerInteraction::Render();
    object->render(object);
}

void zSwitchLever::Ready()
{
    if (state == eSwitchLeverOff) {
        state = eSwitchLeverSwitchingOn;
    } else {
        state = eSwitchLeverSwitchingOff;
    }
}

bool zSwitchLever::Available()
{
    return activated && available && !Switching() && !interactingPlayer && !lockedEntity;
}

// UNUSED: needed to match (code from RotU GC)
void zSwitchLever::Unlock(xEnt* ent)
{
    xASSERT_FMT(lockedEntity == ent, "The wrong entity is trying to unlock this switch");
    lockedEntity = NULL;
}

void zLaunch::SceneInit()
{
    xEnt* ent = GetObject();
    xASSERT_FMT_L(901, ent != NULL, "Interaction %08X (%s) does not have a valid object", id, xSceneID2Name(xglobals->sceneCur, id));
    if (ent->baseType == eBaseTypeStatic) {
        zEntSimpleObj* simp = (zEntSimpleObj*)ent;
        simp->sflags |= 0x8;
        simp->move = zEntSimpleObj_CustomMove;
    }

    xVec3 disp;
    xVec3Sub(&disp, target, (xVec3*)&ent->model->Mat->pos);
    jumpYaw = xatan2(disp.x, disp.z);
}

void zLaunch_SceneInit(zScene* zsc)
{
    S32 count = zsc->baseCount[eBaseTypeLaunch];
    zLaunch* launchList = (zLaunch*)zsc->baseList[eBaseTypeLaunch];
    for (S32 i = 0; i < count; i++) {
        launchList[i].SceneInit();
    }
}

void zLaunch_SceneReset(zScene* zsc)
{
    S32 count = zsc->baseCount[eBaseTypeLaunch];
    zLaunch* launchList = (zLaunch*)zsc->baseList[eBaseTypeLaunch];
    for (S32 i = 0; i < count; i++) {
        zLaunch* launch = &launchList[i];
        // BUG: resets the first launch every time
        launchList->Reset();
    }
}

void zLaunch::Init(xBase& data, xDynAsset& asset, size_t asset_size)
{
    xDynAssetValidate_L(936, asset, asset_size, zLaunchAsset, "interaction:Launch");
    new (&data) zLaunch((zLaunchAsset*)&asset);
}

zLaunch::zLaunch(zLaunchAsset* theAsset) : zInteraction(theAsset)
{
    eventFunc = EventCB;
    type = eInteractionTypeLaunch;

    if (linkCount)
        link = (xLinkAsset*)(theAsset + 1);
    else
        link = NULL;

    xASSERT_FMT_L(952, theAsset->launchObject, "This launch interaction doesn't have an object specified");
    object = (xEnt*)zSceneFindObject(theAsset->launchObject);

    target = NULL;
    U32 size;
    void* obj = xSTFindAsset(theAsset->targetAsset, &size);
    if (obj) {
        PKRAssetTOCInfo assetInfo;
        xSTGetAssetInfo(theAsset->targetAsset, &assetInfo);
        if (assetInfo.typeref->typetag == 'MRKR') {
            target = (xVec3*)obj;
        }

        xDynAsset* da = (xDynAsset*)obj;
        if (da->type == xStrHash(location_asset::type_name())) {
            target = &((location_asset*)obj)->loc;
        }
    }

    xASSERT_FMT_L(972, target, "This launch object can't find the target");
    Reset();
}

void zLaunch::Reset()
{
    launchState = eLaunchStateReleased;
    zInteraction::Reset();
}

void zLaunch::StartBlur()
{
    if (sLaunchBlurLife <= 0.0f || sLaunchBlurAlpha <= 0.0f) {
        return;
    }

    if (!CURPLAYERS[0]->mblur_active()) {
        if (!CURPLAYERS[0]->mblur_activate(0.0f, 0.0f))
            return;
    }

    CURPLAYERS[0]->mblur_set_config(sLaunchBlurRadius, sLaunchBlurColorRed, sLaunchBlurColorGreen, sLaunchBlurColorBlue,
                                    sLaunchBlurColorAlpha, sLaunchBlurCardDist, sLaunchBlurZbias,
                                    sLaunchBlurMaxCardRenders);
    CURPLAYERS[0]->mblur_set_lifetime(sLaunchBlurLife, sLaunchBlurFadeInTime);
    CURPLAYERS[0]->mblur_set_alpha(sLaunchBlurAlpha, sLaunchBlurFadeInTime);
}

void zLaunch::StopBlur()
{
    if (sLaunchBlurLife <= 0.0f || sLaunchBlurAlpha <= 0.0f)
        return;

    if (CURPLAYERS[0]->mblur_active()) {
        CURPLAYERS[0]->mblur_set_lifetime(0.0f, sLaunchBlurFadeOutTime);
        CURPLAYERS[0]->mblur_set_alpha(0.0f, sLaunchBlurFadeOutTime);
    }

    CURPLAYERS[0]->mblur_set_default_config();
}

bool zLaunch::CheckPlayer(zCommonPlayer* player, F32& maxAlpha, F32& yaw, F32& yawDiff)
{
    F32 newAlpha = 0.0f;
    xVec3 disp;
    xVec3Sub(&disp, (xVec3*)&player->model->Mat->pos, (xVec3*)&object->model->Mat->pos);

    F32 len2 = xVec3Length2(&disp);
    yaw = xatan2(player->model->Mat->at.x, player->model->Mat->at.z);

    yawDiff = jumpYaw - yaw;
    if (yawDiff > M_PI)
        yawDiff -= 2.0f * M_PI;
    else if (yawDiff < -M_PI)
        yawDiff += 2.0f * M_PI;

    bool inRange = false;
    if (len2 < sLaunchMaxDist2) {
        if (yawDiff > -sLaunchHalfYawRange && yawDiff < sLaunchHalfYawRange) {
            newAlpha = sMaxDrawAlpha;
            inRange = true;
        } else {
            newAlpha = sMinDrawAlpha;
        }
    } else {
        newAlpha = sMinDrawAlpha * (len2 - sMaxDrawDist2) / (sLaunchMaxDist2 - sMaxDrawDist2);
    }

    if (newAlpha > maxAlpha) {
        maxAlpha = newAlpha;
    }

    return inRange && player->GetPlayerInput().pressed.contextMove && player->AllowInteraction(this);
}

void zLaunch::WindupGrab()
{
    xVec3Copy(&playerMat.pos, (xVec3*)&GetObject()->model->Mat->pos);
    xMat3x3RotY(&playerMat, GetJumpYaw());

    launchState = eLaunchStateWindupGrab;
}

void zLaunch::Update(F32 dt)
{
    zLaunchAsset* asset = GetAsset();

    xAnimSingle* playerSingle = interactingPlayer ? interactingPlayer->model->Anim->Single : NULL;

    F32 newAlpha = 0.0f;

    if (!IsInteractionable()) {
        currAlpha = 0.0f;
        launchState = eLaunchStateReleased;
    }
    else if (launchState == eLaunchStateReleased) {
        for (S32 i = 0; i < CURPLAYERS.size(); i++) {
            F32 yaw, yawDiff;
            if (CheckPlayer((zCommonPlayer*)CURPLAYERS[i], newAlpha, yaw, yawDiff)) {
                interactingPlayer = (zCommonPlayer*)CURPLAYERS[i];
                launchState = eLaunchStateIntro;
                interactingPlayer->currAction = this;
                initYaw = yaw;
                deltaYaw = yawDiff;
                xVec3Copy(&initPos, (xVec3*)&interactingPlayer->model->Mat->pos);
                xMat4x3Copy(&playerMat, (xMat4x3*)interactingPlayer->model->Mat);

                zEntEvent(this, eEventStart);
                break;
            }
        }
    }
    else if (launchState == eLaunchStateIntro) {
        F32 factor = playerSingle->Time / playerSingle->State->Data->Duration;
        F32 currYaw = initYaw + deltaYaw * factor;
        xVec3Sub(&playerMat.pos, (xVec3*)&object->model->Mat->pos, &initPos);
        xVec3SMulBy(&playerMat.pos, factor);
        xVec3AddTo(&playerMat.pos, &initPos);
        xMat3x3RotY(&playerMat, currYaw);
    }
    else if (launchState == eLaunchStateWindupGrab) {
        F32 reelInBegin;
        if (asset->launchType == xStrHash("pull")) {
            reelInBegin = sLaunchReelInBeginPull;
        } else {
            reelInBegin = sLaunchReelInBeginBounce;
        }
        if (playerSingle->Time > reelInBegin) {
            launchState = eLaunchStateWindupReelIn;
        }
    }
    else if (launchState == eLaunchStateWindupReelIn) {
        if (strcmp(playerSingle->State->Name, "ActionLaunchIdle01") == 0) {
            if (!((zPlayer*)interactingPlayer)->GetPlayerInput().on.contextMove) {
                launchState = eLaunchStateFlingBegin;

                zEntEvent(this, eEventSuccess);

                zEntEvent(this, eEventStartMoving);
            } else {
                launchState = eLaunchStateWindupFlingWait;

                zEntEvent(this, eEventSuccess);
            }
        } else {
            if (!((zPlayer*)interactingPlayer)->GetPlayerInput().on.contextMove) {
                launchState = eLaunchStateReleased;
            }
        }
    } else if (launchState == eLaunchStateWindupFlingWait) {
        if (!((zPlayer*)interactingPlayer)->GetPlayerInput().on.contextMove) {
            launchState = eLaunchStateFlingBegin;
            zEntEvent(this, eEventStartMoving);
            StartBlur();
        }
    }
    else if (launchState == eLaunchStateFlingBegin) {
    } else if (launchState == eLaunchStateFlungLift) {
        param += dt;
        if (param > path.minTime) {
            launchState = eLaunchStateFlungFall;

            zEntEvent(this, eEventArriveHalfway);
        }
    }
    else if (launchState == eLaunchStateFlungFall) {
        param += dt;
        if (param > path.maxTime) {
            launchState = eLaunchStateFlungLand;
            xVec3Copy(&playerMat.pos, target);

            zEntEvent(this, eEventStopMoving);
            StopBlur();
        }
    }

    F32 alphaDiff = newAlpha - currAlpha;
    F32 maxUp = sAlphaUpRate * dt;
    F32 maxDown = -sAlphaDownRate * dt;
    if (alphaDiff > maxUp) {
        alphaDiff = maxUp;
    } else if (alphaDiff < maxDown) {
        alphaDiff = maxDown;
    }

    currAlpha += alphaDiff;
    if (currAlpha < 0.0f)
        currAlpha = 0.0f;
    else if (currAlpha > 1.0f)
        currAlpha = 1.0f;

    if (launchState == eLaunchStateFlungLift || launchState == eLaunchStateFlungFall) {
        xParabolaEvalPos(&path, &playerMat.pos, param);
    }
}

void zLaunch::Render()
{
    if (currAlpha > EPSILON) {
        xMat4x3 mat;
        xVec3Copy(&mat.pos, (xVec3*)&object->model->Mat->pos);
        xVec3Copy(&mat.right, (xVec3*)&object->model->Mat->right);
        xVec3Copy(&mat.up, (xVec3*)&object->model->Mat->at);
        xVec3Inv(&mat.at, (xVec3*)&object->model->Mat->up);
        mat.pos.y += 0.01f;

        xColor color;
        color.a = 255.0f * currAlpha;

        zReticle_GetSwirlColor(&color);
        zReticle_RenderSwirl(&mat, sLogoAngle, color, color);
        mat.pos.y += 0.01f;
        zReticle_GetLetterColor(&color);
        zReticle_RenderLetter(&mat, color);
    }
}

void zLaunch::EarlyQuit()
{
    switch (launchState) {
    case eLaunchStateReleased:
        break;

    case eLaunchStateIntro:
    case eLaunchStateWindupGrab:
    case eLaunchStateWindupReelIn:
    case eLaunchStateWindupFlingWait:
    case eLaunchStateFlingBegin:
    case eLaunchStateFlungLand:
        launchState = eLaunchStateReleased;
        break;

    case eLaunchStateFlungLift:
    case eLaunchStateFlungFall:
        launchState = eLaunchStateReleased;
        xParabolaEvalVel(&path, &interactingPlayer->frame->vel, param);
        break;
    }

    StopBlur();
}

void zLaunch::GotoLiftState()
{
    zLaunchAsset* asset = GetAsset();
    launchState = eLaunchStateFlungLift;

    xVec3Copy(&path.initPos, (xVec3*)&interactingPlayer->model->Mat->pos);

    F32 peak = path.initPos.y;
    if (peak < target->y)
        peak = target->y;
    peak += asset->height;

    F32 peakTime = xsqrt(2.0f * (peak - path.initPos.y) / asset->gravity);
    F32 fallTime = xsqrt(2.0f * (peak - target->y) / asset->gravity);

    path.initVel.y = asset->gravity * peakTime;
    F32 airTime = peakTime + fallTime;
    path.initVel.x = (target->x - path.initPos.x) / airTime;
    path.initVel.z = (target->z - path.initPos.z) / airTime;
    path.gravity = asset->gravity;
    path.minTime = peakTime - 0.5f * sLaunchFlipLength;
    path.maxTime = airTime;

    param = globals.update_dt;
    xParabolaEvalPos(&path, &playerMat.pos, param);
}

void zLaunch::EventCB(xBase* from, xBase* to, U32 toEvent, const F32* toParam, xBase* toParamWidget,
                      U32 toParamWidgetID)
{
    xASSERT_L(1360, to);

    zLaunch* launch = (zLaunch*)to;

    xASSERT_L(1364, launch->baseType == eBaseTypeLaunch);
    launch->EventCB(from, toEvent, toParam, toParamWidget, toParamWidgetID);
}

void zLaunch::EventCB(xBase*, U32 toEvent, const F32*, xBase*, U32)
{
    zLaunchAsset* asset = GetAsset();

    switch (toEvent) {
    case eEventActivate:
        activated = true;
        break;

    case eEventDeactivate:
        activated = false;
        break;

    case eEventAvailable:
        available = true;
        break;

    case eEventUnavailable:
        available = false;
        break;

    case eEventStop:
        EarlyQuit();
        break;
    }
}

namespace {
    U32 zLaunch_PlayGrab(xAnimTransition*, xAnimSingle*, void* object)
    {
        for (S32 i = 0; i < CURPLAYERS.size(); i++) {
            zCommonPlayer* commonPlayer = (zCommonPlayer*)CURPLAYERS[i];

            xAnimSingle* single = commonPlayer->model->Anim->Single;
            if (strcmp(single->State->Name, "ActionLaunchGrab01") == 0 && commonPlayer->currAction &&
                commonPlayer->currAction->GetObject() == object) {
                return 1;
            }
        }
        return 0;
    }

    U32 zLaunch_PlayLaunch(xAnimTransition*, xAnimSingle*, void* object)
    {
        for (S32 i = 0; i < CURPLAYERS.size(); i++) {
            zCommonPlayer* commonPlayer = (zCommonPlayer*)CURPLAYERS[i];
            if (commonPlayer->currAction && commonPlayer->currAction->GetType() == eInteractionTypeLaunch &&
                commonPlayer->currAction->GetObject() == object) {
                zLaunch* launch = (zLaunch*)commonPlayer->currAction;
                return launch->GetState() > eLaunchStateWindupFlingWait;
            }
        }
        return 0;
    }

    void MatchPlayerSpeed(xAnimSingle* anim, void* object, const char* name)
    {
        xEnt* ent = (xEnt*)object;
        for (S32 i = 0; i < CURPLAYERS.size(); i++) {
            zCommonPlayer* commonPlayer = (zCommonPlayer*)CURPLAYERS[i];
            if (commonPlayer->currAction && commonPlayer->currAction->GetType() == eInteractionTypeLaunch &&
                commonPlayer->currAction->GetObject() == object) {
                // BUG: reads player 0, not commonPlayer
                xAnimSingle* playerSingle = CURPLAYERS[0]->model->Anim->Single;
                if (strcmp(playerSingle->State->Name, name) == 0) {
                    anim->CurrentSpeed = playerSingle->CurrentSpeed;
                    anim->Time = playerSingle->Time;
                    return;
                }
                break;
            }
        }

        anim->CurrentSpeed = 1.0f;
    }

    void zLaunch_MatchGrabCB(xAnimState*, xAnimSingle* anim, void* object)
    {
        MatchPlayerSpeed(anim, object, "ActionLaunchGrab01");
    }

    void zLaunch_MatchGrabIdleCB(xAnimState*, xAnimSingle* anim, void* object)
    {
        MatchPlayerSpeed(anim, object, "ActionLaunchIdle01");
    }

    void zLaunch_LaunchStateCB(xAnimState*, xAnimSingle* anim, void* object)
    {
        MatchPlayerSpeed(anim, object, "ActionLaunchFlingBegin01");
    }

    U32 zLaunch_AbortLaunch(xAnimTransition*, xAnimSingle*, void* object)
    {
        zCommonPlayer* commonPlayer = (zCommonPlayer*)CURPLAYERS[0];

        for (S32 i = 0; i < CURPLAYERS.size(); i++) {
            zCommonPlayer* commonPlayer = (zCommonPlayer*)CURPLAYERS[i];
            if (commonPlayer->currAction && commonPlayer->currAction->GetObject() == object) {
                zLaunch* launch = (zLaunch*)commonPlayer->currAction;
                return launch->GetState() == eLaunchStateReleased;
            }
        }

        return 1;
    }

    U32 zLaunch_StartCB(xAnimTransition*, xAnimSingle*, void* object)
    {
        xEnt* ent = (xEnt*)object;
        ent->chkby &= (U8)~k_XENT_COLLTYPE_PC;
        return 0;
    }

    U32 zLaunch_StopCB(xAnimTransition*, xAnimSingle*, void* object)
    {
        xEnt* ent = (xEnt*)object;
        ent->chkby |= k_XENT_COLLTYPE_PC;
        return 0;
    }
} // namespace

xAnimTable* zLaunch::CreateAnimTable()
{
    xAnimTable* table = xAnimTableNew("Launch");

    xAnimTableNewState(table, "Idle01", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);
    xAnimTableNewState(table, "Grab01", AnimState_EndTransition, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL, zLaunch_MatchGrabCB);
    xAnimTableNewState(table, "GrabIdle01", AnimState_EndLoop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL, zLaunch_MatchGrabIdleCB);
    xAnimTableNewState(table, "Launch01", AnimState_EndTransition, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL, zLaunch_LaunchStateCB);
    xAnimTableNewState(table, "Fail01", AnimState_EndTransition, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL, NULL);

    xAnimTableNewTransition(table, "Idle01 Fail01", "Grab01", zLaunch_PlayGrab, zLaunch_StartCB, 0, 0, 0.0f, 0.0f, 10, 0, 0.15f);
    xAnimTableNewTransition(table, "Grab01", "GrabIdle01", NULL, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 10, 0, 0.0f);
    xAnimTableNewTransition(table, "GrabIdle01", "Launch01", zLaunch_PlayLaunch, NULL, 0, 0, 0.0f, 0.0f, 10, 0, 0.0f);
    xAnimTableNewTransition(table, "Launch01", "Idle01", NULL, zLaunch_StopCB, AnimTransition_Default, 0, 0.0f, 0.0f, 10, 0, 0.0f);

    xAnimTableNewTransition(table, "Grab01 GrabIdle01", "Fail01", zLaunch_AbortLaunch, zLaunch_StopCB, 0, 0, 0.0f, 0.0f, 20, 0, 0.15f);
    xAnimTableNewTransition(table, "Fail01", "Idle01", NULL, NULL, AnimTransition_Default, 0, 0.0f, 0.0f, 10, 0, 0.0f);

    return table;
}
