#ifndef ZFIRE_H
#define ZFIRE_H

#include "xBound.h"
#include "xColor.h"
#include "xSnd.h"
#include "xSpacePartitionTree.h"

namespace xScreenWarp {
struct warper;
}

struct zFlame;

enum
{
    MAX_NEARBY = 6
};

// zFire::spawn_data::flags, zFlame::flags
// GUESSED NAMES
#define k_ZFIRE_GROUND 0x1
#define k_ZFIRE_ALLOW_OVERLAP 0x2
#define k_ZFIRE_PERSISTENT 0x4
#define k_ZFIRE_INFINITE_FUEL 0x8
#define k_ZFIRE_DRIVEN 0x10
#define k_ZFIRE_SPAWN_BLAST 0x20
#define k_ZFIRE_REFUEL_NEARBY 0x40
#define k_ZFIRE_NO_WARP 0x80
#define k_ZFIRE_CHECK_DESTRUCTIBLES 0x100
#define k_ZFIRE_PLAY_SOUND 0x200
#define k_ZFIRE_OVERLAP_CIRCLE 0x400
#define k_ZFIRE_NO_DRAW_GROUND 0x800
#define k_ZFIRE_NO_DRAW_SHORT 0x1000
#define k_ZFIRE_DYING 0x2000

namespace zFire {

struct property_set
{
    F32 damage;
    F32 knockback;
    F32 heat_magnify;
    F32 height;
    xEnt* driver;
    xBound damageBound;
};

struct spawn_data
{
    U32 flags;
    xVec3 loc;
    xVec3 up;
    F32 radius;
    F32 fuel;
    F32 heat;
    F32 heat_absorb;
    property_set* props;
};

struct handle
{
    xSpacePartitionTree2D::entry_data* node;

    bool valid() const { return node != NULL; }
    zFlame& operator*() const { return *(zFlame*)node->value; }
    zFlame* operator->() const { return (zFlame*)node->value; }
    handle& invalidate() { node = NULL; return *this; }
};

extern bool _enabled;

void scene_enter();
void scene_exit();
void setup();
void reset();
void update(F32 dt);
void pre_render();
void render();
handle emit(const spawn_data& params, bool* success = NULL);
void emit_sphere(const spawn_data& params, const xVec3& center, F32 radius);
void destroy(handle h);
U32 find_in_sphere(zFlame** found, U32 max_found, const xVec3& loc, F32 r);
U32 find_in_circle(zFlame** found, U32 max_found, F32 x, F32 z, F32 r);

inline bool enabled() { return _enabled; }

}

struct zFlame
{
    U32 flags;
    F32 radius;
    F32 fuel;
    F32 heat;
    xMat4x3 mat;
    F32 heat_absorb;
    F32 heat_nearby;
    F32 effects_heat;
    F32 alpha;
    xVec2 scale;
    F32 smoke_emitted;
    F32 wisps_emitted;
    xScreenWarp::warper* warp;
    zFire::property_set* props;
    zFire::handle h;
    U8 nearby_size;
    U8 pad1;
    U8 face_frame;
    U8 floor_frame;
    zFlame* nearby[MAX_NEARBY];
    xSndHandle sound;
    S8 face_flip;
    S8 floor_flip;
    U8 pad2;
    U8 pad3;
    xVec3 driverOffset;
    U32 pad4;

    F32 get_damage() const;
    bool hits_bound(const xBound& bound) const;
    void get_knockback(xVec3& knockBackDir, F32& knockBackAmt, const xVec3& entPos) const;
    void get_bound(xBound& bound) const;
    void refuel(F32 fuel, S32 flags);
    void update(F32 dt, F32 heat_decay);
    void update_effects(F32 dt);
    bool create(const zFire::spawn_data& info);
    void destroy();
    F32 absorb_heat(F32 dh);
    void emit_wisps(F32, F32 dt);
    void emit_smoke(F32 dheat, F32 dt);
    void unlink_nearby();
    void relink_nearby(zFlame* old_addr);
    void refresh_nearby();
    bool ready_to_die() const
    {
        return (flags & (k_ZFIRE_DYING | k_ZFIRE_PERSISTENT)) == k_ZFIRE_DYING && effects_heat <= 0.0f;
    }
};

class card_animator
{
public:
    struct cell_data
    {
        xVec2 uv[2];
    };

    struct card_data
    {
        xMat4x3 mat;
        xColor color;
        U32 pad1;
        U32 pad2;
        U32 pad3;
    };

    struct handle_link;

    struct handle
    {
    private:
        handle_link* link;

    public:
        inline handle& invalidate(); // UNUSED
    };

    struct icard_data : card_data
    {
        handle h;
    };

    struct group_data
    {
        icard_data* cards;
        U32 used;
    };

    struct handle_link
    {
        handle_link* next;
        handle_link* prev;
        icard_data* card;
    };

    F32 frame_rate;

    void create(RwTexture** textures, U32 textures_size, cell_data* cells, S32 cells_size, U32 max_cards, F32 frame_rate); // UNUSED
    void update(F32 dt); // UNUSED
    void pre_render(); // UNUSED
    handle insert(); // UNUSED
    handle insert(U32 subframe); // UNUSED
    void erase(handle h); // UNUSED

private:
    RwTexture** textures;
    cell_data* cells;
    S32 cells_size;
    group_data* groups;
    U32 groups_size;
    U32 cards_per_group;
    U8* group_choices;
    U32 group_choices_size;
    U32 _frame;
    F32 _frame_time;
    handle_link head_link;
    handle_link tail_link;

    static void create_cells(cell_data* cells, S32 rows, S32 cols); // UNUSED
    group_data& choose_group(); // UNUSED
    inline void attach_link(icard_data& card); // UNUSED
    inline void detach_link(icard_data& card); // UNUSED
};

void IntRayWithBoxFindNorm(const xVec3& BoxScale, const xVec3& RayDest, xVec3& Norm);

#endif
