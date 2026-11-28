#include "xCommon.h"
#include "zContextObject.h"

#include "xColor.h"
#include "xDebugTweak.h"
#include "xDraw.h"
#include "xEnt.h"
#include "xEntMotion.h"
#include "xHud.h"
#include "xMath.h"
#include "xModel.h"
#include "xRand.h"
#include "xSplineAsset.h"
#include "zCarryableObject.h"
#include "zCommonPlayer.h"
#include "zContextObjectClimbableRope.h"
#include "zContextObjectPoleSwing.h"
#include "zContextObjectTightrope.h"
#include "zFXGlint.h"
#include "zGlobals.h"
#include "zScene.h"

#define MAX_ENT_FX 16

#define CALL_EACH(type, base, func)                                                               \
    {                                                                                             \
        S32 baseType = base, count = globals.sceneCur->baseCount[baseType];                       \
        type* list = (type*)globals.sceneCur->baseList[baseType];                                 \
        for (S32 i = 0; i < count; i++) {                                                         \
            list[i].func();                                                                       \
        }                                                                                         \
    }

enum
{
    FX_TIGHTROPE_ENDS,
    FX_SURFACES,
    FX_POLE_SWINGS,
    FX_CARRYABLES,
    FX_ENTS,
    FX_COUNT
};

namespace
{
    xTWEAKABLE F32 ROTATION_SPEED = 4.0f * PI;
    xTWEAKABLE F32 MOUNT_SPEED_MIN = 4.5f;
    zFX::glint::config glint_config;
    F32* glintEmit[FX_COUNT];
    S32 contextObjCount[FX_COUNT];
    xEnt* entFXList[MAX_ENT_FX];
    xTWEAKABLE F32 GLINT_RANDOM_RADIUS = 0.5f;
} // namespace

#if DEBUG || RELEASE
void zContextObject::AddStaticTweaks()
{
    const char* prefix = "Player|Context Objects|";
    xAUTOTWEAK(prefix, "ROTATION_SPEED", &ROTATION_SPEED, 0.0f, 100000.0f, &cb_tweak_convert_degrees, NULL, 0, true);

    xAUTOTWEAK(prefix, "glint_config.emit_rate", &glint_config.emit_rate, 0.0f, 1000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK(prefix, "glint_config.min_life", &glint_config.min_life, 0.0f, 1000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK(prefix, "glint_config.max_life", &glint_config.max_life, 0.0f, 1000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK(prefix, "glint_config.min_size", &glint_config.min_size, 0.0f, 1000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK(prefix, "glint_config.max_size", &glint_config.max_size, 0.0f, 1000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK(prefix, "glint_config.size_delta", &glint_config.size_delta, 0.0f, 1000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK(prefix, "GLINT_RANDOM_RADIUS", &GLINT_RANDOM_RADIUS, 0.0f, 1000.0f, NULL, NULL, 0, true);
}
#endif

bool zContextObject::MoveTowardsMountPoint(xEntFrame* frame, const xVec3& mountPoint)
{
    F32 length2 = frame->dpos.length2();

    F32 minDist2 = xsqr(MOUNT_SPEED_MIN * globals.update_dt);
    if (length2 < minDist2) {
        length2 = minDist2;
    }

    xVec3 diff;
    diff.Sub(mountPoint, frame->mat.pos);
    F32 diffLength2 = diff.length2();
    if (length2 >= diffLength2) {
        frame->dpos = diff;
        return true;
    } else {
        frame->dpos.Scale(diff, xsqrt(length2 / diffLength2));
        return false;
    }
}

bool zContextObject::MatchOrientation(xEntFrame* frame, F32 targetAngle, F32 dt)
{
    F32 diffAngle = xClampAnglePI_PI(targetAngle - frame->rot.angle);
    F32 max = ROTATION_SPEED * dt;
    frame->mode |= k_XENT_SET_DROT;
    frame->drot.angle = CLAMP(diffAngle, -max, max);
    return xabs(diffAngle) <= max;
}

bool zContextObject::MatchOrientation(xEntFrame* frame, const xVec3& orientation, F32 dt, bool forward)
{
    F32 targetAngle = xatan2(orientation.x, orientation.z);
    if (!forward) {
        targetAngle += PI;
    }

    return MatchOrientation(frame, targetAngle, dt);
}

namespace
{
    template <class T, S32 baseType>
    zContextObject* AttemptMount(zCommonPlayer* player, zContextObject::MountData& mountData, F32& priority)
    {
        zContextObject* object = NULL;
        S32 count = globals.sceneCur->baseCount[baseType];
        T* list = (T*)globals.sceneCur->baseList[baseType];
        for (S32 i = 0; i < count; i++) {
            if (list[i].CanMount(player, mountData, priority)) {
                object = &list[i];
            }
        }
        return object;
    }

    template <class T, S32 baseType>
    void CallUpdate(F32 dt)
    {
        S32 count = globals.sceneCur->baseCount[baseType];
        T* list = (T*)globals.sceneCur->baseList[baseType];
        for (S32 i = 0; i < count; i++) {
            list[i].Update(dt);
        }
    }
} // namespace

void zContextObjectManager::Setup()
{
    CALL_EACH(zContextObjectTightrope, eBaseTypeTightrope, Setup);
    CALL_EACH(zContextObjectPoleSwing, eBaseTypePoleSwing, Setup);
    CALL_EACH(zContextObjectClimbableRope, eBaseTypeClimbableRope, Setup);

    zFX::glint::setup();
    glint_config = zFX::glint::default_config;
    glint_config.emit_rate = 50.0f;
    glint_config.fade_in = 0.4f;
    glint_config.fade_out = 0.6f;
    glint_config.min_life = 0.25f;
    glint_config.max_life = 0.5f;
    glint_config.min_size = 0.15f;
    glint_config.max_size = 0.2f;
    glint_config.size_delta = 1.5f;

    contextObjCount[FX_TIGHTROPE_ENDS] = globals.sceneCur->baseCount[eBaseTypeTightrope] * 2;
    contextObjCount[FX_SURFACES] = globals.sceneCur->baseCount[eBaseTypeSurface];
    contextObjCount[FX_POLE_SWINGS] = globals.sceneCur->baseCount[eBaseTypePoleSwing];
    contextObjCount[FX_CARRYABLES] = globals.sceneCur->baseCount[eBaseTypeCarryableObject];
    contextObjCount[FX_ENTS] = 0;

    for (S32 i = 0; i < FX_ENTS; i++) {
        glintEmit[i] = (F32*)xMEMALLOC_L(contextObjCount[i] * sizeof(F32), 0, eMemMgrTag_ScreenFX, 0, 180);
    }

    glintEmit[FX_ENTS] = (F32*)xMEMALLOC_L(MAX_ENT_FX * sizeof(F32), 0, eMemMgrTag_ScreenFX, 0, 184);

    for (S32 i = 0; i < MAX_ENT_FX; i++) {
        entFXList[i] = NULL;
    }
}

void zContextObjectManager::AddEntFX(xEnt* ent)
{
    if (contextObjCount[FX_ENTS] >= MAX_ENT_FX) {
        return;
    }

    entFXList[contextObjCount[FX_ENTS]] = ent;
    contextObjCount[FX_ENTS]++;
}

void zContextObjectManager::SetTransitionType(zContextObjectType type)
{
    xASSERT_FMT_L(204, type < ezContextObjectType_Count, "Invalid value for the contextObjectType");
    transition.set(type, true);
}

void zContextObjectManager::Dismount(zCommonPlayer* player)
{
    if (Mounting()) {
        player->Set_collisionOn();
    }

    if (currentObject) {
        currentObject->Dismount();
    }

    MountReset();
}

void zContextObjectManager::BeginUpdate(zCommonPlayer* player, F32)
{
    animStateID = player->model->Anim->Single->State->ID;
    transition.clear();
}

void zContextObjectManager::MountReset()
{
    mounted = false;
    currentObject = NULL;
    attemptContextMove = false;
}

void zContextObjectManager::Reset()
{
    MountReset();
    CALL_EACH(zContextObjectClimbableRope, eBaseTypeClimbableRope, Reset);
}

void zContextObjectManager::Render()
{
    S32 count = globals.sceneCur->baseCount[eBaseTypeTightrope];
    zContextObjectTightrope* tightRopes = (zContextObjectTightrope*)globals.sceneCur->baseList[eBaseTypeTightrope];
    for (S32 i = 0; i < count; i++) {
        tightRopes[i].Draw();
    }
}

void zContextObjectManager::EmitSparks(F32& emitCount, xVec3& refPos, xModelInstance* model, F32 randR, F32 dt)
{
    emitCount += glint_config.emit_rate * dt;
    RpGeometry* geom = NULL;
    xVec3* verts = NULL;
    if (model) {
        geom = model->Data->geometry;
        verts = (xVec3*)RpMorphTargetGetVertices(RpGeometryGetMorphTarget(geom, 0));
    }

    while (emitCount >= 1.0f) {
        xVec3 pos;

        if (model) {
            U32 vert = xrand_RandomChoice(geom->numVertices);
            pos.Add(verts[vert], (xVec3&)model->Mat->pos);
        } else {
            pos.x = refPos.x + xrand_RandomFloatRange(-randR, randR);
            pos.y = refPos.y + xrand_RandomFloatRange(-randR, randR);
            pos.z = refPos.z + xrand_RandomFloatRange(-randR, randR);
        }

        zFX::glint::emit(pos, emitCount, dt, &glint_config);
    }
}

static bool IsClimbableSurface(xSurface* surface); // UNUSED

void zContextObjectManager::UpdateProximityFX(zPlayer* player, F32 dt)
{
    xVec3 playerPos = player->frame->mat.pos;

    S32 count = globals.sceneCur->baseCount[eBaseTypeTightrope];
    zContextObjectTightrope* tightRopes = (zContextObjectTightrope*)globals.sceneCur->baseList[eBaseTypeTightrope];
    for (S32 i = 0; i < count; i++) {
        if (Mounted() && GetCurrentObject() == &tightRopes[i]) {
            continue;
        }

        const xNurbs* curve = tightRopes[i].GetCurve();
        xVec3 start, end;
        curve->evaluate(0.0f, start);
        curve->evaluate(1.0f, end);
        if (playerPos.Distance2(start) <= xsqr(15.0f) || playerPos.Distance2(end) <= xsqr(15.0f)) {
            EmitSparks(glintEmit[FX_TIGHTROPE_ENDS][i * 2], start, NULL, GLINT_RANDOM_RADIUS, dt);
            EmitSparks(glintEmit[FX_TIGHTROPE_ENDS][i * 2 + 1], end, NULL, GLINT_RANDOM_RADIUS, dt);
        }
    }

    count = globals.sceneCur->baseCount[eBaseTypePoleSwing];
    zContextObjectPoleSwing* poleSwings = (zContextObjectPoleSwing*)globals.sceneCur->baseList[eBaseTypePoleSwing];
    for (S32 i = 0; i < count; i++) {
        if (Mounted() && GetCurrentObject() == &poleSwings[i]) {
            continue;
        }

        xVec3 polePos = poleSwings[i].GetPole()->frame->mat.pos;
        if (playerPos.Distance2(polePos) <= xsqr(15.0f)) {
            EmitSparks(glintEmit[FX_POLE_SWINGS][i], polePos, NULL, GLINT_RANDOM_RADIUS, dt);
        }
    }

    count = globals.sceneCur->baseCount[eBaseTypeCarryableObject];
    zCarryableObject* carryableObjs = (zCarryableObject*)globals.sceneCur->baseList[eBaseTypeCarryableObject];
    for (S32 i = 0; i < count; i++) {
        if (carryableObjs[i].CarriedBy() == player) {
            continue;
        }

        if (playerPos.Distance2(carryableObjs[i].frame->mat.pos) <= xsqr(15.0f)) {
            EmitSparks(glintEmit[FX_CARRYABLES][i], carryableObjs[i].frame->mat.pos, carryableObjs[i].model, 0.0f, dt);
        }
    }

    count = contextObjCount[FX_ENTS];
    for (S32 i = 0; i < count; i++) {
        xEnt* ent = entFXList[i];
        if (xEntIsVisible(ent)) {
            if (playerPos.Distance2(ent->frame->mat.pos) <= xsqr(15.0f)) {
                EmitSparks(glintEmit[FX_ENTS][i], ent->frame->mat.pos, ent->model, GLINT_RANDOM_RADIUS, dt);
                xDrawSetColor(g_RED);
                xDrawSphere(&ent->frame->mat.pos, 3.0f, 0xC);
            }
        }
    }
}

void zContextObjectManager::Update(zCommonPlayer* player, F32 dt)
{
    CallUpdate<zContextObjectClimbableRope, eBaseTypeClimbableRope>(dt);

    if (mounted) {
        return;
    }

    if (currentObject) {
        if (!mounted) {
            mounted = currentObject->Mount(player, mountData, dt);
            if (mounted) {
                player->Set_collisionOn();
            }
        }
        return;
    }

    if (player->IsFloorColliding()) {
        attemptContextMove = false;
    }
    else if (player->GetPlayerInput().on.contextMove) {
        attemptContextMove = true;
    }

    if (attemptContextMove && animStateID == player->model->Anim->Single->State->ID) {
        F32 priority = HUGE;

        currentObject = transition.get(ezContextObjectType_Tightrope) ? AttemptMount<zContextObjectTightrope, eBaseTypeTightrope>(player, mountData, priority) : NULL;

        zContextObject* object = transition.get(ezContextObjectType_PoleSwing) ? AttemptMount<zContextObjectPoleSwing, eBaseTypePoleSwing>(player, mountData, priority) : NULL;
        if (object) {
            currentObject = object;
        }

        object = transition.get(ezContextObjectType_ClimbableRope) ? AttemptMount<zContextObjectClimbableRope, eBaseTypeClimbableRope>(player, mountData, priority) : NULL;
        if (object) {
            currentObject = object;
        }

        if (currentObject) {
            player->Clear_collisionOn();
        }
    }
}

bool zContextObjectManager::CheckObjectType(zContextObjectType objectType)
{
    SetTransitionType(objectType);
    return currentObject && currentObject->GetType() == objectType;
}
