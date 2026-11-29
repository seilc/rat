#include "xCommon.h"
#include "zParticleSystemSnow.h"

#include "containers.h"
#include "xCam.h"
#include "xColor.h"
#include "xDraw.h"
#include "xFont.h"
#include "xGlobals.h"
#include "xMath.h"
#include "xMath3.h"
#include "xPtankPool.h"
#include "xRand.h"
#include "xSpacePartitionTree.h"
#include "xstransvc.h"
#include "zParticleLocator.h"

#include <stdio.h>
#include <string.h>

struct zParticleSnowSubBox
{
    xVec3 center;
    xVec3 translatedCenter;
    F32 emitted;
    bool active;
    bool firstEmit;
};

struct zParticleGeneratorSnow : zParticleGenerator
{
    struct particleLocation
    {
        xVec3 loc;
        zParticleSnowSubBox* boxPtr;
    };

    void updateSubBoxStatus(S32& activeBoxes, S32& newBoxes);
    S32 makeLocations(particleLocation* locList, F32 dt);
    void update(F32 dt);
    void create(zParticleSystemSnow& system, zParticleAsset& asset);
    virtual void reset();
    virtual void activate(xEnt*);
    virtual void deactivate(xEnt*);
    virtual void resume();
    virtual void pause();
    virtual bool cullUpdate();
#if DEBUG || RELEASE
    virtual void add_tweaks(const char* prefix);
    virtual void debug_render(bool all);
#endif

protected:
#if DEBUG || RELEASE
    struct debug
    {
        S32 attemptedEmit;
        S32 failedEmit;
        S32 activeBoxes;
    };
#endif

    zParticleSystemSnow* system;
    xEnt* attach_to;
    F32 emitted;
    zParticleLocator locator;
    S32 batch_id;
    bool firstEmit;
    bool killParticles;
    S32 numSubBoxes;
    F32 subBoxRowSize;
    F32 subBoxColSize;
    F32 subBoxHeight;
    F32 subBoxRadius;
    xMat4x3 subBoxRotMat;
    zParticleSnowSubBox* subBoxList;
#if DEBUG || RELEASE
    debug debugInfo;
#endif

    friend class zParticleSystemSnow;
};

namespace {

xTWEAKABLE F32 FADE_TIME = 0.2f;
xTWEAKABLE F32 DAMPENING = 0.01f;
xTWEAKABLE F32 MAX_RENDER_DISTANCE = 40.0f;
xTWEAKABLE F32 MAX_BOX_SIZE = 10.0f;
xTWEAKABLE S32 MAX_PARTICLE_BLOCKS = 5;

}

zParticleGenerator* zParticleSystemSnow::create_generator(zParticleAsset& asset)
{
    zParticleGeneratorSnow* gen = new (eMemStaticType_0, eMemMgrTag_Particle) zParticleGeneratorSnow;
    gen->create(*this, asset);
    return gen;
}

void zParticleSystemSnow::scene_enter()
{
    batch_group.create();
}

void zParticleSystemSnow::update(F32 dt)
{
    update_generators<zParticleGeneratorSnow>(dt);
}

S32 zParticleSystemSnow::get_asset_size() const
{
    return sizeof(asset_data);
}

S32 zParticleSystemSnow::update_particles(U8* mem, S32 count, ptank_pool& apool, F32 dt, void* context)
{
    FPTANK_BEGIN(pos_color_size_rot_uv2, apool);
    particle_instance* p = (particle_instance*)mem, *end = p + count;

    xASSERT_L(57, context);
    zParticleGeneratorSnow& g = *(zParticleGeneratorSnow*)context;

    if (g.killParticles) {
        return 0;
    }

    asset_data& a = *(asset_data*)(g.asset + 1);
    xASSERT_FMT_L(65, a.gravity > 0.0f, "Snow gravity must be positive!!");
    F32 gravity = a.gravity;
    F32 height = g.locator.get_height();
    F32 driftForce = a.driftForce;
    F32 maxDriftSpeed = a.maxDriftSpeed;
    F32 maxDriftDist = a.maxDriftDist;
    F32 fadeDist = gravity * FADE_TIME;
    const xVec3& camPos = xglobals->cam->mat.pos;

    while (p != end) {
        F32 distTraveled = p->orig.y - p->loc.y;
        p->loc.y -= gravity * dt;

        if (distTraveled > height || !p->subBoxPtr->active) {
            end--;
            *p = *end;
            continue;
        }

        F32 newDriftForceX = dt * (driftForce * xrand_RandomBipolarUnitFloat());
        F32 newDriftForceZ = dt * (driftForce * xrand_RandomBipolarUnitFloat());

        F32 driftDistanceX = p->loc.x - p->orig.x;
        if ((driftDistanceX > maxDriftDist && newDriftForceX > 0.0f) ||
            (driftDistanceX < -maxDriftDist && newDriftForceX < 0.0f))
            newDriftForceX = -newDriftForceX;
        F32 driftDistanceZ = p->loc.z - p->orig.z;
        if ((driftDistanceZ > maxDriftDist && newDriftForceZ > 0.0f) ||
            (driftDistanceZ < -maxDriftDist && newDriftForceZ < 0.0f)) {
            newDriftForceZ = -newDriftForceZ;
        }

        p->driftSpeed.x = CLAMP(p->driftSpeed.x * (1.0f - DAMPENING) + newDriftForceX, -maxDriftSpeed, maxDriftSpeed);
        p->driftSpeed.y = CLAMP(p->driftSpeed.y * (1.0f - DAMPENING) + newDriftForceZ, -maxDriftSpeed, maxDriftSpeed);

        p->loc.x += p->driftSpeed.x * dt;
        p->loc.z += p->driftSpeed.y * dt;
        p->rotation += dt * (p->rotSpeed / 128.0f);
        while (p->rotation >= PI)
            p->rotation -= 2.0f * PI;
        while (p->rotation < -PI)
            p->rotation += 2.0f * PI;

        xIF_SPHERE_VISIBLE(p->loc.m_RwV3d, p->scale) {
            if (!(xVec3DistFast(&p->loc, &camPos) > MAX_RENDER_DISTANCE)) {
                FPTANK_NEXT(pos_color_size_rot_uv2);

                *pool_pos = p->loc;
                pool_size->assign(p->scale, p->scale);

                *pool_rot = p->rotation;

                F32 alpha = 1.0f;
                if (distTraveled < fadeDist)
                    alpha = distTraveled / fadeDist;
                else if (distTraveled > height - fadeDist)
                    alpha = (height - distTraveled) / fadeDist;

                *pool_color = g_WHITE;
                pool_color->a = 255.0f * alpha;

                F32 u = (p->flags & 0x4) ? 0.5f : 0.0f;
                F32 v = (p->flags & 0x8) ? 0.5f : 0.0f;
                F32 uOffset = (p->flags & 0x1) ? 0.5f : 0.0f;
                F32 vOffset = (p->flags & 0x2) ? 0.5f : 0.0f;
                pool_uv[0].assign(u + uOffset, v + vOffset);
                pool_uv[1].assign(0.5f - u + uOffset, 0.5f - v + vOffset);
            }
        }

        p++;
    }

    FPTANK_END(pos_color_size_rot_uv2);
    return p - (particle_instance*)mem;
}

void zParticleGeneratorSnow::updateSubBoxStatus(S32& activeBoxes, S32& newBoxes)
{
    activeBoxes = newBoxes = 0;

    zParticleSnowSubBox* boxPtr = subBoxList, *endPtr = subBoxList + numSubBoxes;
    for (; boxPtr != endPtr; boxPtr++) {
        if (!(xVec3DistFast(&boxPtr->translatedCenter, &xglobals->cam->mat.pos) > MAX_RENDER_DISTANCE + subBoxRadius)) {
            xIF_SPHERE_VISIBLE(boxPtr->translatedCenter.m_RwV3d, subBoxRadius) {
                if (boxPtr->active) {
                    activeBoxes++;
                    boxPtr->firstEmit = false;
                } else {
                    newBoxes++;
                    boxPtr->active = true;
                    boxPtr->firstEmit = true;
                }

                continue;
            }
        }

        boxPtr->active = false;
    }
}

S32 zParticleGeneratorSnow::makeLocations(particleLocation* locList, F32 dt)
{
    xASSERT_L(191, locList);

    const zParticleSystemSnow::asset_data& a = *(zParticleSystemSnow::asset_data*)(asset + 1);
    S32 particleCounter = 0;
    zParticleSnowSubBox* boxPtr = subBoxList, *endPtr = subBoxList + numSubBoxes;
    for (; boxPtr != endPtr; boxPtr++) {
        if (!boxPtr->active)
            continue;

        if (boxPtr->firstEmit)
            boxPtr->emitted = xParticleBatchRequest(batch_id, subBoxHeight * (asset->rate * (subBoxRowSize * subBoxColSize) * 0.01f) / a.gravity, MAX_PARTICLE_BLOCKS);
        else
            boxPtr->emitted += xParticleBatchRequest(batch_id, dt * (asset->rate * (subBoxRowSize * subBoxColSize) * 0.01f), MAX_PARTICLE_BLOCKS);

        S32 emit = boxPtr->emitted;
        if (emit <= 0)
            continue;

        boxPtr->emitted -= emit;
        particleCounter += emit;

        for (; emit > 0; emit--) {
            F32 x = xrand_RandomBipolarUnitFloat() * subBoxRowSize * 0.5f;
            F32 z = xrand_RandomBipolarUnitFloat() * subBoxColSize * 0.5f;

            xVec3 offset = { x, subBoxHeight * 0.5f, z };
            xVec3Add(offset, boxPtr->center);
            xMat4x3ToWorld(&locList->loc, &subBoxRotMat, &offset);

            if (boxPtr->firstEmit)
                locList->loc.y -= subBoxHeight * xrand_GenRandFloat();
            locList->boxPtr = boxPtr;
            locList++;
        }
    }

    return particleCounter;
}

void zParticleGeneratorSnow::update(F32 dt)
{
    if (!locator.active())
        return;

    locator.update(dt);

    const zParticleSystemSnow::asset_data& a = *(zParticleSystemSnow::asset_data*)(asset + 1);

    S32 activeBoxes, newBoxes;
    updateSubBoxStatus(activeBoxes, newBoxes);

    S32 partAllocate = (S32)(newBoxes * (1.0f + subBoxHeight * (asset->rate * (subBoxRowSize * subBoxColSize) * 0.01f) / a.gravity));
    partAllocate += (S32)(activeBoxes * (1.0f + dt * (asset->rate * (subBoxRowSize * subBoxColSize) * 0.01f)));
    if (!partAllocate) {
        return;
    }

    particleLocation* locList = (particleLocation*)xMEMPUSHTEMP_L(partAllocate * sizeof(particleLocation), 0, 253);
    if (!locList) {
        xFAIL_MSG_L(256, ("Out of Memory while allocating %d bytes for Snow particles.", partAllocate * sizeof(particleLocation)));
        return;
    }

    memset(locList, 0, partAllocate * sizeof(particleLocation));

    S32 emit = makeLocations(locList, dt);
    xASSERT_L(263, emit <= partAllocate);

#if DEBUG || RELEASE
    debugInfo.attemptedEmit = emit;
    debugInfo.activeBoxes = activeBoxes + newBoxes;
#endif

    F32 minScale = a.minScale, maxScale = a.maxScale, maxRotSpeed = 128.0f * a.maxRotSpeed;
    particleLocation* locPtr = locList;
    for (; emit > 0;) {
        U8* mem;
        S32 have = xParticleBatchEmit(batch_id, emit, &mem);
        if (!have)
            break;

        zParticleSystemSnow::particle_instance* p = (zParticleSystemSnow::particle_instance*)mem, *endp = p + have;

        for (; p != endp; p++) {
            p->loc = locPtr->loc;
            p->subBoxPtr = locPtr->boxPtr;
            xASSERT_L(292, p->subBoxPtr);
            locPtr++;

            p->orig = p->loc;
            p->scale = xrand_RandomFloatRange(minScale, maxScale);
            p->driftSpeed.assign(0.0f, 0.0f);

            p->rotSpeed = maxRotSpeed * xrand_RandomBipolarUnitFloatWithGap(0.5f);
            p->rotation = 0.0f;

            if (firstEmit) {
                p->loc.y -= subBoxHeight * xrand_GenRandFloat();
            }

            p->flags = xrand_RandomInt32() & 0xF;
        }

        emit -= have;
    }

    xMEMPOPTEMP(locList);

    if (firstEmit) {
        firstEmit = false;
    }

#if DEBUG || RELEASE
    debugInfo.failedEmit = emit;
#endif
}

void zParticleGeneratorSnow::create(zParticleSystemSnow& system, zParticleAsset& asset)
{
    zParticleGenerator::create(system, asset);
    this->system = &system;
    locator.create();

    attach_to = get_attach_entity(asset);

    xParticleBatchSystem batch;
    batch.pool_type = PGT_POS_COLOR_SIZE_ROT_UV2;
    batch.rs.texture = !asset.texture ? NULL : (RwTexture*)xSTFindAsset(asset.texture);
    batch.rs.src_blend = rwBLENDSRCALPHA;
    batch.rs.dst_blend = rwBLENDINVSRCALPHA;
    batch.rs.flags = ptank_pool::FLAG_ORDERED;
    batch.order_group = 'HOBO';
    batch.order_index = 1;
    batch.stride = sizeof(zParticleSystemSnow::particle_instance);
    batch.update = zParticleSystemSnow::update_particles;
    batch.context = this;

    batch_id = xPARTICLEBATCHGROUP_CREATE_SYSTEM_NAMED(system.batch_group, batch, "Snow");

    reset();

    xASSERT_FMT_L(350, asset.volume_type == zParticleAsset::VOLUME_BOX, "Must use a Box volume with Snow.");

    S32 numRows = (S32)(asset.volume.box.dimensions.x / MAX_BOX_SIZE) + 1;
    S32 numCols = (S32)(asset.volume.box.dimensions.z / MAX_BOX_SIZE) + 1;

    if (!(numRows & 1)) numRows++;
    if (!(numCols & 1)) numCols++;

    numSubBoxes = numRows * numCols;

    subBoxList = (zParticleSnowSubBox*)xMEMALLOC_L(numSubBoxes * sizeof(zParticleSnowSubBox), 0, eMemMgrTag_Particle, 0, 362);
    memset(subBoxList, 0, numSubBoxes * sizeof(zParticleSnowSubBox));

    subBoxRowSize = asset.volume.box.dimensions.x / numRows;
    subBoxColSize = asset.volume.box.dimensions.z / numCols;
    subBoxHeight = asset.volume.box.dimensions.y;
    subBoxRadius = xVec3Length(0.5f * subBoxRowSize, 0.5f * subBoxHeight, 0.5f * subBoxColSize);

    xMat3x3Euler(&subBoxRotMat, asset.axis.yaw, asset.axis.pitch, asset.axis.roll);
    subBoxRotMat.pos = asset.location;

    S32 rowsToEdge = -(numRows - 1) / 2, colsToEdge = -(numCols - 1) / 2;
    xVec3 topLeft = { subBoxRowSize * rowsToEdge, 0.0f, subBoxColSize * colsToEdge };

    zParticleSnowSubBox* boxPtr = subBoxList;
    for (S32 i = 0; i < numRows; i++) {
        for (S32 j = 0; j < numCols; j++) {
            xVec3AddC(&boxPtr->center, &topLeft, subBoxRowSize * i, 0.0f, subBoxColSize * j);
            xMat4x3ToWorld(&boxPtr->translatedCenter, &subBoxRotMat, &boxPtr->center);
            boxPtr++;
        }
    }
}

void zParticleGeneratorSnow::reset()
{
    if (flags & FLAG_RUNNING) {
        pause();
    }

    zParticleGenerator::reset();
    emitted = 0.0f;
    locator.restart();
    locator.deactivate();
    if (flags & FLAG_ON) {
        locator.activate(*asset, attach_to);
        resume();
    }
}

void zParticleGeneratorSnow::activate(xEnt*)
{
    zParticleGenerator::activate();
    locator.activate(*asset, attach_to);
    resume();
}

void zParticleGeneratorSnow::deactivate(xEnt*)
{
    pause();
    locator.deactivate();
    zParticleGenerator::deactivate();
}

void zParticleGeneratorSnow::resume()
{
    zParticleGenerator::resume();

    locator.setEmitFromEdge(true);
    firstEmit = true;
    killParticles = false;
}

void zParticleGeneratorSnow::pause()
{
    zParticleGenerator::pause();
    killParticles = true;
}

bool zParticleGeneratorSnow::cullUpdate()
{
    xSphere sphere;
    locator.get_bounding_sphere(sphere);

    if (xVec3DistFast(&sphere.center, &xglobals->cam->mat.pos) > MAX_RENDER_DISTANCE + sphere.r) {
    } else {
        return false;
    }

    return true;
}

#if DEBUG || RELEASE
void zParticleGeneratorSnow::add_tweaks(const char* prefix)
{
    zParticleGenerator::add_tweaks(prefix);
    system->batch_group.add_tweaks(&batch_id, prefix);
    locator.add_tweaks(prefix, *asset, attach_to);

    char buffer[128];
    sprintf(buffer, "%s\001system|", prefix);
    prefix = buffer;

    zParticleSystemSnow::asset_data& a = *(zParticleSystemSnow::asset_data*)(asset + 1);

    xAUTOTWEAK_MEMBER(prefix, a., gravity, 0.001f, 1e9f, NULL, NULL, 0, true);
    xAUTOTWEAK_MEMBER(prefix, a., driftForce, 0.0f, 1e9f, NULL, NULL, 0, true);
    xAUTOTWEAK_MEMBER(prefix, a., maxDriftSpeed, 0.0f, 1e9f, NULL, NULL, 0, true);
    xAUTOTWEAK_MEMBER(prefix, a., maxDriftDist, 0.0f, 1e9f, NULL, NULL, 0, true);
    xAUTOTWEAK_MEMBER(prefix, a., minScale, 0.001f, 1e9f, NULL, NULL, 0, true);
    xAUTOTWEAK_MEMBER(prefix, a., maxScale, 0.001f, 1e9f, NULL, NULL, 0, true);
    xAUTOTWEAK_MEMBER(prefix, a., maxRotSpeed, 0.0f, 1e9f, NULL, NULL, 0, true);
    xAUTOTWEAK(prefix, "FADE_TIME", &FADE_TIME, 0.0f, 1e9f, NULL, NULL, 0, true);
    xAUTOTWEAK(prefix, "DAMPENING", &DAMPENING, 0.0f, 1.0f, NULL, NULL, 0, true);
    xAUTOTWEAK(prefix, "MAX_RENDER_DISTANCE", &MAX_RENDER_DISTANCE, 0.0f, 1e9f, NULL, NULL, 0, true);
    xAUTOTWEAK(prefix, "MAX_PARTICLE_BLOCKS", &MAX_PARTICLE_BLOCKS, 0, 64, NULL, NULL, 0, true);
    xAUTOTWEAK(prefix, "debugInfo.attemptedEmit", &debugInfo.attemptedEmit, 0.0f, 1e9f, NULL, NULL, 1, true);
    xAUTOTWEAK(prefix, "debugInfo.failedEmit", &debugInfo.failedEmit, 0.0f, 1e9f, NULL, NULL, 1, true);
    xAUTOTWEAK(prefix, "debugInfo.activeBoxes", &debugInfo.activeBoxes, 0.0f, 1e9f, NULL, NULL, 1, true);
}

void zParticleGeneratorSnow::debug_render(bool all)
{
    zParticleGenerator::debug_render(all);
    if (all) {
        if (locator.active()) {
            locator.debug_render();
        }

        xVec3 dimensions = { subBoxRowSize, subBoxHeight, subBoxColSize };
        dimensions.Scale(0.5f);

        xBox box;
        box.lower = box.upper = dimensions;
        box.lower.negate();
        for (S32 i = 0; i < numSubBoxes; i++) {
            if (subBoxList[i].active) {
                xMat4x3 mat = subBoxRotMat;
                mat.pos = subBoxList[i].translatedCenter;
                xDrawBox(&box, &mat);
            }
        }
    }
}
#endif
