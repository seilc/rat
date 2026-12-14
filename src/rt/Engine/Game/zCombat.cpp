#include "xCommon.h"
#include "zCombat.h"

#include "xCollideSweptSphere.h"
#include "xDebugTweak.h"
#include "xDraw.h"
#include "xEnt.h"
#include "xFX.h"
#include "xGrid.h"
#include "xHud.h"
#include "xRumbleEmitter.h"
#include "xRumbleManager.h"
#include "xSndMgr.h"
#include "xSurface.h"
#include "xstransvc.h"
#include "zCommonPlayer.h"
#include "zDestructible.h"
#include "zEntButton.h"
#include "zEntSimpleObj.h"
#include "zEvent.h"
#include "zGlobals.h"
#include "zGrid.h"
#include "zINPC.h"
#include "zNPCCommon.h"
#include "zPad.h"
#include "zReactiveAnimation.h"
#include "zScene.h"
#include "zShrapnel.h"
#include "zSurface.h"

#include <stdio.h>
#include <string.h>

#if DEBUG || RELEASE
#define EXTRA_DEBUG_BOUNDS 16 // GUESSED NAME
#else
#define EXTRA_DEBUG_BOUNDS 0 // GUESSED NAME
#endif

namespace {

bool hasAddedToCount;

#if DEBUG || RELEASE
const char* combatBoundsDrawString[4] = { "None", "Outer", "All", "All Force" };
S32 drawCombatBounds;
bool drawCombatAttack;

void ExplodeCombatTweaks(const tweak_info& info)
{
    ((zCombat*)info.context)->ExplodeCombatTweaks(info.name.text, info.name.size);
}
#endif

inline void GetBonePos(xVec3& pos, S32 boneNumber, const xMat4x3* mats)
{
    pos = mats[boneNumber + 1].pos;

    if (boneNumber != -1) {
        xMat3x3RMulVec(&pos, mats, &pos);
        xVec3Add(&pos, &pos, &mats->pos);
    }
}

} // namespace

void zCombatInit()
{
    zCombatEffects::init_emitters();
    zCombatEffects::init_slam_drop_ribbon();
    zCombatEffects::init_slam_land_ribbon();
    zCombatEffects::PunchEffect::Init();

    xTWEAK_SELECT("Debugging Options|Draw Combat Bounds", &drawCombatBounds, combatBoundsDrawString,
                  NULL, ARRAY_LENGTH(combatBoundsDrawString), NULL, NULL, 0);
    xTWEAK_BOOL("Debugging Options|Draw Combat Attack", &drawCombatAttack, NULL, NULL, 0);
}

bool zCombat::CheckForCollisionWrapper::operator()(xEnt& ent) const
{
    if (attacker != &ent) {
        xSweptSphereResetCollision(sphere);
        combat->CheckForCollision(attacker, &ent, sphere, move_dir);
    }
    return true;
}

S32 zCombat::Setup(const xHierarchyBoundInitData* initHierarchy, U32 boundsNumber)
{
    if (initHierarchy) {
        return xHierarchyBoundSetup(&bounds, initHierarchy, EXTRA_DEBUG_BOUNDS);
    }

    return xHierarchyBoundSetup(&bounds, boundsNumber + EXTRA_DEBUG_BOUNDS);
}

void zCombat::Init(const xHierarchyBoundInitData* initHierarchy, F32 masterRadius, const zCombatAttack* stateTable,
                   U16 stateTableSize, S32 hitPoints, F32 scale, const char* baseName, const char** boneNames,
                   S32 boneCount)
{
    if (initHierarchy) {
        xHierarchyBoundInit(&bounds, initHierarchy, masterRadius, scale);

#if DEBUG || RELEASE
        if (baseName && (boneNames || boneCount != -1)) {
            char name[128];

            if (initHierarchy) {
                sprintf(name, "%s|Combat|Bounds", baseName);
                xHierarchyBoundAddDebugTweaks(&bounds, name, boneNames, boneCount);
            }
        }
#endif
    } else {
        xHierarchyBoundClear(&bounds);
    }

    this->stateTable = stateTable;
    this->stateTableSize = stateTableSize;
    currentHitPoints = hitPoints;
    maximumHitPoints = hitPoints;
    animationState = NULL;
    runningAttack = NULL;
    forceReset = false;

#if DEBUG || RELEASE
    DEBUG_bones = NULL;
    DEBUG_boneCount = -1;
    DEBUG_ent = NULL;
#endif
}

void zCombat::PreUpdate(xEnt*, F32)
{
}

bool zCombat::ShouldRunEffect()
{
    return runningAttack->effectStart != runningAttack->effectEnd && runningAttackTimer >= runningAttack->effectStart &&
           (runningAttack->effectEnd <= runningAttack->effectStart || runningAttackTimer <= runningAttack->effectEnd);
}

zCombatAttack* zCombat::FindAttackState(U32 id)
{
    const zCombatAttack* result = NULL;

    for (S32 i = 0; i < stateTableSize; i++) {
        if (id == stateTable[i].state) {
            result = &stateTable[i];
        }
    }

    return (zCombatAttack*)result;
}

void zCombat::PostUpdate(xEnt* ent, F32 dt)
{
    zCombatEffects::update_hit_effects(dt);

    for (S32 i = 0; i < bounds.count; i++) {
        xHierarchyNode& node = bounds.nodes[i];
        GetBonePos(node.sphere.center, node.bone, (xMat4x3*)ent->model->Mat);
    }
    bounds.master.center = *xEntGetCenter(ent);

#if DEBUG || RELEASE
    if (drawCombatBounds == 3) {
        if (lastBoundUpdateTime != globals.boundUpdateTime) {
            UpdateBounds(ent);
        }
    }
#endif
    hitting = false;

    dt *= ent->model->Anim->Single->CurrentSpeed;

    if (runningAttack) {
        if (runningAttack->rumbleEffect.emitterID && runningAttackTimer < runningAttack->rumbleEffect.startTime &&
            runningAttackTimer + dt >= runningAttack->rumbleEffect.startTime) {
            xRumble::effect* rumble = (xRumble::effect*)zSceneFindObject(runningAttack->rumbleEffect.emitterID);

            xRumble::Manager::Get().Add(mPad, rumble);
        }
        if (runningAttack->shrapnelEffect.id && runningAttackTimer < runningAttack->shrapnelEffect.startTime &&
            runningAttackTimer + dt >= runningAttack->shrapnelEffect.startTime) {
            if (!runningAttack->shrapnelEffect.asset) {
                ((zCombatAttack*)runningAttack)->shrapnelEffect.asset = (zShrapnelAsset*)xSTFindAsset(runningAttack->shrapnelEffect.id);
            }

            if (runningAttack->shrapnelEffect.asset && runningAttack->shrapnelEffect.asset->initCB) {
                runningAttack->shrapnelEffect.asset->initCB(runningAttack->shrapnelEffect.asset,
                                                            ent->model, NULL, NULL, NULL);
            }
        }
    }

    bool needToContinue = false, resetSphere = false;
    const xAnimState* curState = ent->model->Anim->Single->State;
    if (animationState != curState || forceReset) {
        animationState = curState;
        if (animationState->UserFlags & 0x08000000) {
            if (!runningAttack) {
                resetSphere = true;
            }

            const zCombatAttack* temp = FindAttackState(animationState->ID);
            if (!runningAttack || temp) {
                runningAttackTimer = ent->model->Anim->Single->Time;
                needToContinue = true; runningAttack = temp;
                currentDamage = runningAttack->damage;
            } else {
                runningAttackTimer += dt;
            }
        } else {
            if (runningEffect)
                StopEffect(ent);
            if (runningBlur) {
                StopBlur(ent);
            }
            runningAttackTimer = 0.0f;
            hitObjectCount = 0;
            hitEnv = false;
            hitObject = false;
            if (ent->baseType == eBaseTypePlayer)
                hasAddedToCount = false;
            runningAttack = NULL;
            runningEffect = false;
            runningBlur = false;
            lastNPCDamaged = NULL;
            forceReset = false;

            if (animationState->UserFlags & 0x04000000) {
                runningAttackTimer = ent->model->Anim->Single->Time;
                runningAttack = FindAttackState(animationState->ID);
                xASSERT_L(336, runningAttack);

                if (!runningAttack) {
                    xASSERT_FMT_L(341, 0, "Warning: cannot find animation state %s in state definition\n",
                                  animationState->Name);
                } else {
                    currentDamage = runningAttack->damage;
                }
            }

            resetSphere = true;
        }
    } else {
        if ((animationState->UserFlags & 0x08000000) && runningAttack && animationState->ID != runningAttack->state) {
            runningAttackTimer += dt;
        } else {
            F32 newTime = ent->model->Anim->Single->Time;
            if (runningAttackTimer > newTime) {
                needToContinue = true;
            }
            runningAttackTimer = ent->model->Anim->Single->Time;
        }
    }

    if (!runningAttack) {
        return;
    }

    for (S32 i = 0; i < MAX_HIT_BONES; i++) {
        if (runningAttack->hitBones[i].bone == 0xffff)
            continue;
        location[i].previousSphere = location[i].sphere;
        location[i].sphere.r = runningAttack->attackRadius;
        xMat4x3* mat = (xMat4x3*)ent->model->Mat;
        UpdateSphere(&location[i].sphere, runningAttack->hitBones[i].bone, mat,
                     &runningAttack->hitBones[i].boneOffset);

        if (resetSphere)
            location[i].previousSphere = location[i].sphere;
    }

    bool ranAttack = false;
    if (runningAttackTimer >= runningAttack->attackStart &&
        (runningAttack->attackEnd <= runningAttack->attackStart || runningAttackTimer <= runningAttack->attackEnd)) {
        ranAttack = true;
        if (ent->baseType == eBaseTypePlayer && !hasAddedToCount && ((zCommonPlayer*)ent)->Get_usingPower()) {
            hasAddedToCount = true;
        }

        if (runningAttack->damage >= 0) {
            CheckForHit(ent);
        }
    }

    if (ShouldRunEffect()) {
        if (!runningEffect) {
            StartEffect(ent);
            runningEffect = true;
        } else {
            if (needToContinue)
                ContinueEffect();
            UpdateEffect(ent, dt);
        }
    } else if (runningEffect) {
        StopEffect(ent);
        runningEffect = false;
    }

    UpdateBlur(ent, dt);

#if DEBUG || RELEASE
    if (drawCombatAttack) {
        if (ranAttack)
            xDrawSetColor(255, 0, 0);
        else
            xDrawSetColor(0, 255, 0);

        for (S32 i = 0; i < MAX_HIT_BONES; i++) {
            if (runningAttack->hitBones[i].bone != 0xffff) {
                xDrawSphere2(&location[i].previousSphere.center, location[i].previousSphere.r, 0xc);
                xDrawSphere2(&location[i].sphere.center, location[i].sphere.r, 0xc);
            }
        }
    }
#endif
}

#if DEBUG || RELEASE
void zCombat::SetupTweaks(const char* base, xEnt* ent, const char** bones, S32 boneCount)
{
    DEBUG_bones = bones;
    DEBUG_boneCount = boneCount;
    DEBUG_ent = ent;

    static tweak_callback cb = tweak_callback::create_expand(::ExplodeCombatTweaks);
    xTWEAK_BRANCH(base, &cb, this, 2);
}

void zCombat::ExplodeCombatTweaks(const char* base, S32 baseSize)
{
    char buffer[128];
    strncpy(buffer, base, baseSize);

    strcpy(buffer + baseSize, "|CurrentHitPoints");
    xTWEAK(buffer, &currentHitPoints, 0, 0x7fff, NULL, NULL, 2);
    strcpy(buffer + baseSize, "|MaximumHitPoints");
    xTWEAK(buffer, &maximumHitPoints, 0, 0x7fff, NULL, NULL, 2);
    strcpy(buffer + baseSize, "|flag RunningEffect");
    xTWEAK_BOOL(buffer, &runningEffect, NULL, NULL, 3);
    strcpy(buffer + baseSize, "|flag RunningBlur");
    xTWEAK_BOOL(buffer, &runningBlur, NULL, NULL, 3);
    strcpy(buffer + baseSize, "|flag Hitting");
    xTWEAK_BOOL(buffer, &hitting, NULL, NULL, 3);
    strcpy(buffer + baseSize, "|RunningAttackTimer");
    xTWEAK(buffer, &runningAttackTimer, 0.0f, 1000.0f, NULL, NULL, 2);
    strcpy(buffer + baseSize, "|Bounds");
    xHierarchyBoundAddDebugTweaks(&bounds, buffer, DEBUG_bones, DEBUG_boneCount);

    for (S32 i = 0; i < stateTableSize; i++) {
        zCombatAttack* asset = (zCombatAttack*)&stateTable[i];
        char statename[64];
        xAnimState* state = (DEBUG_ent == NULL || DEBUG_ent->model == NULL || DEBUG_ent->model->Anim == NULL) ? NULL : xAnimTableGetStateID(DEBUG_ent->model->Anim->Table, asset->state);

        if (!state)
            sprintf(statename, "%08X", asset->state);
        else
            strcpy(statename, state->Name);

        sprintf(buffer + baseSize, "|States|%s|AttackStart", statename);
        xTWEAK(buffer, &asset->attackStart, 0.0f, 1000.0f, NULL, NULL, 2);
        sprintf(buffer + baseSize, "|States|%s|AttackEnd", statename);
        xTWEAK(buffer, &asset->attackEnd, 0.0f, 1000.0f, NULL, NULL, 2);
        sprintf(buffer + baseSize, "|States|%s|AttackRadius", statename);
        xTWEAK(buffer, &asset->attackRadius, 0.0f, 1000.0f, NULL, NULL, 2);
        sprintf(buffer + baseSize, "|States|%s|EffectStart", statename);
        xTWEAK(buffer, &asset->effectStart, 0.0f, 1000.0f, NULL, NULL, 2);
        sprintf(buffer + baseSize, "|States|%s|EffectEnd", statename);
        xTWEAK(buffer, &asset->effectEnd, 0.0f, 1000.0f, NULL, NULL, 2);
        sprintf(buffer + baseSize, "|States|%s|Damage", statename);
        xTWEAK(buffer, &asset->damage, 0, 0x7fff, NULL, NULL, 2);

        for (S32 i = 0; i < MAX_HIT_BONES; i++) {
            sprintf(buffer + baseSize, "|States|%s|BoneOffset%d", statename, i + 1);
            xTWEAK_VEC3(buffer, &asset->hitBones[i].boneOffset, NULL, NULL, 2);
            sprintf(buffer + baseSize, "|States|%s|Bone%d", statename, i + 1);
            if (!DEBUG_bones)
                xTWEAK(buffer, &asset->hitBones[i].bone, 0, (DEBUG_ent && DEBUG_ent->model) ? (U16)DEBUG_ent->model->BoneCount : (U16)99, NULL, NULL, 2);
            else
                xTWEAK_SELECT(buffer, &asset->hitBones[i].bone, DEBUG_bones, NULL, DEBUG_boneCount, NULL, NULL, 2);
        }

        sprintf(buffer + baseSize, "|States|%s|Effect", statename);
        xTWEAK(buffer, &asset->effect, 0, zAE_COUNT, NULL, NULL, 2);
        sprintf(buffer + baseSize, "|States|%s|Hit Effect", statename);
        xTWEAK(buffer, &asset->hitEffect, 0, 10, NULL, NULL, 2);
        sprintf(buffer + baseSize, "|States|%s|Blur|Start", statename);
        xTWEAK(buffer, &asset->blurEffect.start, 0.0f, 1000.0f, NULL, NULL, 2);
        sprintf(buffer + baseSize, "|States|%s|Blur|End", statename);
        xTWEAK(buffer, &asset->blurEffect.end, -1.0f, 1000.0f, NULL, NULL, 2);
        sprintf(buffer + baseSize, "|States|%s|Blur|Life", statename);
        xTWEAK(buffer, &asset->blurEffect.life, 0.0f, 1000.0f, NULL, NULL, 2);
        sprintf(buffer + baseSize, "|States|%s|Blur|Alpha", statename);
        xTWEAK(buffer, &asset->blurEffect.alpha, 0.0f, 1000.0f, NULL, NULL, 2);
        sprintf(buffer + baseSize, "|States|%s|Blur|FadeInTime", statename);
        xTWEAK(buffer, &asset->blurEffect.fadeInTime, 0.0f, 1000.0f, NULL, NULL, 2);
        sprintf(buffer + baseSize, "|States|%s|Blur|FadeOutTime", statename);
        xTWEAK(buffer, &asset->blurEffect.fadeOutTime, 0.0f, 1000.0f, NULL, NULL, 2);
    }
}
#endif

#define MAX_DAMAGE_INFO_STACK 4 // GUESSED NAME

namespace {

zCombatDamageInfo* damage_info_stack[MAX_DAMAGE_INFO_STACK];
S32 damage_info_stack_count;

void PushDamageInfo(const zCombatDamageInfo* info)
{
    if (damage_info_stack_count >= MAX_DAMAGE_INFO_STACK) {
        xFAIL_L(562);

        damage_info_stack_count++;

        return;
    }

    damage_info_stack[damage_info_stack_count] = (zCombatDamageInfo*)info;

    damage_info_stack_count++;
}

void PopDamageInfo()
{
    xASSERT_L(582, damage_info_stack_count > 0);

    damage_info_stack_count--;
}

} // namespace

void zCombatDamage(xEnt* ent, const zCombatDamageInfo& damageInfo)
{
    PushDamageInfo(&damageInfo);

    if (damageInfo.from) {
        switch (damageInfo.from->baseType) {
        case eBaseTypeNPC:
        case eBaseTypeNPCEntity:
            zINPC::NPCGivesDamage((xEnt*)damageInfo.from, ent, damageInfo);
            break;
        }
    }

    switch (ent->baseType) {
    case eBaseTypePlayer:
        if (damageInfo.from) {
            zEntEvent(damageInfo.from, eEventPlayerHit);
        }
        ((zPlayer*)ent)->Damage(damageInfo);
        break;
    case eBaseTypeNPC:
    case eBaseTypeNPCEntity:
        if (damageInfo.from && damageInfo.from->baseType == eBaseTypePlayer) {
            zINPC::NPCGetsDamage(ent, damageInfo);
        }
        break;
    case eBaseTypeButton:
        zEntButton_Press((zEntButton*)ent, damageInfo.source == zHS_MELEE_BACK ? 2 : 1);
        break;
    case eBaseTypeStatic:
        if (zReactiveIsReactive(*ent)) {
            zReactiveDamage(*(zEntSimpleObj*)ent, damageInfo.source, 0.0f);
        }
    default:
        F32 params[4] = { damageInfo.damage, damageInfo.source, damageInfo.knockback.x, damageInfo.knockback.z };

        U32 toEvent;
        switch (damageInfo.source) {
        case zHS_THROW:
            toEvent = eEventHit_Throw;
            break;
        case zHS_INCREDISLAM_FALL_LEVEL1:
            toEvent = eEventHit_Melee;
            break;
        default:
            toEvent = eEventHit;
        }

        zEntEvent(damageInfo.from, ent, toEvent, params);
    }

    PopDamageInfo();
}

U32 zCombatGetHitTarget(xEnt* attacker, xEnt* target)
{
    zHitTarget hitTarget = zHT_GENERAL;
    if (attacker) {
        hitTarget = (zHitTarget)zCombatGetHitTarget(&attacker->frame->mat.pos, target);
    }
    return hitTarget;
}

U32 zCombatGetHitTarget(xVec3* attackerPos, xEnt* target)
{
    zHitTarget hitTarget = zHT_GENERAL;

    if (attackerPos && target && target->frame) {
        xVec3 attack_dir;
        xVec3SubMacro(&attack_dir, &target->frame->mat.pos, attackerPos);
        attack_dir.y = 0.0f;

        if (xfeq0(attack_dir.x) && xfeq0(attack_dir.z)) {
            hitTarget = zHT_FRONT;
        } else {
            attack_dir.safe_normalize(xVec3::m_Null);

            F32 dot = attack_dir.dot(target->frame->mat.at);

            if (dot > 0.7071f) {
                hitTarget = zHT_BACK;
            }
            else if (dot < -0.7071f) {
                hitTarget = zHT_FRONT;
            }
            else if (attack_dir.dot(target->frame->mat.right) > 0.0f) {
                hitTarget = zHT_RIGHT;
            } else {
                hitTarget = zHT_LEFT;
            }
        }
    }

    return hitTarget;
}

void zCombat::UpdateSphere(xSphere* sphere, S32 boneNumber, const xMat4x3* mats, const xVec3* boneOffset)
{
    xVec3 offset;
    xMat3x3RMulVec(&offset, &mats[boneNumber + 1], boneOffset);
    xVec3 bone;
    bone.Add(mats[boneNumber + 1].pos, offset);
    xMat3x3RMulVec(&sphere->center, mats, &bone);
    xVec3Add(&sphere->center, &sphere->center, &mats->pos);
}

void zCombat::UpdateBounds(xEnt* ent)
{
    const xVec3* pos = xEntGetPos(ent);
    const xVec3* playerCenter = xEntGetCenter(CURPLAYERS[0]);
    xVec3 objectDirection;
    xVec3Sub(&objectDirection, pos, playerCenter);
    F32 length2 = xVec3Length2(&objectDirection);

#if DEBUG || RELEASE
    if (drawCombatBounds && length2 < xsqr(5.0f)) {
        bool rs = bounds.tweakInfo.rootSelected;

        switch (drawCombatBounds) {
        case 1:
            xDrawSetColor(rs ? 255 : 0, rs ? 255 : 255, rs ? 255 : 0);
            xDrawSphere(&bounds.master);
            break;
        case 2:
        case 3:
            xHierarchyBoundDraw(&bounds, rs ? 255 : 0, rs ? 255 : 0, rs ? 255 : 0, 0x80, 0, 0xff, 0,
                                0xff, bounds.tweakInfo.hilight, 255, 255, 255, 255);
            break;
        }
    }
#endif

    lastBoundUpdateTime = globals.boundUpdateTime;
}

void zCombat::SendObjectHit(xEnt* attacker, xEnt* target, xSurface* surface, zHitTarget hitTarget, const xVec3* direction,
                            const xVec3* hit_loc, const xVec3* hit_norm, const xVec3* move_dir, bool hitEffect)
{
    xASSERT_ONCE_L(816, hitObjectCount < MAX_HIT_OBJECTS);
    if (hitObjectCount >= MAX_HIT_OBJECTS) {
        return;
    }

    if (target && !(runningAttack->flags & zASF_MULTI_HIT)) {
        for (S32 i = 0; i < hitObjectCount; i++) {
            if (hitObjects[i] == target) return;
        }
        hitObjects[hitObjectCount] = target;

        hitObjectCount++;
    }

    bool connect = false;
    if (hitEffect) {
        zCombatEffects::hit_effect(runningAttack, surface, hit_loc, hit_norm, move_dir, target,
                                   connect);
        if (runningAttack->hitCB) {
            runningAttack->hitCB(attacker, runningAttack, target, hit_loc, hit_norm);
        }
    }

    if (target) {
        xVec3 dir;
        if (runningAttack->velocityAway > EPSILON || runningAttack->velocityAway < -EPSILON ||
            runningAttack->velocityUp > EPSILON || runningAttack->velocityUp < -EPSILON) {
            xASSERT_FMT_L(849, runningAttack, "Sending an object hit with no running attack");
            dir.Sub(*xEntGetCenter(target), *xEntGetCenter(attacker));
            dir.y = 0.0f;
            dir.safe_normalize(xVec3::m_Null);
            dir *= runningAttack->velocityAway;
            dir.AddScale(xVec3::m_UnitAxisY, runningAttack->velocityUp);
        } else {
            xVec3SMul(&dir, direction, 7.0f);
            dir.y = 7.0f;
        }

        zCombatDamageInfo params(attacker, currentDamage, (zHitSource)runningAttack->source, hitTarget, dir, *hit_loc, *direction);

        if (attacker->baseType == eBaseTypePlayer) {
            if (hitEffect) {
                if (target->baseType == eBaseTypeNPC)
                    connect = true;
                else if (zDestructibleGetFromEntity(target))
                    connect = true;
                else
                    connect = false;
            }
        }

        zCombatDamage(target, params);

        if (runningAttack->flags & zASF_DAMAGE_FALLOFF) {
            currentDamage -= (S16)(currentDamage / 3);
        }
    }
    hitting = true;
}

void zCombat::CheckForCollision(xEnt* attacker, xEnt* target, xSweptSphere* sphere, const xVec3* hitDirection)
{
    bool isPlayer = attacker->baseType == eBaseTypePlayer;

    if (!xEntIsVisible(target)) {
        return;
    }
    if (isPlayer && !(target->chkby & k_XENT_COLLTYPE_PC) && !zReactiveIsReactive(*target)) {
        return;
    }
    if (target->baseType == eBaseTypeNPC && target == lastNPCDamaged) {
        return;
    }

    bool hitIt = false;
    zHitTarget hitTarget;
    xASSERT_L(904, attacker != target);
    zCombat* targetCombat = zCombatGetFrom(target);

    if (target->miscflags & 0x10) {
        hitIt = xSweptSphereToBound(sphere, &target->bound) != 0;
        if (hitIt) {
            xSweptSphereResetCollision(sphere);
            hitIt = xSweptSphereToModel(sphere, target->model->Data, target->model->Mat, false) != 0;
        }
        hitTarget = zHT_GENERAL;
    } else if (targetCombat && xHierarchyBoundIsValid(&targetCombat->bounds)) {
        S8 subsphere;
        U16 hitTargetU16;

        if (globals.boundUpdateTime != targetCombat->lastBoundUpdateTime) {
            targetCombat->UpdateBounds(target);
        }
        hitIt = xHierarchyBoundTest(&targetCombat->bounds, sphere, &hitTargetU16, &subsphere,
                                    false);
        hitTarget = (zHitTarget)hitTargetU16;

        if (hitIt) {
            if (attacker && attacker->frame && target && target->frame) {
                xVec3 attack_dir;
                xVec3SubMacro(&attack_dir, &target->frame->mat.pos, &attacker->frame->mat.pos);
                attack_dir.y = 0.0f;

                if (xfeq0(attack_dir.x) && xfeq0(attack_dir.z)) {
                    hitTarget = zHT_FRONT;
                } else {
                    attack_dir.safe_normalize(xVec3::m_Null);

                    F32 dot = attack_dir.dot(target->frame->mat.at);

                    if (dot > 0.7071f) {
                        hitTarget = zHT_BACK;
                    }
                    else if (dot < -0.7071f) {
                        hitTarget = zHT_FRONT;
                    }
                    else if (attack_dir.dot(target->frame->mat.right) > 0.0f) {
                        hitTarget = zHT_RIGHT;
                    } else {
                        hitTarget = zHT_LEFT;
                    }
                }
            }
        }
    } else {
        hitTarget = zHT_ENTITY;
        if (xSweptSphereToBound(sphere, &target->bound)) {
            hitIt = true;
            if (target->moreFlags & k_MORE_FLAGS_MODEL_COLL) {
                if (!target->collModel) {
                    target->collModel = target->model;
                }
                xSweptSphereResetCollision(sphere);
                if (!xSweptSphereToModel(sphere, target->collModel->Data, target->model->Mat, false)) {
                    hitIt = false;
                }
            }
        }
    }

    if (hitIt) {
        xSweptSphereGetResults(sphere);
        xVec3 direction, hitLoc, hitNorm;
        hitLoc = sphere->worldContact;
        hitNorm = sphere->worldNormal;
        xVec3Sub(direction, sphere->worldContact, sphere->worldPos);
        xVec3Normalize(&direction, &direction);

        bool hitEffect = true;
        if (target->baseType == eBaseTypeNPC) {
            lastNPCDamaged = target;
        } else if (!(target->penby & k_XENT_COLLTYPE_PC)) {
            hitEffect = false;
        } else if (!zDestructibleGetFromEntity(target)) {
            hitEnv = true;
        }
        if (hitEffect && isPlayer) {
            ((zPlayer*)attacker)->AttackHit(false);
        }

        hitObject = true;

        SendObjectHit(attacker, target, target->model ? target->model->Surf : NULL, hitTarget, &direction, &hitLoc, &hitNorm, hitDirection, hitEffect);
    }
}

void zCombat::CheckForCollisionEnv(xEnt* attacker, xEnv* env, xSweptSphere* sphere, const xVec3* hitDirection)
{
    if (xSweptSphereToEnv(sphere, env)) {
        xASSERT_FMT_L(1037, !(runningAttack->flags & zASF_USE_ENV_COLLISION_CB) || envCollisionCB,
                      "The running attack says to use the collision callback but there is no one defined");
        xSweptSphereGetResults(sphere);

        xVec3 hdng;
        xVec3Sub(hdng, sphere->worldContact, sphere->worldPos);
        xVec3Normalize(&hdng, &hdng);
        if (attacker->baseType == eBaseTypePlayer) {
            ((zPlayer*)attacker)->AttackHit(true);
        }
        bool oldHitEnv = hitEnv;
        if (!(runningAttack->flags & zASF_USE_ENV_COLLISION_CB) || envCollisionCB(attacker, sphere, env)) {
            hitEnv = true;
        }
        bool firstContact = !oldHitEnv && hitEnv;
        if (firstContact) {
            xSurface* pXSurface = zSurfaceGetSurface(sphere);
            SendObjectHit(attacker, NULL, pXSurface, zHT_ENV, &hdng, &sphere->worldContact, &sphere->worldNormal, hitDirection, true);
            zSurfaceProps* prop = (zSurfaceProps*)pXSurface->moprops;
            if (prop && prop->asset) {
                zSurfAssetIN* pZSurface = prop->asset;
                if (pZSurface->impact_sound) {
                    xSndGroupHandle pSmackSound = xSndMgrGetSoundGroup(pZSurface->impact_sound);
                    xSndMgrPlay(pSmackSound, xSnd_UNIQUE, &sphere->worldContact);
                }
            }
        }
        xSweptSphereResetCollision(sphere);
    }
}

void zCombat::SweepSphere(xEnt* attacker, xVec3* pos1, xVec3* pos2, F32 radius)
{
    xVec3 moveDirection;
    F32 moveMagnitude2;
    xVec3* moveDirectionPtr;

    if (*pos1 == *pos2) {
        moveDirection.assign(0.0f, -1.0f, 0.0f);
        moveMagnitude2 = 1.0f;
        moveDirectionPtr = NULL;
    } else {
        moveDirection.Sub(*pos2, *pos1);
        moveMagnitude2 = moveDirection.length2();
        moveDirectionPtr = &moveDirection;
    }

    moveDirection *= 1.0f / xsqrt(moveMagnitude2);

    xSweptSphere swept;

    xSweptSpherePrepare(&swept, pos1, pos2, radius, 0);
    xSweptSphereDetectInitialPenetration(swept);

    xSphere previousSphere, sphere;
    previousSphere.center = *pos1;
    previousSphere.r = radius;
    sphere.center = *pos2;
    sphere.r = radius;

    for (S32 i = 0; i < CURPLAYERS.size(); i++) {
        if (attacker != CURPLAYERS[i]) {
            CheckForCollision(attacker, CURPLAYERS[i], &swept, moveDirectionPtr);
        }
    }

    xBound tempBound;
    xBoundFromBox(tempBound, swept.box);
    CheckForCollisionWrapper callback(attacker, &swept, this, moveDirectionPtr);

    xGridCheckBound(npcs_grid, tempBound, swept.qcd, callback);
    xGridCheckBound(colls_grid, tempBound, swept.qcd, callback);
    xGridCheckBound(colls_oso_grid, tempBound, swept.qcd, callback);

    CheckForCollisionEnv(attacker, globals.sceneCur->env, &swept, moveDirectionPtr);
}

void zCombat::CheckForHit(xEnt* attacker)
{
    for (S32 i = 0; i < MAX_HIT_BONES; i++) {
        if (runningAttack->hitBones[i].bone != 0xffff) {
            F32 radius = location[i].previousSphere.r;
            if (location[i].sphere.r > radius) {
                radius = location[i].sphere.r;
            }
            SweepSphere(attacker, &location[i].previousSphere.center, &location[i].sphere.center,
                        radius);
        }
    }
}

void zCombat::StartEffect(xEnt* attacker)
{
    if (runningAttack->effect & zAE_SIMPLE_STREAK) {
        if (attacker == CURPLAYERS[0] || attacker == CURPLAYERS[1]) {
            zCommonPlayerUpgradeLevel meleeUpgrade = ((zCommonPlayer*)attacker)->GetUpgradeLevel(ezCommonPlayerUpgradeType_Melee);
            if (meleeUpgrade == ezCommonPlayerUpgradeLevel_Level2)
                punchEffect.Start(runningAttack);
        } else {
            punchEffect.Start(runningAttack);
        }
    }
    if (runningAttack->effect & zAE_TWO_BONE_STREAK) {
        xFAIL_MSG_L(1196, "Sorry, two bone streak is not currently supported.");
    }
    if (runningAttack->effect & zAE_FIST_CONE) {
        xFAIL_MSG_L(1199, "Sorry, fist_cone is not currently supported.");
    }
    if (runningAttack->effect & zAE_BODY_SLAM_RINGS) {
        zCombatEffects::start_slam_drop_ribbon();
        effectParam = 1;
    }
    if (runningAttack->effect & zAE_BODY_SLAM_DROP) {
        zCombatEffects::start_slam_drop_ribbon();
    }
    if (runningAttack->effect & zAE_BODY_SLAM_LAND) {
        zCombatEffects::start_slam_land_ribbon();
    }
}

void zCombat::StopEffect(xEnt*)
{
    if ((runningAttack->effect & zAE_SIMPLE_STREAK) || (runningAttack->effect & zAE_TWO_BONE_STREAK)) {
        punchEffect.Stop();
    }
}
void zCombat::RenderEffectModel(xEnt*)
{
    if (runningAttack && ShouldRunEffect()) {
        punchEffect.RenderModels();
    }
}
void zCombat::RenderAfterEffect(xEnt*)
{
    punchEffect.RenderEffects();
}

void zCombat::UpdateEffect(xEnt* attacker, F32 dt)
{
    if (runningAttack->effect & zAE_SIMPLE_STREAK) {
        F32 startDiff = runningAttackTimer - runningAttack->effectStart;
        punchEffect.Update(runningAttack, attacker, MIN(startDiff, dt));
    }
    if (runningAttack->effect & zAE_BODY_SLAM_RINGS) {
        static xFXRing sBodySlamRing[3] = {
            { 0xD7763300, 1.0f, { 0.0f, 0.0f, 0.0f }, 0.0f, 0.5f, 6.0f, M_PI_2, -M_PI_2, 0.5f, -0.25f, { 0xff, 0xff, 0xff, 0xff }, 32, 3, 1 },
            { 0xD7763300, 1.5f, { 0.0f, 0.0f, 0.0f }, 0.0f, 0.75f, 7.0f, M_PI_2, -M_PI_2, 0.375f, -0.1875f, { 0x7f, 0x7f, 0x7f, 0x7f }, 32, 2, 1 },
            { 0xD7763300, 2.0f, { 0.0f, 0.0f, 0.0f }, 0.0f, 1.0f, 8.0f, M_PI_2, -M_PI_2, 0.25f, -0.125f, { 0x3f, 0x3f, 0x3f, 0x3f }, 32, 1, 1 },
        };

        if (effectParam) {
            const xVec3* center = xEntGetPos(attacker);
            F32 radius = location[0].sphere.r;

            sBodySlamRing[0].ring_radius = 0.5f * (radius / 2.0f);
            xFXRingCreate(center, &sBodySlamRing[0]);

            sBodySlamRing[1].ring_radius = 0.75f * (radius / 2.0f);
            xFXRingCreate(center, &sBodySlamRing[1]);

            sBodySlamRing[2].ring_radius = radius / 2.0f;
            xFXRingCreate(center, &sBodySlamRing[2]);

            effectParam = 0;
        }
    }

    if (runningAttack->effect & zAE_BODY_SLAM_DROP) {
        zCombatEffects::update_slam_drop_ribbon(*xEntGetPos(attacker), dt);
    }
    if (runningAttack->effect & zAE_BODY_SLAM_LAND) {
        zCombatEffects::update_slam_land_ribbon(*xEntGetPos(attacker), dt);
    }
}

void zCombat::ContinueEffect()
{
    if (runningAttack->effect & zAE_SIMPLE_STREAK) {
        punchEffect.Continue(runningAttack);
    }
}

void zCombat::StartBlur(xEnt* attacker)
{
    xASSERT_L(1329, attacker->baseType == eBaseTypePlayer);
    if (!((zPlayer*)attacker)->mblur_active()) {
        if (!((zPlayer*)attacker)->mblur_activate(0.0f, 0.0f))
            return;
    }
    ((zPlayer*)attacker)->mblur_set_lifetime(runningAttack->blurEffect.life, runningAttack->blurEffect.fadeInTime);
    ((zPlayer*)attacker)->mblur_set_alpha(runningAttack->blurEffect.alpha, runningAttack->blurEffect.fadeInTime);
    runningBlur = true;
}

void zCombat::StopBlur(xEnt* attacker)
{
    if (attacker->baseType != eBaseTypePlayer)
        return;
    if (((zPlayer*)attacker)->mblur_active()) {
        ((zPlayer*)attacker)->mblur_set_lifetime(0.0f, runningAttack->blurEffect.fadeOutTime);
        ((zPlayer*)attacker)->mblur_set_alpha(0.0f, runningAttack->blurEffect.fadeOutTime);
    }
    runningBlur = false;
}

void zCombat::UpdateBlur(xEnt* attacker, F32)
{
    if (attacker->baseType != eBaseTypePlayer) {
        return;
    }
    bool run = runningAttack->blurEffect.life > 0.0f && runningAttack->blurEffect.start != runningAttack->blurEffect.end &&
               runningAttackTimer >= runningAttack->blurEffect.start &&
               (runningAttack->blurEffect.end <= runningAttack->blurEffect.start || runningAttackTimer <= runningAttack->blurEffect.end);

    if (run && !runningBlur)
        StartBlur(attacker);
    else if (!run && runningBlur)
        StopBlur(attacker);
}
