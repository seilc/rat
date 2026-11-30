#ifndef ZFORCEFIELDEFFECT_H
#define ZFORCEFIELDEFFECT_H

#include "xColor.h"
#include "xMath3.h"

struct xIMLockContext;
struct xModelInstance;
struct tweak_info;

class zForceFieldEffect
{
    struct meshData
    {
        xVec3* verts;
        S32 verts_size;
        U16* strip_indices;
        S32 strip_indices_size;
        F32* full_heightmap[2];
        F32* heightmap[2];
        S32 active_heightmap;
        xVec2* energy_uv;
        xColor* refract_color;
        F32* cell_width_scale;
#if DEBUG || RELEASE
        bool malloced;
#endif
    };

    meshData mesh;
    xMat4x3 ball_mat;
    F32 energy_spin;
    F32 Aold;
    F32 Avel;
    F32 midHeight;
    S32 sphereRows;
    S32 midRows;
    xVec3 offset;
    F32 scale;
    bool used;
    bool skipFrame;
    bool overrideColor;
    bool distortShield;
    F32 lastUsedTime;
    F32 fadeTimer;
    xFColor baseShieldColor;
    xFColor currentColor;
    F32 shieldColorCycle;
    F32 shieldStrength;
    F32 timeToNextRipple;
    bool shieldDestroyed;
    F32 arcEmitRemaining;
    xModelInstance* electricModel;

#if DEBUG || RELEASE
    static void AddTweaks(const char* name, zForceFieldEffect* ffe);
    static void on_refresh_mesh(const tweak_info& info); // UNUSED
    static void on_change_energy_uv(const tweak_info& info);
    static void on_reload_energy_texture(const tweak_info& info);
#endif
    void nearest_point_on_shield(xVec3& dest, const xVec3& source); // UNUSED
    void unit_sphere_calc_vertices(xVec3* verts, S32 rows, S32 cols);
    void refresh_energy_uv();
    void refresh_refract_color();
    void refresh_cell_width_scale();
    void create_sphere_mesh();
    void load_energy_raster();
    void animate_heightmap(F32 dt);
    void copy_buffers(xIMLockContext& energy_lock, const xVec3* verts, const xColor* colors);
    void nearest_surface_point(xVec2& loc2, const xVec3& dir); // UNUSED
    void impact_surface(const xVec2& grid_center, const xVec3& dir, F32 radius, F32 mag, bool depress); // UNUSED
    void shade_sphere(xVec3* verts, xColor* colors, const xMat4x3&, const xFColor* shieldColor);
    void Setup();
    void FadeOutShield();
    void updateColor(F32 dt);
    void updateDestroyEffects(F32 dt);
    void RenderBack();
    void RenderFront();
    static S32 sortForceFields(const void* elem1, const void* elem2);

public:
    static S32 GetSparkSystemID();
    static S32 GetGlintSystemID();
    static void SceneSetup();
    void EmitRandomRipple(F32 force);
    static zForceFieldEffect* GetForceField(F32 midHeight, F32 scale, const xVec3& offset,
                                            bool initalRipples); // UNUSED
    void FreeForceField();
    void Move(const xMat4x3& mat);
    static F32 GetShieldFadeOutTime();
    void Update(F32 dt);
    void DestroyShield(F32 dt, xModelInstance* model);
    static void RenderAll();
    void ImpactSimple(const xVec3& loc, F32 force); // UNUSED
    void Impact(const xVec3& loc, F32 radius, F32 amount, bool depress); // UNUSED
    inline void SetShieldColor(const xFColor& color); // UNUSED
};

#endif
