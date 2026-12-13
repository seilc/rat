#ifndef ZPARTICLESYSTEMHELPER_H
#define ZPARTICLESYSTEMHELPER_H

#include "xCam.h"
#include "xGlobals.h"
#include "xMemMgr.h"
#include "xParticleBatch.h"
#include "xPtankPool.h"

#include "decomp.h"

#include <string.h>

template <class P>
class zParticleSystemHelperEmitter
{
public:
    union padded_particle
    {
        P p;
        char padding[64];
    };

    static void Emit(F32&, typename P::EmitState&, S32);

    static S32 Update(U8* mem, S32 count, ptank_pool& base_pool, F32 dt, void*)
    {
        typename P::pool_type* pool = (typename P::pool_type*)&base_pool;

        if (count < 1) {
            return 0;
        }

        DECOMP_FORCEVREGS(count);

        padded_particle* padded_particles = (padded_particle*)mem;
        S32 source_particle_index = 0;
        padded_particle* cur_padded_particle = padded_particles;

        while (true) {
            P* particle = &cur_padded_particle->p;

            if (particle->update_position(dt) == true) {
                count--;

                P* last_particle = &padded_particles[count].p;

                if (particle == last_particle) {
                    break;
                }

                memcpy(particle, last_particle, sizeof(P));
                continue;
            }

            xIF_SPHERE_VISIBLE(cur_padded_particle->p.position.m_RwV3d, cur_padded_particle->p.radius) {
                pool->next();

                if (!pool->valid()) {
                    count = source_particle_index;
                    break;
                }

                particle->update_render(pool);
                particle->update_uv(dt, pool);
            }

            source_particle_index++;

            if (source_particle_index >= count) {
                break;
            }

            cur_padded_particle++;
        }

        return count;
    }
};

template <class P, class System>
class zParticleSystemHelper : public zParticleSystemHelperEmitter<P>
{
    S32 particle_batch_id;

public:
    zParticleSystemHelper()
    {
        Reset();
    }

    void Reset()
    {
        particle_batch_id = -1;
    }

#if DEBUG || RELEASE
    void Init(xParticleBatchSystem& params, const char* dbgFile, S32 dbgLine)
#else
    void Init(xParticleBatchSystem& params)
#endif
    {
        xASSERT_L(295, particle_batch_id == 0xffffffff);

        params.pool_type = (ptank_group_type)P::pool_type::GROUP_TYPE;
        params.stride = sizeof(padded_particle);
        params.update = Update;
#if DEBUG || RELEASE
        particle_batch_id = xParticleBatchAddSystem(params, dbgFile, dbgLine);
#else
        particle_batch_id = xParticleBatchAddSystem(params);
#endif
    }

    void Emit(F32&, typename P::EmitState&);
};

template <class P, class System>
class RegisterOnFirstEmitSystem : public zParticleSystemHelper<P, System>
{
    bool registered;

public:
    static void UnRegister(RegisterOnFirstEmitSystem* system)
    {
        system->SceneInit();
    }

    void SceneInit()
    {
        registered = false;
        Reset();
    }

    void Emit(F32&, typename P::EmitState&);

#if DEBUG || RELEASE
    void Register(U32 src_blend, U32 dst_blend, S32 flags, void* context, RwTexture* texture, const char* dbgFile, S32 dbgLine)
#else
    void Register(U32 src_blend, U32 dst_blend, S32 flags, void* context, RwTexture* texture)
#endif
    {
        xParticleBatchSystem particles;
        particles.rs.texture = texture;
        particles.rs.src_blend = src_blend;
        particles.rs.dst_blend = dst_blend;
        particles.rs.flags = flags;
        particles.context = context;
#if DEBUG || RELEASE
        Init(particles, dbgFile, dbgLine);
#else
        Init(particles);
#endif

        xMemAllocFreeable(xMEMALLOC_L(4 + sizeof(xMemFreeLink), 0, eMemMgrTag_Particle, 0, 412), 4, (xMemFreeFunc)UnRegister, this);
    }

    virtual void Register() = 0;
};

#if DEBUG || RELEASE
// GUESSED NAME
#define zPARTICLESYSTEM_REGISTER_NAMED(src_blend, dst_blend, flags, context, texture, name)       \
    RegisterOnFirstEmitSystem::Register((src_blend), (dst_blend), (flags), (context), (texture), (name), 0)
#else
// GUESSED NAME
#define zPARTICLESYSTEM_REGISTER_NAMED(src_blend, dst_blend, flags, context, texture, name)       \
    RegisterOnFirstEmitSystem::Register((src_blend), (dst_blend), (flags), (context), (texture))
#endif

#endif
