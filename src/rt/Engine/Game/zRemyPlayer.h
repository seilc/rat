#ifndef ZREMYPLAYER_H
#define ZREMYPLAYER_H

#include "zCommonPlayer.h"

struct zRemyPlayer : zCommonPlayer
{
    virtual void Exit();
    virtual void SetupRumbles();
    virtual void Rumble(U32 rumbleType);
    virtual void Init(xEntAsset* asset);
    void InitAtomicRenderOrder();
    virtual void SceneSetup();
    virtual void Reset();
    virtual void DefaultBeginUpdate(F32 dt);
    virtual void DefaultUpdate(F32 dt);
    virtual void RenderEffects();
    void GetOrderedModels(xModelInstance** submodels, xModelInstance* model); // UNUSED
    void ImmediateRenderOrdered(xModelInstance* model); // UNUSED
    void BucketRenderOrdered(xModelInstance* model); // UNUSED
    virtual void BoundUpdate(xVec3* _pos);
#if DEBUG || RELEASE
    virtual void SetupTweaks();
#endif
    virtual void BeforeAnimMatrices(xAnimPlay*, xQuat* quat, xVec3* tran, S32);
    void Update_FX(F32 dt);
    void Update_Particles(F32);
    virtual bool AllowInteraction(zInteraction*);
    virtual void UpdateAttackFX(F32 dt);
    virtual F32 InitialDepenetrationVelocity();
    virtual void BreakGrab();
    virtual xVec3 get_target();
    virtual void InitActions();
    virtual void SetUpgrade(zCommonPlayerUpgradeType forThisType, zCommonPlayerUpgradeLevel level);
    virtual void LoadUpgrades();
    virtual void LoadSetupUpgrades();
    virtual S32* GetHeadBones();
    virtual xHierarchyBoundInitData* GetHierarchyBoundInitData() const;
    virtual F32 GetHierarchyMasterRadius() const;
#if DEBUG || RELEASE
    virtual const char** GetBoneNames() const;
#endif

    S32 lastSlickness;
    F32 minVelmag;
    F32 surfDamping;
    S32 surfSlickness;
    F32 surfFriction;
    U32 surfSticky;

private:
    F32 ShockRadius;
    F32 ShockRadiusOld;
    U32* atomics_order;
    U32 atomics_count;
    xVec3 bone_adjust;
    xVec3 prev_at;
    xVec3 prev_bi_normal;
    F32 x_lean;
    F32 y_lean;
    F32 last_sign;
    U32 modelRender;
    xResponseCurve mShockWaveAlphaCurve;
};

#endif
