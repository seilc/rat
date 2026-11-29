#include "xCommon.h"
#include "zFlameEmitter.h"

#include "containers.h"
#include "xDebugTweak.h"
#include "xDraw.h"
#include "xDynAsset.h"
#include "xEnt.h"
#include "xFont.h"
#include "xMath.h"
#include "xMath3.h"
#include "xMemMgr.h"
#include "xPad.h"
#include "xRand.h"
#include "xSndMgr.h"
#include "xstransvc.h"
#include "xTransient.h"
#include "zBase.h"
#include "zEvent.h"
#include "zGlobals.h"
#include "zScene.h"

#include <stdio.h>
#include <string.h>

struct zFlameEmitter::asset_type : xDynAsset
{
    enum { VERSION = 5 };

    // flags
    enum
    {
        FLAG_GROUND = 0x1,
        FLAG_VISIBLE = 0x2,
        FLAG_DRAW_GROUND = 0x4,
        FLAG_DRAW_SHORT = 0x8
    };

    U32 flags;
    xVec3 loc;
    xVec3 dir;
    xVec3 scale;
    F32 heat_random;
    F32 damage;
    F32 damageBoxHeightRatio;
    F32 knockback;
    U32 soundID;
    U32 driverID;

    static const char* type_name() { return "game_object:flame_emitter"; }
};

namespace {
    namespace tweak {
        xTWEAKABLE F32 rand_offset = 0.0f;
        xTWEAKABLE F32 oscil_rate = 0.5f;

        void add_tweaks(const char* prefix)
        {
            xAUTOTWEAK(prefix, "rand_offset", &rand_offset, 0.0f, 1.0f, NULL, NULL, 0, true);
            xAUTOTWEAK(prefix, "oscil_rate", &oscil_rate, 0.01f, 1000.0f, NULL, NULL, 0, true);
        }
    }
}

#if DEBUG || RELEASE
zFlameEmitter* zFlameEmitter::hilighted;
#endif

void zFlameEmitter::load(const asset_type& a)
{
    memset(this, 0, sizeof(*this));
    xBaseInit(this, &a);
    baseType = eBaseTypeFlameEmitter;
    asset = &a;
    eventFunc = cb_dispatch;
    if (linkCount) link = (xLinkAsset*)(&a + 1);

    refresh_mat();
    refresh_properties();

    flames_size = 0;
    flags = 0;
    sound_group = xSndMgrGetSoundGroup(asset->soundID);
    sound_playing = XSNDMGR_INVALID_SND_HANDLE;

    debug_init();
}

#if DEBUG || RELEASE
void zFlameEmitter::debug_reset()
{
    refresh_mat();
    refresh_properties();
    destroy_flames();
    create_flames(0);
    reset();
}
#endif

void zFlameEmitter::reset()
{
    if (asset->flags & asset_type::FLAG_VISIBLE)
        show();
    else
        hide();
}

void zFlameEmitter::hide()
{
    if (flags & FLAG_ON) {
        destroy_flames();
        flags &= ~FLAG_ON;
    }
}

void zFlameEmitter::show()
{
    if (!(flags & FLAG_ON)) {
        create_flames(0);
        flags |= FLAG_ON;
    }
}

void zFlameEmitter::spawn()
{
    if (!(flags & FLAG_ON)) {
        create_flames(0x20);
        flags |= FLAG_ON;
    }
}

void zFlameEmitter::kill(F32)
{
    if (flags & FLAG_ON) {
        destroy_flames();
        flags &= ~FLAG_ON;
    }
}

void zFlameEmitter::update(F32 dt)
{
    oscil += xrmod(dt * (2.0f * PI * tweak::oscil_rate));

    if (props.driver)
        xMat4x3ToWorld(&mat.pos, &props.driver->frame->mat, &driverOffset);
}

void zFlameEmitter::render()
{
    debug_render();
}

void zFlameEmitter::load(xBase& data, xDynAsset& asset, size_t asset_size)
{
    xDynAssetValidate_L(185, asset, asset_size, zFlameEmitter::asset_type, zFlameEmitter::asset_type::type_name());
    ((zFlameEmitter&)data).load((asset_type&)asset);
}

void zFlameEmitter::get_bounding_box(xBox& box) const
{
    xBox obb;
    obb.lower = obb.upper = asset->scale;
    obb.lower *= -0.5f;
    obb.upper *= 0.5f;
    xBoxInitBoundOBB(&box, &obb, &mat);
}

void zFlameEmitter::scene_enter()
{
#if DEBUG || RELEASE
    hilighted = NULL;
    tweak::add_tweaks("Widgets|Flame Emitter|\001Globals|");
#endif
}

void zFlameEmitter::scene_exit()
{
    zScene& scene = *globals.sceneCur;
    zFlameEmitter* it = (zFlameEmitter*)scene.baseList[eBaseTypeFlameEmitter], *end = it + scene.baseCount[eBaseTypeFlameEmitter];

    for (; it != end; it++)
        it->destroy();

    xTWEAK_REMOVE("Widgets|Flame Emitter");
}

void zFlameEmitter::setup_all()
{
    zScene& scene = *globals.sceneCur;
    zFlameEmitter* it = (zFlameEmitter*)scene.baseList[eBaseTypeFlameEmitter], *end = it + scene.baseCount[eBaseTypeFlameEmitter];

    for (; it != end; it++)
        it->setup();
}

void zFlameEmitter::update_all(F32 dt)
{
    zScene& scene = *globals.sceneCur;
    zFlameEmitter* it = (zFlameEmitter*)scene.baseList[eBaseTypeFlameEmitter], *end = it + scene.baseCount[eBaseTypeFlameEmitter];

    for (; it != end; it++)
        it->update(dt);
}

void zFlameEmitter::render_all()
{
    zScene& scene = *globals.sceneCur;
    zFlameEmitter* it = (zFlameEmitter*)scene.baseList[eBaseTypeFlameEmitter], *end = it + scene.baseCount[eBaseTypeFlameEmitter];

    for (; it != end; it++)
        it->render();
}

void zFlameEmitter::fire_reset()
{
    zScene& scene = *globals.sceneCur;
    zFlameEmitter* it = (zFlameEmitter*)scene.baseList[eBaseTypeFlameEmitter], *end = it + scene.baseCount[eBaseTypeFlameEmitter];

    for (; it != end; it++)
        it->dump_flames();
}

void zFlameEmitter::refresh_mat()
{
    xMat3x3Euler(&mat, &asset->dir);
    mat.pos = asset->loc;
    mat.pos.AddScale(mat.up, 0.5f * asset->scale.y);
}

void zFlameEmitter::refresh_properties()
{
    props.damage = asset->damage;
    props.knockback = asset->knockback;
    props.heat_magnify = 1.0f;
    props.height = asset->scale.y;

    xBox box;
    box.lower = box.upper = asset->scale;
    box.lower *= -0.5f;
    box.upper *= 0.5f;
    box.upper.y -= (1.0f - asset->damageBoxHeightRatio) * asset->scale.y;
    xBoundFromOBB(props.damageBound, box, &mat);
}

void zFlameEmitter::setup()
{
    flames = NULL;
    flames_size = 0;
    flames_allocated = -1;
    reset();
}

void zFlameEmitter::destroy()
{
    hide();
#if DEBUG || RELEASE
    RwFree(flames);
#endif
}

void zFlameEmitter::create_flames(S32 flags)
{
    if (!zFire::enabled()) return;
    xASSERT_L(313, flames_size == 0);

    F32 radius, width;
    S32 ux, uz;

    if (asset->scale.x < asset->scale.z) {
        width = range_limit(asset->scale.x, 1.0f, 5.0f);
        radius = 0.5f * width;
        ux = 1;
        uz = (S32)(asset->scale.z / width);
        if (uz < 1) uz = 1;
    } else {
        width = range_limit(asset->scale.z, 1.0f, 5.0f);
        radius = 0.5f * width;
        ux = (S32)(asset->scale.x / width);
        uz = 1;
        if (ux < 1) ux = 1;
    }

    flames_size = ux * uz;

#if DEBUG || RELEASE
    if (flames)
        RwFree(flames);
    flames_allocated = flames_size;
    flames = (zFire::handle*)RwMallocL(flames_allocated * sizeof(zFire::handle), rwMEMHINTDUR_NADURATION, 342);
#else
    if (flames_allocated >= 0) {
        if (flames_size > flames_allocated)
            flames_size = flames_allocated;
    } else {
        flames_allocated = flames_size;
        flames = new (eMemStaticType_0, eMemMgrTag_Flame) zFire::handle[flames_allocated];
    }
#endif

    if (flames_size <= 0)
        return;

    zFire::spawn_data sd = { flags | 0x10c, { 0.0f, 0.0f, 0.0f }, mat.up, radius, 0.0f, 0.0f, 0.0f, &props };
    sd.flags |= 0x80;

    if (asset->flags & asset_type::FLAG_GROUND)
        sd.flags |= 0x1;
    if (~asset->flags & asset_type::FLAG_DRAW_GROUND)
        sd.flags |= 0x800;
    if (~asset->flags & asset_type::FLAG_DRAW_SHORT)
        sd.flags |= 0x1000;

    if (asset->driverID) {
        props.driver = (xEnt*)zSceneFindObject(asset->driverID);
        if (props.driver) {
            sd.flags |= 0x10;
            xMat4x3ToLocal(&driverOffset, &props.driver->frame->mat, &mat.pos);
        } else {
            xFAIL_MSG_L(393, "Could not find drivenBy object for flame emitter.");
        }
    }

    const xVec3& center = asset->loc;
    xVec3 dx = { mat.right.x * width, mat.right.y * width, mat.right.z * width }, dz = { mat.at.x * width, mat.at.y * width, mat.at.z * width };
    F32 hx = 0.5f * (ux - 1), hz = 0.5f * (uz - 1);
    const F32 rr = width * tweak::rand_offset;
    xVec3 corner = { center.x - dx.x * hx - dz.x * hz, center.y - dx.y * hx - dz.y * hz, center.z - dx.z * hx - dz.z * hz };

    zFire::handle* flame = flames;
    zFire::handle* const end_flame = flames + flames_allocated;

    for (U32 ix = 0; ix < ux; ix++) {
        xVec3 v = corner;
        for (U32 iz = 0; iz < uz; iz++) {
            sd.loc = v;
            sd.loc.AddScale(mat.right, rr * (xurand() - 0.5f));
            sd.loc.AddScale(mat.at, rr * (xurand() - 0.5f));
            *flame = zFire::emit(sd, NULL);
            if (flame->valid()) {
                flame++;
                if (flame == end_flame)
                    goto done;
            }
            v += dz;
        }
        corner += dx;
    }

done:
    flames_size = flame - flames;
    start_flames_sound();
}

void zFlameEmitter::destroy_flames()
{
    if (!zFire::enabled()) return;

    if (flames) {
        zFire::handle* flame = flames, *end_flame = flame + flames_size;
        for (; flame != end_flame; flame++)
            zFire::destroy(*flame);
    }

    flames_size = 0;
    end_flames_sound();

#if DEBUG
    xTransient::space_tree.debug_validate();
#endif
}

void zFlameEmitter::dump_flames()
{
    if (flags & FLAG_ON) {
        flags &= ~FLAG_ON;
        flames_size = 0;
        end_flames_sound();
    }
}

void zFlameEmitter::start_flames_sound()
{
    if (!(flags & FLAG_ON))
        if (sound_group != ISND_INVALID_SND_GROUP_HANDLE)
            sound_playing = xSndMgrPlay(sound_group, 0, &mat.pos);
}

void zFlameEmitter::end_flames_sound()
{
    if (flags & FLAG_ON)
        if (sound_group != ISND_INVALID_SND_GROUP_HANDLE)
            if (xSndMgrIsPlaying(sound_playing))
                xSndMgrStop(sound_playing);
}

void zFlameEmitter::cb_dispatch(xBase*, xBase* to, U32 event, const F32* argf, xBase*, U32)
{
    xASSERT_L(512, to != 0);
    zFlameEmitter& e = *(zFlameEmitter*)to;
    xASSERT_L(514, e.baseType == eBaseTypeFlameEmitter);

    switch (event) {
    case eEventEnable:
        xBaseEnable(to);
        break;
    case eEventDisable:
        xBaseDisable(to);
        break;
#if DEBUG || RELEASE
    case eEventDebugReset:
        e.debug_reset();
        break;
#endif
    case eEventReset:
        e.reset();
        break;
    case eEventInvisible:
    case eEventFastInvisible:
        e.hide();
        break;
    case eEventVisible:
    case eEventFastVisible:
        e.show();
        break;
    case eEventOn:
        e.spawn();
        break;
    case eEventOff:
        e.kill(argf[0]);
        break;
    }
}

#if DEBUG || RELEASE
void zFlameEmitter::debug_init()
{
    debug = (debug_data*)xDebugTweak_StaticAlloc(sizeof(debug_data));
    memset(debug, 0, sizeof(debug_data));

    add_tweaks();
}

void zFlameEmitter::debug_render()
{
    if (hilighted == this) {
        xDrawSetColor(255, 150, 0, 100);

        xBox box;
        box.lower = box.upper = asset->scale;
        box.lower *= -0.5f;
        box.upper *= 0.5f;
        xDrawOBB(&box, &mat);

        xDrawSetColor(0, 150, 255, 100);
        xDrawOBB(&props.damageBound.box.box, props.damageBound.mat);
    }
}

void zFlameEmitter::add_tweaks()
{
    char prefix[128] = "Widgets|Flame Emitter|";
    sprintf(prefix, "Widgets|Flame Emitter|%s|", xSTAssetNameOrID(asset->id));

    static const tweak_callback cb_hilight = { NULL, enable_hilight, disable_hilight, NULL, NULL, NULL, NULL, NULL, NULL, NULL };
    static const tweak_callback cb_visible = { on_change_visible, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL };
    static const tweak_callback cb_move = { on_move, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL };
    static const tweak_callback cb_move_dir = { on_move, NULL, NULL, NULL, NULL, NULL, NULL, NULL, tweak_rtod, tweak_dtor };
    static const tweak_callback cb_refresh_props = { on_refresh_props, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL };

    asset_type& a = (asset_type&)*asset;

    _auto_tweak_branch(prefix, "", &cb_hilight, this, 0);

    xAUTOTWEAK_FLAG(prefix, "grounded", &a.flags, asset_type::FLAG_GROUND, NULL, NULL, 0);
    xAUTOTWEAK_FLAG(prefix, "visible", &a.flags, asset_type::FLAG_VISIBLE, &cb_visible, this, 0);
    xAUTOTWEAK_FLAG(prefix, "draw_ground", &a.flags, asset_type::FLAG_DRAW_GROUND, &cb_move, this, 0);
    xAUTOTWEAK_FLAG(prefix, "draw_short", &a.flags, asset_type::FLAG_DRAW_SHORT, &cb_move, this, 0);
    xAUTOTWEAK_MEMBER(prefix, a., dir.x, -1000.0f, 1000.0f, &cb_move_dir, this, 0, true);
    xAUTOTWEAK_MEMBER(prefix, a., dir.y, -1000.0f, 1000.0f, &cb_move_dir, this, 0, true);
    xAUTOTWEAK_MEMBER(prefix, a., dir.z, -1000.0f, 1000.0f, &cb_move_dir, this, 0, true);
    xAUTOTWEAK_MEMBER(prefix, a., loc, 0, 0, &cb_move, this, 0, true);
    xAUTOTWEAK_MEMBER(prefix, a., scale, 0, 0, &cb_move, this, 0, true);
    xAUTOTWEAK_MEMBER(prefix, a., heat_random, 0.0f, 1000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK_MEMBER(prefix, a., damage, 0.0f, 1e9f, &cb_refresh_props, this, 0, true);
    xAUTOTWEAK_MEMBER(prefix, a., knockback, 0.0f, 1e9f, &cb_refresh_props, this, 0, true);

    static tweak_callback cb_update_flame_heat = tweak_callback::create_update(on_update_flame_heat);
    xAUTOTWEAK_MESSAGE(prefix, "\001stats|flame_heat", debug->flame_heat, &cb_update_flame_heat, this, 1, false);
}

void zFlameEmitter::enable_hilight(const tweak_info& info)
{
    hilighted = (zFlameEmitter*)info.context;
}

void zFlameEmitter::disable_hilight(const tweak_info&)
{
    hilighted = NULL;
}

void zFlameEmitter::on_change_visible(const tweak_info& info)
{
    zFlameEmitter* f = (zFlameEmitter*)info.context;
    if (f->asset->flags & asset_type::FLAG_VISIBLE)
        f->show();
    else
        f->hide();
}

void zFlameEmitter::on_move(const tweak_info& info)
{
    zFlameEmitter* f = (zFlameEmitter*)info.context;
    // BUG: casts the asset pointer itself, not the asset
    asset_type& a = (asset_type&)f->asset;

    a.dir.x = xrmod(a.dir.x);
    a.dir.y = xrmod(a.dir.y + PI) - PI;
    a.dir.z = xrmod(a.dir.z);
    f->refresh_mat();
    f->destroy_flames();
    f->create_flames(0);
}

void zFlameEmitter::tweak_rtod(const tweak_info&, void* value)
{
    F32& f = *(F32*)value;
    f = (180.0f / PI) * f;
}

void zFlameEmitter::tweak_dtor(const tweak_info&, void* value)
{
    F32& f = *(F32*)value;
    f = (PI / 180.0f) * f;
}

void zFlameEmitter::update_heat_stats()
{
    char* s = debug->flame_heat;
    char header_text[] = "{f=2}{w*.5}{h*.5}{wrap=word}";
    strcpy(s, header_text);
    s += sizeof(header_text) - 1;

    S32 max_entries = 24;
    if (flames_size < max_entries) max_entries = flames_size;
    zFire::handle* flame = flames, *end_flame = flame + max_entries;
    for (; flame != end_flame; flame++) {
        S32 heat = (S32)(100.0f * (*flame)->heat + 0.5f);
        heat = range_limit(heat, 0, 100);
        sprintf(s, "%03d ", heat);
        s += 4;
    }
}

void zFlameEmitter::on_update_flame_heat(const tweak_info& info)
{
    zFlameEmitter* f = (zFlameEmitter*)info.context;
    f->update_heat_stats();
}

void zFlameEmitter::on_refresh_props(const tweak_info& info)
{
    zFlameEmitter* f = (zFlameEmitter*)info.context;
    f->refresh_properties();
}
#endif
