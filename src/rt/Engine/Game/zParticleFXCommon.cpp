#include "xCommon.h"
#include "zParticleFXCommon.h"

#include "xSpacePartitionTree.h"
#include "xstransvc.h"
#include "zHashes.h"
#include "zParticleSystemHelper.h"

class EnergyPulseSystem : public RegisterOnFirstEmitSystem<zParticleUVStaticTile<3, 3, zParticleEmitterConeSurface<zParticleColorWhiteFadeOut<zParticleMoverLinearDecel<zParticleRadiusConst<zParticlePoolType<ptank_pool__pos_color_size_uv2, zParticleBase> > > > > >, EnergyPulseSystem>
{
    void Register()
    {
        XSTRHASH(texture_name_hash, "electricity", HASH_electricity);

        RwTexture* texture = (RwTexture*)xSTFindAsset(texture_name_hash);
        xASSERT_DESIGN_L(46, texture != NULL,
                         "The texture asset for the EnergyPulseSystem is missing.  Include texture asset 'electricity' in the level.");

        zPARTICLESYSTEM_REGISTER_NAMED(rwBLENDSRCALPHA, rwBLENDINVSRCALPHA, ptank_pool::FLAG_BRIGHT,
                                       NULL, texture, "zParticleFXCommon:EnergyPulse");
    }
};

static EnergyPulseSystem energy_pulse_system;

// GUESSED NAMES
typedef zParticlePoolType<ptank_pool__pos_color_size, zParticleBase> pos_color_size_particle;
typedef zParticleRadiusPercent<pos_color_size_particle> radius_percent_particle;

class RubbleSystem : public RegisterOnFirstEmitSystem<zParticleEmitterConeSurface<zParticleColorWhiteOpaque<zParticleMoverGravity<radius_percent_particle> > >, RubbleSystem>
{
    void Register()
    {
        XSTRHASH(texture_name_hash, "Rubble_Sprite", HASH_Rubble_Sprite);

        RwTexture* texture = (RwTexture*)xSTFindAsset(texture_name_hash);
        xASSERT_DESIGN_L(116, texture != NULL,
                         "The texture asset for the RubbleSystem is missing.  Include texture asset 'Rubble_Sprite' in the level.");

        zPARTICLESYSTEM_REGISTER_NAMED(rwBLENDSRCALPHA, rwBLENDINVSRCALPHA, 0, NULL, texture,
                                       "zParticleFxCommon:Rubble");
    }
};

static RubbleSystem rubble_system;

typedef zParticleMoverLinearVel<radius_percent_particle> linear_vel_particle; // GUESSED NAME

class FlameConeSystem : public RegisterOnFirstEmitSystem<zParticleEmitterConeVolume<zParticleColorToBlackFadeOut<linear_vel_particle> >, FlameConeSystem>
{
    void Register()
    {
        XSTRHASH(texture_name_hash, "procedural_flame", HASH_procedural_flame);

        RwTexture* texture = (RwTexture*)xSTFindAsset(texture_name_hash);
        xASSERT_DESIGN_L(187, texture != NULL,
                         "The texture asset for the FlameConeSystem is missing.  Include texture asset 'procedural_flame' in the level.");

        zPARTICLESYSTEM_REGISTER_NAMED(rwBLENDSRCALPHA, rwBLENDONE, ptank_pool::FLAG_BRIGHT, NULL,
                                       texture, "zParticleFXCommon:FireCone");
    }
};

static FlameConeSystem flame_cone_system;

class SmokePuffSystem : public RegisterOnFirstEmitSystem<zParticleEmitterConeVolume<zParticleColorToBlackFadeOut<linear_vel_particle> >, SmokePuffSystem>
{
    void Register()
    {
        // BUG: hash of "procedural_flame", not "Particle_cloud"
        XSTRHASH(texture_name_hash, "Particle_cloud", HASH_procedural_flame);

        RwTexture* texture = (RwTexture*)xSTFindAsset(texture_name_hash);
        xASSERT_DESIGN_L(260, texture != NULL,
                         "The texture asset for the SmokePuffSystem is missing.  Include texture asset 'Particle_cloud' in the level.");

        zPARTICLESYSTEM_REGISTER_NAMED(rwBLENDSRCALPHA, rwBLENDONE, 0, NULL, texture,
                                       "zParticleFXCommon:SmokePuff");
    }
};

static SmokePuffSystem smoke_puff_system;

class LavaDripSystem : public RegisterOnFirstEmitSystem<zParticleEmitterConeVolume<zParticleColorWhiteFadeOut<linear_vel_particle> >, LavaDripSystem>
{
    void Register()
    {
        XSTRHASH(texture_name_hash, "spark_single_muzzle", HASH_spark_single_muzzle);

        RwTexture* texture = (RwTexture*)xSTFindAsset(texture_name_hash);
        xASSERT_DESIGN_L(332, texture != NULL,
                         "The texture asset for the LavaDripSystem is missing.  Include texture asset 'spark_single_muzzle' in the level.");

        zPARTICLESYSTEM_REGISTER_NAMED(rwBLENDSRCALPHA, rwBLENDONE, ptank_pool::FLAG_BRIGHT, NULL,
                                       texture, "zParticleFXCommon:LavaDrip");
    }
};

static LavaDripSystem lava_drip_system;

class SparkSystem : public RegisterOnFirstEmitSystem<zParticleEmitterConeVolume<zParticleColorWhiteFadeOut<zParticleMoverGravity<zParticleRadiusConst<pos_color_size_particle> > > >, SparkSystem>
{
    void Register()
    {
        XSTRHASH(texture_name_hash, "spark_single_muzzle", HASH_spark_single_muzzle);

        RwTexture* texture = (RwTexture*)xSTFindAsset(texture_name_hash);
        xASSERT_DESIGN_L(400, texture != NULL,
                         "The texture asset for the SparkSystem is missing.  Include texture asset 'spark_single_muzzle' in the level.");

        zPARTICLESYSTEM_REGISTER_NAMED(rwBLENDSRCALPHA, rwBLENDONE, 0, NULL, texture,
                                       "zParticleFXCommon:Spark");
    }
};

static SparkSystem spark_system;

void zParticleFXCommon_SceneInit()
{
    new (&energy_pulse_system) EnergyPulseSystem;
    new (&rubble_system) RubbleSystem;
    new (&flame_cone_system) FlameConeSystem;
    new (&smoke_puff_system) SmokePuffSystem;
    new (&lava_drip_system) LavaDripSystem;
    new (&spark_system) SparkSystem;

    energy_pulse_system.SceneInit();
    rubble_system.SceneInit();
    flame_cone_system.SceneInit();
    smoke_puff_system.SceneInit();
    lava_drip_system.SceneInit();
    spark_system.SceneInit();
}
