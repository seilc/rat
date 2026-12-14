#include "xCommon.h"
#include "zNPCCommon.h"

#include "iCamera.h"
#include "xDebugTweak.h"
#include "xDraw.h"
#include "xEvent.h"
#include "xGlobals.h"
#include "xModelAsset.h"
#include "xMovePoint.h"
#include "xPlatformAsset.h"
#include "xstransvc.h"
#include "xutil.h"
#include "zCheat.h"
#include "zCombat.h"
#include "zCombatSystem.h"
#include "zCam.h"
#include "zCommonPlayer.h"
#include "zForceFieldEffect.h"
#include "zSparkEmitter.h"
#include "zEntTrigger.h"
#include "zEvent.h"
#include "zGlobals.h"
#include "zGoo.h"
#include "zGrid.h"
#include "zMeshNavigation.h"
#include "zNPC.h"
#include "zNPCCommonBehavior.h"
#include "zNPCMgr.h"
#include "zNPCMove.h"
#include "zNPCNavigation.h"
#include "zPlatform.h"
#include "zPlayer.h"
#include "zRenderState.h"
#include "zScene.h"
#include "zTransient.h"

#include "decomp.h"

#include <stdio.h>
#include <string.h>

static xTWEAKABLE bool DRAW_ANIM_PHYSICS = false;

namespace {

void scale_model(xModelInstance* modelInst, F32 scale)
{
    if (scale != 1.0f) {
        do {
            modelInst->Scale.assign(scale);
            modelInst = modelInst->Next;
        } while (modelInst);
    }
}

void draw_grid(F32 angle, const xVec3& pos, F32 range); // UNUSED

DECOMP_FORCEFLOAT(0.5f)

bool is_conveyor_belt(xEnt* ent)
{
    return ent && ent->baseType == eBaseTypePlatform &&
        ent->subType == ePlatformTypeConvBelt;
}

} // namespace

static RpAtomic* TranslucentRenderCallBack(RpAtomic* atomic); // UNUSED

RwTexture* whiteTex;
static F32 FREEZING_MUL_R = 0.05f;
static F32 FREEZING_MUL_G = 0.2f;
static F32 FREEZING_MUL_B = 0.9f;
xTWEAKABLE F32 TEST_ALPHA = 1.0f;

static S32 sNPCHitPoints[NPC_TYPE_COUNT][2] = { { 0, 0 }, { 1, 1 }, { 0, 0 } };

namespace zNPC {

class StaticObjectsCallBack
{
public:
    StaticObjectsCallBack(const xSphere& sphere, xCollis* coll, U8& index, U8& startIndex, U8& endIndex)
        : sphere(&sphere), coll(coll), index(index), startIndex(startIndex), endIndex(endIndex)
    {
    }

    bool operator()(xEnt& ent)
    {
        if (index >= k_XENT_MAX_COLL) {
            return false;
        }

        if (ent.baseType == eBaseTypeStatic) {
            if (zGooIs(&ent) && globals.sceneCur->sceneID == IDTAG('M','T','0','1')) {
                return false;
            }
        }

        if (!(ent.baseType == eBaseTypePlatform && (ent.chkby & ent.penby & k_XENT_COLLTYPE_NPC))) {
            if (ent.baseType == eBaseTypeStatic) {
                if (!ent.driver) {
                    return true;
                }
            } else {
                return true;
            }
        }

        coll[index].flags = k_HIT_CALC_ALL;
        xSphereHitsBound(sphere, &ent.bound, &coll[index]);
        if (!(coll[index].flags & k_HIT_IT)) {
            return true;
        }

        if (ent.collLev == k_XENT_COLLLEV_MODEL) {
            coll[index].flags = k_HIT_CALC_ALL;
            xModelInstance* collmod = ent.collModel ? ent.collModel : ent.model;
            xSphereHitsModel(sphere, collmod, &coll[index]);
            if (!(coll[index].flags & k_HIT_IT)) {
                return true;
            }
        }

        if (startIndex == endIndex) {
            startIndex = index;
            endIndex = index + 1;
        } else if (endIndex == index) {
            endIndex++;
        }

        coll[index].oid = ent.id;
        coll[index].optr = &ent;
        index++;
        return true;
    }

private:
    const xSphere* sphere;
    xCollis* coll;
    U8& index;
    U8& startIndex;
    U8& endIndex;
};

ezHitReaction zNPCCommon::hitReactionTable[NPC_TYPE_COUNT][zHRS_Total][zHS_COUNT] = { zHR_FlyBack };

#if DEBUG || RELEASE
DECOMP_FORCEACTIVE("zNPCCommon.cpp", "start_color != 0", "%s", "xMemMgr.h", "ptr",
                   DEBUG ? "for %d bytes from %s, in %s line %d" : 0, iDebugBreak)
#endif

ezHitReaction zNPCCommon::GetDamageHitReaction(const zCombatDamageInfo& damageInfo, ezHitReactionState inState)
{
    if (damageInfo.source == zHS_LASERBEAM) {
        if (inState == zHRS_Frozen) {
            return zHR_Smash;
        } else {
            return zHR_FlyBack;
        }
    }

    if (get_current_behavior() == manager.getProjectileBehavior()) {
        xASSERT_L(332, inState == zHRS_Normal);
        ezHitReaction react = hitReactionTable[GetNPCType()][inState][damageInfo.source];
        if (react == zHR_None || react == zHR_Damage) {
            return zHR_FlyBack;
        }

        return react;
    }

    if (!get_current_behavior()->DamageTransitionAllowable()) {
        return zHR_None;
    }

    zCombat* combat = get_combat();
    if (combat->currentHitPoints - damageInfo.damage <= 0 &&
        (inState == zHRS_Frozen || hitReactionTable[GetNPCType()][inState][damageInfo.source] == zHR_Damage ||
         hitReactionTable[GetNPCType()][inState][damageInfo.source] == zHR_None)) {
        if (inState == zHRS_Frozen) {
            return zHR_Smash;
        } else {
            return zHR_FlyBack;
        }
    }

    return hitReactionTable[GetNPCType()][inState][damageInfo.source];
}

static zSparkEmitterAsset sNPCCommonDestroyShieldGeneratorSparks;
#if DEBUG || RELEASE
bool draw_npc_bounds;
bool draw_npc_combat_bounds;
bool m_bDebugAnimation;
#endif
xTWEAKABLE bool update_npcs = true;
#if DEBUG || RELEASE
bool m_bShowName = true;
bool m_bShowAnimation = true;
bool m_bShowBehavior = true;
bool m_bShowTarget;
bool m_bShowHitTarget;
bool m_bShowFrozen;
bool m_bShowRecentEvents;
bool m_bShowRecentAnimChanges;
bool m_bShowHitPoints;
bool m_bShowPosition;
bool m_bShowShield;
bool m_bShowDetection;

static xBase* reset_all(xBase* base_npc, zScene*, void*); // UNUSED
static xBase* kill_all(xBase* base_npc, zScene*, void*); // UNUSED

static void on_kill_all(const tweak_info&)
{
    zNPCMgr_KillAll();
}

static void on_reset_all(const tweak_info&)
{
}

bool zNPCCommon::static_setup()
{
    xTWEAK_BOOL("NPC OLD|debug|Draw move to", &draw_move_to, NULL, NULL, 0);
    xTWEAK_BOOL("NPC OLD|debug|Draw NPC Bounds", &draw_npc_bounds, NULL, NULL, 0);
    xTWEAK_BOOL("NPC OLD|debug|Draw NPC Combat Bounds", &draw_npc_combat_bounds, NULL, NULL, 0);
    xTWEAK_BOOL("NPC OLD|debug|Debug Animation", &m_bDebugAnimation, NULL, NULL, 0);
    xTWEAK_BOOL("NPC OLD|debug|Update NPCs", &update_npcs, NULL, NULL, 0);

    xTWEAK_BOOL("NPC OLD|List All Display|Name", &m_bShowName, NULL, NULL, 0);
    xTWEAK_BOOL("NPC OLD|List All Display|Animation", &m_bShowAnimation, NULL, NULL, 0);
    xTWEAK_BOOL("NPC OLD|List All Display|Behavior", &m_bShowBehavior, NULL, NULL, 0);
    xTWEAK_BOOL("NPC OLD|List All Display|Target", &m_bShowTarget, NULL, NULL, 0);
    xTWEAK_BOOL("NPC OLD|List All Display|Hit Target", &m_bShowHitTarget, NULL, NULL, 0);
    xTWEAK_BOOL("NPC OLD|List All Display|Frozen", &m_bShowFrozen, NULL, NULL, 0);
    xTWEAK_BOOL("NPC OLD|List All Display|Recent Events", &m_bShowRecentEvents, NULL, NULL, 0);
    xTWEAK_BOOL("NPC OLD|List All Display|Anim Changes", &m_bShowRecentAnimChanges, NULL, NULL, 0);
    xTWEAK_BOOL("NPC OLD|List All Display|Shield", &m_bShowShield, NULL, NULL, 0);
    xTWEAK_BOOL("NPC OLD|List All Display|Hit Points", &m_bShowHitPoints, NULL, NULL, 0);
    xTWEAK_BOOL("NPC OLD|List All Display|Position", &m_bShowPosition, NULL, NULL, 0);
    xTWEAK_BOOL("NPC OLD|List All Display|Detection States", &m_bShowDetection, NULL, NULL, 0);

    xTWEAK("NPC OLD|Freezing|MUL_R", &FREEZING_MUL_R, 0.0f, 1.0f, NULL, NULL, 0);
    xTWEAK("NPC OLD|Freezing|MUL_G", &FREEZING_MUL_G, 0.0f, 1.0f, NULL, NULL, 0);
    xTWEAK("NPC OLD|Freezing|MUL_B", &FREEZING_MUL_B, 0.0f, 1.0f, NULL, NULL, 0);

    xTWEAK("NPC OLD|TEST ALPHA", &TEST_ALPHA, 0.0f, 1.0f, NULL, NULL, 0);

    static const tweak_callback cb_kill_all = { on_kill_all };
    static const tweak_callback cb_reset_all = { on_reset_all };

    char prefix[] = "";
    xAUTOTWEAK_MESSAGE(prefix, "NPC OLD|debug|kill all", "Go!", &cb_kill_all, NULL, 0, false);
    xAUTOTWEAK_MESSAGE(prefix, "NPC OLD|debug|reset all", "Go!", &cb_reset_all, NULL, 0, false);

    return true;
}

S32 DM_NPC;

void zNPCCommon::debug_display()
{
    if (npc_selection) {
        xVec3 txtPos;
        txtPos.AddScale(frame->mat.pos, frame->mat.up, 2.0f);

        xDrawSetColor(g_GREEN);
        char messageTxt[2048];
        if (m_bShowName) {
            xDrawText(txtPos, xSTAssetName(id));
        }

        if (m_bShowAnimation) {
            zCombat* combat = get_combat();
            S32 hp = 0, mhp = 0;
            if (combat) {
                hp = combat->currentHitPoints;
                mhp = combat->maximumHitPoints;
            }

            txtPos.AddScale(frame->mat.up, 0.35f);
            sprintf(messageTxt, "%s %.4f %d/%d\n", model->Anim->Single->State->Name, model->Anim->Single->Time, hp, mhp);
            xDrawText(txtPos, messageTxt);
        }

        if (m_bShowBehavior) {
            txtPos.AddScale(frame->mat.up, 0.35f);
            xDrawText(txtPos, manager.getCurrentBehavior()->getName());
        }

        if (m_bShowTarget) {
            txtPos.AddScale(frame->mat.up, 0.35f);
            xEnt* target = perception.GetPriorityTarget();
            if (!target) {
                strcpy(messageTxt, "Target <none>\n");
            } else {
                sprintf(messageTxt, "Target %s\n", xSTAssetName(target->id));
            }
            xDrawText(txtPos, messageTxt);
        }

        if (m_bShowHitTarget) {
            txtPos.AddScale(frame->mat.up, 0.35f);
            sprintf(messageTxt, "Hit target %s\n", zHitTargetNames[currentCombatInfo.target]);
            xDrawText(txtPos, messageTxt);
        }

        if (m_bShowFrozen) {
            txtPos.AddScale(frame->mat.up, 0.35f);
            sprintf(messageTxt, "Freeze %f Color %f\n", freezeValue, freezeColorValue);
            xDrawText(txtPos, messageTxt);
        }

        if (m_bShowRecentAnimChanges) {
            iTime lastTime = storedAnimChanges[NPC_DEBUG_HISTORY_SIZE - 1].storedTime;
            for (S32 i = NPC_DEBUG_HISTORY_SIZE - 1; i >= 0; i--) {
                zDebugStoredAnimChanges* ac = &storedAnimChanges[i];

                txtPos.AddScale(frame->mat.up, 0.35f);

                F32 diffSec = iTimeDiffSec(ac->storedTime, lastTime);
                sprintf(messageTxt, "%3.3f %s ", diffSec, ac->animName);

                xDrawText(txtPos, messageTxt);

                lastTime = ac->storedTime;
            }
        }

        if (m_bShowRecentEvents) {
            iTime curTime = iTimeGet();
            for (S32 i = NPC_DEBUG_HISTORY_SIZE - 1; i >= 0; i--) {
                zDebugStoredEvents* se = &storedEvents[i];

                txtPos.AddScale(frame->mat.up, 0.35f);

                F32 diffSec = iTimeDiffSec(se->storedTime, curTime);
                sprintf(messageTxt, "%3.3f %s ", diffSec, zEventName(se->to_event));

                if (se->from) {
                    strcat(messageTxt, "From ");
                    const char* fromName = xSTAssetName(se->from);
                    if (fromName) {
                        strcat(messageTxt, fromName);
                    }
                }

                if (se->to_param_widget) {
                    strcat(messageTxt, "Param ");
                    const char* widgetName = xSTAssetName(se->to_param_widget);
                    if (widgetName) {
                        strcat(messageTxt, widgetName);
                    }
                }
                xDrawText(txtPos, messageTxt);
            }
        }

        if (m_bShowDetection) {
            txtPos.AddScale(frame->mat.up, 0.35f);

            if (CanDetect()) {
                strcpy(messageTxt, "Detect On, ");
            } else {
                strcpy(messageTxt, "Detect Off, ");
            }
            if (CanChase()) {
                strcat(messageTxt, "Chase On, ");
            } else {
                strcat(messageTxt, "Chase Off, ");
            }
            if (CanAttack()) {
                strcat(messageTxt, "Attack On\n");
            } else {
                strcat(messageTxt, "Attack Off\n");
            }
            if (inst->ShouldIgnoreAllDamage()) {
                strcat(messageTxt, "Ignore All Damage On\n");
            } else {
                strcat(messageTxt, "Ignore All Damage Off\n");
            }
            xDrawText(txtPos, messageTxt);
        }

        if (m_bShowShield) {
            txtPos.AddScale(frame->mat.up, 0.35f);
            sprintf(messageTxt, "Shield at %f\n", shieldCurrent);
            xDrawText(txtPos, messageTxt);
        }

        if (m_bShowPosition) {
            xVec3* pos = xEntGetPos(this);
            txtPos.AddScale(frame->mat.up, 0.35f);
            sprintf(messageTxt, "Pos %f %f %f\n", pos->x, pos->y, pos->z);
            xDrawText(txtPos, messageTxt);
        }

        if (m_bShowHitPoints) {
            zCombat* combat = get_combat();
            if (combat) {
                txtPos.AddScale(frame->mat.up, 0.35f);
                sprintf(messageTxt, "Hitpoints %d\n", combat->currentHitPoints);
                xDrawText(txtPos, messageTxt);
            }
        }

        xDrawSetColor(g_RED);
        xDrawArrow(&frame->mat.pos, &frame->mat.at, true, 3.0f);
        xDrawSetColor(g_GREEN);
        xDrawArrow(&frame->mat.pos, &frame->mat.up, true, 3.0f);
        xDrawSetColor(g_BLUE);
        xDrawArrow(&frame->mat.pos, &frame->mat.right, true, 3.0f);
        xDrawSetColor(g_WHITE);
        xDrawArrow(&currentCombatInfo.hitLocation, &currentCombatInfo.direction, true, 3.0f);
        xDrawSetColor(g_YELLOW);
        xDrawSphere((xVec3*)&model->Mat->pos, 0.5f, 0xC);
    }
}
#endif

namespace {

// UNUSED (code from Incredibles GC)
void move_wrapper(xEnt* ent, xScene*, F32, xEntFrame*)
{
    if (((zNPCCommon*)ent)->alive()) {
        ((zNPCCommon*)ent)->move();
    }
}

void bupdate_wrapper(xEnt* ent, xVec3*)
{
    if (((zNPCCommon*)ent)->alive()) {
        ((zNPCCommon*)ent)->update_bounds();
    }
}

void event_wrapper(xBase* from, xBase* to, U32 to_event, const F32* to_param, xBase* to_param_widget, U32 to_param_widget_id)
{
    if (((zNPCCommon*)to)->alive()) {
        ((zNPCCommon*)to)->systemEvent(from, to, to_event, to_param, to_param_widget, to_param_widget_id);
    }
}

} // namespace

static void onChange(const tweak_info& info); // UNUSED

xModelInstance* zNPCCommonFindFXModel(U32 modelID)
{
    xModelInstance* minstance = NULL;
    RpAtomic* imodel = (RpAtomic*)xSTFindAsset(modelID);
    if (imodel) {
        minstance = xModelInstanceAlloc(imodel, NULL, 0);
        xModelInstanceSetIDSafe_L(827, minstance, modelID);
    }

    return minstance;
}

#if DEBUG || RELEASE
void zNPCCommon::StoreEvent(xBase* from, xBase* to, U32 to_event, F32* to_param, xBase* to_param_widget)
{
    zDebugStoredEvents* se = &storedEvents[NPC_DEBUG_HISTORY_SIZE - 1];
    if (se->from != from || se->to != to || se->to_event != to_event || se->to_param != to_param ||
        se->to_param_widget != to_param_widget) {
        for (S32 i = 1; i < NPC_DEBUG_HISTORY_SIZE; i++) {
            storedEvents[i - 1] = storedEvents[i];
        }
        se = &storedEvents[NPC_DEBUG_HISTORY_SIZE - 1];
        se->storedTime = iTimeGet();
        se->from = from;
        se->to = to;
        se->to_event = to_event;
        se->to_param = to_param;
        se->to_param_widget = to_param_widget;
    }
}

void zNPCCommon::StoreAnimChange()
{
    for (S32 i = 1; i < NPC_DEBUG_HISTORY_SIZE; i++) {
        storedAnimChanges[i - 1] = storedAnimChanges[i];
    }

    S32 idx = NPC_DEBUG_HISTORY_SIZE - 1;
    storedAnimChanges[idx].storedTime = iTimeGet();
    strncpy(storedAnimChanges[idx].animName, model->Anim->Single->State->Name,
            sizeof(storedAnimChanges[idx].animName));
}
#endif

zNPCCommon::zNPCCommon()
{
    nukeTransient = NULL;
    moveToTransient = NULL;
    animTestState = NULL;
    playTauntState = NULL;
    playCustomTransient = NULL;
    interestingIdleState = NULL;

    interestPointerGroup = NULL;
#if DEBUG || RELEASE
    debug_name = NULL;
#endif
}

zNPCCommon::~zNPCCommon()
{
    manager.exit();
}

void zNPCCommon::SceneSetup()
{
    whiteTex = (RwTexture*)xSTFindAsset(xStrHash("npc_freezing_white"));

    sNPCCommonDestroyShieldGeneratorSparks.SetDefaults();
    sNPCCommonDestroyShieldGeneratorSparks.num_sparks = 10;
    sNPCCommonDestroyShieldGeneratorSparks.period = 0.3f;
    sNPCCommonDestroyShieldGeneratorSparks.dir_vary = 90.0f;
    sNPCCommonDestroyShieldGeneratorSparks.lifetime_min = 0.4f;
    sNPCCommonDestroyShieldGeneratorSparks.lifetime_rand = 0.2f;
}

#if DEBUG || RELEASE
DECOMP_FORCEACTIVE("play")
#endif

void zNPCCommon::create_anim_table(xAnimTable* table)
{
    zNPCCommonNukeTransient::create_anim_table(table);

    xAnimTableNewState(table, "ERROR", AnimState_EndStop, 0, 1.0f, NULL, NULL, 0.0f, NULL, NULL,
                       NULL);

    xAnimTableNewTransition(table, "*", "ERROR", NULL, ErrorCB, AnimTransition_Default, 0, 0.0f, 0.0f, 0, 0, 0.1f);
}

void zNPCCommon::apply_anim_physics()
{
    if (model->Anim && (model->Anim->Single->SingleFlags & AnimSingle_PhysDisp)) {
        if (model->Anim->Single->State->Data->FileFlags & AnimFile_PhysicsKillVelY) {
            frame->vel.y = 0.0f;
        }

        F32 yawDisp = model->Anim->Single->YawDisp;
        if (yawDisp != 0.0f) {
            xMat3x3 rot;
            xMat3x3RotY(&rot, yawDisp);
            xMat3x3Mul(&frame->mat, &rot, &frame->mat);
        }

        xVec3 disp;
        xMat3x3RMulVec(&disp, &frame->mat, &model->Anim->Single->PhysDisp);
        xVec3AddTo(frame->setDpos(), disp);

        xVec3Init(&model->Anim->Single->PhysDisp, 0.0f, 0.0f, 0.0f);
        model->Anim->Single->YawDisp = 0.0f;
        model->Anim->Single->SingleFlags &= ~AnimSingle_PhysDisp;

        if (DRAW_ANIM_PHYSICS) {
            xAnimSingle* single = model->Anim->Single;
            xAnimState* state = single->State;
            F32 time = 0.0f;

            if (state->Data->PhysicsData) {
                xVec3 initPos, currPos, lastPos;
                F32 yaw;
                xAnimPhysicsEval(state->Data->PhysicsData, single->Time, &initPos, &yaw);
                xMat3x3 rot;
                if (yaw != 0.0f) {
                    xMat3x3RotY(&rot, -yaw);
                    xMat3x3Mul(&rot, &rot, &frame->mat);
                } else {
                    xMat3x3Copy(&rot, &frame->mat);
                }

                xMat3x3RMulVec(&initPos, &rot, &initPos);
                xVec3Inv(&initPos, &initPos);
                xVec3AddTo(initPos, frame->mat.pos);
                xVec3AddTo(initPos, frame->getDpos());
                lastPos = initPos;

                xDrawSetColor(g_RED);
                while (time < state->Data->Duration) {
                    time += 0.008f;
                    xAnimPhysicsEval(state->Data->PhysicsData, time, &currPos, &yaw);
                    xMat3x3RMulVec(&currPos, &rot, &currPos);
                    xVec3AddTo(&currPos, &initPos);
                    xDrawLine(&lastPos, &currPos);
                    xVec3Copy(&lastPos, &currPos);
                }

                xVec3* table = state->Data->PhysicsData->tranTable;
                S32 count = state->Data->PhysicsData->tranCount;
                xVec3* finalPos = &table[count - 1];
                xprintf("AnimPhysics -> (%4.2f, %4.2f, %4.2f)\n", finalPos->x, finalPos->y,
                        finalPos->z);
            }
        }
    }
}

bool zNPCCommon::CanHelperAITarget()
{
    zCombat* combat = get_combat();
    xASSERT_L(1036, combat);
    if (!combat) {
        return false;
    }
    if (combat->currentHitPoints <= 0) {
        return false;
    }
    if (inst && (!inst->ShouldHaveData() || !inst->get_flags().activated)) {
        return false;
    }

    if (manager.IsInDamageBehavior()) {
        return false;
    }
    return true;
}

xEnt* zNPCCommon::GetAttackingPlayerEnt()
{
    if (attackingPlayerTimer > 0.0f) {
        return attackingPlayerEnt;
    }

    return NULL;
}

void zNPCCommon::SetAttackingPlayerEnt(xEnt* inAttackingPlayer, F32 inTime)
{
    attackingPlayerEnt = inAttackingPlayer;
    attackingPlayerTimer = inTime;
}

void zNPCCommon::check_transient_damage()
{
    zTransient::damage_result hits[8];
    xBox box;
    xBoundGetBox(box, bound);
    S32 hits_found = zTransient::check_damage(hits, box, 8, k_XENT_COLLTYPE_NPC,
                                              k_ZTRANSIENT_TYPE_ALL);
    zTransient::damage_result* hit = hits;
    zTransient::damage_result* end_hit = hit + hits_found;
    while (hit != end_hit) {
        if (xBoundHitsBound(bound, hit->bound)) {
            const xVec3& hitcenter = *xBoundCenter(&hit->bound);
            if (hit->knockbackDir == xVec3::m_Null) {
                const xVec3& npccenter = *xBoundCenter(&bound);
                xVec3 hitdir = { 0.0f, 0.0f, 0.0f };

                xVec3SubMacro(&hitdir, &npccenter, &hitcenter); hitdir.up_normalize();

                hit->knockbackDir = hitdir;
            }

            zCombatDamageInfo info;
            if (hit->source == zHS_FIRE) {
                info.flags |= 0x1;
            }
            info.from = NULL;
            info.damage = hit->damage;
            info.source = hit->source;
            info.target = zHT_GENERAL;
            info.knockback.x = hit->knockbackDir.x * hit->knockbackAmt;
            info.knockback.y = hit->knockbackDir.y * hit->knockbackAmt;
            info.knockback.z = hit->knockbackDir.z * hit->knockbackAmt;
            info.hitLocation = hitcenter;
            zCombatDamage(this, info);
        }
        hit++;
    }
}

void zNPCCommon::timestep(xScene* xscn, F32 dt)
{
    if (update_npcs) {
        if (model && frame) {
            xVec3Copy(&frame->oldvel, &frame->vel);
            frame->oldmat = frame->mat;
            xRotCopy(&frame->oldrot, &frame->rot);
            xMat4x3Copy(&frame->mat, xModelGetFrame(model));
            xVec3Init(frame->setDpos(), 0.0f, 0.0f, 0.0f);
            frame->mode = 0;
        }

        if (alive()) {
            update_npc(dt);

            if (commonFlags.cast_shadow && !commonFlags.complex_shadow && simpShadow->alpha) {
                U32 boneIndex = GetShadowBoneIndex();
                if (boneIndex > model->BoneCount) {
                    boneIndex = 0;
                }
                if (boneIndex == 0) {
                    xShadowSimple_Add(simpShadow, this, shadow_radius);
                } else {
                    xMat4x3 boneMat;
                    xModelGetBoneMat(boneMat, *model, boneIndex);
                    xShadowSimple_Add(simpShadow, &boneMat, shadow_radius);
                }
            }
        }

        if (alive()) {
#if DEBUG || RELEASE
            if (DM_NPC == xDebugModeGet() || npc_selection) {
                debug_display();
                debug_render();
            }

            if (draw_npc_bounds) {
                xDrawSetColor(0, 0, 255);
                switch (bound.type) {
                case k_XBOUNDTYPE_SPHERE:
                    xDrawSphere(&bound.sph);
                    break;
                case k_XBOUNDTYPE_OBB:
                    xDrawBox(&bound.box.box, &frame->mat);
                    break;
                case k_XBOUNDTYPE_BOX:
                    xDrawBox(&bound.box.box);
                    break;
                }
            }

            if (draw_npc_combat_bounds) {
                zCombat* combat = get_combat();
                if (combat) {
                    xHierarchyBoundDraw(&combat->bounds, 55, 55, 255, 100, 255, 255, 0, 255, -1, 255, 255, 255, 255);
                }
            }
#endif

            if (model) {
                F32 originalSpeed = model->Anim->Single->CurrentSpeed;
                F32 frozenSpeed = 1.0f;
                if (!IsFrozen()) {
                    F32 factor = xsqr(1.0f - freezeValue);
                    factor = CLAMP(factor, 0.1f, 1.0f);
                    frozenSpeed = originalSpeed * factor;
                    model->Anim->Single->CurrentSpeed = frozenSpeed;
                }

                xModelUpdate(model, dt);

                if (!IsFrozen() && model->Anim->Single->CurrentSpeed == frozenSpeed) {
                    model->Anim->Single->CurrentSpeed = originalSpeed;
                }
            }

            if (zCombatGetFrom(this)) {
                zCombatSystemUpdateEntity(this, dt);
            }
        }
        xEntEndUpdate(this, xscn, dt);
        inst->update_matrix(frame->mat);
        lastAnimTime = model->Anim->Single->Time;
    }
}

void zNPCCommon::ExitingSpawnState()
{
    if (inst && inst->InSpawnState()) {
        inst->SetSpawnState(false);

        delayedFinishedSpawningEvent = true;

        perception.ForceCompleteUpdate();
        navigation_behavior->reset();

        inst->ExitingSpawnState();

        xASSERT_FMT_L(1302, navigation_behavior->HasNavmesh(), "NPC %s has spawned off the navmesh.", xSceneID2Name(xglobals->sceneCur, id));
    }
}

bool zNPCCommon::IsGrabbable()
{
    if (((zCommonPlayer*)CURPLAYERS[0])->GetUpgradeLevel(ezCommonPlayerUpgradeType_Distance) > ezCommonPlayerUpgradeLevel_Normal) {
        return manager.getCurrentBehavior() == manager.getDamageBehavior();
    }

    return false;
}

void zNPCCommon::CheckForDrivable(F32)
{
    zNPCCommon& npc = *this;

    xEntCollis collisionRecords;
    memset(&collisionRecords, 0, sizeof(collisionRecords));

    xBound tempBound;
    tempBound.type = k_XBOUNDTYPE_SPHERE;
    xSphere sphere;
    sphere.center = npc.frame->mat.pos;
    sphere.r = npc.bound.sph.r;
    sphere.center.y += sphere.r - 0.05f;

    xQuickCullForSphere(&tempBound.qcd, &sphere);
    tempBound.sph = sphere;

    collisionRecords.stat_sidx = collisionRecords.idx;
    collisionRecords.stat_eidx = collisionRecords.idx;

    StaticObjectsCallBack checkPlatforms(sphere, collisionRecords.colls, collisionRecords.idx, collisionRecords.stat_sidx, collisionRecords.stat_eidx);

    xGridCheckBound(colls_grid, tempBound, tempBound.qcd, checkPlatforms);
    xGridCheckBound(colls_oso_grid, tempBound, tempBound.qcd, checkPlatforms);

    if (collisionRecords.stat_eidx > collisionRecords.stat_sidx) {
        S32 i;
        xEnt* floorEntity = NULL;
        for (i = collisionRecords.stat_sidx; i < collisionRecords.stat_eidx; i++) {
            xCollis* collisionRec = &collisionRecords.colls[i];
            if (collisionRec->optr) {
                xCollsIdx collsIndex = xCollideGetCollsIdx(collisionRec, &collisionRec->tohit, &frame->mat);
                if (collsIndex == k_XCOLLS_IDX_FLOOR) {
                    floorEntity = (xEnt*)collisionRec->optr;
                    if ((floorEntity->baseType == eBaseTypePlatform && npc.npcDrive.driver != floorEntity) ||
                        (floorEntity->baseType == eBaseTypeStatic && floorEntity->driver != floorEntity)) {
                        if (npc.npcDrive.driver == floorEntity) {
                            break;
                        }
                    }
                }
            }
        }

        if (floorEntity) {
            xEnt* driver = NULL;
            if (floorEntity->baseType == eBaseTypePlatform) {
                driver = floorEntity;
            } else if (floorEntity->baseType == eBaseTypeStatic && floorEntity->driver) {
                driver = floorEntity->driver;
            } else {
                char tempString[256];
                sprintf(tempString, "Trying to drive NPC %s with driver %s. The driver is not a platform nor a drivenBy simple object!", xSTAssetName(npc.id), xSTAssetName(floorEntity->id));
                xFAIL_ONCE_L(1408, "%s", tempString);
            }

            if (driver != npc.npcDrive.driver) {
                xEntDriveDismount(&npc.npcDrive, 0.0f);

                if (driver) {
                    xEntDriveMount(&npc.npcDrive, driver, 0.15f, NULL);
                } else {
                    npc.npcDrive.driver = NULL;
                }
            }
        } else if (npc.npcDrive.driver) {
            xEntDriveDismount(&npc.npcDrive, 0.0f);
            npc.npcDrive.driver = NULL;
        }
    } else {
        if (npc.npcDrive.driver) {
            xEntDriveDismount(&npc.npcDrive, 0.0f);
        }
        npc.npcDrive.driver = NULL;
    }
}

void zNPCCommon::CheckForSlowCollisionVolume()
{
    xVec3 npcPos = frame->mat.pos;
    zEntTrigger* trigger = zSpecialTriggersTree::IntersectingSphere(npcPos, bound.sph.r,
                                                                    eSlowEnemyCollisionVolume, 0);
    if (!inSlowEnemyCollisionVolume && trigger) {
        inSlowEnemyCollisionVolume = true;
    } else if (inSlowEnemyCollisionVolume && !trigger) {
        inSlowEnemyCollisionVolume = false;
        xEntDriveDismount(&npcDrive, 0.0f);
        npcDrive.oldDriver = NULL;
    }
}

#if DEBUG || RELEASE
DECOMP_FORCEACTIVE("shieldRechargeRate < shieldDepletionRate")
#endif

bool zNPCCommon::ShieldHasEnergyToDeploy()
{
    return shieldCurrent > 0.0f;
}

void zNPCCommon::update_npc(F32 dt)
{
    if (!inst->HasNuke() && nukeIcon) {
        xModelInstanceFree_L(nukeIcon, true, 1520);

        for (S32 i = 0; i < 6; i++) {
            xModelInstanceFree_L(nukeRings[i], true, 1524);
        }

        nukeIcon = NULL;
    }

    if (!IsGrabbable() && stunIcon) {
        xModelInstanceFree_L(stunIcon, true, 1532);

        stunIcon = NULL;
    }

    attackingPlayerTimer -= dt;

    check_transient_damage();

    perception.UpdateComplete(dt, false);
    perception.UpdateBasics(dt);

    UpdateFrozen(dt);

    BehaviorUpdate(dt);

    if (npcDrive.driver && is_conveyor_belt(npcDrive.driver)) {
        zPlatform* belt = (zPlatform*)npcDrive.driver;
        F32 beltSpeed = belt->plat_asset->cb.speed;
        xVec3 disp;
        disp.assign(beltSpeed * dt, 0.0f, 0.0f);
        xMat3x3RMulVec(&disp, &npcDrive.driver->frame->mat, &disp);
        frame->mat.pos += disp;
    } else {
        xEntDriveUpdate(&npcDrive, globals.sceneCur, dt);
    }

    UpdateBlurs(dt);

    if (alive()) {
        CheckForSlowCollisionVolume();

        if (commonFlags.noDamageSmoke) {
            commonFlags.noDamageSmoke = false;
        }

        manager.update(dt);
        if (delayedFinishedSpawningEvent) {
            zEntEvent(this, this, eEventNPCFinishedSpawning);
        }
        delayedFinishedSpawningEvent = false;

        if (pflags & k_XENT_HAS_VELOCITY) {
            if (inSlowEnemyCollisionVolume && manager.getCurrentBehavior() != manager.getProjectileBehavior() &&
                manager.getCurrentBehavior() != manager.getThrowBehavior()) {
                pflags |= k_XENT_HAS_GRAVITY;
            } else {
                pflags &= (U8)~k_XENT_HAS_GRAVITY;
            }
            xEntApplyPhysics(this, globals.sceneCur, dt);
        }

        apply_anim_physics();

        if (navigation_behavior) {
            navigation_behavior->collide(dt);

            if (inSlowEnemyCollisionVolume && manager.getCurrentBehavior() != manager.getProjectileBehavior() &&
                manager.getCurrentBehavior() != manager.getThrowBehavior()) {
                xVec3 initialDisp = { 0.0f, 0.0f, 0.0f };
                xSphere sphere;
                sphere = bound.sph;
                sphere.center = frame->mat.pos;
                sphere.center.y += sphere.r;
                zMeshNavigationCommon::SimpleSweptSphereCollide(*this, sphere, initialDisp, frame->setDpos());
            }
            navigation_behavior->apply_dpos(dt);
            navigation_behavior->update_stuck(dt);
        }

        if (aboutToBeHitBy && !xEntIsEnabled(aboutToBeHitBy)) {
            ResetHitBy();
        }

        if (pflags & k_XENT_IS_MOVING) {
            xEntMove(this, globals.sceneCur, dt);
        }

        if (inSlowEnemyCollisionVolume) {
            CheckForDrivable(dt);
        }

        if (perception.GetPriorityTargetDistance() != -1.0f &&
            perception.GetPriorityTargetDistance() <= near_target_radius &&
            (!get_combat() || get_combat()->currentHitPoints > 0)) {
            if (perception.IsPriorityTargetAPlayer()) {
                ((zPlayer*)perception.GetPriorityTarget())->SetEnemyIsNear(true);
            }
        }

        NPCFXUpdate(dt);

        if (FunkyCheatEffective()) {
            if (gCheats.bigCritters) {
                F32 maxScale = GetFunkyCheatScale();
                if (model->Scale.x < maxScale) {
                    F32 maxChange = dt * ((maxScale - originalScale) / 2.0f);

                    xModelInstance* m = model;
                    while (m) {
                        m->Scale.assign(MIN(maxScale, m->Scale.x + maxChange));
                        m = m->Next;
                    }
                }
            } else if (model->Scale.x > originalScale) {
                F32 maxChange = dt * (-(GetFunkyCheatScale() - originalScale) / 2.0f);

                xModelInstance* m = model;
                while (m) {
                    m->Scale.assign(MAX(originalScale, m->Scale.x + maxChange));
                    m = m->Next;
                }
            }
        }
    } else {
        inSlowEnemyCollisionVolume = false;
        npcDrive.driver = NULL;
    }

    if (skipThaw) {
        skipThaw = false;
    }
    if (commonFlags.firstUpdate) {
        commonFlags.firstUpdate = false;
    }
}

void zNPCCommon::NPCFXUpdate(F32)
{
}

void zNPCCommon::add_states(xAnimTable* table)
{
    manager.add_states(table);
}

void zNPCCommon::add_transitions(xAnimTable* table)
{
    manager.add_transitions(table);
}

zCombat* zNPCCommon::get_combat()
{
    return zCombatGetFrom(this);
}

void zNPCCommon::deliver_damage(const zCombatDamageInfo& damageInfo)
{
    if (damageInfo.source != zHS_LASERBEAM && !manager.getCurrentBehavior()->DamageCanBeDealt()) {
        return;
    }

    if (inst->ShouldIgnoreAllDamage()) {
        return;
    }

    bool npcHit = false;
    if (damageInfo.from && damageInfo.from->baseType == eBaseTypeNPC) {
        switch (damageInfo.source) {
        case zHS_LASER:
        case zHS_ENEMY_DAMAGE:
            return;
        case zHS_ENEMY_FLYBACK:
            npcHit = true;
            break;
        default:
            xASSERT_L(1784,
                      !"Enemies should only deliver zHS_ENEMY_DAMAGE, zHS_LASER & zHS_ENEMY_FLYBACK damage");
        }
    }

    if (damageInfo.from == this) {
        return;
    }

    zCombat* combat = get_combat();
    if (!combat || combat->currentHitPoints <= 0) {
        return;
    }
    if (!npcHit) {
        S16 beforeHitPoints = combat->currentHitPoints;
        combat->currentHitPoints -= damageInfo.damage;

        if (damageInfo.from && damageInfo.from->baseType == eBaseTypePlayer) {
            zPlayer* fromPlayer = (zPlayer*)damageInfo.from;
            fromPlayer->RegisterDamage(damageInfo.damage, damageInfo.source);
        }

        if (combat->currentHitPoints <= 0) {
            combat->currentHitPoints = 0;
            if (damageInfo.source != zHS_NUKE_MRI) {
                DECOMP_FORCEVREGS(0);
            }
        } else {
            if (beforeHitPoints == combat->maximumHitPoints) {
                zEntEvent(this, eEventNPCHasTakenDamage);
            }

            S32 quarterHealth = combat->maximumHitPoints / 4;

            if (combat->currentHitPoints <= quarterHealth * 3 && beforeHitPoints > quarterHealth * 3) {
                zEntEvent(this, eEventNPCThreeQuarterHealth);
            }

            if (combat->currentHitPoints <= quarterHealth * 2 && beforeHitPoints > quarterHealth * 2) {
                zEntEvent(this, eEventNPCHalfHealth);
            }

            if (combat->currentHitPoints <= quarterHealth && beforeHitPoints > quarterHealth) {
                zEntEvent(this, eEventNPCQuarterHealth);
            }
        }
    }

    if (!npcHit) {
        combat->lastHitDamage = damageInfo.damage;
    } else {
        combat->lastHitDamage = 0;
    }
    combat->lastHitSource = damageInfo.source;
    combat->lastHitTarget = damageInfo.target;
}

bool zNPCCommon::valid_damage(const zCombatDamageInfo& damageInfo)
{
    if (hitByThrowable) {
        hitByThrowable = false;
        if (aboutToBeHitBy) {
            if (aboutToBeHitBy == lastHitBy) {
                return false;
            }

            lastHitBy = aboutToBeHitBy;
        }
    }

    if (commonFlags.invincible) {
        return false;
    }
    if (!damageInfo.from) {
        return true;
    }
    if (damageInfo.from->baseType == eBaseTypeNPC) {
        switch (damageInfo.source) {
        case zHS_PROJECTILE:
        case zHS_LASER:
        case zHS_ENEMY_DAMAGE:
            return false;
        case zHS_ENEMY_FLYBACK:
            return true;
        default:
            xASSERT_L(1912, !"Enemies should only deliver zHS_PROJECTILE, zHS_LASER, zHS_ENEMY_DAMAGE & zHS_ENEMY_FLYBACK damage");
        }
    }

    return damageInfo.from != this;
}

void zNPCCommon::AdjustDamage(zCombatDamageInfo& newInfo)
{
    if (newInfo.from && newInfo.from->baseType == eBaseTypePlayer) {
        const zPlayer& player = *(zPlayer*)newInfo.from;

        if (!player.Get_humanPlayer()) {
            newInfo.damage = newInfo.damage * 0.75f + 0.5f;
        }
        if (gCheats.makeEasier) {
            newInfo.damage *= 2;
        } else if (gCheats.makeHarder) {
            newInfo.damage = newInfo.damage * 0.5f + 0.5f;
        }
    }

    if (newInfo.source != zHS_NUKE_MRI && newInfo.source != zHS_NUKE_FRO) {
        perception.DamagedBy((xEnt*)newInfo.from);
    }
    SetKiller((xEnt*)newInfo.from);
}

void zNPCCommon::PlayDamageSound()
{
    U32 sndID = 0, sndID2 = 0, loopSndID = 0;

    if (sndID) {
        xSndGroupHandle soundGroupHandle = xSndMgrGetSoundGroup(sndID);
        if (soundGroupHandle) {
            xSndMgrPlay(soundGroupHandle, 0, xEntGetPos(this));
        }
    }
    if (sndID2) {
        xSndGroupHandle soundGroupHandle2 = xSndMgrGetSoundGroup(sndID2);
        if (soundGroupHandle2) {
            xSndMgrPlay(soundGroupHandle2, 0, xEntGetPos(this));
        }
    }
    if (loopSndID && hackE3LoopingSoundHandle == 0) {
        xSndGroupHandle soundGroupHandle = xSndMgrGetSoundGroup(loopSndID);
        if (soundGroupHandle) {
            hackE3LoopingSoundHandle = xSndMgrPlay(soundGroupHandle, 0, xEntGetPos(this));
        }
    }
}

void zNPCCommon::damage(const zCombatDamageInfo& damageInfo)
{
    if (valid_damage(damageInfo)) {
        zCombatDamageInfo newInfo = damageInfo;

        AdjustDamage(newInfo);

        manager.damage(newInfo);
        deliver_damage(newInfo);
        PlayDamageSound();
    }
}

void zNPCCommon::AboutToBeHitBy(xEnt* thrown)
{
    if (thrown) {
        aboutToBeHitBy = thrown;
        hitByThrowable = true;
    }
}

void zNPCCommon::scene_setup()
{
    manager.staticSetup();
}

void zNPCCommon::BeforeAnimMatrices(xAnimPlay* play, xQuat* quat, xVec3* tran, S32 boneCount)
{
    zNPCCommon* pBase = (zNPCCommon*)play->Object;
    pBase->before_anim_matrices(play, quat, tran, boneCount);
}

void zNPCCommon::before_anim_matrices(xAnimPlay* play, xQuat* quat, xVec3* tran, S32 boneCount)
{
    manager.beforeAnimMatrices(play, quat, tran, boneCount);
}

struct xNPCSettingsIN2Asset
{
    U32 count;
    xModelAssetParam param;
};
void zNPCCommon::init(zNPCInstance* init_inst)
{
    inst = init_inst;
    NPCFXdt = 0.0f;
    attackingPlayerTimer = 0.0f;
    attackingPlayerEnt = NULL;
    blurInstance = NULL;
    nukeIcon = NULL;
    stunIcon = NULL;
    shieldGenerator = NULL;
    destroyShieldGeneratorTimer = 0.0f;
    destroyShieldSparkTimer = 0.0f;

    const zNPCAssetIN2* npcAsset = inst->get_npc_asset();

#if DEBUG || RELEASE
    if (!debug_name) {
        debug_name = xSceneID2Name(xglobals->sceneCur, npcAsset->ent_asset.id);
    }
    static bool __bSetStatics = false;
    if (!__bSetStatics) {
        __bSetStatics = static_setup();
    }
#endif

    xEntInit(this, (xEntAsset*)&npcAsset->ent_asset);
    bupdate = bupdate_wrapper;
    eventFunc = event_wrapper;

    navigation_behavior = NULL;

    collType = k_XENT_COLLTYPE_NPC;
    collLev = k_XENT_COLLLEV_BOUND;
    bound.type = k_XBOUNDTYPE_SPHERE;
    moreFlags |= k_MORE_FLAGS_HITTABLE;
    collis = NULL;
    baseFlags |= k_XBASE_IS_NPC;

    zEntParseModelInfo(this, npcAsset->ent_asset.modelInfoID);

    xEntInitForType(this);

    chkby |= k_XENT_COLLTYPE_DYN | k_XENT_COLLTYPE_NPC;
    commonFlags.old_chkby = chkby;

    frame = (xEntFrame*)xMEMALLOC_L(sizeof(xEntFrame), 0, eMemMgrTag_EntityMisc, IDTAG('N','B','A','S'), 2087);
    memset(frame, 0, sizeof(xEntFrame));

    if (linkCount) {
        link = (xLinkAsset*)(npcAsset + 1);
    } else {
        link = NULL;
    }

    globalParameters = zEntGetModelParams(npcAsset->ent_asset.modelInfoID, &globalParametersSize);

    if (npcAsset->settingsHashID) {
        U32 bufsize;
        xNPCSettingsIN2Asset* settingsAsset = (xNPCSettingsIN2Asset*)xSTFindAsset(npcAsset->settingsHashID, &bufsize);
        xASSERT_FMT_L(2104, settingsAsset, "Cannot find asset ID 0x%08x for NPC with id 0x%08x", npcAsset->settingsHashID, asset->id);
        overrideParametersSize = bufsize - 4;
        overrideParameters = &settingsAsset->param;
    } else {
        overrideParametersSize = 0;
        overrideParameters = NULL;
    }

    bool tempBool;
    GetParameter("Collision", &tempBool, true);
    GetParameter("NoAttackDuringCinematic", &off_during_cinematic, true);
    freezeMultiplier = GetFreezeTime();

    if (!tempBool) {
        chkby &= (U8)~k_XENT_COLLTYPE_PC;
        commonFlags.old_chkby = chkby;
    }

    simpShadow = NULL;
    entShadow = NULL;
    GetParameter("CastShadow", &tempBool, true);
    commonFlags.cast_shadow = tempBool;
    GetParameter("ComplexShadow", &tempBool, false);
    commonFlags.complex_shadow = tempBool;

    commonFlags.invincible = false;
    commonFlags.firstUpdate = true;
    commonFlags.noDamageSmoke = false;
    if (commonFlags.cast_shadow) {
        simpShadow = (xShadowSimpleCache*)xMEMALLOC_L(sizeof(xShadowSimpleCache), 0, eMemMgrTag_EntityMisc, 0, 2145);
        if (commonFlags.complex_shadow) {
            entShadow = (xEntShadow*)xMEMALLOC_L(sizeof(xEntShadow), 0, eMemMgrTag_EntityMisc, 0, 2148);
            xVec3Copy(&entShadow->pos, &asset->pos);
            xVec3Init(&entShadow->vec, 0.0f, 1.0f, 0.0f);
            entShadow->shadowModel = NULL;
        }
    }

    xEntSetup(this);

    pflags &= (U8)~k_XENT_HAS_GRAVITY;

    move_speed_multiply = 1.0f;
    F32 scale = 1.0f;
#if DEBUG || RELEASE
    tweak_use_bounding_box = bound.type != k_XBOUNDTYPE_SPHERE;
    tweak_scale = scale;
#endif

    if (commonFlags.cast_shadow) {
        xShadowSimple_CacheInit(simpShadow, this);
        if (commonFlags.complex_shadow) {
            shadow_strength = 0.3f;
        } else {
            xSphere s;
            xBoundGetSphere(s, bound);
            GetParameter("ShadowRadius", &shadow_radius, 1.25f * s.r);
            simpShadow->alpha = 0x50;
        }
    }

    GetParameter("IncrediPowerPoints", &incredi_power_points, 0);
    GetParameter("GrabBone", &grab_bone, -1);
    GetParameter("GrabOffset", &grab_offset, g_O3);
    GetParameter("Mass", &mass, 1.0f);

    const char* group_name;
    GetParameter("NPCGroup", &group_name, "default_group");
    group_data = (group*)zSceneFindObject(xStrHash(group_name));

    model->Anim->BeforeAnimMatrices = BeforeAnimMatrices;

    user_data = NULL;

    perception.Reset(this);

    commonFlags.carried = false;
    GetParameter("NearPlayerRadius", &near_target_radius, 15.0f);

    GetParameter("BlockDir", (U32*)&blockDirection, 0);

    get_type();

    commonFlags.human = false;

    inJumpVolume = false;
    inSlowEnemyCollisionVolume = false;

    if (npcAsset->interestPointerGroupID) {
        interestPointerGroup = (xGroup*)zSceneFindObject(npcAsset->interestPointerGroupID);
    }
}

void zNPCCommon::SetDefaultLightKit()
{
    const zNPCAssetIN2* npcAsset = inst->get_npc_asset();

    xLightKit* lightKit = NULL;

    zEnv* zen = globals.sceneCur->zen;
    xEnvAsset* easset = zen->easset;

    if (easset->objectLightKit) {
        lightKit = (xLightKit*)xSTFindAsset(easset->objectLightKit);
    }
    if (!lightKit && easset->bspLightKit) {
        lightKit = (xLightKit*)xSTFindAsset(easset->bspLightKit);
    }
    if (npcAsset->lightKitID) {
        lightKit = (xLightKit*)xSTFindAsset(npcAsset->lightKitID);
    }
    xASSERT_DESIGN_L(2259, lightKit && model, "Bad initialization... Cannot set the default enemy light kit!");
    xModelSetLightKit(model, lightKit, 0.0f);
}

void zNPCCommon::revive()
{
    activate();
}

void zNPCCommon::activate()
{
    reset();

    if (nukeIcon) {
        xModelInstanceFree_L(nukeIcon, true, 2275);

        for (S32 i = 0; i < 6; i++) {
            xModelInstanceFree_L(nukeRings[i], true, 2279);
        }

        nukeIcon = NULL;
    }

    if (stunIcon) {
        xModelInstanceFree_L(stunIcon, true, 2287);
        stunIcon = NULL;
    }

    if (shieldGenerator) {
        xModelInstanceFree_L(shieldGenerator, true, 2293);
        shieldGenerator = NULL;
    }

    if (HasDodgeAbility()) {
        shieldGenerator = zNPCCommonFindFXModel(xStrHash("bot_shield_gen.dff"));
    }

    destroyShieldGeneratorTimer = 0.0f;
    destroyShieldSparkTimer = 0.0f;

    inst->set_activated(true);
    chkby = commonFlags.old_chkby;
    penby = k_XENT_COLLTYPE_PC;
    xGridAdd(&npcs_grid, this);
    xEntShow(this);
    xEntEnable(this);

    SetDefaultLightKit();
}

void zNPCCommon::deactivate()
{
    if (nukeIcon) {
        xModelInstanceFree_L(nukeIcon, true, 2321);

        for (S32 i = 0; i < 6; i++) {
            xModelInstanceFree_L(nukeRings[i], true, 2325);
        }

        nukeIcon = NULL;
    }

    if (stunIcon) {
        xModelInstanceFree_L(stunIcon, true, 2333);
        stunIcon = NULL;
    }

    if (shieldGenerator) {
        xModelInstanceFree_L(shieldGenerator, true, 2339);
        shieldGenerator = NULL;
    }

    destroyShieldGeneratorTimer = 0.0f;
    destroyShieldSparkTimer = 0.0f;

    freezeValue = 0.0f;
    freezeColorValue = 0.0f;

    if (model->Anim) {
        xAnimPlaySetState(model->Anim->Single, xAnimTableGetState(model->Anim->Table, "ERROR"));
    }
    inst->set_activated(false);
    chkby = k_XENT_COLLTYPE_NONE;
    penby = k_XENT_COLLTYPE_NONE;
    xGridRemove(&gridb);
    xEntHide(this);
    xEntDisable(this);

    manager.exit();

    if (navigation_behavior) {
        navigation_behavior->remove();
    }
}

void zNPCCommon::activate_visible()
{
    chkby = commonFlags.old_chkby;
    penby = k_XENT_COLLTYPE_PC;
    xGridAdd(&npcs_grid, this);
}

void zNPCCommon::deactivate_visible()
{
    if (model->Anim) {
        xAnimPlaySetState(model->Anim->Single, xAnimTableGetState(model->Anim->Table, "ERROR"));
    }
    chkby = k_XENT_COLLTYPE_NONE;
    penby = k_XENT_COLLTYPE_NONE;
    xGridRemove(&gridb);
}

void zNPCCommon::imminent_death()
{
    if (commonFlags.dying) {
        return;
    }
    if (incredi_power_points > 0) {
        DECOMP_FORCEVREGS(0);
    }

    commonFlags.dying = true;
}

void zNPCCommon::kill()
{
    if (hackE3LoopingSoundHandle != 0) {
        xSndMgrStop(hackE3LoopingSoundHandle);
        hackE3LoopingSoundHandle = (xSndHandle)0;
    }

    imminent_death();
    deactivate();

    xEntHide(this);

    commonFlags.dying = false;
    commonFlags.shouldGivePower = true;
    commonFlags.carried = false;
    commonFlags.firstUpdate = true;
    commonFlags.noDamageSmoke = false;
    inst->set_living(false);
    inst->squelch_spawning(true);

    if (npcDrive.driver) {
        xEntDriveDismount(&npcDrive, 0.0f);
        npcDrive.driver = NULL;
    }
}

bool zNPCCommon::alive()
{
    return inst->get_flags().living;
}

bool zNPCCommon::grabbable(GrabType grabType)
{
    if (manager.getCurrentBehavior()) {
        return manager.getCurrentBehavior()->grabbable(grabType);
    }
    return false;
}

bool zNPCCommon::punchable()
{
    if (manager.getCurrentBehavior()) {
        return manager.getCurrentBehavior()->punchable();
    }
    return false;
}

void zNPCCommon::GetNukeIconMatrix(xMat4x3* posMat)
{
    S32 boneIdx = GetNukeBoneIndex();

    xMat4x3 boneMat;
    xVec3 boneOffset;

    xMat4x3Copy(&boneMat, (xMat4x3*)&model->Mat[boneIdx]);

    GetNukeBoneOffset(&boneOffset);
    xMat4x3MoveWorldRight(&boneMat, boneOffset.x);
    xMat4x3MoveWorldUp(&boneMat, boneOffset.y);
    xMat4x3MoveWorldAt(&boneMat, boneOffset.z);

    xMat3x3RotY(posMat, nukeRotation);

    posMat->pos = boneMat.pos;
}

static void render_npc_nuke_ring_prepare(xModelInstance* ring, S32 ringNum, F32 ringEmitStep, F32 ratio, F32 sizeMultiplier, xMat3x3* orientMat, xMat3x3* rotMat)
{
    F32 nukeShockScale;
    F32 step = ringEmitStep * ringNum;
    if (ratio > step) {
        nukeShockScale = sizeMultiplier * (ratio - step);
    } else {
        nukeShockScale = sizeMultiplier * (ratio + (1.0f - step));
    }
    xVec3 scaleVec;
    scaleVec.assign(nukeShockScale, nukeShockScale, nukeShockScale);
    xMat3x3 scaleMat;
    xMat3x3Scale(&scaleMat, &scaleVec);

    xMat3x3 finalMat;
    xMat3x3Mul(&finalMat, orientMat, rotMat);
    xMat3x3Mul(&finalMat, &scaleMat, &finalMat);

    xMat3x3Copy((xMat3x3*)ring->Mat, &finalMat);
    if (ratio > step) {
        ring->Alpha = 1.0f - (ratio - step);
    } else {
        ring->Alpha = 1.0f - (ratio + (1.0f - step));
    }
}

void zNPCCommon::render_npc_nuke()
{
    if (inst->HasNuke() && !nukeIcon) {
        nukeIcon = zNPCCommonFindFXModel(xStrHash("pickup_nuke"));

        bool failed = false;
        for (S32 i = 0; i < 6; i++) {
            xModelInstance* mi = zNPCCommonFindFXModel(xStrHash("pickup_nuke_shock"));
            nukeRings[i] = mi;
            failed = failed || !mi;
        }
        if (failed || !nukeIcon) {
            if (nukeIcon) {
                xModelInstanceFree_L(nukeIcon, true, 2550);
                nukeIcon = NULL;
            }
            for (S32 i = 0; i < 6; i++) {
                if (nukeRings[i]) {
                    xModelInstanceFree_L(nukeRings[i], true, 2557);
                    nukeRings[i] = NULL;
                }
            }
            return;
        }
    }

    xASSERT_L(2565, nukeIcon);

    xMat4x3 posMat;

    nukeRotation += -6.0f * gSceneUpdateTime;

    GetNukeIconMatrix(&posMat);

    xMat4x3Mul((xMat4x3*)nukeIcon->Mat, &posMat, (xMat4x3*)model->Mat);
    xModelBucket_Add(nukeIcon, true);

    nukeRings[0]->Mat->pos = nukeIcon->Mat->pos;
    nukeRings[1]->Mat->pos = nukeIcon->Mat->pos;
    nukeRings[2]->Mat->pos = nukeIcon->Mat->pos;
    nukeRings[3]->Mat->pos = nukeIcon->Mat->pos;
    nukeRings[4]->Mat->pos = nukeIcon->Mat->pos;
    nukeRings[5]->Mat->pos = nukeIcon->Mat->pos;

    xMat4x3 camMat = zCamGetMatrix();
    xMat3x3 rotMat;

    rotMat.at.Sub(camMat.pos, *(xVec3*)&nukeRings[0]->Mat->pos);
    rotMat.at.safe_normalize(g_X3);
    rotMat.up = camMat.up;
    rotMat.right.cross(rotMat.up, rotMat.at);

    xMat3x3 orientMat;
    xMat3x3RotZ(&orientMat, M_PI_2);

    nukeShockScaleRatio += gSceneUpdateTime / 3.0f;
    if (nukeShockScaleRatio > 1.0f) {
        nukeShockScaleRatio -= 1.0f;
    }

    render_npc_nuke_ring_prepare(nukeRings[0], 0, 0.16667f, nukeShockScaleRatio, 6.0f, &orientMat, &rotMat);
    render_npc_nuke_ring_prepare(nukeRings[1], 1, 0.16667f, nukeShockScaleRatio, 6.0f, &orientMat, &rotMat);
    render_npc_nuke_ring_prepare(nukeRings[2], 2, 0.16667f, nukeShockScaleRatio, 6.0f, &orientMat, &rotMat);
    render_npc_nuke_ring_prepare(nukeRings[3], 3, 0.16667f, nukeShockScaleRatio, 6.0f, &orientMat, &rotMat);
    render_npc_nuke_ring_prepare(nukeRings[4], 4, 0.16667f, nukeShockScaleRatio, 6.0f, &orientMat, &rotMat);
    render_npc_nuke_ring_prepare(nukeRings[5], 5, 0.16667f, nukeShockScaleRatio, 6.0f, &orientMat,
                                 &rotMat);

    xModelBucket_Add(nukeRings[0], true);
    xModelBucket_Add(nukeRings[1], true);
    xModelBucket_Add(nukeRings[2], true);
    xModelBucket_Add(nukeRings[3], true);
    xModelBucket_Add(nukeRings[4], true);
    xModelBucket_Add(nukeRings[5], true);
}

void zNPCCommon::render_npc_stun()
{
    if (IsGrabbable() && !stunIcon) {
        stunIcon = zNPCCommonFindFXModel(xStrHash("fx_bot_stun"));
        if (!stunIcon) {
            return;
        }
    }

    xASSERT_L(2642, stunIcon);

    xMat3x3 rotMat1;

    stunRotation += -3.0f * gSceneUpdateTime;
    stunAxisRotation += -8.0f * gSceneUpdateTime;

    xMat3x3Identity(&rotMat1);

    xMat3x3MulRotC(&rotMat1, &rotMat1, 0.0f, 1.0f, 0.0f, stunRotation);
    xMat3x3MulRotC(&rotMat1, &rotMat1, 0.0f, 0.0f, 1.0f, M_PI / 6);
    xMat3x3MulRotC(&rotMat1, &rotMat1, 0.0f, 1.0f, 0.0f, stunAxisRotation);

    xVec3ScaleC(rotMat1.right, 0.6f);
    xVec3ScaleC(rotMat1.up, 0.6f);
    xVec3ScaleC(rotMat1.at, 0.6f);

    S32 boneIdx = GetNukeBoneIndex();
    xMat4x3 boneMat;
    xMat4x3Copy(&boneMat, (xMat4x3*)&model->Mat[boneIdx]);
    xMat4x3Mul(&boneMat, &boneMat, (xMat4x3*)model->Mat);
    *(xVec3*)&stunIcon->Mat->pos = boneMat.pos;

    xVec3 boneOffset;
    GetStunIconBoneOffset(&boneOffset);
    ((xVec3*)&stunIcon->Mat->pos)->Add(boneOffset);

    xMat3x3Copy((xMat3x3*)stunIcon->Mat, &rotMat1);
    xModelBucket_Add(stunIcon, true);
}

void zNPCCommon::render_npc_shield_generator()
{
    S32 boneID = GetShieldGeneratorBoneIndex();
    F32 rotation = GetShieldGeneratorBoneRotation();
    xVec3 boneOffset;
    GetShieldGeneratorBoneOffset(&boneOffset);

    xMat4x3 boneMat;
    xMat4x3Identity(&boneMat);

    xMat4x3 rotMat;
    xMat4x3RotC(&rotMat, 0.0f, 1.0f, 0.0f, rotation);
    xMat4x3Mul(&boneMat, &boneMat, &rotMat);

    boneMat.pos = boneOffset;

    xMat4x3Mul(&boneMat, &boneMat, (xMat4x3*)&model->Mat[boneID]);
    xMat4x3Mul(&boneMat, &boneMat, (xMat4x3*)model->Mat);

    if (destroyShieldGeneratorTimer > 0.0f) {
        destroyShieldGeneratorTimer -= gSceneUpdateTime;

        if (shieldGenerator && destroyShieldGeneratorTimer > 0.2f) {
            *(xVec3*)&shieldGenerator->Mat->pos = boneMat.pos;
            xMat3x3Copy((xMat3x3*)shieldGenerator->Mat, &boneMat);

            xModelBucket_Add(shieldGenerator, true);
        }

        if (destroyShieldGeneratorTimer < 0.3f) {
            destroyShieldSparkTimer += gSceneUpdateTime;
            while (destroyShieldSparkTimer > 0.03333f) {
                zSparkEmitter::EmitSparks(sNPCCommonDestroyShieldGeneratorSparks, boneMat.pos,
                                          boneMat.at, 0.03333f, zForceFieldEffect::GetSparkSystemID(), zForceFieldEffect::GetGlintSystemID(), (xSndGroupHandle)-1);
                destroyShieldSparkTimer -= 0.03333f;
            }
        }
    } else {
        if (ShieldHasEnergyToDeploy()) {
            if (shieldGenerator) {
                *(xVec3*)&shieldGenerator->Mat->pos = boneMat.pos;
                xMat3x3Copy((xMat3x3*)shieldGenerator->Mat, &boneMat);

                xModelBucket_Add(shieldGenerator, true);
            }
        }
    }
}

void zNPCCommon::render_extra()
{
    if (xEntIsVisible(this)) {
        if (!(model->Flags & ModelInstance_NoRender)) {
            if (!alive()) {
                return;
            }
        }
    }
}

void zNPCCommon::post_render_cleanup()
{
    if (shakeModelDisp.x != 0.0f || shakeModelDisp.y != 0.0f || shakeModelDisp.z != 0.0f) {
        xVec3Copy((xVec3*)&model->Mat->pos, &frame->mat.pos);
    }
}

void zNPCCommon::debug_render()
{
#if DEBUG || RELEASE
    manager.debugRender();
#endif
}

void zNPCCommon::SetDefaultAndEventStates()
{
    manager.setNukeBehavior(nukeTransient);
}

bool zNPCCommon::systemEvent(xBase* from, xBase* to, U32 to_event, const F32* to_param, xBase* to_param_widget, U32 to_param_widget_id)
{
    zNPC_STORE_EVENT(from, to, to_event, to_param, to_param_widget);

    switch (to_event) {
    case eEventNPCSetCloseEnoughToTargetDist:
        xASSERT_FMT_L(2840, to_param[ 0 ] > 0.f,
                      "NPC Set Move Point Distance %s has invalid parameter of %f.", xSTAssetName(this), to_param[0]);
        moveToTransient->SetCloseEnoughToTargetDistance(to_param[0]);
        break;

    case eEventNPCOneLiner:
    {
        xASSERT_L(2847, to_param_widget &&"missing sound group widget parameter");

        xSndGroupHandle soundGroupHandle = xSndMgrGetSoundGroup(to_param_widget_id);
        if (soundGroupHandle) {
            if (to_param[0] <= 0.0f) {
                zNPCOneLinerPlayExternal(this, soundGroupHandle, to_param[0]);
            } else {
                zNPCOneLinerPlayExternal(this, soundGroupHandle, 10.0f);
            }
        }
        return true;
    }

    case eEventNPCStartCustomAV:
    {
        xASSERT_FMT_L(2865, to_param_widget, "NPC %s", xSTAssetName(this));
        zNPCCustomAV* customAV = (zNPCCustomAV*)to_param_widget;

        zTransientNodeData transientData;
        transientData.contextDataPtr[0] = customAV;
        transientData.contextDataS32[0] = 0;

        manager.PushTransient(playCustomTransient, &transientData);
        return true;
    }

    case eEventNPCPlayTaunt:
    {
        zTransientNodeData transientData;
        F32 taunt = to_param[0];
        F32 times = to_param[1];
        transientData.contextDataF32[0] = taunt;
        transientData.contextDataF32[1] = times;
        manager.PushTransient(playTauntState, &transientData);
        return true;
    }

    case eEventDrop:
    case eEventThrown:
        commonFlags.carried = false;
        break;
    case eEventPickup:
        commonFlags.carried = true;
        break;
    case eEventUnknown:
        iprintf("NPC: Received 'eEventUnknown' event\n");
        break;
    case eEventSetSpeed:
        move_speed_multiply = to_param[0];
        break;
    case eEventReset:
    case eEventDebugReset:
        reset();
        break;
    case eEventVisible:
    case eEventFastVisible:
        xEntShow(this);
        break;
    case eEventInvisible:
    case eEventFastInvisible:
        xEntHide(this);
        break;
    case eEventSetUpdateDistance:
        if (globals.updateMgr) {
            if (to_param[0] <= 0.0f) {
                xUpdateCull_SetCB(globals.updateMgr, this, xUpdateCull_AlwaysTrueCB, NULL);
            } else {
                FloatAndVoid dist;
                dist.f = xsqr(to_param[0]);
                xUpdateCull_SetCB(globals.updateMgr, this, xUpdateCull_DistanceSquaredCB, dist.v);
            }
        }
        break;
    case eEventSetLightKit:
        xModelSetLightKit(model, (xLightKit*)to_param_widget, 0.0f);
        break;
    case eEventNPCSetActiveOn:
        revive();
        break;
    case eEventNPCSetActiveOff:
        if (CURPLAYERS[0]->GetCarriedEntity() != this) {
            deactivate();
            manager.exit();
        }
        break;
    case eEventNPCTakeNoDamageOn:
        commonFlags.invincible = true;
        break;
    case eEventNPCTakeNoDamageOff:
        commonFlags.invincible = false;
        break;
    case eEventKill:
        if (CURPLAYERS[0]->GetCarriedEntity() != this) {
            zCombat* combat = get_combat();
            if (combat) {
                zCombatDamageInfo info;
                info.damage = combat->currentHitPoints;
                info.from = NULL;
                info.hitLocation = frame->mat.pos;
                info.knockback = g_O3;
                info.source = zHS_LASERBEAM;
                info.target = zHT_GENERAL;
                zCombatDamage(this, info);
            }
        }
        break;
    case eEventKilled:
    case eEventNPCAlert:
    case eEventNPCThaw:
    case eEventNPCMoveTo:
        break;
    case eEventNPCTakeDamageOn:
        canTakeDamage = true;
        return true;
    case eEventNPCTakeDamageOff:
        canTakeDamage = false;
        return true;
    }

    return manager.systemEvent(from, to, to_event, to_param, to_param_widget, to_param_widget_id);
}

void zNPCCommon::GetPosFromBase(xBase* inBase, xVec3* outPos)
{
    xASSERT_L(3074, inBase);

    if (inBase->baseType == eBaseTypeMovePoint) {
        xVec3Copy(outPos, xMovePointGetPos((xMovePoint*)inBase));
    } else {
        xVec3Copy(outPos, xEntGetPos((xEnt*)inBase));
    }
}

#if DEBUG || RELEASE
void zNPCCommon::ForceEnterDeathState()
{
    if (manager.getDeathBehavior()) {
        manager.setBehavior(manager.getDeathBehavior());
    }
}

static void on_reset(const tweak_info& info)
{
    zNPCCommon* npc = (zNPCCommon*)info.context;
    npc->reset();
}

static void on_kill(const tweak_info& info)
{
    zNPCCommon* npc = (zNPCCommon*)info.context;
    npc->kill();
}

static void on_damage(const tweak_info& info)
{
    zNPCCommon* npc = (zNPCCommon*)info.context;
    zCombatDamageInfo damage;
    memset(&damage, 0, sizeof(damage));
    damage.damage = 100;
    npc->damage(damage);
}

static void on_atomic_toggle(const tweak_info& info)
{
    zNPCCommon* npc = (zNPCCommon*)info.context;
    const char* current = info.name.text + (info.name.size - 1);
    xASSERT_L(3125, isdigit(*current));
    while (isdigit(*current)) {
        current--;
    }
    current++;
    S32 index = atoi(current);

    xModelInstance* atomic = npc->model;
    for (S32 i = 0; i < index; i++) {
        atomic = atomic->Next;
    }
    if (atomic->Flags & ModelInstance_Render) {
        if (index) {
            atomic->Flags &= (U16)~(ModelInstance_Render | ModelInstance_Eval);
        } else {
            atomic->Flags &= (U16)~ModelInstance_Render;
        }
    } else {
        atomic->Flags |= ModelInstance_Render | ModelInstance_Eval;
    }
}

void zNPCCommon::add_tweaks(const char* prefix)
{
    static const tweak_callback cb_reset = { on_reset };
    static const tweak_callback cb_kill = { on_kill };
    static const tweak_callback cb_damage = { on_damage };
    static const tweak_callback cb_atomic_toggle = { on_atomic_toggle };

    xAUTOTWEAK_MESSAGE(prefix, "debug|reset", "Go!", &cb_reset, this, 0, false);
    xAUTOTWEAK_MESSAGE(prefix, "debug|kill", "Go!", &cb_kill, this, 0, false);
    xAUTOTWEAK_MESSAGE(prefix, "debug|100 pt damage", "Go!", &cb_damage, this, 0, false);

    xAUTOTWEAK(prefix, "bound|bound_bone", &bound_bone, -1, 100, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "bound|bound_offset", &bound_offset, 0, 0, NULL, NULL, 0, false);
    xAUTOTWEAK(prefix, "bound|sphere_radius", &bound.sph.r, 0, 1000, NULL, NULL, 0, false);
    xAUTOTWEAK_VAR(prefix, mass, 0, 1000, NULL, NULL, 0, false);
    if (get_combat()) {
        xAUTOTWEAK(prefix, "combat|current hit points", &get_combat()->currentHitPoints, 0, 1000, NULL, NULL, 0, false);
    }

    U32 index = 0;
    xModelInstance* curr_model = model;
    while (curr_model) {
        char buffer[128];
        sprintf(buffer, "debug|atomic visibility|Atomic %i", index);
        xAUTOTWEAK_MESSAGE(prefix, buffer, "Toggle!", &cb_atomic_toggle, this, 0, false);

        curr_model = curr_model->Next;
        index++;
    }

    manager.addTweaks(prefix);
}
#endif

void zNPCCommon::reset()
{
    zNPCBaseIN2::reset();

#if DEBUG || RELEASE
    memset(storedEvents, 0, sizeof(storedEvents));
#endif

    hackE3LoopingSoundHandle = (xSndHandle)0;

    lastHitBy = aboutToBeHitBy = NULL;
    hitByThrowable = false;

    nukeRotation = 0.0f;
    stunRotation = 0.0f;
    stunAxisRotation = 0.0f;
    nukeShockRotation = 0.0f;
    nukeShockScaleRatio = 0.0f;

    ourDeathHasBeenRegistered = false;

    shieldCurrent = GetMaxShieldValue();

    surroundedValid = false;

    xEntReset(this, inst->get_last_pos(), inst->get_last_orientation());

    if (navigation_behavior) {
        if (!(inst->get_npc_asset()->ent_asset.baseFlags & k_XBASE_IS_ENABLED) && !inst->get_flags().activated) {
            navigation_behavior->InvalidateMeshPosition();
        } else {
            navigation_behavior->reset();
        }
    }

    manager.reset();

    killedBy = NULL;

    freezeValue = 0.0f;
    freezeColorValue = 0.0f;

    lever = NULL;
    leverAction = 0;

    frame->drot.axis = xVec3::m_UnitAxisY;
    frame->rot.axis = xVec3::m_UnitAxisY;
    frame->rot.angle = xatan2(frame->mat.at.x, frame->mat.at.z);

    F32 scale = 1.0f;
    GetParameter("Scale", &scale, 1.0f);
    scale_model(model, scale);
    originalScale = scale;

    initialize_bounds(scale);

    chkby = commonFlags.old_chkby;
    penby = k_XENT_COLLTYPE_PC;
    if (commonFlags.cast_shadow) {
        if (commonFlags.complex_shadow) {
            shadow_strength = 0.3f;
        } else {
            simpShadow->alpha = 0x50;

            xSphere s;
            xBoundGetSphere(s, bound);
            GetParameter("ShadowRadius", &shadow_radius, 1.25f * s.r);
        }
    }

    if (get_combat()) {
        get_combat()->currentHitPoints = get_combat()->maximumHitPoints;
    }

    perception.Reset(this);

    commonFlags.dying = false;
    commonFlags.shouldGivePower = true;
    commonFlags.not_throw_target = false;
    commonFlags.carried = false;
    commonFlags.invincible = false;
    commonFlags.firstUpdate = true;
    commonFlags.noDamageSmoke = false;

    xEntDriveInit(&npcDrive, this);
    npcDrive.flags = 1;

    xModelInstance* m = model;
    while (m) {
        m->Alpha = 1.0f;
        m = m->Next;
    }
    prevAlpha = 1.0f;

    shakeModelDisp.assign(0.0f);

    delayedFinishedSpawningEvent = false;
}

void zNPCCommon::render_npc()
{
    manager.preRender();

    if (shakeModelDisp.x != 0.0f || shakeModelDisp.y != 0.0f || shakeModelDisp.z != 0.0f) {
        xVec3 worldPos;
        xMat4x3ToWorld(&worldPos, (xMat4x3*)model->Mat, &shakeModelDisp);
        xVec3Copy((xVec3*)&model->Mat->pos, &worldPos);
    }

    xEntRender(this);

    zCombat* combat = get_combat();

    if (combat) {
        combat->RenderEffectModel(this);
    }

    manager.render();

    NPCFXRender();

    if (HasNuke() || HasDodgeAbility() || IsGrabbable() || blurInstance) {
        SDRenderState oldRenderState = zRenderStateCurrent();
        zRenderState(eRenderStateAlphaModels);

        if (HasNuke()) {
            render_npc_nuke();
        }

        if (IsGrabbable()) {
            render_npc_stun();
        }

        zRenderState(oldRenderState);
    }

    if (HasDodgeAbility()) {
        render_npc_shield_generator();
    }
}

void zNPCCommon::render_npc_freezing()
{
    if (freezeColorValue == 0.0f || !whiteTex) {
        return;
    }
    xModelInstance* m = model;

    RwTexture* texture = m->Data->geometry->matList.materials[0]->texture;
    m->Data->geometry->matList.materials[0]->texture = whiteTex;

    F32 original_r = model->RedMultiplier;
    F32 original_g = model->GreenMultiplier;
    F32 original_b = model->BlueMultiplier;
    F32 factor = xsqr(freezeColorValue);
    model->RedMultiplier = factor * FREEZING_MUL_R;
    model->GreenMultiplier = factor * FREEZING_MUL_G;
    model->BlueMultiplier = factor * FREEZING_MUL_B;
    xEntRender(this);

    model->RedMultiplier = original_r;
    model->GreenMultiplier = original_g;
    model->BlueMultiplier = original_b;
    m->Data->geometry->matList.materials[0]->texture = texture;
}

xSndHandle zNPCCommon::play_sound(zAnimFxSoundGroup* sound)
{
    U32 soundID = sound->ID;
    if (sound->count > 1) {
        if (sound_id_offset == 0xFFFF) {
            sound_id_offset = xrand_RandomChoice(sound->count);
        }
        soundID += sound_id_offset;
    }
    xSndGroupHandle GroupToPlay = xSndMgrGetSoundGroup(soundID);
    if (GroupToPlay == ISND_INVALID_SND_GROUP_HANDLE) {
        if (xglobals->fromLauncher) xASSERT_DESIGN_L(3497, false, "NPC %s couldn't locate sound id 0x%x (id offset #%d)\n", xSTAssetNameOrID(asset->id), soundID, sound_id_offset);
    }

    return xSndMgrPlay(GroupToPlay, xSnd_FOLLOW, NULL, NULL, this);
}

void zNPCCommon::initialize_bounds(F32 modelScale)
{
    sound_id_offset = 0xFFFF;
    bool use_bounding_box;
    GetParameter("UseBoundingBox", &use_bounding_box, false);

    GetParameter("BoundBone", &bound_bone, -1);

    xVec3 offset;
    F32 scale;
    if (!use_bounding_box && GetParameter("BoundRadius", &scale, 1.0f)) {
        bound.type = k_XBOUNDTYPE_SPHERE;
        if (GetParameter("BoundCenter", &offset, g_O3)) {
            bound.sph.center = offset;
        } else {
            GetParameter("BoundOffset", &bound_offset, g_O3);
        }
        bound.sph.r = scale;
    } else {
        GetParameter("BoundOffset", &offset, g_O3);
        GetParameter("BoundScale", &scale, 1.0f);
        scale *= modelScale;
        change_bounds(scale, offset, use_bounding_box);
    }
}

void zNPCCommon::change_bounds(F32 scale, xVec3 offset, bool use_bounding_box)
{
    xVec3Copy(&bound_offset, &offset);

    if (use_bounding_box) {
        bound.type = k_XBOUNDTYPE_OBB;

        xBoxForModel(bound.box.box, model, true);

        bound.box.box.upper.x -= model->Mat->pos.x;
        bound.box.box.upper.y -= model->Mat->pos.y;
        bound.box.box.upper.z -= model->Mat->pos.z;
        bound.box.box.lower.x -= model->Mat->pos.x;
        bound.box.box.lower.y -= model->Mat->pos.y;
        bound.box.box.lower.z -= model->Mat->pos.z;

        bound.mat = &frame->mat;
        F32 width = bound.box.box.upper.x - bound.box.box.lower.x;
        F32 height = bound.box.box.upper.y - bound.box.box.lower.y;
        F32 length = bound.box.box.upper.z - bound.box.box.lower.z;
        bound.box.box.lower.x += (width - width * scale) / 2.0f;
        bound.box.box.lower.y += (height - height * scale) / 2.0f;
        bound.box.box.lower.z += (length - length * scale) / 2.0f;
        bound.box.box.upper.x -= (width - width * scale) / 2.0f;
        bound.box.box.upper.y -= (height - height * scale) / 2.0f;
        bound.box.box.upper.z -= (length - length * scale) / 2.0f;
        bound.box.box.lower += bound_offset;
        bound.box.box.upper += bound_offset;

        bound.box.center.m_RwV3d = model->Mat->pos;
        bound.box.center.y += (bound.box.box.upper.y - bound.box.box.lower.y) / 2.0f;
    } else {
        bound.type = k_XBOUNDTYPE_SPHERE;
        xSphereForModel(bound.sph, model, true);
        bound.sph.center = *(xVec3*)&model->Mat->pos;
        bound.sph.r *= scale;

        bound.sph.center.AddScale(*(xVec3*)&model->Mat->up, bound.sph.r + bound_offset.y);
        bound.sph.center.AddScale(*(xVec3*)&model->Mat->right, bound_offset.x);
        bound.sph.center.AddScale(*(xVec3*)&model->Mat->at, bound_offset.z);
    }
}

void zNPCCommon::update_bounds()
{
    switch (bound.type) {
    case k_XBOUNDTYPE_SPHERE:
        if (bound_bone != -1) {
            bound.sph.center = get_bone_world_position(bound_bone);
        } else {
            bound.sph.center = *(xVec3*)&model->Mat->pos;
            bound.sph.center.AddScale(*(xVec3*)&model->Mat->up, bound.sph.r);
        }

        bound.sph.center.AddScale(*(xVec3*)&model->Mat->up, bound_offset.y);
        bound.sph.center.AddScale(*(xVec3*)&model->Mat->right, bound_offset.x);
        bound.sph.center.AddScale(*(xVec3*)&model->Mat->at, bound_offset.z);
        break;
    case k_XBOUNDTYPE_BOX:
        bound.box.box.lower.AddSub(frame->mat.pos, frame->oldmat.pos);
        bound.box.box.upper.AddSub(frame->mat.pos, frame->oldmat.pos);
        xVec3Copy(&bound.box.center, &frame->mat.pos);
        break;
    case k_XBOUNDTYPE_OBB:
        bound.mat = &frame->mat;
        xVec3Copy(&bound.box.center, &frame->mat.pos);

        bound.box.center.AddScale(frame->mat.up, 0.5f * (bound.box.box.upper.y - bound.box.box.lower.y));
        break;
    default:
        xFAIL_MSG_L(3642, "Unknown bound type");
        break;
    }

    if (bound.type != k_XBOUNDTYPE_NONE) {
        xQuickCullForBound(&bound.qcd, &bound);
    }
#if DEBUG
    xQuickCullDebugRegister(&bound.qcd);
#endif

    zGridUpdateEnt(this);
}

xVec3 zNPCCommon::get_bone_world_position(S32 bone)
{
    xASSERT_L(3669, bone<model->BoneCount);
    if (bone == -1) {
        return *(xVec3*)&model->Mat->pos;
    }
    xVec3 position;
    xMat4x3ToWorld(&position, (xMat4x3*)model->Mat, (xVec3*)&model->Mat[bone + 1].pos);
    return position;
}

bool zNPCCommon::GetParameter(const char* name, U32* value, U32 defaultValue)
{
    const char* text;
    if (GetParameter(name, &text, NULL)) {
        *value = atoi(text);
        return true;
    }

    *value = defaultValue;
    return false;
}

bool zNPCCommon::GetParameter(const char* name, S32* value, S32 defaultValue)
{
    const char* text;
    if (GetParameter(name, &text, NULL)) {
        *value = atoi(text);
        return true;
    }

    *value = defaultValue;
    return false;
}

bool zNPCCommon::GetParameter(const char* name, S16* value, S16 defaultValue)
{
    const char* text;
    if (GetParameter(name, &text, NULL)) {
        *value = atoi(text);
        return true;
    }

    *value = defaultValue;
    return false;
}

bool zNPCCommon::GetParameter(const char* name, bool* value, bool defaultValue)
{
    const char* text;
    if (GetParameter(name, &text, NULL)) {
        *value = stricmp(text, "true") == 0 || atoi(text) != 0;
        return true;
    }

    *value = defaultValue;
    return false;
}

bool zNPCCommon::GetParameter(const char* name, F32* value, F32 defaultValue)
{
    const char* text;
    if (GetParameter(name, &text, NULL)) {
        *value = xStrParseFloat(text);
        return true;
    }

    *value = defaultValue;
    return false;
}

bool zNPCCommon::GetParameter(const char* name, xVec3* value, const xVec3& defaultValue)
{
    const char* text;
    if (GetParameter(name, &text, NULL)) {
        S32 size = xStrParseFloatList((F32*)value, text, 3);
        if (size < 3) {
            *value = defaultValue;
            return false;
        }

        return true;
    }

    *value = defaultValue;
    return false;
}

bool zNPCCommon::GetParameter(const char* name, const char** value, const char* defaultValue)
{
    const char* text = NULL;

    if (overrideParameters) {
        text = zParamGetString(overrideParameters, overrideParametersSize, name);
    }

    if (!text) {
        text = zParamGetString(globalParameters, globalParametersSize, name);
    }

    if (!text) {
        *value = defaultValue;
        return false;
    }

    *value = text;
    return true;
}

S32 zNPCCommon::GetMaxHitPoints()
{
    S32 hp = sNPCHitPoints[GetNPCType()][GetVariant()];

    return hp;
}

U32 zNPCCommon::GetNPCIceType()
{
    return 0;
}

F32 zNPCCommon::WeaponGetMaxRange()
{
    return 0.0f;
}

bool zNPCCommon::HasRangeWeapon()
{
    return false;
}

void init_system()
{
#if DEBUG || RELEASE
    DM_NPC = xDebugModeAdd("DM_NPC", NULL);
#endif
}

void zNPCCommon::TellTargetAboutUs()
{
    xEnt* ent = perception.GetPriorityTarget();
    if (ent && ent->baseType == eBaseTypePlayer) {
        zPlayer* playerEnt = (zPlayer*)ent;
        playerEnt->NPCAttackerAdd(this);
    }
}

bool zNPCCommon::Freeze(F32 intensity)
{
    if (!xEntIsEnabled(this)) {
        return false;
    }
    if (freezeMultiplier == 0.0f) {
        return false;
    }

    behavior* cur = manager.getCurrentBehavior();
    xASSERT_L(3895, cur);

    if (!cur->CanBeFrozen()) {
        return false;
    }
    zNPCOneLinerPlayInternal(this, ezOLT_Frozen);

    skipThaw = true;

    freezeValue += intensity / freezeMultiplier;
    if (freezeValue > 1.0f) {
        freezeValue = 1.0f;
    }
    if (freezeColorValue < freezeValue) {
        freezeColorValue = freezeValue;
    }
    if (freezeValue == 1.0f) {
        xASSERT_L(3924, manager.getFrozenBehavior());
        manager.setBehavior(manager.getFrozenBehavior());
        return true;
    }

    return false;
}

void zNPCCommon::UpdateFrozen(F32 dt)
{
    if (skipThaw || freezeMultiplier == 0.0f) {
        return;
    }

    xASSERT_L(3945, manager.getCurrentBehavior());

    behavior* currBehavior = manager.getCurrentBehavior();
    if (currBehavior == manager.getFrozenBehavior() || currBehavior == manager.getFrozenCarryBehavior() ||
        currBehavior == manager.getFrozenThrowBehavior()) {
        return;
    }

    freezeValue -= dt / freezeMultiplier;
    if (freezeValue < 0.0f) {
        freezeValue = 0.0f;
    }

    freezeColorValue -= MAX(1.5f * dt, dt / freezeMultiplier);
    if (freezeColorValue < 0.0f) {
        freezeColorValue = 0.0f;
    }
}

void zNPCCommon::PastUpdateDistCleanup()
{
    if (manager.getCurrentBehavior() == manager.getThrowBehavior() ||
        manager.getCurrentBehavior() == manager.getProjectileBehavior() ||
        manager.getCurrentBehavior() == manager.getFrozenThrowBehavior()) {
        manager.getCurrentBehavior()->behaviorFlags &= ~zBEHAVIORFLAG_Uninterruptable;
        manager.setBehavior(manager.getDeathBehavior());

        manager.getDeathBehavior()->updateBehavior(0.0f);
    }
}

void zNPCCommon::VisibilityCullCleanup()
{
    if (manager.getCurrentBehavior() == manager.getThrowBehavior() ||
        manager.getCurrentBehavior() == manager.getProjectileBehavior() ||
        manager.getCurrentBehavior() == manager.getFrozenThrowBehavior()) {
        manager.getCurrentBehavior()->behaviorFlags &= ~zBEHAVIORFLAG_Uninterruptable;
        manager.setBehavior(manager.getDeathBehavior());

        manager.getDeathBehavior()->updateBehavior(0.0f);
    } else {
        bool activatedFlag = inst->get_flags().activated;
        deactivate();
        inst->set_activated(activatedFlag);
    }
}

void zNPCCommon::SetRandomAnimSpeed(F32 inMin, F32 inMax)
{
    xASSERT_L(4000, model);

    F32 newSpeed = xrand_RandomFloatRange(inMin, inMax);

    model->Anim->Single->CurrentSpeed = newSpeed;
}

void zNPCCommon::SetRandomAnimTime(F32 inMin, F32 inMax)
{
    xASSERT_L(4009, model);

    F32 newTime = xrand_RandomFloatRange(inMin, inMax);

    if (newTime < 0.0f) {
        newTime = 0.0f;
    } else if (newTime > model->Anim->Single->State->Data->Duration) {
        newTime = model->Anim->Single->State->Data->Duration;
    }

    model->Anim->Single->Time = newTime;
}

void zNPCCommon::SetRandomAnimSpeedAndTime(F32 inMin, F32 inMax)
{
    SetRandomAnimSpeed(inMin, inMax);
    SetRandomAnimTime(0.0f, model->Anim->Single->State->Data->Duration);
}

void zNPCCommon::SetRandomAnimTime()
{
    SetRandomAnimTime(0.0f, model->Anim->Single->State->Data->Duration);
}

void zNPCCommon::BuildStateMachine()
{
    zNPC_ADD_BEHAVIOR(moveToTransient, zNPCCommonMoveToTransient);
    zNPC_ADD_BEHAVIOR(nukeTransient, zNPCCommonNukeTransient);
    zNPC_ADD_BEHAVIOR(animTestState, zNPCCommonAnimTest);
    zNPC_ADD_BEHAVIOR(playTauntState, zNPCCommonPlayTaunt);
    zNPC_ADD_BEHAVIOR(playCustomTransient, zNPCCommonPlayCustomTransient);
    zNPC_ADD_BEHAVIOR(interestingIdleState, zNPCCommonInterestingIdle);
}

F32 zNPCCommon::DistanceToPriorityTarget()
{
    xVec3* targetPos = perception.GetPriorityTargetPos();
    if (targetPos) {
        F32 dist = targetPos->Distance(*xEntGetPos(this));

        F32 bound_r = perception.GetPriorityTarget()->bound.sph.r;

        F32 dist2;
        if (bound_r < dist) {
            dist2 = xsqr(dist - bound_r);
        } else {
            dist2 = xsqr(bound_r);
        }
        return dist2;
    }

    return -1.0f;
}

F32 zNPCCommon::CalcTranslucency()
{
    const xMat4x3* camMat = &globals.cam->mat;

    xVec3 delta;
    delta.Sub(bound.sph.center, camMat->pos);
    F32 distanceFromPlane = delta.dot(camMat->at);
    if (std::fabsf(distanceFromPlane) <= EPSILON) {
        return prevAlpha;
    }

    xVec3 screenCenter;
    globals.screen->world_to_screen(screenCenter, bound.sph.center);
    screenCenter.x *= FB_XRES;
    screenCenter.y *= FB_YRES;

    xVec3 pointOnSphere, screenPointOnCircle;
    pointOnSphere.AddScale(bound.sph.center, camMat->up, bound.sph.r);
    globals.screen->world_to_screen(screenPointOnCircle, pointOnSphere);
    screenPointOnCircle.x *= FB_XRES;
    screenPointOnCircle.y *= FB_YRES;

    F32 circleRadius = xsqrt(
        xsqr(screenPointOnCircle.x - screenCenter.x) + xsqr(screenPointOnCircle.y - screenCenter.y));

    F32 screenArea = (F32)FB_XRES * (F32)FB_YRES;

    F32 screenMinX = 0.0f;
    F32 screenMaxX = FB_XRES;
    F32 screenMinY = 0.0f;
    F32 screenMaxY = FB_YRES;
    F32 squareMinX = screenCenter.x - circleRadius;
    F32 squareMaxX = screenCenter.x + circleRadius;
    F32 squareMinY = screenCenter.y - circleRadius;
    F32 squareMaxY = screenCenter.y + circleRadius;
    if (squareMinX >= screenMaxX || squareMaxX <= screenMinX || squareMinY >= screenMaxY || squareMaxY <= screenMinY) {
        return 1.0f;
    }
    F32 overlapArea = (MIN(squareMaxX, screenMaxX) - MAX(squareMinX, screenMinX)) * (MIN(squareMaxY, screenMaxY) - MAX(squareMinY, screenMinY));
    if (overlapArea / screenArea <= GetScreenBlockTolerance()) {
        return 1.0f;
    }

    F32 nearP, farP;
    iCameraGetNearFarClip(nearP, farP);

    xVec3 point;
    point.AddScale(camMat->pos, camMat->at, nearP);
    xPlane nearPlane;
    nearPlane.Init(camMat->at, point);

    F32 r = 5.0f * bound.sph.r;

    F32 distance = nearPlane.Dist(bound.sph.center);
    if (distance <= -r) {
        return 1.0f;
    } else if (distance <= 0.0f) {
        return 0.1f * ((distance + r) / r);
    } else if (distance <= r && distance >= 0.0f) {
        return 0.8f * (1.0f - (r - distance) / r) + 0.1f;
    }
    return 1.0f;
}

#if DEBUG || RELEASE
DECOMP_FORCEACTIVE("xVec3.h", "len2 > 0.f")
#endif
} // namespace zNPC
