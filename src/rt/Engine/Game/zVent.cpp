#include "xCommon.h"
#include "zVent.h"

#include "containers.h"
#include "xBound.h"
#include "xCollide.h"
#include "xDebugTweak.h"
#include "xDraw.h"
#include "xEntBoulder.h"
#include "xEvent.h"
#include "xFont.h"
#include "xGlobals.h"
#include "xGrid.h"
#include "xSndMgr.h"
#include "xstransvc.h"
#include "zAutoTweak.h"
#include "zBase.h"
#include "zCombat.h"
#include "zEvent.h"
#include "zGlobals.h"
#include "zGrid.h"
#include "zPlayer.h"
#include "zPlayerContainer.h"
#include "zScene.h"
#include "zVentType.h"

#include <stdio.h>
#include <string.h>

#define MAX_SORTED_VENTS 128

#if DEBUG || RELEASE
zVent* zVent::hilighted;

static char* zVentStateNames[eVentStateMax] = { "Idle", "Warn", "Damage", "Off" };
static U32 zVentStateValues[eVentStateMax] = { eVentStateIdle, eVentStateWarn, eVentStateDamage, eVentStateOff };
#endif

void zVent::load(const asset_type& a)
{
    memset(this, 0, sizeof(zVent));
    xBaseInit(this, &a);
    baseType = eBaseTypeVent;
    asset = &a;
    eventFunc = cbDispatch;
    if (linkCount) link = (xLinkAsset*)(&a + 1);

    refreshMat();

    if (asset->ventType) {
        xBase* obj = zSceneFindObject(asset->ventType);
        ventType = (zVentType*)obj;
    }

    xASSERT_L(99, ventType);

    state = eVentStateIdle;
    timeRemaining = asset->idleTime;

    initVelocity[eVentStateIdle] = ventType->idleEmitter->tasset->vel;
    initVelocity[eVentStateWarn] = ventType->warnEmitter->tasset->vel;
    initVelocity[eVentStateDamage] = ventType->damageEmitter->tasset->vel;
    idleEmit = *ventType->idleEmitter;
    warnEmit = *ventType->warnEmitter;
    damageEmit = *ventType->damageEmitter;

    damageEmit.sortID = id;
    warnEmit.sortID = id;

    idleEmit.sortID = 0;

    snd = XSNDMGR_INVALID_SND_HANDLE;

    debugInit();
}

void zVent::refreshMat()
{
    xMat3x3Euler(&mat, &asset->dir);
    mat.pos = asset->loc;
}

void zVent::reset()
{
    state = eVentStateIdle;
    timeRemaining = asset->idleTime;
}

S32 zVent::checkHitPlayer(xEnt* tgt, xCollis* collide)
{
    xBound bnd;
    xBoundFromOBB(bnd, *(xVec3*)&asset->lowerLeftX, asset->upperRight, &mat);

    xASSERT_L(145, collide);
    xCollis* colrec = collide;

    colrec->optr = tgt;
    colrec->oid = tgt->id;
    colrec->flags = k_HIT_CALC_ALL;

    xBoundHitsBound(&bnd, &tgt->bound, colrec);

    S32 hittgt = (colrec->flags & k_HIT_IT) ? TRUE : FALSE;
    return hittgt;
}

struct cbVentHitsBoulder
{
    xBase* owner;
    const xBox& box;
    const xMat4x3& mat;
    F32 boulderInfluence;
    bool fDestroyBoulders;

    cbVentHitsBoulder(xBase* owner, const xBox& box, const xMat4x3& mat, F32 boulderInfluence, bool fDestroyBoulders) : owner(owner), box(box), mat(mat), boulderInfluence(boulderInfluence), fDestroyBoulders(fDestroyBoulders) {}

    bool operator()(xEnt& ent)
    {
        if (ent.baseType != eBaseTypeBoulder)
            return true;
        if (!xEntIsVisible(&ent))
            return true;
        if (!ent.model)
            return true;

        if (!xOBBHitsBound(box, mat, ent.bound))
            return true;

        xEntBoulder* boulder = (xEntBoulder*)&ent;
        if (fDestroyBoulders) {
            zEntEvent(owner, &ent, eEventHit, NULL);
        } else {
            xVec3 force = { 0.0f, 0.0f, 0.0f };
            force.y = 1000.0f * boulderInfluence;

            xMat3x3RMulVec(&force, &mat, &force);
            xVec3AddTo(&boulder->force, &force);
        }

        return true;
    }
};

void zVent::update(F32 dt)
{
    if (!ventType)
        return;

    if (state == eVentStateOff)
        return;

    if (asset->flags & k_ZVENT_USE_TIMERS) {
        timeRemaining -= dt;
        if (timeRemaining < 0.0f)
            switch (state) {
            case eVentStateIdle:
                zEntEvent(this, this, eEventVentSetStateWarn);
                timeRemaining = asset->warnTime;
                break;
            case eVentStateWarn:
                zEntEvent(this, this, eEventVentSetStateDamage);
                timeRemaining = asset->damageTime;
                break;
            case eVentStateDamage:
                zEntEvent(this, this, eEventVentSetStateIdle);
                timeRemaining = asset->idleTime;
                break;
            }
    }

    xParEmitter* pEmit;
    if (state == eVentStateIdle)
        pEmit = &idleEmit;
    else if (state == eVentStateWarn)
        pEmit = &warnEmit;
    else
        pEmit = &damageEmit;

    xParEmitterCustomSettings ventInfo;
    memset(&ventInfo, 0, sizeof(ventInfo));

    xMat4x3* pMat = &mat;
    ventInfo.custom_flags = 0x300;

    xVec3 ventVel;
    xMat3x3RMulVec(&ventVel, pMat, &initVelocity[state]);

    ventInfo.pos = asset->loc;
    ventInfo.vel = ventVel;
    ventInfo.last_emit_position = pEmit->last_emit_position;
    ventInfo.last_emit_velocity = pEmit->last_emit_velocity;
    xParEmitterEmitCustom(pEmit, dt, &ventInfo);

    if (state != eVentStateDamage)
        return;

    for (S32 i = 0; i < CURPLAYERS.size(); i++) {
        xCollis collide;
        memset(&collide, 0, sizeof(collide));
        if (checkHitPlayer(CURPLAYERS[i], &collide)) {
            zCombatDamageInfo params(this, asset->damagePoints, zHS_FIRE, zHT_GENERAL, asset->dir, xVec3::m_Null, xVec3::m_Null, 0);
            zCombatDamage(CURPLAYERS[i], params);
        }
    }

    if (asset->boulderInfluence > 0.0f) {
        xBound bnd;
        xBoundFromOBB(bnd, *(xVec3*)&asset->lowerLeftX, asset->upperRight, &mat);

        xBox box;
        box.upper = asset->upperRight;
        box.lower.x = asset->lowerLeftX;
        box.lower.y = asset->lowerLeftY;
        box.lower.z = asset->lowerLeftZ;

        cbVentHitsBoulder cb(this, box, mat, asset->boulderInfluence, asset->flags & k_ZVENT_BOULDER_DESTROY);

        xGridCheckBound(colls_grid, bnd, bnd.qcd, cb);
    }
}

static F32 distSquaredToCam(const xVec3* posFrom); // UNUSED

xSndHandle zVent::playSound(xSndGroupHandle sndID)
{
    if (sndID == ISND_INVALID_SND_GROUP_HANDLE)
        return XSNDMGR_INVALID_SND_HANDLE;

    S32 sndFlags = 0;
    return xSndMgrPlay(sndID, sndFlags, &asset->loc);
}

void zVent::changeState(eVentState newState)
{
    switch (newState) {
    case eVentStateIdle:
        if (snd != XSNDMGR_INVALID_SND_HANDLE) {
            xSndMgrStop(snd);
            snd = XSNDMGR_INVALID_SND_HANDLE;
        }
        snd = playSound(idleSndID);
        state = eVentStateIdle;
        break;
    case eVentStateWarn:
        if (snd != XSNDMGR_INVALID_SND_HANDLE) {
            xSndMgrStop(snd);
            snd = XSNDMGR_INVALID_SND_HANDLE;
        }
        snd = playSound(warningSndID);
        state = eVentStateWarn;
        break;
    case eVentStateDamage:
        if (snd != XSNDMGR_INVALID_SND_HANDLE) {
            xSndMgrStop(snd);
            snd = XSNDMGR_INVALID_SND_HANDLE;
        }
        snd = playSound(damageSndID);
        state = eVentStateDamage;
        break;
    case eVentStateOff:
        if (snd != XSNDMGR_INVALID_SND_HANDLE) {
            xSndMgrStop(snd);
            snd = XSNDMGR_INVALID_SND_HANDLE;
        }
        state = eVentStateOff;
        break;
    }
}

void zVent::render()
{
    debugRender();
}

void zVent::load(xBase& data, xDynAsset& asset, size_t asset_size)
{
    xDynAssetValidate_L(381, asset, asset_size, zVent::asset_type, zVent::asset_type::type_name());
    ((zVent&)data).load((const asset_type&)asset);
}

// UNUSED: needed to match (speculative code)
void zVent::sceneExit()
{
    xTWEAK_REMOVE("Widgets|Vent");
}

void zVent::setupAll()
{
    zScene& scene = *globals.sceneCur;
    zVent* it = (zVent*)scene.baseList[eBaseTypeVent], *end = it + scene.baseCount[eBaseTypeVent];

    for (; it != end; it++)
        it->setup();
}

void zVent::updateAll(F32 dt)
{
    zScene& scene = *globals.sceneCur;
    zVent* it = (zVent*)scene.baseList[eBaseTypeVent], *end = it + scene.baseCount[eBaseTypeVent];

    xASSERT_ONCE_L(431, scene.baseCount[eBaseTypeVent] <= MAX_SORTED_VENTS);

    for (; it != end; it++)
        it->update(dt);
}

void zVent::renderAll()
{
    zScene& scene = *globals.sceneCur;
    zVent* it = (zVent*)scene.baseList[eBaseTypeVent], *end = it + scene.baseCount[eBaseTypeVent];

    for (; it != end; it++)
        it->render();
}

void zVent::setup()
{
    reset();
    idleSndID = xSndMgrGetSoundGroup(ventType->asset->idleSound);
    damageSndID = xSndMgrGetSoundGroup(ventType->asset->damageSound);
    warningSndID = xSndMgrGetSoundGroup(ventType->asset->warnSound);
}

void zVent::cbDispatch(xBase*, xBase* to, U32 event, const F32*, xBase*, U32)
{
    xASSERT_L(497, to != 0);
    zVent& e = *(zVent*)to;
    xASSERT_L(499, e.baseType == eBaseTypeVent);

    switch (event) {
    case eEventReset:
    case eEventDebugReset:
    case eEventSceneEnd:
        e.reset();
        break;
    case eEventVentSetStateIdle:
        e.changeState(eVentStateIdle);
        break;
    case eEventVentSetStateWarn:
        e.changeState(eVentStateWarn);
        break;
    case eEventVentSetStateDamage:
        e.changeState(eVentStateDamage);
        break;
    case eEventVentSetStateOff:
        e.changeState(eVentStateOff);
        break;
    }
}

#if DEBUG || RELEASE
void zVent::debugRender()
{
    if (hilighted == this) {
        xBox box;
        box.upper = asset->upperRight;
        box.lower.x = asset->lowerLeftX;
        box.lower.y = asset->lowerLeftY;
        box.lower.z = asset->lowerLeftZ;
        xDrawOBB(&box, &mat);
    }
}

void zVent::enableHilight(const tweak_info& info)
{
    hilighted = (zVent*)info.context;
}

void zVent::disableHilight(const tweak_info&)
{
    hilighted = NULL;
}

void zVent::onMove(const tweak_info& info)
{
    zVent* f = (zVent*)info.context;
    f->refreshMat();
}

void zVent::tweakRToD(const tweak_info&, void* value)
{
    F32& f = *(F32*)value;
    f = (180.0f / PI) * f;
}

void zVent::tweakDToR(const tweak_info&, void* value)
{
    F32& f = *(F32*)value;
    f = (PI / 180.0f) * f;
}

void zVent::debugInit()
{
    addTweaks();
}

void zVent::addTweaks()
{
    char prefix[128] = "Widgets|Vent|";
    sprintf(prefix, "Widgets|Vent|%s|", xSTAssetNameOrID(asset->id));

    static const tweak_callback cbHilight = { NULL, enableHilight, disableHilight, NULL, NULL, NULL, NULL, NULL, NULL, NULL };
    static const tweak_callback cbMove = { onMove, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL };
    static const tweak_callback cbMoveDir = { onMove, NULL, NULL, NULL, NULL, NULL, NULL, NULL, tweakRToD, tweakDToR };

    asset_type& a = (asset_type&)*asset;

    _auto_tweak_branch(prefix, "", &cbHilight, this, 0);

    zAUTOTWEAK_FLAG(prefix, "Boulder Destroy", &a.flags, k_ZVENT_BOULDER_DESTROY, NULL, NULL, 0x2);
    zAUTOTWEAK_FLAG(prefix, "Damage Spongeball", &a.flags, k_ZVENT_DAMAGE_SPONGEBALL, NULL, NULL, 0x2);
    zAUTOTWEAK(prefix, "Boulder influence", &a.boulderInfluence, 0.0f, 1000.0f, NULL, NULL, 0x2);
    zAUTOTWEAK(prefix, "Direction \001yaw", &a.dir.x, -1000.0f, 1000.0f, &cbMoveDir, this, 0x2);
    zAUTOTWEAK(prefix, "Direction \002pitch", &a.dir.y, -1000.0f, 1000.0f, &cbMoveDir, this, 0x2);
    zAUTOTWEAK(prefix, "Direction roll", &a.dir.z, -1000.0f, 1000.0f, &cbMoveDir, this, 0x2);
    zAUTOTWEAK(prefix, "Location ", &a.loc, 0, 0, &cbMove, this, 0x2);
    zAUTOTWEAK(prefix, "Bounds|lowerLeftX", &a.lowerLeftX, -1000.0f, 1000.0f, NULL, NULL, 0x2);
    zAUTOTWEAK(prefix, "Bounds|lowerLeftY", &a.lowerLeftY, -1000.0f, 1000.0f, NULL, NULL, 0x2);
    zAUTOTWEAK(prefix, "Bounds|lowerLeftZ", &a.lowerLeftZ, -1000.0f, 1000.0f, NULL, NULL, 0x2);
    zAUTOTWEAK(prefix, "Bounds|upperRight", &a.upperRight, 0, 0, NULL, NULL, 0x2);
    zAUTOTWEAK_FLAG(prefix, "Timer|built in timers used ", &a.flags, k_ZVENT_USE_TIMERS, NULL, NULL, 0x2);
    zAUTOTWEAK(prefix, "Timer|idle time", &a.idleTime, 0.0f, 1000.0f, NULL, NULL, 0x2);
    zAUTOTWEAK(prefix, "Timer|warning time", &a.warnTime, 0.0f, 1000.0f, NULL, NULL, 0x2);
    zAUTOTWEAK(prefix, "Timer|damage time", &a.damageTime, 0.0f, 1000.0f, NULL, NULL, 0x2);
    zAUTOTWEAK(prefix, "Damage Points", &a.damagePoints, 0, 100, NULL, NULL, 0x2);

    {
        char _buffer[128];
        strcpy(_buffer, prefix);
        strcat(_buffer, "State");
        xTWEAK_SELECT(_buffer, (U32*)&state, (const char**)zVentStateNames, zVentStateValues, eVentStateMax, NULL, NULL, 0x2);
    }
}
#endif
