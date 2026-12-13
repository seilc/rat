#include "xCommon.h"
#include "zParticleLocator.h"

#include "xBound.h"
#include "xDebugTweak.h"
#include "xDraw.h"
#include "xEnt.h"
#include "xGlobals.h"
#include "xMath.h"
#include "xModel.h"
#include "xRand.h"
#include "xVec3.h"
#include "iModel.h"
#include "zHashes.h"
#include "zParticleAsset.h"
#include "zPlayer.h"
#include "zScene.h"

#include <rpskin.h>
#include <stdio.h>
#include <string.h>

// GUESSED NAMES
#define MAX_POPPERS 8
#define MAX_POPPER_ATOMICS 4

namespace {

    enum { MAX_ACTIVE = 128 };

    struct popper_data
    {
        enum state_enum
        {
            STATE_NONE,
            STATE_OFF,
            STATE_ON
        };

        state_enum state;
        xEnt* ent;
        RpAtomic* atomic[MAX_POPPER_ATOMICS];
        U32 atomic_size;
        F32 emitted;
        F32 radius;
        F32 area;
        S32 faces;
        S32 max_faces;
        F32* weight;

        S32 find_weight(F32 v) const
        {
            S32 start = 0, end = faces;
            do {
                S32 index = (start + end) / 2;
                F32 w = weight[index];
                if (v <= w) end = index;
                else start = index + 1;
            } while (start < end);

            xASSERT_L(68, (start < faces) && ( ((start == 0) && (v <= weight[start])) || ((weight[start-1] <= v) && (v <= weight[start])) || ((weight[start-1] <= v) && (start == (faces-1))) ));
            return start;
        }
    };

    struct volume_data
    {
        F32 radius;
        union
        {
            struct
            {
                F32 ang_delta;
                F32 height;
            } circle;
            struct
            {
                F32 length;
                U32 cap_weight;
            } line;
            struct
            {
                S32 vertices[8];
                xModelInstance* models[8];
                S32 models_size;
                S32 total_vertices;
            } model_vert;
            struct
            {
                popper_data* popper;
            } model_surface;
            struct
            {
                xVec3 dim;
                xVec3 halfDim;
            } box;
        };
    };

    struct attach_data
    {
        union
        {
            struct
            {
                xMat4x3 mat;
                S32 bone;
            } entity;
        };
    };

    // GUESSED NAMES
    typedef void (*update_attach_callback)(zParticleLocator::activity_data&, F32);
    typedef void (*get_offset_callback)(xVec3&, volume_data&);
    typedef bool (*setup_callback)(zParticleLocator::activity_data&, const zParticleAsset&);
    typedef void (*edge_emit_callback)(zParticleLocator::activity_data&, bool);

} // namespace

struct zParticleLocator::activity_data
{
    zParticleLocator* owner;
    const zParticleAsset* asset;
    update_attach_callback update_attach;
    get_offset_callback get_offset;
    attach_data attach;
    volume_data volume;
    xEnt* attach_to;
    xMat4x3 buffer_mat;
    xMat4x3* attach_mat;
    bool edge_only;
};

#if DEBUG || RELEASE
struct zParticleLocator::debug_info
{
    char prefix[128];
    zParticleAsset* asset;
    xEnt* attach_to;
    xEnt* original_attach_to;
    S32 attach_tweaking;
    S32 motion_tweaking;
    S32 volume_tweaking;
    zParticleAsset::attach_fixed_data attach_fixed;
    zParticleAsset::attach_entity_data attach_entity;
    zParticleAsset::attach_entity_tag_data attach_entity_tag;
    zParticleAsset::motion_none_data motion_none;
    zParticleAsset::motion_spiral_data motion_spiral;
    zParticleAsset::volume_point_data volume_point;
    zParticleAsset::volume_sphere_data volume_sphere;
    zParticleAsset::volume_circle_data volume_circle;
    zParticleAsset::volume_line_data volume_line;
    zParticleAsset::volume_model_data volume_model;
    zParticleAsset::volume_box_data volume_box;
};
#endif

static const U16 popper_weight_sizes[MAX_POPPERS] = { 0x100, 0x100, 0x200, 0x200, 0x400, 0x400, 0x800, 0x1000 };

bool setup_popper_emitter(popper_data& popper);
popper_data* grab_popper(xEnt* ent);
popper_data* find_popper(xEnt* ent);
popper_data* find_free_popper(S32 facesNeeded);
void random_surface_point(xVec3& loc, xVec3& norm, const popper_data& popper);
S32 count_faces(xModelInstance* model);
F32 get_triangle_area(const xVec3& a, const xVec3& b, const xVec3& c);

namespace {

    zParticleLocator::activity_data* activities;
    S32 activities_used;
    popper_data* poppers;

    zParticleLocator::activity_data* alloc_activity()
    {
        xASSERT_L(181, activities_used < MAX_ACTIVE);
        zParticleLocator::activity_data* activity = activities + activities_used;
        activities_used++;
        return activity;
    }

    void free_activity(zParticleLocator::activity_data* activity)
    {
        xASSERT_L(189, (activity >= activities) && (activity < (activities + activities_used)));
        activities_used--;
        zParticleLocator::activity_data* tail_activity = activities + activities_used;
        if (activity != tail_activity) {
            *activity = *tail_activity;
            activity->owner->activity = activity;
            if (tail_activity->attach_mat == &tail_activity->buffer_mat)
                activity->attach_mat = &activity->buffer_mat;
        }
    }

    bool setup_attach_fixed(zParticleLocator::activity_data& activity, const zParticleAsset& asset)
    {
        activity.attach_mat = &activity.buffer_mat;
        xMat3x3Euler(activity.attach_mat, asset.axis.yaw, asset.axis.pitch, asset.axis.roll);
        activity.attach_mat->pos = asset.location;
        activity.update_attach = NULL;
        return true;
    }

    void update_attach_entity(zParticleLocator::activity_data& activity, F32)
    {
        xMat4x3Mul(activity.attach_mat, &activity.attach.entity.mat, (xMat4x3*)activity.attach_to->model->Mat);
    }

    void update_attach_entity_bone(zParticleLocator::activity_data& activity, F32)
    {
        xMat4x3 bone_mat;
        xModelGetBoneMat(bone_mat, *activity.attach_to->model, activity.attach.entity.bone);
        xMat4x3Mul(activity.attach_mat, &activity.attach.entity.mat, &bone_mat);
    }

    bool setup_attach_entity(zParticleLocator::activity_data& activity, const zParticleAsset& asset)
    {
        xEnt* attach_to = activity.attach_to;
        if (!attach_to || !attach_to->model) {
            return setup_attach_fixed(activity, asset);
        }

        xASSERT_L(234, attach_to->baseFlags & k_XBASE_IS_ENTITY);

        activity.attach_mat = (xMat4x3*)attach_to->model->Mat;

        U32 need_update = *(const U32*)&asset.location.x | *(const U32*)&asset.location.y | *(const U32*)&asset.location.z |
                          *(const U32*)&asset.axis.yaw | *(const U32*)&asset.axis.pitch | *(const U32*)&asset.axis.roll;

        if (need_update) {
            activity.attach.entity.bone = MIN(asset.attach.entity.bone, attach_to->model->BoneCount);
            if (activity.attach.entity.bone == 0)
                activity.update_attach = update_attach_entity;
            else
                activity.update_attach = update_attach_entity_bone;
            activity.attach_mat = &activity.buffer_mat;
            xMat3x3Euler(&activity.attach.entity.mat, asset.axis.yaw, asset.axis.pitch, asset.axis.roll);

            activity.attach.entity.mat.pos = asset.location;
        } else {
            activity.update_attach = NULL;
        }

        return true;
    }

    bool setup_attach_entity_tag(zParticleLocator::activity_data&, const zParticleAsset&)
    { return false; }

    void get_offset_point(xVec3& offset, volume_data&)
    {
        offset = 0.0f;
    }

    bool setup_volume_point(zParticleLocator::activity_data& activity, const zParticleAsset&)
    {
        activity.get_offset = get_offset_point;
        return true;
    }

    void edge_emit_point(zParticleLocator::activity_data& activity, bool edge_only)
    {
        activity.edge_only = edge_only;
    }

    void get_offset_sphere(xVec3& offset, volume_data& data)
    {
        F32 ang = (2.0f * M_PI / 4294967296.0f) * xrand_RandomInt32();
        F32 uz = (2.0f / 4294967296.0f) * xrand_RandomInt32() - 1.0f;
        F32 r = xsqrt(1.0f - uz * uz);
        F32 rr = (1.0f / 4294967296.0f) * xrand_RandomInt32();
        rr = 1.0f - rr * rr * rr;
        rr *= data.radius;

        offset.assign(rr * r * icos(ang), rr * r * isin(ang), rr * uz);
    }

    void get_offset_sphere_edge(xVec3& offset, volume_data& data)
    {
        F32 ang = (2.0f * M_PI / 4294967296.0f) * xrand_RandomInt32();
        F32 uz = (2.0f / 4294967296.0f) * xrand_RandomInt32() - 1.0f;
        F32 r = data.radius * xsqrt(1.0f - uz * uz);
        offset.assign(r * icos(ang), r * isin(ang), uz * data.radius);
    }

    bool setup_volume_sphere(zParticleLocator::activity_data& activity, const zParticleAsset& asset)
    {
        S32 edge_only = asset.volume_flags & k_PARTICLE_VOLUME_EDGE;
        activity.edge_only = edge_only ? true : false;
        activity.get_offset = edge_only ? get_offset_sphere_edge : get_offset_sphere;
        activity.volume.radius = asset.volume.sphere.radius;
        return true;
    }

    void edge_emit_sphere(zParticleLocator::activity_data& activity, bool edge_only)
    {
        activity.edge_only = edge_only;
        activity.get_offset = edge_only ? get_offset_sphere_edge : get_offset_sphere;
    }

    void get_offset_circle(xVec3& offset, volume_data& data)
    {
        F32 ang = data.circle.ang_delta * xrand_RandomInt32();
        F32 rr = data.radius * xsqrt((1.0f / 4294967296.0f) * xrand_RandomInt32());
        offset.assign(rr * icos(ang), rr * isin(ang), 0.0f);
    }

    void get_offset_circle_edge(xVec3& offset, volume_data& data)
    {
        F32 ang = data.circle.ang_delta * xrand_RandomInt32();
        F32 rr = data.radius;
        offset.assign(rr * icos(ang), rr * isin(ang), 0.0f);
    }

    void get_offset_circle_cylinder(xVec3& offset, volume_data& data)
    {
        F32 ang = data.circle.ang_delta * xrand_RandomInt32();
        F32 rr = data.radius * xsqrt((1.0f / 4294967296.0f) * xrand_RandomInt32());
        F32 z = (1.0f / 4294967296.0f) * data.circle.height * xrand_RandomInt32();
        offset.assign(rr * icos(ang), rr * isin(ang), z);
    }

    void edge_emit_circle(zParticleLocator::activity_data& activity, bool edge_only)
    {
        activity.edge_only = edge_only;
        if (activity.volume.circle.height)
            activity.get_offset = edge_only ? get_offset_circle : get_offset_circle_cylinder;
        else
            activity.get_offset = edge_only ? get_offset_circle_edge : get_offset_circle;
    }

    bool setup_volume_circle(zParticleLocator::activity_data& activity, const zParticleAsset& asset)
    {
        activity.volume.radius = asset.volume.circle.radius;
        activity.volume.circle.height = asset.volume.circle.height;
        bool edge_only = (asset.volume_flags & k_PARTICLE_VOLUME_EDGE) ? true : false;

        edge_emit_circle(activity, edge_only);
        if (asset.volume.circle.arc_length >= 2.0f * M_PI - 0.001f)
            activity.volume.circle.ang_delta = 2.0f * M_PI / 4294967296.0f;
        else
            activity.volume.circle.ang_delta = (1.0f / 4294967296.0f) * asset.volume.circle.arc_length;
        return true;
    }

    void get_offset_line(xVec3& offset, volume_data& data)
    {
        F32 d = (1.0f / 4294967296.0f) * data.line.length * xrand_RandomInt32();
        offset.assign(0.0f, 0.0f, d);
    }

    void get_offset_capsule(xVec3& offset, volume_data& data)
    {
        F32 ang = (2.0f * M_PI / 4294967296.0f) * xrand_RandomInt32();
        if (xrand_RandomInt32() <= data.line.cap_weight) {
            F32 uz = (2.0f / 4294967296.0f) * xrand_RandomInt32() - 1.0f;
            F32 r = xsqrt(1.0f - uz * uz);
            F32 rr = (1.0f / 4294967296.0f) * xrand_RandomInt32();
            rr = 1.0f - rr * rr * rr;
            rr *= data.radius;

            offset.assign(rr * r * icos(ang), rr * r * isin(ang), rr * uz);
            if (uz > 0.0f)
                offset.z += data.line.length;
        } else {
            F32 d = (1.0f / 4294967296.0f) * xrand_RandomInt32();
            F32 rr = data.radius * xsqrt((1.0f / 4294967296.0f) * xrand_RandomInt32());
            F32 dx = rr * isin(ang), dy = rr * icos(ang);
            offset.assign(rr * isin(ang), rr * icos(ang), d * data.line.length);
        }
    }

    void get_offset_capsule_edge(xVec3& offset, volume_data& data)
    {
        F32 ang = (2.0f * M_PI / 4294967296.0f) * xrand_RandomInt32();
        if (xrand_RandomInt32() <= data.line.cap_weight) {
            F32 uz = (2.0f / 4294967296.0f) * xrand_RandomInt32() - 1.0f;
            F32 r = xsqrt(1.0f - uz * uz);
            F32 rr = data.radius;
            offset.assign(rr * r * icos(ang), rr * r * isin(ang), rr * uz);
            if (uz > 0.0f)
                offset.z += data.line.length;
        } else {
            F32 d = (1.0f / 4294967296.0f) * xrand_RandomInt32();

            F32 rr = data.radius, dx = rr * isin(ang), dy = rr * icos(ang);
            offset.assign(rr * isin(ang), rr * icos(ang), d * data.line.length);
        }
    }

    void get_offset_cylinder(xVec3& offset, volume_data& data)
    {
        F32 ang = (2.0f * M_PI / 4294967296.0f) * xrand_RandomInt32();
        F32 d = (1.0f / 4294967296.0f) * data.line.length * xrand_RandomInt32();
        F32 rr = data.radius * xsqrt((1.0f / 4294967296.0f) * xrand_RandomInt32());
        F32 dx = rr * isin(ang), dy = rr * icos(ang);
        offset.assign(rr * isin(ang), rr * icos(ang), d);
    }

    void get_offset_cylinder_edge(xVec3& offset, volume_data& data)
    {
        F32 ang = (2.0f * M_PI / 4294967296.0f) * xrand_RandomInt32();
        F32 d = (1.0f / 4294967296.0f) * data.line.length * xrand_RandomInt32();

        F32 rr = data.radius, dx = rr * isin(ang), dy = rr * icos(ang);
        offset.assign(rr * isin(ang), rr * icos(ang), d);
    }

    bool setup_volume_line(zParticleLocator::activity_data& activity, const zParticleAsset& asset)
    {
        const zParticleAsset::volume_line_data& line = asset.volume.line;
        S32 edge_only = asset.volume_flags & k_PARTICLE_VOLUME_EDGE;
        activity.edge_only = edge_only ? true : false;
        volume_data& ovolume = activity.volume;
        ovolume.radius = line.radius;
        ovolume.line.length = line.length;

        if (line.radius <= 0.0f) {
            activity.get_offset = get_offset_line;
        }
        else if (line.flags & line.FLAG_CYLINDRICAL) {
            activity.get_offset = edge_only ? get_offset_cylinder_edge : get_offset_cylinder;
        } else {
            activity.get_offset = edge_only ? get_offset_capsule_edge : get_offset_capsule;

            F32 r = line.radius;
            F32 d = line.length;
            F32 rr = r * (edge_only ? 2.0f : 4.0f / 3.0f);
            ovolume.line.cap_weight = 4294967296.0f * (rr / (d + rr));
        }

        return true;
    }

    void edge_emit_line(zParticleLocator::activity_data& activity, bool edge_only)
    {
        const zParticleAsset::volume_line_data& line = activity.asset->volume.line;

        activity.edge_only = edge_only;

        if (line.radius <= 0.0f) {
            activity.get_offset = get_offset_line;
        }
        else if (line.flags & line.FLAG_CYLINDRICAL) {
            activity.get_offset = edge_only ? get_offset_cylinder_edge : get_offset_cylinder;
        } else {
            activity.get_offset = edge_only ? get_offset_capsule_edge : get_offset_capsule;
        }
    }

    void get_offset_model_vert(xVec3& offset, volume_data& data)
    {
        xASSERT_L(491, data.model_vert.total_vertices > 0);
        S32 vert_index = xrand_RandomInt32() % data.model_vert.total_vertices;

        xModelInstance** models = data.model_vert.models;
        const S32* vertices = data.model_vert.vertices;
        while (true) {
            xASSERT_L(498, models < (data.model_vert.models + data.model_vert.models_size));
            if (vert_index < *vertices)
                break;

            vert_index -= *vertices;

            models++;
            vertices++;
        }

        iModelVertEval((*models)->Data, vert_index, 1, (*models)->Mat, NULL, &offset);
    }

    void get_offset_model_vert_expand(xVec3& offset, volume_data& data)
    {
        get_offset_model_vert(offset, data);
    }

    void get_offset_model_surface(xVec3& offset, volume_data& data)
    {
        xVec3 vel = { 0.0f, 0.0f, 0.0f };
        random_surface_point(offset, vel, *data.model_surface.popper);
    }

    bool setup_volume_model(zParticleLocator::activity_data& activity, const zParticleAsset& asset)
    {
        xEnt* attach_to = activity.attach_to;
        const zParticleAsset::volume_model_data& model = asset.volume.model;
        if (model.flags & model.FLAG_SURFACE) {
            activity.get_offset = get_offset_model_surface;

            if (!attach_to) {
                return false;
            }

            activity.volume.model_surface.popper = grab_popper(attach_to);
            if (!activity.volume.model_surface.popper) {
                return false;
            }

            activity.volume.model_surface.popper->state = popper_data::STATE_ON;
            activity.volume.model_surface.popper->ent = attach_to;
            setup_popper_emitter(*activity.volume.model_surface.popper);
        } else {
            activity.get_offset = model.expand <= 0.0f ? get_offset_model_vert : get_offset_model_vert_expand;

            if (!attach_to) {
                return false;
            }

            S32 model_index = 0, models_size = 0, total_vertices = 0;
            for (xModelInstance* m = attach_to->model; m; m = m->Next, model_index++) {
                if (model.exclude & (1 << model_index))
                    continue;
                RpGeometry* geom = RpAtomicGetGeometry(m->Data);
                S32 size = RpGeometryGetNumVertices(geom);
                activity.volume.model_vert.models[models_size] = m;
                activity.volume.model_vert.vertices[models_size] = size;
                models_size++;
                total_vertices += size;
            }
            if (total_vertices <= 0)
                return false;
            activity.volume.model_vert.total_vertices = total_vertices;
            activity.volume.model_vert.models_size = models_size;
        }

        return true;
    }

    void edge_emit_model(zParticleLocator::activity_data& activity, bool edge_only)
    {
        activity.edge_only = edge_only;
    }

    void get_offset_box(xVec3& offset, volume_data& data)
    {
        F32 x = (1.0f / 4294967296.0f) * data.box.dim.x * xrand_RandomInt32() - data.box.halfDim.x;
        F32 y = (1.0f / 4294967296.0f) * data.box.dim.y * xrand_RandomInt32() - data.box.halfDim.y;
        F32 z = (1.0f / 4294967296.0f) * data.box.dim.z * xrand_RandomInt32() - data.box.halfDim.z;

        offset.assign(x, y, z);
    }

    void get_offset_box_edge(xVec3& offset, volume_data& data)
    {
        F32 x = (1.0f / 4294967296.0f) * data.box.dim.x * xrand_RandomInt32() - data.box.halfDim.x;
        F32 z = (1.0f / 4294967296.0f) * data.box.dim.z * xrand_RandomInt32() - data.box.halfDim.z;

        offset.assign(x, data.box.halfDim.y, z);
    }

    bool setup_volume_box(zParticleLocator::activity_data& activity, const zParticleAsset& asset)
    {
        activity.volume.box.dim = asset.volume.box.dimensions;
        xVec3ScaleC(activity.volume.box.halfDim, activity.volume.box.dim, 0.5f);
        activity.volume.radius = xVec3Length(&activity.volume.box.halfDim);
        S32 edge_only = asset.volume_flags & k_PARTICLE_VOLUME_EDGE;
        activity.edge_only = edge_only ? true : false;
        activity.get_offset = edge_only ? get_offset_box_edge : get_offset_box;
        return true;
    }

    void edge_emit_box(zParticleLocator::activity_data& activity, bool edge_only)
    {
        activity.edge_only = edge_only;
        activity.get_offset = edge_only ? get_offset_box_edge : get_offset_box;
    }

} // namespace

void zParticleLocator::scene_enter()
{
    activities = new (eMemStaticType_0, eMemMgrTag_Particle) activity_data[MAX_ACTIVE];
    activities_used = 0;

    poppers = new (eMemStaticType_0, eMemMgrTag_Particle) popper_data[MAX_POPPERS];

    U32 index = 0;
    for (popper_data* it = poppers, *end = it + MAX_POPPERS; it != end; it++) {
        it->weight = (F32*)xMEMALLOC_L(popper_weight_sizes[index] * sizeof(F32), 0, eMemMgrTag_Particle, 0, 626);
        it->max_faces = popper_weight_sizes[index];
        it->ent = NULL;
        it->state = popper_data::STATE_NONE;
        index++;
    }
}

void zParticleLocator::scene_exit()
{
    activities = NULL;
    activities_used = 0;

    poppers = NULL;
}

void zParticleLocator::create()
{
    activity = NULL;
}

void zParticleLocator::restart()
{
}

bool zParticleLocator::activate(const zParticleAsset& asset, xEnt* attach_to)
{
    static const setup_callback setup_attach_table[] =
    {
        setup_attach_fixed,
        setup_attach_entity,
        setup_attach_entity_tag
    };

    static const setup_callback setup_volume_table[] =
    {
        setup_volume_point,
        setup_volume_sphere,
        setup_volume_circle,
        setup_volume_line,
        setup_volume_model,
        setup_volume_box
    };

    if (activity) {
        return true;
    }

    if (activities_used >= MAX_ACTIVE)
        return false;
    activity = alloc_activity();
    activity->owner = this;
    activity->asset = &asset;
    activity->attach_to = attach_to;
    ent = attach_to;

    xASSERT_L(684, (asset.attach_type >= 0) && (asset.attach_type < asset.MAX_ATTACH));
    if (setup_attach_table[asset.attach_type](*activity, asset)) {
        xASSERT_L(688, (asset.volume_type >= 0) && (asset.volume_type < asset.MAX_VOLUME));
        if (setup_volume_table[asset.volume_type](*activity, asset)) {
            return true;
        }
    }

    free_activity(activity);
    activity = NULL;
    return false;
}

void zParticleLocator::deactivate()
{
    if (!activity) {
        return;
    }

    if (activity->asset->volume_type == zParticleAsset::VOLUME_MODEL) {
        const zParticleAsset::volume_model_data& model = activity->asset->volume.model;
        if (model.flags & model.FLAG_SURFACE) {
            activity->volume.model_surface.popper->state = popper_data::STATE_NONE;
        }
    }

    free_activity(activity);
    activity = NULL;
}

void zParticleLocator::setEmitFromEdge(bool edgeEmit)
{
    static const edge_emit_callback edge_emit_table[] =
    {
        edge_emit_point,
        edge_emit_sphere,
        edge_emit_circle,
        edge_emit_line,
        edge_emit_model,
        edge_emit_box
    };

    edge_emit_table[activity->asset->volume_type](*activity, edgeEmit);
}

void zParticleLocator::update(F32 dt)
{
    xASSERT_L(736, active());

    if (activity->update_attach) {
        activity->update_attach(*activity, dt);
    }
}

void zParticleLocator::make_locations(void* data, S32 stride, S32 elements, S32 loc_offset)
{
    xASSERT_L(746, active());

    const xMat4x3& amat = *activity->attach_mat;
    const get_offset_callback get_offset = activity->get_offset;
    volume_data& volume = activity->volume;
    U8* p = (U8*)data, *endp = p + stride * elements;
    for (; p != endp; p += stride) {
        xVec3& loc = *(xVec3*)(p + loc_offset);

        xVec3 offset;

        get_offset(offset, volume);

        if (activity->asset->volume_type != zParticleAsset::VOLUME_MODEL)
            xMat4x3ToWorld(&loc, &amat, &offset);
        else
            loc = offset;
    }
}

xMat4x3& zParticleLocator::get_frame() const
{
    xASSERT_L(772, active());
    return *activity->attach_mat;
}

void zParticleLocator::get_center(xVec3& center) const
{
    const xMat4x3& mat = *activity->attach_mat;
    switch (activity->asset->volume_type) {
    case zParticleAsset::VOLUME_LINE:
    {
        F32 hlen = 0.5f * activity->volume.line.length;
        center.x = mat.at.x * hlen + mat.pos.x;
        center.y = mat.at.y * hlen + mat.pos.y;
        center.z = mat.at.z * hlen + mat.pos.z;
    }
        break;
    case zParticleAsset::VOLUME_MODEL:
        center = !ent ? mat.pos : *xBoundCenter(&ent->bound);
        break;
    case zParticleAsset::VOLUME_POINT:
    case zParticleAsset::VOLUME_SPHERE:
    case zParticleAsset::VOLUME_CIRCLE:
    case zParticleAsset::VOLUME_BOX:
    default:
        center = mat.pos;
        break;
    }
}

// GUESSED NAME
#define SPHERE_SET(s, pos, radius)              \
do {                                            \
    xVec3Copy(&(s).center, &(pos));             \
    (s).r = (radius);                           \
} while (0)

void zParticleLocator::get_bounding_sphere(xSphere& sphere) const
{
    const xMat4x3& mat = *activity->attach_mat;
    switch (activity->asset->volume_type) {
    case zParticleAsset::VOLUME_LINE:
        sphere.r = 0.5f * activity->volume.line.length;
        sphere.center.x = mat.at.x * sphere.r + mat.pos.x;
        sphere.center.y = mat.at.y * sphere.r + mat.pos.y;
        sphere.center.z = mat.at.z * sphere.r + mat.pos.z;
        break;
    case zParticleAsset::VOLUME_MODEL:
        if (ent)
            xBoundGetSphere(sphere, ent->bound);
        else
            SPHERE_SET(sphere, mat.pos, 0.0f);
        break;
    case zParticleAsset::VOLUME_CIRCLE:
        SPHERE_SET(sphere, mat.pos, activity->volume.radius + activity->volume.circle.height);
        break;
    case zParticleAsset::VOLUME_SPHERE:
    case zParticleAsset::VOLUME_BOX:
        SPHERE_SET(sphere, mat.pos, activity->volume.radius);
        break;
    default:
        SPHERE_SET(sphere, mat.pos, 0.0f);
    }
}

F32 zParticleLocator::get_height() const
{
    switch (activity->asset->volume_type) {
    case zParticleAsset::VOLUME_LINE:
    {
        const xMat4x3& mat = *activity->attach_mat;
        F32 yend = mat.pos.y - mat.at.y * activity->volume.line.length;
        return yend < 0.0f ? -yend : yend;
    }
    case zParticleAsset::VOLUME_POINT:
        return 0.0f;
    case zParticleAsset::VOLUME_SPHERE:
        return 2.0f * activity->volume.radius;
    case zParticleAsset::VOLUME_BOX:
        return activity->volume.box.dim.y;
    case zParticleAsset::VOLUME_CIRCLE:
        return activity->volume.circle.height;
    default:
        xFAIL_MSG_L(859, "get_height() not yet supported for this volume type");
        return 0.0f;
    }
}

F32 zParticleLocator::get_area() const
{
    switch (activity->asset->volume_type) {
    case zParticleAsset::VOLUME_LINE:
        return activity->volume.line.length;
    case zParticleAsset::VOLUME_POINT:
        return 0.0f;
    case zParticleAsset::VOLUME_BOX:
    {
        F32 area = activity->volume.box.dim.x * activity->volume.box.dim.y;
        if (activity->edge_only) {
            return area;
        }
        return area * activity->volume.box.dim.z;
    }
    case zParticleAsset::VOLUME_CIRCLE:
    {
        F32 area = activity->volume.circle.ang_delta * activity->volume.circle.height;
        if (activity->edge_only) {
            return 2.0f * M_PI * activity->volume.radius;
        }
        return M_PI * activity->volume.radius * activity->volume.radius;
    }
    case zParticleAsset::VOLUME_MODEL:
    {
        const zParticleAsset::volume_model_data& model = activity->asset->volume.model;
        if (model.flags & model.FLAG_SURFACE) {
            return activity->volume.model_surface.popper->area;
        }
        xFAIL_MSG_L(896, "get_area() not yet supported for this volume type");
    }
    case zParticleAsset::VOLUME_SPHERE:
        return 4.0f * M_PI * activity->volume.radius * activity->volume.radius;
    default:
        xFAIL_MSG_L(901, "get_area() not yet supported for this volume type");
        return 0.0f;
    }
}

inline void SkinXformVertAndNormal(xVec3* vert, xVec3* norm, const xVec3* in_vert, const xVec3* in_norm, const xMat4x3* mat, const xMat4x3* skinmat, const F32* wt, const U32* idx, const U16* vert_index, U32 count)
{
    U32 catMatFlags[2] = { 0, 0 };
    xMat4x3* catmat = (xMat4x3*)xMemScratchPush(256 * sizeof(xMat4x3));
    xASSERT_L(915, catmat != 0);

    const xMat4x3* rootmat = mat;
    mat++;

    for (; count != 0; count--) {
        U16 i = *vert_index;
        const xVec3* cur_in_vert = in_vert + i;
        const xVec3* cur_in_norm = in_norm + i;
        U32 cur_idx = idx[i];
        const F32* cur_wt = wt + i * 4;

        for (U32 i = 0; i < 4; i++) {
            U32 midx = (cur_idx >> (i * 8)) & 0xFF;
            if (!(catMatFlags[midx >> 5] & (1 << (midx & 31)))) {
                xMat4x3Mul(&catmat[midx], &skinmat[midx], &mat[midx]);
                catMatFlags[midx >> 5] |= 1 << (midx & 31);
            }
        }

        const xMat4x3* pMatrix;
        const F32* fwt = cur_wt;
        U32 wtidx = cur_idx;
        U32 maxwt = 4;
        xVec3 accumV = { 0.0f, 0.0f, 0.0f };
        for (; *fwt && maxwt; fwt++, --maxwt) {
            pMatrix = &catmat[wtidx & 0xFF];
            wtidx >>= 8;
            xVec3 v;
            xMat4x3ToWorld(&v, pMatrix, cur_in_vert);
            v *= *fwt;
            accumV += v;
        }
        xMat4x3ToWorld(vert, rootmat, &accumV);

        fwt = cur_wt;
        wtidx = cur_idx;
        maxwt = 4;
        accumV = 0.0f;
        for (; *fwt && maxwt; fwt++, --maxwt) {
            pMatrix = &catmat[wtidx & 0xFF];
            wtidx >>= 8;

            xVec3 v;
            xMat3x3RMulVec(&v, pMatrix, cur_in_norm);
            v *= *fwt;
            accumV += v;
        }
        xMat3x3RMulVec(norm, rootmat, &accumV);

        vert++;
        norm++;
        vert_index++;
    }

    xMemScratchPop(catmat);
}

void eval_tri(xVec3* vert, xVec3* norm, const xMat4x3* mat, const RpGeometry* geom, const RpTriangle* tri)
{
    const RpSkin* skin = RpSkinGeometryGetSkin((RpGeometry*)geom);
    const RpMorphTarget* mt = RpGeometryGetMorphTarget(geom, 0);
    const xVec3* in_vert = (const xVec3*)RpMorphTargetGetVertices(mt);
    const xVec3* in_norm = (const xVec3*)RpMorphTargetGetVertexNormals(mt);

    if (skin) {
        const xMat4x3* skinmat = (const xMat4x3*)RpSkinGetSkinToBoneMatrices((RpSkin*)skin);
        const F32* vert_bone_weight = (const F32*)RpSkinGetVertexBoneWeights((RpSkin*)skin);
        const U32* vert_bone_index = RpSkinGetVertexBoneIndices((RpSkin*)skin);
        SkinXformVertAndNormal(vert, norm, in_vert, in_norm, mat, skinmat, vert_bone_weight, vert_bone_index, tri->vertIndex, 3);
    } else {
        xMat4x3ToWorld(&vert[0], mat, &in_vert[tri->vertIndex[0]]);
        xMat4x3ToWorld(&vert[1], mat, &in_vert[tri->vertIndex[1]]);
        xMat4x3ToWorld(&vert[2], mat, &in_vert[tri->vertIndex[2]]);

        xMat3x3RMulVec(&norm[0], mat, &in_norm[tri->vertIndex[0]]);
        norm[0].up_normalize();
        xMat3x3RMulVec(&norm[1], mat, &in_norm[tri->vertIndex[1]]);
        norm[1].up_normalize();
        xMat3x3RMulVec(&norm[2], mat, &in_norm[tri->vertIndex[2]]);
        norm[2].up_normalize();
    }
}

void random_point_on_triangle(xVec3& loc, xVec3& norm, const xVec3* v, const xVec3* n)
{
    F32 s = xurand(), t = xurand();

    if (s + t > 1.0f) { s = 1.0f - s; t = 1.0f - t; }

    loc.x = v[0].x + s * (v[1].x - v[0].x) + t * (v[2].x - v[0].x);
    loc.y = v[0].y + s * (v[1].y - v[0].y) + t * (v[2].y - v[0].y);
    loc.z = v[0].z + s * (v[1].z - v[0].z) + t * (v[2].z - v[0].z);

    norm.x = n[0].x + s * (n[1].x - n[0].x) + t * (n[2].x - n[0].x);
    norm.y = n[0].y + s * (n[1].y - n[0].y) + t * (n[2].y - n[0].y);
    norm.z = n[0].z + s * (n[1].z - n[0].z) + t * (n[2].z - n[0].z);

    norm.up_normalize();
}

void random_surface_point(xVec3& loc, xVec3& norm, const popper_data& popper)
{
    xASSERT_L(1038, popper.faces > 0);

    const xMat4x3* mat = (xMat4x3*)popper.ent->model->Mat;

    S32 which = popper.find_weight(popper.area * xurand());

    RpGeometry* geom = NULL;
    RpAtomic* const* atomic = popper.atomic, *const* end = atomic + popper.atomic_size;

    for (; atomic != end; atomic++) {
        geom = RpAtomicGetGeometry(*atomic);
        S32 size = RpGeometryGetNumTriangles(geom);
        if (which < size) break;
        which -= size;
    }

    RpTriangle* tri = RpGeometryGetTriangles(geom) + which;
    xVec3 v[3], n[3];
    eval_tri(v, n, mat, geom, tri);
    random_point_on_triangle(loc, norm, v, n);
}

bool setup_popper_emitter(popper_data& popper)
{
    popper.faces = count_faces(popper.ent->model);

    if (popper.faces <= 0) {
        return false;
    }

    xASSERT_FMT_L(1072, (popper.faces <= popper.max_faces), "'%s' exceeds Pop On/Off face limit (%d/%d)\n", xSceneID2Name(xglobals->sceneCur, popper.ent->id), popper.faces, popper.max_faces);
    if (popper.faces > popper.max_faces) {
        return false;
    }

    popper.area = 0.0f;
    F32* weight = popper.weight;
    popper.atomic_size = 0;
    for (xModelInstance* model = popper.ent->model; model; model = model->Next) {
        if (popper.atomic_size >= MAX_POPPER_ATOMICS) break;
        popper.atomic[popper.atomic_size] = model->Data;

        RpGeometry* geom = RpAtomicGetGeometry(model->Data);
        S32 size = RpGeometryGetNumTriangles(geom);
        RpMorphTarget* mt = RpGeometryGetMorphTarget(geom, 0);
        const xVec3* vert = (const xVec3*)RpMorphTargetGetVertices(mt);
        const RpTriangle* tri = RpGeometryGetTriangles(geom);

        for (F32* end = weight + size; weight != end; weight++, tri++) {
            const xVec3& a = vert[tri->vertIndex[0]];
            const xVec3& b = vert[tri->vertIndex[1]];
            const xVec3& c = vert[tri->vertIndex[2]];
            popper.area += get_triangle_area(a, b, c);
            *weight = popper.area;
        }

        popper.atomic_size++;
    }

    if (popper.atomic_size == 0) return false;

    return true;
}

inline S32 count_faces(xModelInstance* model)
{
    S32 total = 0;
    for (; model; model = model->Next) {
        RpGeometry* geom = RpAtomicGetGeometry(model->Data);
        total += RpGeometryGetNumTriangles(geom);
    }
    return total;
}

inline F32 get_triangle_area(const xVec3& a, const xVec3& b, const xVec3& c)
{
    xVec3 ab = { b.x - a.x, b.y - a.y, b.z - a.z };
    xVec3 ac = { c.x - a.x, c.y - a.y, c.z - a.z };

    xVec3 abXac = { ab.y * ac.z - ac.y * ab.z, ab.z * ac.x - ac.z * ab.x, ab.x * ac.y - ac.x * ab.y };

    return 0.5f * abXac.length();
}

popper_data* grab_popper(xEnt* ent)
{
    popper_data* popper = find_popper(ent);
    if (popper) {
        if (popper->faces == count_faces(ent->model)) {
            return popper;
        }
    } else {
        S32 numFaces = count_faces(ent->model);
        popper = find_free_popper(numFaces);
        xASSERT_MSG_L(1148, (popper != 0), "Too many things popping on/off at once. Or 'popper_weight_sizes' too low in code?");
        if (!popper) return NULL;
        popper->ent = ent;
    }
    return popper;
}

popper_data* find_popper(xEnt* ent)
{
    for (popper_data* it = poppers, *end = it + MAX_POPPERS; it != end; it++)
        if (it->ent == ent) return it;
    return NULL;
}

popper_data* find_free_popper(S32 facesNeeded)
{
    popper_data* found = NULL;
    for (popper_data* it = poppers, *end = it + MAX_POPPERS; it != end; it++) {
        if (it->state == popper_data::STATE_NONE && it->max_faces >= facesNeeded) {
            if (!it->ent)
                return it;
            found = it;
        }
    }
    return found;
}

#if DEBUG || RELEASE
namespace {

    const tweak_callback cb_tweaked = { zParticleLocator::on_tweaked };
    const tweak_callback cb_tweaked_degrees = { zParticleLocator::on_tweaked, NULL, NULL, NULL, NULL, NULL, NULL, NULL, tweak_rtod, tweak_dtor };

    struct range_type
    {
        S32 debug_offset;
        S32 asset_offset;
        S32 size;
    };

    const range_type attach_range[] =
    {
        { offsetof(zParticleLocator::debug_info, attach_fixed), offsetof(zParticleAsset, attach), sizeof(zParticleAsset::attach_fixed_data) },
        { offsetof(zParticleLocator::debug_info, attach_entity), offsetof(zParticleAsset, attach), sizeof(zParticleAsset::attach_entity_data) },
        { offsetof(zParticleLocator::debug_info, attach_entity_tag), offsetof(zParticleAsset, attach), sizeof(zParticleAsset::attach_entity_tag_data) }
    };

    const range_type motion_range[] =
    {
        { offsetof(zParticleLocator::debug_info, motion_none), offsetof(zParticleAsset, motion), sizeof(zParticleAsset::motion_none_data) },
        { offsetof(zParticleLocator::debug_info, motion_spiral), offsetof(zParticleAsset, motion), sizeof(zParticleAsset::motion_spiral_data) }
    };

    const range_type volume_range[] =
    {
        { offsetof(zParticleLocator::debug_info, volume_point), offsetof(zParticleAsset, volume), sizeof(zParticleAsset::volume_point_data) },
        { offsetof(zParticleLocator::debug_info, volume_sphere), offsetof(zParticleAsset, volume), sizeof(zParticleAsset::volume_sphere_data) },
        { offsetof(zParticleLocator::debug_info, volume_circle), offsetof(zParticleAsset, volume), sizeof(zParticleAsset::volume_circle_data) },
        { offsetof(zParticleLocator::debug_info, volume_line), offsetof(zParticleAsset, volume), sizeof(zParticleAsset::volume_line_data) },
        { offsetof(zParticleLocator::debug_info, volume_model), offsetof(zParticleAsset, volume), sizeof(zParticleAsset::volume_model_data) },
        { offsetof(zParticleLocator::debug_info, volume_box), offsetof(zParticleAsset, volume), sizeof(zParticleAsset::volume_box_data) }
    };

    void copy_attach(zParticleLocator::debug_info& debug, const zParticleAsset& asset, S32 type)
    {
        xASSERT_L(1248, (type >= 0) && (type < asset.MAX_ATTACH));
        memcpy((U8*)&debug + attach_range[type].debug_offset, (U8*)&asset + attach_range[type].asset_offset, attach_range[type].size);
    }

    void copy_attach(zParticleAsset& asset, const zParticleLocator::debug_info& debug, S32 type)
    {
        xASSERT_L(1255, (type >= 0) && (type < asset.MAX_ATTACH));
        memcpy((U8*)&asset + attach_range[type].asset_offset, (U8*)&debug + attach_range[type].debug_offset, attach_range[type].size);
    }

    void copy_motion(zParticleLocator::debug_info& debug, const zParticleAsset& asset, S32 type)
    {
        xASSERT_L(1263, (type >= 0) && (type < asset.MAX_MOTION));
        memcpy((U8*)&debug + motion_range[type].debug_offset, (U8*)&asset + motion_range[type].asset_offset, motion_range[type].size);
    }

    void copy_motion(zParticleAsset& asset, const zParticleLocator::debug_info& debug, S32 type)
    {
        xASSERT_L(1270, (type >= 0) && (type < asset.MAX_MOTION));
        memcpy((U8*)&asset + motion_range[type].asset_offset, (U8*)&debug + motion_range[type].debug_offset, motion_range[type].size);
    }

    void copy_volume(zParticleLocator::debug_info& debug, const zParticleAsset& asset, S32 type)
    {
        xASSERT_L(1278, (type >= 0) && (type < asset.MAX_VOLUME));
        memcpy((U8*)&debug + volume_range[type].debug_offset, (U8*)&asset + volume_range[type].asset_offset, volume_range[type].size);
    }

    void copy_volume(zParticleAsset& asset, const zParticleLocator::debug_info& debug, S32 type)
    {
        xASSERT_L(1285, (type >= 0) && (type < asset.MAX_VOLUME));
        memcpy((U8*)&asset + volume_range[type].asset_offset, (U8*)&debug + volume_range[type].debug_offset, volume_range[type].size);
    }

    void draw_arc(const xMat4x3& mat, F32 radius, F32 arc_length, S32 segments); // UNUSED

} // namespace

void zParticleLocator::add_tweaks(const char* prefix, zParticleAsset& asset, xEnt* attach_to)
{
    if (!debug) {
        debug_init();
    }

    debug->asset = &asset;
    debug->attach_to = debug->original_attach_to = attach_to;

    copy_attach(*debug, asset, asset.attach_type);
    copy_motion(*debug, asset, asset.motion_type);
    copy_volume(*debug, asset, asset.volume_type);

    strcpy(debug->prefix, prefix);

    static char* attach_labels[zParticleAsset::MAX_ATTACH] = { "Fixed", "Entity", "Entity Tag" };
    static char* motion_labels[zParticleAsset::MAX_MOTION] = { "None", "Spiral" };
    static char* volume_labels[zParticleAsset::MAX_VOLUME] = { "Point", "Sphere", "Circle", "Line", "Model", "Box" };

    zParticleAsset& a = asset;

    xAUTOTWEAK_FLAG(prefix, "rotate_location", &a.attach_flags, k_PARTICLE_ROTATE_LOCATION, &cb_tweaked, this, 0);
    xAUTOTWEAK_FLAG(prefix, "rotate_direction", &a.attach_flags, k_PARTICLE_ROTATE_DIRECTION, &cb_tweaked, this, 0);
    xAUTOTWEAK_FLAG(prefix, "rotate_motion", &a.motion_flags, k_PARTICLE_ROTATE_MOTION, &cb_tweaked, this, 0);
    xAUTOTWEAK_FLAG(prefix, "volume_edge", &a.volume_flags, k_PARTICLE_VOLUME_EDGE, &cb_tweaked, this, 0);
    xAUTOTWEAK_FLAG(prefix, "rotate_volume", &a.volume_flags, k_PARTICLE_ROTATE_VOLUME, &cb_tweaked, this, 0);
    xAUTOTWEAK_FLAG(prefix, "extrude_volume", &a.volume_flags, k_PARTICLE_EXTRUDE_VOLUME, &cb_tweaked, this, 0);

    xAUTOTWEAK_MEMBER(prefix, a., location, 0, 0, &cb_tweaked, this, 0, true);
    xAUTOTWEAK(prefix, "axis \001yaw", &a.axis.yaw, 0.0f, 360.0f, &cb_tweaked_degrees, this, 0, false);
    xAUTOTWEAK(prefix, "axis \001pitch", &a.axis.pitch, -90.0f, 90.0f, &cb_tweaked_degrees, this, 0, false);
    xAUTOTWEAK(prefix, "axis \001roll", &a.axis.roll, 0.0f, 360.0f, &cb_tweaked_degrees, this, 0, false);

    xAUTOTWEAK_SELECT(prefix, "attach\001_type", &a.attach_type, (const char**)attach_labels, (const U8*)NULL, (U8)zParticleAsset::MAX_ATTACH, &cb_tweaked, this, 0, false);
    xAUTOTWEAK_SELECT(prefix, "motion\001_type", &a.motion_type, (const char**)motion_labels, (const U8*)NULL, (U8)zParticleAsset::MAX_MOTION, &cb_tweaked, this, 0, false);
    xAUTOTWEAK_SELECT(prefix, "volume\001_type", &a.volume_type, (const char**)volume_labels, (const U8*)NULL, (U8)zParticleAsset::MAX_VOLUME, &cb_tweaked, this, 0, false);

    debug->attach_tweaking = debug->motion_tweaking = debug->volume_tweaking = -1;
    refresh_attach_tweaks();
    refresh_motion_tweaks();
    refresh_volume_tweaks();
}

void zParticleLocator::debug_render()
{
    if (!active() || !debug) {
        return;
    }

    const xMat4x3& amat = *activity->attach_mat;
    const xVec3& ref = xEntGetFrame(CURPLAYERS[0])->pos;
    const xVec3& center = amat.pos;
    F32 radius = activity->volume.radius;

    xDrawSetColor(g_BLUE);
    xDrawLine(&ref, &center);
    xDrawAxis(&amat, 1.0f);

    xDrawSetColor(g_RED);
    switch (debug->asset->volume_type) {
    case zParticleAsset::VOLUME_POINT:
        xDrawMarker(&center, 0.5f, 0);
        break;
    case zParticleAsset::VOLUME_SPHERE:
        xDrawSphere(&center, radius);
        break;
    case zParticleAsset::VOLUME_CIRCLE:
        xDrawArc(amat, radius, debug->asset->volume.circle.arc_length, 16);
        if (debug->asset->volume.circle.height) {
            const xVec3& start = amat.pos;
            xVec3 end = { 0.0f, 0.0f, debug->asset->volume.circle.height };
            xMat4x3ToWorld(&end, &amat, &end);
            xDrawCylinder(start, end, radius, 7, 4);
        }
        break;
    case zParticleAsset::VOLUME_LINE:
    {
        const zParticleAsset::volume_line_data& line = debug->asset->volume.line;
        const xVec3& start = amat.pos;
        xVec3 end = { 0.0f, 0.0f, line.length };
        xMat4x3ToWorld(&end, &amat, &end);
        if (radius <= 0.0f)
            xDrawLine(&start, &end);
        else if (line.flags & line.FLAG_CYLINDRICAL)
            xDrawCylinder(start, end, radius, 7, 4);
        else
            xDrawCapsule(&start, &end, radius, 7);
        break;
    }
    case zParticleAsset::VOLUME_BOX:
    {
        xVec3 dimensions = debug->asset->volume.box.dimensions;
        dimensions.Scale(0.5f);

        xBox box;
        box.lower = box.upper = dimensions;
        box.lower.negate();
        xDrawBox(&box, &amat);
        break;
    }
    }
}

void zParticleLocator::debug_init()
{
    xASSERT_L(1441, debug == 0);
    debug = new (eMemTweakType_0, eMemMgrTag_Debug) debug_info;

    static const zParticleAsset::attach_fixed_data default_attach_fixed = {};
    static const zParticleAsset::attach_entity_data default_attach_entity = { HASH_PLAYER, 0 };
    static const zParticleAsset::attach_entity_tag_data default_attach_entity_tag = { HASH_PLAYER, { 0.0f, 0.0f, 0.0f } };
    static const zParticleAsset::motion_none_data default_motion_none = {};
    static const zParticleAsset::motion_spiral_data default_motion_spiral = { 0, 1, 0, 0, 0.0f, 1.0f, 1.0f, 1.0f };
    static const zParticleAsset::volume_point_data default_volume_point = {};
    static const zParticleAsset::volume_sphere_data default_volume_sphere = { 1.0f };
    static const zParticleAsset::volume_circle_data default_volume_circle = { 1.0f, 0.0f, 0.0f };
    static const zParticleAsset::volume_line_data default_volume_line = { 0, 0, 0, 0, 0.0f, 1.0f };
    static const zParticleAsset::volume_model_data default_volume_model = { 0, 0, 0, 0, 0.0f };
    static const zParticleAsset::volume_box_data default_volume_box = { 1.0f, 1.0f, 1.0f };

    debug->attach_fixed = default_attach_fixed;
    debug->attach_entity = default_attach_entity;
    debug->attach_entity_tag = default_attach_entity_tag;
    debug->motion_none = default_motion_none;
    debug->motion_spiral = default_motion_spiral;
    debug->volume_point = default_volume_point;
    debug->volume_sphere = default_volume_sphere;
    debug->volume_circle = default_volume_circle;
    debug->volume_line = default_volume_line;
    debug->volume_model = default_volume_model;
    debug->volume_box = default_volume_box;
}

xEnt* zParticleLocator::get_attach_to() const
{
    U32 id = 0;
    switch (debug->asset->attach_type) {
    case zParticleAsset::ATTACH_ENTITY:
        id = debug->asset->attach.entity.entity;
        break;
    case zParticleAsset::ATTACH_ENTITY_TAG:
        id = debug->asset->attach.entity_tag.entity;
        break;
    }

    if (!id)
        return NULL;
    xEnt* ent = (xEnt*)zSceneFindObject(id);
    if (!ent || !(ent->baseFlags & k_XBASE_IS_ENTITY) || !ent->model)
        return debug->original_attach_to;
    return ent;
}

void zParticleLocator::on_tweaked(const tweak_info& info)
{
    zParticleLocator* owner = (zParticleLocator*)info.context;
    owner->on_tweaked();
}

void zParticleLocator::on_tweaked()
{
    zParticleAsset& a = *debug->asset;

    refresh_attach_tweaks();
    refresh_motion_tweaks();
    refresh_volume_tweaks();

    if (active()) {
        xEnt* attach_to = get_attach_to();
        activity_data old_activity = *activity;
        deactivate();
        if (!activate(a, attach_to)) {
            xASSERT_L(1561, activities_used < MAX_ACTIVE);
            activity = alloc_activity();
            *activity = old_activity;
        }
    }
}

void zParticleLocator::refresh_attach_tweaks()
{
    if (debug->asset->attach_type == debug->attach_tweaking) {
        return;
    }

    char prefix[128];
    sprintf(prefix, "%sattach_data|", debug->prefix);

    if (debug->attach_tweaking != -1) {
        xDebugRemoveTweaks(prefix);
        copy_attach(*debug, *debug->asset, debug->attach_tweaking);
    }
    copy_attach(*debug->asset, *debug, debug->asset->attach_type);

    const char** ent_labels;
    const U32* ent_ids;
    U32 ents = zSceneGetEntityTweakMap(ent_labels, ent_ids);

    switch (debug->asset->attach_type) {
    case zParticleAsset::ATTACH_FIXED:
        break;
    case zParticleAsset::ATTACH_ENTITY:
    {
        zParticleAsset::attach_entity_data& d = debug->asset->attach.entity;
        xAUTOTWEAK_SELECT_MEMBER(prefix, d., entity, ent_labels, ent_ids, ents, &cb_tweaked, this, 0, true);
        xAUTOTWEAK_MEMBER(prefix, d., bone, 0, 64, &cb_tweaked, this, 0, true);
    }
        break;
    case zParticleAsset::ATTACH_ENTITY_TAG:
    {
        zParticleAsset::attach_entity_tag_data& d = debug->asset->attach.entity_tag;
        xAUTOTWEAK_SELECT_MEMBER(prefix, d., entity, ent_labels, ent_ids, ents, &cb_tweaked, this, 0, true);
        xAUTOTWEAK_MEMBER(prefix, d., tag, 0, 0, &cb_tweaked, this, 0, true);
    }
        break;
    }

    debug->attach_tweaking = debug->asset->attach_type;
}

void zParticleLocator::refresh_motion_tweaks()
{
    if (debug->asset->motion_type == debug->motion_tweaking) {
        return;
    }

    char prefix[128];
    sprintf(prefix, "%smotion_data|", debug->prefix);

    if (debug->motion_tweaking != -1) {
        xDebugRemoveTweaks(prefix);
        copy_motion(*debug, *debug->asset, debug->motion_tweaking);
    }
    copy_motion(*debug->asset, *debug, debug->asset->motion_type);

    switch (debug->asset->motion_type) {
    case zParticleAsset::MOTION_NONE:
        break;
    case zParticleAsset::MOTION_SPIRAL:
    {
        zParticleAsset::motion_spiral_data& d = debug->asset->motion.spiral;
        xAUTOTWEAK_FLAG(prefix, "reverse_repeat", &d.flags, d.FLAG_REVERSE_REPEAT, &cb_tweaked, this, 0);
        xAUTOTWEAK_MEMBER(prefix, d., points, 0, 255, &cb_tweaked, this, 0, true);
        xAUTOTWEAK_MEMBER(prefix, d., radius_inner, 0.0f, 1e9f, &cb_tweaked, this, 0, true);
        xAUTOTWEAK_MEMBER(prefix, d., radius_outer, 0.0f, 1e9f, &cb_tweaked, this, 0, true);
        xAUTOTWEAK_MEMBER(prefix, d., duration, 0.01f, 10000.0f, &cb_tweaked, this, 0, true);
        xAUTOTWEAK_MEMBER(prefix, d., frequency, 0.0f, 1e9f, &cb_tweaked, this, 0, true);
        break;
    }
    }

    debug->motion_tweaking = debug->asset->motion_type;
}

void zParticleLocator::refresh_volume_tweaks()
{
    if (debug->asset->volume_type == debug->volume_tweaking) {
        return;
    }

    char prefix[128];
    sprintf(prefix, "%svolume_data|", debug->prefix);

    if (debug->volume_tweaking != -1) {
        xDebugRemoveTweaks(prefix);
        copy_volume(*debug, *debug->asset, debug->volume_tweaking);
    }
    copy_volume(*debug->asset, *debug, debug->asset->volume_type);

    switch (debug->asset->volume_type) {
    case zParticleAsset::VOLUME_POINT:
        break;
    case zParticleAsset::VOLUME_SPHERE:
    {
        zParticleAsset::volume_sphere_data& d = debug->asset->volume.sphere;
        xAUTOTWEAK_MEMBER(prefix, d., radius, 0.0f, 1e9f, &cb_tweaked, this, 0, true);
    }
        break;
    case zParticleAsset::VOLUME_CIRCLE:
    {
        zParticleAsset::volume_circle_data& d = debug->asset->volume.circle;
        xAUTOTWEAK_MEMBER(prefix, d., radius, 0.0f, 1e9f, &cb_tweaked, this, 0, true);
        xAUTOTWEAK_MEMBER(prefix, d., arc_length, 0.0f, 360.01f, &cb_tweaked_degrees, this, 0, true);
    }
        break;
    case zParticleAsset::VOLUME_LINE:
    {
        zParticleAsset::volume_line_data& d = debug->asset->volume.line;
        xAUTOTWEAK_FLAG(prefix, "cylindrical", &d.flags, d.FLAG_CYLINDRICAL, &cb_tweaked, this, 0);
        xAUTOTWEAK_MEMBER(prefix, d., length, 0.0f, 1e9f, &cb_tweaked, this, 0, true);
        xAUTOTWEAK_MEMBER(prefix, d., radius, 0.0f, 1e9f, &cb_tweaked, this, 0, true);
    }
        break;
    case zParticleAsset::VOLUME_MODEL:
    {
        zParticleAsset::volume_model_data& d = debug->asset->volume.model;
        xAUTOTWEAK_FLAG(prefix, "surface", &d.flags, d.FLAG_SURFACE, &cb_tweaked, this, 0);
        xAUTOTWEAK_FLAG(prefix, "exclude_atomic0", &d.exclude, 1 << 0, &cb_tweaked, this, 0);
        xAUTOTWEAK_FLAG(prefix, "exclude_atomic1", &d.exclude, 1 << 1, &cb_tweaked, this, 0);
        xAUTOTWEAK_FLAG(prefix, "exclude_atomic2", &d.exclude, 1 << 2, &cb_tweaked, this, 0);
        xAUTOTWEAK_FLAG(prefix, "exclude_atomic3", &d.exclude, 1 << 3, &cb_tweaked, this, 0);
        xAUTOTWEAK_FLAG(prefix, "exclude_atomic4", &d.exclude, 1 << 4, &cb_tweaked, this, 0);
        xAUTOTWEAK_FLAG(prefix, "exclude_atomic5", &d.exclude, 1 << 5, &cb_tweaked, this, 0);
        xAUTOTWEAK_FLAG(prefix, "exclude_atomic6", &d.exclude, 1 << 6, &cb_tweaked, this, 0);
        xAUTOTWEAK_FLAG(prefix, "exclude_atomic7", &d.exclude, 1 << 7, &cb_tweaked, this, 0);
        xAUTOTWEAK_MEMBER(prefix, d., expand, 0.0f, 1e9f, &cb_tweaked, this, 0, true);
    }
        break;
    }

    debug->volume_tweaking = debug->asset->volume_type;
}
#endif
