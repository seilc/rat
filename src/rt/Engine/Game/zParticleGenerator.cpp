#include "xCommon.h"
#include "zParticleGenerator.h"

#include "xCam.h"
#include "xPtankPool.h"
#include "xRand.h"
#include "xString.h"
#include "xstransvc.h"
#include "zBase.h"
#include "zEvent.h"
#include "zParticleLocator.h"
#include "zParticleSystems.h"
#include "zPlayerContainer.h"
#include "zScene.h"

#include <stdio.h>
#include <stdlib.h>

// GUESSED NAMES
#define EXTRA_GENERATORS 128
#define NUM_HANDLER_SETS 7

namespace
{
S32 max_system_asset_size;
zParticleSystem** systems;
zParticleSystem** system_handler_set[NUM_HANDLER_SETS];
S32 system_handler_set_size[NUM_HANDLER_SETS];
zParticleGenerator** generators;
S32 max_generators;
S32 generators_used;

#if DEBUG || RELEASE
void validate_asset(const zParticleAsset& asset, S32 asset_size)
{
    xASSERT_L(55, asset.type == xStrHash(asset.type_name()));

    xASSERT_FMT_L(58, asset.version == zParticleAsset::VERSION, "%s %s - Wrong version: %d (expected %d).  Get latest and repack.",
                  asset.type_name(), xSTAssetName((void*)&asset), asset.version, zParticleAsset::VERSION);
    S32 expected_asset_size = sizeof(zParticleAsset) + max_system_asset_size + asset.linkCount * sizeof(xLinkAsset);

    xASSERT_FMT_L(63, asset_size == expected_asset_size, "%s %s - Wrong asset size: %d (expected %d).  Get latest and repack.",
                  asset.type_name(), xSTAssetName((void*)&asset), asset_size, expected_asset_size);
    xASSERT_L(64, asset.type == xStrHash(asset.type_name()));
    xASSERT_L(65, asset.attach_type < asset.MAX_ATTACH);
    xASSERT_L(66, asset.motion_type < asset.MAX_MOTION);
    xASSERT_L(67, asset.volume_type < asset.MAX_VOLUME);
    xASSERT_L(68, asset.system_type < asset.MAX_SYSTEM);
}
#else
inline void validate_asset(const zParticleAsset&, S32) {}
#endif

void create_handler_sets()
{
    S32 total_size = 0;
    for (S32 handler = 0; handler < NUM_HANDLER_SETS; handler++) {
        S32 size = 0;
        zParticleSystem** sys = systems, **end_sys = sys + zParticleAsset::MAX_SYSTEM;

        for (; sys != end_sys; sys++) {
            S32 need_mask = 1 << handler;
            if ((*sys)->need & need_mask)
                size++;
        }
        system_handler_set_size[handler] = size;
        total_size += size;
    }

    if (total_size <= 0) {
        return;
    }

    zParticleSystem** handler_buffer = new (eMemStaticType_0, eMemMgrTag_Particle) zParticleSystem*[total_size];

    zParticleSystem** set = handler_buffer;
    for (S32 handler = 0; handler < NUM_HANDLER_SETS; handler++) {
        system_handler_set[handler] = set;
        zParticleSystem** sys = systems, **end_sys = sys + zParticleAsset::MAX_SYSTEM;

        for (; sys != end_sys; sys++) {
            S32 need_mask = 1 << handler;
            if ((*sys)->need & need_mask) {
                *set = *sys;
                set++;
            }
        }
    }
}

void sort_handler_sets()
{
}

S32 compare_generator_systems_function(const void* e1, const void* e2)
{
    const zParticleGenerator* g1 = *(const zParticleGenerator**)e1;
    const zParticleGenerator* g2 = *(const zParticleGenerator**)e2;
    if (g1->asset->system_type != g2->asset->system_type)
        return g1->asset->system_type - g2->asset->system_type;
    return (S32)g1 - (S32)g2;
}

void sort_generators()
{
    qsort(generators, generators_used, sizeof(zParticleGenerator*), compare_generator_systems_function);
    zParticleSystem** sys = systems;
    zParticleSystem** end_sys = sys + zParticleAsset::MAX_SYSTEM;
    zParticleGenerator** first_gen = generators;
    zParticleGenerator** last_gen = first_gen + generators_used;
    for (; sys != end_sys; sys++) {
        if (first_gen == last_gen)
            break;
        S32 system_type = sys - systems, next_system_type = system_type + 1;
        zParticleGenerator** found_gen = first_gen;
        for (; found_gen < last_gen; found_gen++) {
            if (system_type != (*found_gen)->asset->system_type)
                break;
        }
        (*sys)->generators = first_gen;
        (*sys)->generators_size = found_gen - first_gen;
        first_gen = found_gen;
        if (first_gen == last_gen)
            break;
    }
}

void create_generators()
{
    U32 type = xStrHash(zParticleAsset::type_name());
    S32 asses = xSTAssetCountByType('DYNA');

    S32 total = 0;
    for (S32 i = 0; i < asses; i++) {
        U32 asset_size;
        const zParticleAsset* asset = (const zParticleAsset*)xSTFindAssetByType('DYNA', i, &asset_size);
        if (asset->type != type)
            continue;
        validate_asset(*asset, asset_size);
        total++;
    }

    max_generators = total + EXTRA_GENERATORS;
    generators = new (eMemStaticType_0, eMemMgrTag_Particle) zParticleGenerator*[max_generators];

    zParticleGenerator** gen = generators;
    if (total > 0) {
        for (S32 i = 0; i < asses; i++) {
            zParticleAsset* asset = (zParticleAsset*)xSTFindAssetByType('DYNA', i, NULL);
            if (asset->type != type)
                continue;
            *gen = systems[asset->system_type]->create_generator(*asset);
            if (*gen)
                gen++;
        }
    }
    generators_used = gen - generators;
    sort_generators();
}
} // namespace

void zParticleSceneEnter()
{
    zParticleLocator::scene_enter();

    systems = zParticleSystemCreateAll();

    max_system_asset_size = 0;
    zParticleSystem** sys = systems, **end_sys = sys + zParticleAsset::MAX_SYSTEM;
    for (; sys != end_sys; sys++) {
        xASSERT_L(222, *sys != 0);
        (*sys)->generators = NULL;
        (*sys)->generators_size = 0;

        S32 size = (*sys)->get_asset_size();
        if (max_system_asset_size < size)
            max_system_asset_size = size;
    }

    create_handler_sets();
    sort_handler_sets();

    zParticleSystem** set = system_handler_set[0];
    zParticleSystem** end_set = set + system_handler_set_size[0];
    for (; set != end_set; set++)
        (*set)->scene_enter();
    create_generators();
}

void zParticleSceneExit()
{
    zParticleGenerator** gen = generators;
    zParticleGenerator** end_gen = gen + generators_used;
    for (; gen != end_gen; gen++)
        systems[(*gen)->asset->system_type]->destroy_generator(*gen);
    zParticleSystem** set = system_handler_set[1];
    zParticleSystem** end_set = set + system_handler_set_size[1];
    for (; set != end_set; set++)
        (*set)->scene_exit();
    zParticleLocator::scene_exit();
}

#if DEBUG || RELEASE
void zParticleGenerator::addTweaksCB(const tweak_info& info)
{
    zParticleGenerator* gen = (zParticleGenerator*)info.context;
    gen->add_tweaks(gen->tweakPrefix);
}
#endif

void zParticleSetup()
{
    zParticleSystem** set = system_handler_set[2], **end_set = set + system_handler_set_size[2];
    for (; set != end_set; set++)
        (*set)->setup();

#if DEBUG || RELEASE
    char prefix[128];
    zParticleSystem** sys = systems, **end_sys = sys + zParticleAsset::MAX_SYSTEM;
    for (; sys != end_sys; sys++) {
        xASSERT_L(284, *sys != 0);
        sprintf(prefix, "FX|Particles|%s|\001Globals|", (*sys)->name);
        (*sys)->add_tweaks(prefix);

        zParticleGenerator** gen = (*sys)->generators, **end_gen = gen + (*sys)->generators_size;
        for (; gen != end_gen; gen++) {
            sprintf(prefix, "FX|Particles|%s|%s", (*sys)->name,
                    xSTAssetNameOrID((*gen)->asset->id));
            sprintf((*gen)->tweakPrefix, "%s|", prefix);
            static tweak_callback tweakCallback = tweak_callback::create_expand(zParticleGenerator::addTweaksCB);
            xTWEAK_BRANCH(prefix, &tweakCallback, *gen, 2);
        }
    }
#endif
}

void zParticleReset()
{
    zParticleSystem** set = system_handler_set[3], **end_set = set + system_handler_set_size[3];
    for (; set != end_set; set++) {
        (*set)->reset();
    }
}

void zParticleUpdate(F32 dt)
{
    zParticleSystem** set = system_handler_set[4], **end_set = set + system_handler_set_size[4];
    for (; set != end_set; set++)
        (*set)->update(dt);
}

void zParticlePreRender()
{
    zParticleSystem** set = system_handler_set[5], **end_set = set + system_handler_set_size[5];
    for (; set != end_set; set++)
        (*set)->pre_render();
}

void zParticleRender()
{
    zParticleSystem** set = system_handler_set[6], **end_set = set + system_handler_set_size[6];
    for (; set != end_set; set++)
        (*set)->render();

#if DEBUG || RELEASE
    char prefix[128];
    zParticleSystem** sys = systems, **end_sys = sys + zParticleAsset::MAX_SYSTEM;
    for (; sys != end_sys; sys++) {
        xASSERT_L(342, *sys != 0);
        sprintf(prefix, "FX|Particles|%s", (*sys)->name);
        (*sys)->debug_render(xDebugTweakSelected(prefix));

        zParticleGenerator** gen = (*sys)->generators, **end_gen = gen + (*sys)->generators_size;
        for (; gen != end_gen; gen++) {
            sprintf(prefix, "FX|Particles|%s|%s", (*sys)->name, xSTAssetNameOrID((*gen)->asset->id));

            xDebugGetSelectedTweak();
            (*gen)->debug_render(xDebugTweakSelected(prefix));
        }
    }
#endif
}

void zParticleSystem::reset()
{
    zParticleGenerator** gen = generators, **end_gen = gen + generators_size;
    for (; gen != end_gen; gen++) {
        (*gen)->reset();
    }
}

void zParticleGenerator::create(zParticleSystem&, zParticleAsset& asset)
{
    xBaseInit(this, &asset);
    this->asset = &asset;
    baseType = eBaseTypeParticleGenerator;
    flags = 0;
    eventFunc = event_handler;
    if (linkCount) link = (xLinkAsset*)((U8*)(&asset + 1) + max_system_asset_size);
    zSceneObjHashtableAdd(id, this);
}

void zParticleGenerator::reset()
{
    lifetime = 0.0f;
    if (asset->flags & 0x1)
        flags |= FLAG_ON;
    else
        flags &= ~FLAG_ON;
}

void zParticleGenerator::activate(xEnt*)
{
    flags |= FLAG_ON | FLAG_RUNNING;
}

void zParticleGenerator::deactivate(xEnt*)
{
    flags &= ~(FLAG_ON | FLAG_RUNNING);
}

bool zParticleGenerator::cullUpdate()
{
    return false;
}

void zParticleGenerator::pause()
{
    flags &= ~FLAG_RUNNING;
}

void zParticleGenerator::resume()
{
    flags |= FLAG_RUNNING;
}

void zParticleGenerator::event_handler(xBase*, xBase* to, U32 event, const F32* argf, xBase*, U32)
{
    xASSERT_L(418, to != 0);
    xASSERT_L(419, to->baseType == eBaseTypeParticleGenerator);
    zParticleGenerator& gen = *(zParticleGenerator*)to;
    switch (event) {
    case eEventReset:
    case eEventDebugReset:
        gen.reset();
        break;
    case eEventOn:
        gen.activate();
        gen.lifetime = argf[0];
        break;
    case eEventOff:
        gen.deactivate();
        break;
    }
}

xEnt* zParticleGenerator::get_attach_entity(const zParticleAsset& asset)
{
    U32 id;
    switch (asset.attach_type) {
    case zParticleAsset::ATTACH_ENTITY:
        id = asset.attach.entity.entity;
        break;
    case zParticleAsset::ATTACH_ENTITY_TAG:
        id = asset.attach.entity_tag.entity;
        break;
    case zParticleAsset::ATTACH_FIXED:
    default:
        return NULL;
    }

    xBase* ent = zSceneFindObject(id);

    xASSERT_FMT_L(457, (ent != 0) && xEntValidType(ent->baseType), "Particle Generator %s - attach entity is not a valid entity type: %s",
                  xSTAssetNameOrID((void*)&asset), xSTAssetNameOrID(id));
    if (!ent || !xEntValidType(ent->baseType)) {
        return NULL;
    }
    xEnt* pEnt = (xEnt*)ent;
    if (pEnt->model == NULL) {
        return NULL;
    }
    return pEnt;
}

void zParticleGenerator::perturb_dir(xVec3& dir, F32 angle)
{
    F32 rand_scale = angle * (1.0f / 4294967296.0f);
    F32 ang_min = 0.5f * angle;
    xVec3 ang = { rand_scale * xrand_RandomInt32() - ang_min, rand_scale * xrand_RandomInt32() - ang_min,
                  rand_scale * xrand_RandomInt32() - ang_min };
    xMat3x3 mat;
    xMat3x3Euler(&mat, &ang);
    xMat3x3LMulVec(&dir, &mat, &dir);
}

#if DEBUG || RELEASE
void zParticleGenerator::on_tweaked(const tweak_info& info)
{
    zParticleGenerator* gen = (zParticleGenerator*)info.context;
    if (*(S32*)info.value & info.flag_context.mask)
        gen->activate();
    else
        gen->deactivate();
}

void zParticleGenerator::add_tweaks(const char* prefix)
{
    static const tweak_callback on_tweaked_cb = { on_tweaked };
    xAUTOTWEAK_FLAG(prefix, "on", &flags, FLAG_ON, &on_tweaked_cb, this, 0);

    zParticleAsset& a = *asset;
    xAUTOTWEAK_MEMBER(prefix, a., rate, 0.0f, 1e9f, NULL, NULL, 0, true);
    xAUTOTWEAK_MEMBER(prefix, a., emitDistance, 0.0f, 1e9f, NULL, NULL, 0, true);
}

void zParticleGenerator::debug_render(bool all)
{
    (void)all;
}
#endif
