#include "xCommon.h"
#include "zPourStream.h"

#include "containers.h"
#include "xCam.h"
#include "xDebugTweak.h"
#include "xFont.h"
#include "xGlobals.h"
#include "xMath.h"
#include "xParticleBatch.h"
#include "xPtankPool.h"
#include "xRand.h"
#include "xScene.h"
#include "xstransvc.h"
#include "zBase.h"
#include "zEvent.h"
#include "zGlobals.h"
#include "zOtherAsset.h"
#include "zScene.h"

bool zFX::zPourStreamParticleSystem::need_setup;
U32 zFX::zPourStreamParticleSystem::numTextureSystems;
zFX::zPourStreamParticleSystem::config zFX::zPourStreamParticleSystem::default_config;
zFX::zPourStreamParticleSystem::TextureSystem zFX::zPourStreamParticleSystem::textureSystems[MAX_POUR_TEXTURES];

void zFX::zPourStreamParticleSystem::setup()
{
    need_setup = true;
    numTextureSystems = 0;

    default_config.min_life = 1.0f;
    default_config.max_life = 1.0f;
    default_config.min_size = 0.3f;
    default_config.max_size = 0.2f;
    default_config.velocity_min = 0.0f;
    default_config.velocity_max = 0.5f;
    default_config.emit_rate = 500.0f;
    default_config.gravity = 2.0f;
    default_config.slow = 0.0f;
    default_config.fade_start = 0.0f;
    default_config.r = 255;
    default_config.g = 255;
    default_config.b = 255;
    default_config.cinematic_only = 0;
    default_config.system_emit_time = 0.1f;
    default_config.glow = 0.3f;
    default_config.min_rot = -5.0f;
    default_config.max_rot = 5.0f;
    default_config.size_delta = 0.0f;
    default_config.start_velocity.assign(0.0f, 2.0f, 0.0f);
    default_config.velocity_dir_scale.assign(0.1f, 1.0f, 0.1f);
}

U32 zFX::zPourStreamParticleSystem::register_texture(U32 texId)
{
    xASSERT_L(48, need_setup == true);
    if (need_setup != true) {
        return 0;
    }

    for (U32 i = 0; i < numTextureSystems; i++) {
        if (texId == textureSystems[i].texture_id) {
            return i;
        }
    }

    xASSERT_L(62, numTextureSystems < MAX_POUR_TEXTURES);
    if (numTextureSystems >= MAX_POUR_TEXTURES) {
        return 0;
    }

    textureSystems[numTextureSystems].texture_id = texId;
    numTextureSystems++;
    return numTextureSystems - 1;
}

#if DEBUG || RELEASE
namespace zFX
{

char* zPourStreamParticleSystemNames[MAX_POUR_TEXTURES] = {
    "zPourStreamParticleSystem:1",
    "zPourStreamParticleSystem:2",
    "zPourStreamParticleSystem:3",
    "zPourStreamParticleSystem:4",
    "zPourStreamParticleSystem:5",
    "zPourStreamParticleSystem:6",
    "zPourStreamParticleSystem:7",
    "zPourStreamParticleSystem:8"
};

} // namespace zFX
#endif

void zFX::zPourStreamParticleSystem::scene_setup()
{
    for (U32 i = 0; i < numTextureSystems; i++) {
        RwTexture* texture = (RwTexture*)xSTFindAsset(textureSystems[i].texture_id);

        xParticleBatchSystem batch_system;
        batch_system.context = NULL;
        batch_system.update = update;
        batch_system.pool_type = PGT_POS_COLOR_SIZE_ROT_UV2;
        batch_system.rs.flags = 0;
        batch_system.rs.src_blend = rwBLENDSRCALPHA;
        batch_system.rs.dst_blend = rwBLENDINVSRCALPHA;
        batch_system.rs.texture = texture;
        batch_system.stride = sizeof(particle);
        textureSystems[i].system_id = xPARTICLEBATCHADDSYSTEM_NAMED(batch_system, zPourStreamParticleSystemNames[i]);
    }
}

void zFX::zPourStreamParticleSystem::add_tweaks(const char* prefix, config* dust)
{
    xAUTOTWEAK(prefix, "dust->min_life", &dust->min_life, 0.0f, 1000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK(prefix, "dust->max_life", &dust->max_life, 0.0f, 1000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK(prefix, "dust->slow", &dust->slow, 0.0f, 1000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK(prefix, "dust->max_size", &dust->max_size, 0.0f, 1000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK(prefix, "dust->min_size", &dust->min_size, 0.0f, 1000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK(prefix, "dust->velocity_min", &dust->velocity_min, 0.0f, 1000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK(prefix, "dust->velocity_max", &dust->velocity_max, 0.0f, 1000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK(prefix, "dust->r", &dust->r, 0, 255, NULL, NULL, 0, true);
    xAUTOTWEAK(prefix, "dust->g", &dust->g, 0, 255, NULL, NULL, 0, true);
    xAUTOTWEAK(prefix, "dust->b", &dust->b, 0, 255, NULL, NULL, 0, true);
    xAUTOTWEAK(prefix, "dust->emit_rate", &dust->emit_rate, 0.0f, 10000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK(prefix, "dust->system_emit_time", &dust->system_emit_time, 0.0f, 1000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK(prefix, "dust->glow", &dust->glow, 0.0f, 1.0f, NULL, NULL, 0, true);
    xAUTOTWEAK(prefix, "dust->fade_start", &dust->fade_start, 0.0f, 1000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK(prefix, "dust->min_rot", &dust->min_rot, -10000.0f, 1000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK(prefix, "dust->gravity", &dust->gravity, -10000.0f, 10000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK(prefix, "dust->max_rot", &dust->max_rot, -10000.0f, 1000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK(prefix, "dust->size_delta", &dust->size_delta, -10000.0f, 1000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK(prefix, "dust->start_velocity", &dust->start_velocity, 0, 0, NULL, NULL, 0, true);
    xAUTOTWEAK(prefix, "dust->velocity_dir_scale", &dust->velocity_dir_scale, 0, 0, NULL, NULL, 0, true);
}

void zFX::zPourStreamParticleSystem::emit(const xVec3& position, const xVec3& normal, F32& emit_remaining,
                                          const xVec3& velocity, F32 dt, config* cfg, F32 velocity_scale,
                                          F32 emit_scale, U32 systemIdx)
{
    if (need_setup) {
        need_setup = false;
        scene_setup();
    }

    F32 denom = cfg->emit_rate * emit_scale, time_passed;
    if (denom != 0.0f)
        time_passed = (1.0f - emit_remaining) / (cfg->emit_rate * emit_scale);
    else
        time_passed = 1.0f - emit_remaining;

    emit_remaining += xParticleBatchRequest(textureSystems[systemIdx].system_id, cfg->emit_rate * emit_scale * dt);

    S32 emit = emit_remaining;
    emit_remaining -= emit;

    while (emit > 0) {
        particle* p;
        S32 count = xParticleBatchEmit(textureSystems[systemIdx].system_id, emit, (U8**)&p);
        if (count == 0) {
            emit_remaining = 0.0f;
            break;
        }

        particle* end = p + count;

        while (p != end) {
            p->life = xurand() * (cfg->max_life - cfg->min_life) + cfg->min_life - time_passed;
            p->size = xurand() * (cfg->max_size - cfg->min_size) + cfg->min_size;

            p->vel.assign(xurand() - 0.5f, xurand() - 0.5f, xurand() - 0.5f);
            p->vel.ScaleComponents(cfg->velocity_dir_scale);

            p->vel.safe_normalize(g_O3);

            p->vel *= xurand() * (cfg->velocity_max - cfg->velocity_min) + cfg->velocity_min;
            p->vel *= velocity_scale;
            p->vel += cfg->start_velocity;
            p->rot = PI * (xurand() - 0.5f);
            p->rot_delta = xurand() * (cfg->max_rot - cfg->min_rot) + cfg->min_rot;

            F32 dir_dot = p->vel.dot(normal);
            if (dir_dot < 0.0f) {
                p->vel.AddScale(normal, -2.0f * dir_dot);
            }

            p->texture_index = 4.0f * xurand();

            F32 vel_length = p->vel.length();
            p->vel.Scale(MAX(vel_length - cfg->slow * dt, 0.0f) / vel_length);
            p->vel.y += cfg->size_delta / 2.0f;
            p->vel.y -= cfg->gravity * dt;

            p->pos.AddScale(position, velocity, time_passed);

            p->pos.y += p->size / 2.0f;
            p->cfg = cfg;

            p->pos.AddScale(p->pos, p->vel, dt);

            dt -= 1.0f / (cfg->emit_rate * emit_scale);
            time_passed += 1.0f / (cfg->emit_rate * emit_scale);
            p++;
        }

        emit -= count;
    }
}

S32 zFX::zPourStreamParticleSystem::update(U8* mem, S32 count, ptank_pool& pool_, F32 dt, void*)
{
    ptank_pool__pos_color_size_rot_uv2& pool = (ptank_pool__pos_color_size_rot_uv2&)pool_;
    S32 cinematic_not_running = globals.cmgr == NULL ? TRUE : FALSE;

    particle* p = (particle*)mem;
    particle* end = p + count;

    while (p != end) {
        p->life -= dt;

        if (p->life < 0.0f || (cinematic_not_running & p->cfg->cinematic_only)) {
            *p = *--end;
            continue;
        }

        F32 vel_length = p->vel.length();
        if (vel_length > EPSILON) {
            p->vel.Scale(MAX(vel_length - p->cfg->slow * dt, 0.0f) / vel_length);
        } else {
            p->vel = g_O3;
        }

        p->vel.y -= p->cfg->gravity * dt;
        p->pos.AddScale(p->vel, dt);

        p->rot += p->rot_delta * dt;
        p->rot = xDangleClamp(p->rot);

        p->size += p->cfg->size_delta * dt;

        xIF_SPHERE_VISIBLE(p->pos.m_RwV3d, p->size) {
            pool.next();
            if (!pool.valid()) {
                end = p;
                break;
            }

            *pool.pos = p->pos;

            pool.color->b = p->cfg->b;
            pool.color->g = p->cfg->g;
            pool.color->r = p->cfg->r;

            if (p->texture_index > 1) {
                pool.uv->y = 0.5f;
            } else {
                pool.uv->y = 0.0f;
            }

            if (p->texture_index % 2 == 1) {
                pool.uv->x = 0.5f;
            } else {
                pool.uv->x = 0.0f;
            }

            pool.uv[1].assign(pool.uv->x + 0.5f, pool.uv->y + 0.5f);

            pool.SetRot(p->rot);

            F32 alpha;
            if (p->life < p->cfg->fade_start) {
                alpha = p->life / p->cfg->fade_start;
            } else {
                alpha = 1.0f;
            }

            pool.color->a = 255.0f * (alpha * p->cfg->glow);

            pool.size->assign(p->size, p->size);
        }

        p++;
    }

    return end - (particle*)mem;
}

zPourStreamWidget::zPourStreamWidget(zPourStreamWidgetAsset* theAsset)
{
    xBaseInit(this, theAsset);

    asset = theAsset;

    xASSERT_FMT_L(389, theAsset->pointerId, "The pour stream \"%s\" doesn't have a pointer specified", xSceneID2Name(xglobals->sceneCur, theAsset->id));
    pourPointer = (pointer_asset*)xSTFindAsset(theAsset->pointerId);
    xASSERT_FMT_L(391, pourPointer, "The pour stream \"%s\" can't find its pointer (ID=0x%08x)", xSceneID2Name(xglobals->sceneCur, theAsset->id), theAsset->pointerId);

    eventFunc = EventCB;

    if (linkCount)
        link = (xLinkAsset*)((U8*)theAsset + sizeof(zPourStreamWidgetAsset));
    else
        link = NULL;

    systemIdx = zFX::zPourStreamParticleSystem::register_texture(asset->textureId);
    zPourStreamManager::AddPourStreamWidget(this);

    xMat3x3Euler(&pointerMat, (PI / 180.0f) * pourPointer->yaw, (PI / 180.0f) * pourPointer->pitch, (PI / 180.0f) * pourPointer->roll);
    emitRemaining = 0.0f;
    numToEmit = 0.0f;
}

void zPourStreamWidget::Init(xBase& data, xDynAsset& asset, size_t asset_size)
{
    xDynAssetValidate_L(411, asset, asset_size, zPourStreamWidgetAsset, "Pour_Stream");
    new (&data) zPourStreamWidget((zPourStreamWidgetAsset*)&asset);
}

void zPourStreamWidget::EventCB(xBase*, U32 toEvent, const F32* toParam, xBase*, U32)
{
    switch (toEvent) {
    case eEventSceneEnter:
        streamConfig = zFX::zPourStreamParticleSystem::default_config;
#if DEBUG || RELEASE
        zFX::zPourStreamParticleSystem::add_tweaks(zFX::zPourStreamParticleSystemNames[systemIdx], &streamConfig);
#endif
        break;

    case eEventAnalogValue:
        numToEmit += *toParam * streamConfig.emit_rate;
        break;
    }
}

void zPourStreamWidget::EventCB(xBase* from, xBase* to, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32 toParamWidgetID)
{
    xASSERT_L(437, to);

    zPourStreamWidget* pourStream = (zPourStreamWidget*)to;

    xASSERT_L(441, pourStream->baseType == eBaseTypePourStream);
    pourStream->EventCB(from, toEvent, toParam, toParamWidget, toParamWidgetID);
}

void zPourStreamWidget::Update(F32 dt)
{
    F32 t = streamConfig.emit_rate;
    streamConfig.emit_rate = numToEmit;
    zFX::zPourStreamParticleSystem::emit(pourPointer->loc, pointerMat.at, emitRemaining, xVec3::m_Null, dt, &streamConfig, 1.0f, 1.0f, systemIdx);
    numToEmit = 0.0f;
    streamConfig.emit_rate = t;
}

PourStreamList* zPourStreamManager::headList;

void zPourStreamManager::Init()
{
    headList = NULL;
    zFX::zPourStreamParticleSystem::setup();
}

void zPourStreamManager::UpdateAll(F32 dt)
{
    PourStreamList* curList = headList;
    while (curList != NULL) {
        if (curList->widget != NULL) {
            curList->widget->Update(dt);
            curList = curList->next;
        } else {
            xFAIL_MSG_L(475, "Bad widget in pour stream manager");
            break;
        }
    }
}

void zPourStreamManager::AddPourStreamWidget(zPourStreamWidget* inWidget)
{
    PourStreamList* curList = headList;
    if (curList == NULL) {
        headList = (PourStreamList*)xMEMALLOC_L(sizeof(PourStreamList), 0, eMemMgrTag_CookingMinigame, 0, 486);
        headList->next = NULL;
        headList->widget = inWidget;
        return;
    }

    while (curList->next != NULL) {
        curList = curList->next;
    }

    curList->next = (PourStreamList*)xMEMALLOC_L(sizeof(PourStreamList), 0, eMemMgrTag_CookingMinigame, 0, 496);
    curList->next->next = NULL;
    curList->next->widget = inWidget;
}

void zPourStreamManager::ShutDown()
{
    headList = NULL;
}
