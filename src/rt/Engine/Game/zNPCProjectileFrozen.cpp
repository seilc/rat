#include "xCommon.h"
#include "zNPCProjectileFrozen.h"

#include "xCam.h"
#include "xDebugTweak.h"
#include "xDecal.h"
#include "xEntBoulder.h"
#include "xEntBoulderAsset.h"
#include "xEntMotion.h"
#include "xEvent.h"
#include "xFont.h"
#include "xGlobals.h"
#include "xGrid.h"
#include "xHud.h"
#include "xLightKit.h"
#include "xMath.h"
#include "xModel.h"
#include "xModelBucket.h"
#include "xPtankPool.h"
#include "xSpacePartitionTree.h"
#include "xstransvc.h"
#include "zBomb.h"
#include "zCombat.h"
#include "zEnv.h"
#include "zEvent.h"
#include "zGlobals.h"
#include "zHashes.h"
#include "zLightWeight.h"
#include "zParSysSnowsplosion.h"
#include "zPlayer.h"
#include "zScene.h"
#include "zShrapnelAsset.h"
#include "zThrowableSystem.h"

#include <string.h>

namespace
{
    xTWEAKABLE F32 angularSpeedMult = 1.0f / (6.0f * PI);
    xLightKit* envLightKit;
    xTWEAKABLE F32 DECAL_LIFETIME = 10.0f;
    xTWEAKABLE F32 DECAL_SIZE = 1.0f;
    xTWEAKABLE S32 THROWN_DAMAGE = 10;
    xTWEAKABLE F32 THROWN_DAMAGE_RADIUS = 0.4f;
    xTWEAKABLE F32 FROZEN_LIFETIME = 10.0f;
    xTWEAKABLE F32 FALL_OUT_OF_WORLD_THRESHOLD = -40.0f;

    const xDecal::curve_node meltedPoolCurveNodes[4] = {
        { 0.0f, { 1.0f, 1.0f, 1.0f, 0.0f, 0.0f, 0.0f } },
        { 0.25f, { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f } },
        { 0.75f, { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f } },
        { 1.0f, { 1.0f, 1.0f, 1.0f, 0.0f, 0.0f, 0.0f } },
    };

    F32 GetParticleMeltTime() { return DECAL_LIFETIME * meltedPoolCurveNodes[1].t; }

    xResponseCurve meltedPoolCurve;

    struct FrozenProjectileAssets
    {
        U32 outerModelID;
        U32 innerModelID;
        U32 shrapnelID;
        U32 decalTextureID;
        zShrapnelAsset* shrapnel;
        RpAtomic* innerModelFile;
        RwTexture* decalTexture;
        xEntAsset entAsset;
        xEntBoulderAsset boulderAsset;
    };

    FrozenProjectileAssets assets[ezNPCProjectileFrozenType_Count] = {
        { HASH_proj_grub_ice_reg_b, HASH_proj_grub_ice_reg_a, HASH_proj_grub_reg_ice_shrapnel, 0x2A9AFEE5 },
        { HASH_proj_grub_ice_seek_b, HASH_proj_grub_ice_seek_a, HASH_proj_grub_seek_ice_shrapnel, 0x2A9AFEE5 },
    };

    U32 DestroyCB(xEnt* object, void*, bool)
    {
        zEntEvent(object, eEventKill);
        return 1;
    }

    U32 CollideCB(F32& blastRadius, xEnt* thrown, xEnt* hit, const xVec3* point, const xVec3*, F32 damageMultiplier,
                  F32 radiusMultiplier, void*)
    {
        blastRadius = THROWN_DAMAGE_RADIUS * radiusMultiplier;

        zHitTarget hitTarget = (zHitTarget)zCombatGetHitTarget(thrown, hit);
        sphere_damage(CURPLAYERS[0], *point, blastRadius, THROWN_DAMAGE * damageMultiplier, 0.0f, 0.0f, zHS_THROW,
                      zHT_GENERAL);
        return 1;
    }

    xTWEAKABLE zParSysSnowsplosionConfig snowConfig = { 1.0f, 2.0f, 0.4f, 0.6f, 3.0f, 5.0f, 4.0f, 1.0f, 2.0f, 40, 60, 155, true };

    class zNPCProjectileFrozen : public xEntBoulder
    {
    protected:
        bool active;
        bool pickedUp;
        bool melting;
        zNPCProjectileFrozenType type;
        xModelInstance* innerModel;
        F32 timer;

    public:
        static void SceneSetup();

        void Init(zNPCProjectileFrozenType newType);
        void Reset();
        void Update(F32 dt);
        void Explode();
        void Melt();
        void HandleEvent(xBase* from, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32 toParamWidgetID);
        void Activate(const xMat4x3& frameMatrix, const xVec3& velocity, zNPCProjectileFrozenType newType);

        bool IsActive() const { return active; }

        void PostRender2d() const {}
        void PostRender3d() const {}

        void Setup()
        {
            type = ezNPCProjectileFrozenType_Invalid;
            model = NULL;
            innerModel = NULL;
            xEntInit(this, &assets[0].entAsset);
        }

        void Render()
        {
            if (melting) {
                if (timer > 0.0f) {
                    F32 totalMeltTime = GetParticleMeltTime();
                    F32 scale = timer / totalMeltTime;
                    innerModel->Scale.assign(scale);
                    innerModel->Alpha = scale;
                    innerModel->Mat->pos.y -= 0.1f * bound.sph.r / totalMeltTime;
                }
            } else {
                xMat4x3Copy((xMat4x3*)innerModel->Mat, &frame->mat);
                innerModel->Alpha = 1.0f;
                innerModel->Scale.assign(0.0f);
            }

            xModelBucket_Add(innerModel, false);

            xEntBoulder_Render(this);
        }

        void Exit()
        {
            if (model) {
                xModelInstanceFree_L(model, true, 192);
            }
            if (innerModel) {
                xModelInstanceFree_L(innerModel, true, 196);
            }
            type = ezNPCProjectileFrozenType_Invalid;
        }

        void RemoveFromGrid()
        {
            if (gridb.grid) {
                xGridRemove(&gridb);
            }
        }
    };

    void zNPCProjectileFrozen::SceneSetup()
    {
        meltedPoolCurve.reset(6, meltedPoolCurveNodes, ARRAY_LENGTH(meltedPoolCurveNodes));

#if DEBUG || RELEASE
        meltedPoolCurve.add_tweaks("Player|Frozone|Freeze|Projectile|Effect|Melted Pool|Curve|", (const char**)xDecal::animix_labels);

        const char* prefix = "Player|Frozone|Freeze|Projectile|Effect|Melted Pool|";
        xAUTOTWEAK(prefix, "DECAL_LIFETIME", &DECAL_LIFETIME, 0.0f, 1000.0f, NULL, NULL, 0, true);
        xAUTOTWEAK(prefix, "DECAL_SIZE", &DECAL_SIZE, 0.0f, 1000.0f, NULL, NULL, 0, true);
        xAUTOTWEAK(prefix, "THROWN_DAMAGE", &THROWN_DAMAGE, 0, 1000, NULL, NULL, 0, true);
        prefix = "Player|Frozone|Freeze|Projectile|";
        xAUTOTWEAK(prefix, "FROZEN_LIFETIME", &FROZEN_LIFETIME, 0.0f, 1000.0f, NULL, NULL, 0, true);
        snowConfig.AddTweaks("Player|Frozone|Freeze|Projectile|Effect|Snow|");
#endif

        zEnv* zen = globals.sceneCur->zen;
        xEnvAsset* easset = zen->easset;

        if (easset->objectLightKit) {
            envLightKit = (xLightKit*)xSTFindAsset(easset->objectLightKit);
        }

        for (S32 i = 0; i < ezNPCProjectileFrozenType_Count; i++) {
            assets[i].shrapnel = (zShrapnelAsset*)xSTFindAsset(assets[i].shrapnelID);
            assets[i].innerModelFile = xModelFindAtomic(assets[i].innerModelID);
            assets[i].decalTexture = (RwTexture*)xSTFindAsset(assets[i].decalTextureID);

            assets[i].entAsset.id = HASH_grub_frozen;
            assets[i].entAsset.baseType = eBaseTypeFrozenProjectile;
            assets[i].entAsset.baseFlags = k_XBASE_IS_ENABLED | k_XBASE_IS_VISIBLE_IN_CUTSCENES;
            assets[i].entAsset.flags = 0;
            assets[i].entAsset.moreFlags = 0;
            assets[i].entAsset.redMult = 1.0f;
            assets[i].entAsset.greenMult = 1.0f;
            assets[i].entAsset.blueMult = 1.0f;
            assets[i].entAsset.scale.assign(1.0f);
            assets[i].entAsset.seeThru = 1.0f;
            assets[i].entAsset.modelInfoID = assets[i].outerModelID;

            assets[i].boulderAsset.gravity = 10.0f;
            assets[i].boulderAsset.mass = 1.0f;
            assets[i].boulderAsset.bounce = 0.3f;
            assets[i].boulderAsset.friction = 5.0f;
            assets[i].boulderAsset.maxVel = 40.0f;
            assets[i].boulderAsset.maxAngVel = 1080.0f;
            assets[i].boulderAsset.stickiness = 0.15f;
            assets[i].boulderAsset.bounceDamp = 0.0f;
            assets[i].boulderAsset.flags = 0x1F0;
            assets[i].boulderAsset.killtimer = 0.0f;
            assets[i].boulderAsset.hitpoints = 0;
            assets[i].boulderAsset.uSoundGroupHash = 0;
            assets[i].boulderAsset.minSoundVel = 2.5f;
            assets[i].boulderAsset.maxSoundVel = 7.5f;
            assets[i].boulderAsset.fSphereRadius = 1.0f;
            assets[i].boulderAsset.uBoneIndex = 0;

            if (!zThrowableSystemModelAddedBeforeSort(assets[i].outerModelID)) {
                zThrowableSystemRegister(assets[i].outerModelID, HASH_Small, 50.0f, 100.0f, 3.0f, 0.5f, 8.0f * PI,
                                         CollideCB, NULL, DestroyCB, NULL, assets[i].shrapnel, NULL, 0, NULL, NULL);
            }
        }
    }

    void FrozenEventWrapper(xBase* from, xBase* to, U32 toEvent, const F32* toParam, xBase* toParamWidget,
                            U32 toParamWidgetID)
    {
        ((zNPCProjectileFrozen*)to)->HandleEvent(from, toEvent, toParam, toParamWidget, toParamWidgetID);
    }

    void zNPCProjectileFrozen::Init(zNPCProjectileFrozenType newType)
    {
        type = newType;
        if (model) {
            xModelInstanceFree_L(model, true, 288);
        }
        if (innerModel) {
            xModelInstanceFree_L(innerModel, true, 292);
        }

        assets[type].boulderAsset.uSoundGroupHash = 0;
        xASSERT_FMT_L(296, xModelFindAtomic( assets[ type ].outerModelID ), "The model with ID 0x%08x is not included in this scene", assets[type].outerModelID);
        xASSERT_FMT_L(297, assets[ type ].innerModelFile, "The model with ID 0x%08x is not included in this scene", assets[type].innerModelID);
        innerModel = xModelInstanceAlloc(assets[type].innerModelFile, NULL, 0);
        xModelInstanceSetIDSafe_L(299, innerModel, assets[type].innerModelID);

        xEntBoulder_InitNoEntInit(this, &assets[type].entAsset);
        xEntBoulder_Setup(this);

        eventFunc = FrozenEventWrapper;
        if (model) {
            xModelSetLightKit(model, envLightKit, 0.0f);
        }
    }

    void zNPCProjectileFrozen::Reset()
    {
        active = false;
        RemoveFromGrid();
    }

    void zNPCProjectileFrozen::Update(F32 dt)
    {
        timer -= dt;
        if (melting) {
            xASSERT_FMT_L(323, !pickedUp, "You shouldn't be able to pick up a melting projectile");
            if (timer > 0.0f) {
                F32 totalMeltTime = GetParticleMeltTime();
                F32 scale = timer / totalMeltTime;
                model->Scale.assign(scale);
                model->Alpha = scale;
                model->Mat->pos.y -= bound.sph.r * dt / totalMeltTime;
            } else {
                xASSERT_FMT_L(334, !gridb.grid || gridb.deleted, "There has been an error in the frozen projectile code. See a programmer");
                active = false;
            }
        }
        else if (!pickedUp) {
            if ((timer < 0.0f && vel.x * vel.x + vel.z * vel.z <= 0.01f) ||
                frame->mat.pos.y - globals.cam->mat.pos.y <= FALL_OUT_OF_WORLD_THRESHOLD) {
                zEntEvent(this, eEventKill);
                return;
            }

            xEntBoulder_Update(this, globals.sceneCur, dt);
        }
    }

    void zNPCProjectileFrozen::Explode()
    {
        if (assets[type].shrapnel) {
            assets[type].shrapnel->initCB(assets[type].shrapnel, model, NULL, &vel, NULL);
        }

        active = false;
    }

    void zNPCProjectileFrozen::Melt()
    {
        xEntShow(this);
        timer = GetParticleMeltTime();
        melting = true;

        flags |= k_XENT_NO_SHADOW;
        if (assets[type].decalTexture) {
            xDecal::emit_context decalContext;
            memset(&decalContext, 0, sizeof(decalContext));
            decalContext.flags = xDecal::emit_context::FLAG_ANIM_COLOR | xDecal::emit_context::FLAG_ANIM_UV;
            decalContext.blend_mode = xDecal::BLEND_MODE_AVERAGE;
            decalContext.curve = &meltedPoolCurve;
            decalContext.uv[0].assign(0.0f, 0.0f);
            decalContext.uv[1].assign(1.0f, 1.0f);
            decalContext.texture = assets[type].decalTexture;
            decalContext.life = DECAL_LIFETIME;
            decalContext.max_dist = 1.5f * bound.sph.r;
            decalContext.size.assign(DECAL_SIZE, DECAL_SIZE);

            xMat4x3 mat;
            xVec3Copy(&mat.pos, &frame->mat.pos);
            xVec3 cast = { 0.0f, -1.0f, 0.0f };
            xMat3x3LookVec(&mat, &cast);
            xDecal::emit(decalContext, mat, k_XENT_COLLTYPE_STAT | k_XENT_COLLTYPE_ENV);
        }
    }

    void zNPCProjectileFrozen::HandleEvent(xBase* from, U32 toEvent, const F32* toParam, xBase* toParamWidget,
                                           U32 toParamWidgetID)
    {
        xEntBoulderEventCB(from, this, toEvent, toParam, toParamWidget, toParamWidgetID);
        switch (toEvent) {
        case eEventKill:
            RemoveFromGrid();
            if (timer > 0.0f || pickedUp) {
                Explode();
            } else {
                Melt();
            }
            break;
        case eEventPickup:
            RemoveFromGrid();
            xASSERT_FMT_L(406, !melting, "You shouldn't be able to pick up a melting projectile");
            pickedUp = true;
            bupdate = xEntBoulder_RealBUpdate;
            break;
        }
    }

    void zNPCProjectileFrozen::Activate(const xMat4x3& frameMatrix, const xVec3& velocity,
                                        zNPCProjectileFrozenType newType)
    {
        xASSERT_FMT_L(415, !gridb.grid || gridb.deleted, "There has been an error in the frozen projectile code. See a programmer");
        if (newType != type) {
            Init(newType);
        } else {
            xEntBoulder_Reset(this, globals.sceneCur);
        }

        if (model && innerModel) {
            update = (xEntUpdateCallback)xEntBoulder_Update;
            bupdate = xEntBoulder_BUpdate;
            pickedUp = false;
            melting = false;
            active = true;
            flags &= (U8)~k_XENT_NO_SHADOW;
            flags |= k_XENT_IS_VISIBLE;
            moreFlags |= k_MORE_FLAGS_THROWABLE;
            timer = FROZEN_LIFETIME;
            xMat4x3Copy(&frame->mat, &frameMatrix);
            xMat4x3Copy((xMat4x3*)model->Mat, &frame->mat);
            vel = velocity;
            rotVec = frame->mat.right;
            rotVec.normalize();

            angVel = angularSpeedMult * vel.length();
            zParSysSnowsplosionEmit(frame->mat.pos, snowConfig);
        } else {
            if (model) {
                xModelInstanceFree_L(model, true, 452);
                model = NULL;
            }
            if (innerModel) {
                xModelInstanceFree_L(innerModel, true, 457);
                innerModel = NULL;
            }
            type = ezNPCProjectileFrozenType_Invalid;
        }
    }

    class zNPCProjectileFrozenManager : public zLightweightList<zNPCProjectileFrozen>
    {
    public:
        zNPCProjectileFrozen* FindOffscreen()
        {
            node_type* currentNode = list.get_buffer(), * const endNode = currentNode + list.max_size();
            for (; currentNode != endNode; currentNode++) {
                zNPCProjectileFrozen* proj = &currentNode->value;
                xIF_SPHERE_VISIBLE(proj->frame->mat.pos.m_RwV3d, proj->bound.sph.r) {
                    continue;
                }

                return &currentNode->value;
            }
            return NULL;
        }

        zNPCProjectileFrozenManager()
        {
        }

        void Freeze(const xMat4x3& frameMatrix, const xVec3& velocity, zNPCProjectileFrozenType type)
        {
            zNPCProjectileFrozen* newFrozen = GetFree();
            if (!newFrozen) {
                newFrozen = FindOffscreen();
                if (!newFrozen) {
                    node_type* currentNode = list.get_buffer(), * const endNode = currentNode + list.max_size();

                    newFrozen = &currentNode->value;
                    F32 lowestYHeight = newFrozen->frame->mat.pos.y;
                    currentNode++;
                    for (; currentNode != endNode; currentNode++) {
                        zNPCProjectileFrozen* currentProj = &currentNode->value;
                        F32 currentNodeY = currentProj->frame->mat.pos.y;
                        if (currentNodeY < lowestYHeight) {
                            lowestYHeight = currentNodeY;
                            newFrozen = currentProj;
                        }
                    }
                    newFrozen->Explode();
                }
                newFrozen->RemoveFromGrid();
            }

            if (newFrozen) {
                newFrozen->Activate(frameMatrix, velocity, type);
            }
        }
    };

    zNPCProjectileFrozenManager frozenManager;
}

void zNPCProjectileFreeze(const xMat4x3& frameMatrix, const xVec3& velocity, zNPCProjectileFrozenType type)
{
    frozenManager.Freeze(frameMatrix, velocity, type);
}

void zNPCProjectileFrozenInit(S32 maxNumFrozen)
{
    frozenManager.Init(maxNumFrozen);
}
