#ifndef ZNPCPROJECTILE_H
#define ZNPCPROJECTILE_H

#include "xVec3.h"
#include "zLightWeight.h"

struct xEnt;

template <class T, S32 maxProjectiles>
class zNPCProjectileSystem : public zLightweightSystemBase
{
public:
    zNPCProjectileSystem()
    {
        totalCount = maxProjectiles;
        for (S32 i = 0; i < totalCount; i++)
            activeList[i] = i;

        Reset();

        zLightweightManager::RegisterLightweight(this);

        T::StaticSetup();

#if DEBUG || RELEASE
        AddStaticTweaks();
#endif
    }

    void Reset()
    {
        for (S32 i = 0; i < totalCount; i++)
            projectiles[i].Reset();

        endIndex = -1;
    }

    void Update(F32 dt)
    {
        S32 i = 0;
        while (i <= endIndex) {
            if (!projectiles[activeList[i]].IsActive()) {
                S32 temp = activeList[i];
                activeList[i] = activeList[endIndex];
                activeList[endIndex--] = temp;
            } else {
                projectiles[activeList[i]].Update(dt);
                i++;
            }
        }
    }

    void Render()
    {
        for (S32 i = 0; i <= endIndex; i++) {
            if (projectiles[activeList[i]].IsActive()) {
                projectiles[activeList[i]].Render();
            }
        }
    }

    void PostRender2d() const
    {
        for (S32 i = 0; i <= endIndex; i++)
            projectiles[activeList[i]].PostRender2d();
    }

    void PostRender3d() const
    {
        for (S32 i = 0; i <= endIndex; i++)
            projectiles[activeList[i]].PostRender3d();
    }

    void Exit()
    {
        for (S32 i = 0; i < totalCount; i++)
            projectiles[i].Destroy();

        T::Exit();
    }

    void SceneSetup() {}

    void KillProjectilesInRangeOfPos(const xVec3& pos, F32 range)
    {
        F32 range2 = range * range;
        for (S32 i = 0; i <= endIndex; i++) {
            if (pos.Distance2(projectiles[activeList[i]].GetPosition()) <= range2)
                projectiles[activeList[i]].Explode(false, NULL);
        }
    }

#if DEBUG || RELEASE
    virtual void AddStaticTweaks()
    {
        T::AddStaticTweaks();
    }
#endif

private:
    T projectiles[maxProjectiles];
    S32 activeList[maxProjectiles];
    S32 endIndex;
    S32 totalCount;
};

enum zNPCProjectileType
{
    eProjectileGrub,
    eProjectileTrackingGrub,
    eProjectileMetalSheet,
    eProjectileExplodingGrub
};

class zNPCProjectile
{
public:
    zNPCProjectile(zNPCProjectileType projectileType) : type(projectileType)
    {
    }

    virtual void Freeze() = 0;
    const xVec3& GetPosition() const { return position; }
    virtual F32 GetRadius() { return 0.0f; }
    virtual bool IsActive() const { return active; }

protected:
    xVec3 position;
    bool active;
    zNPCProjectileType type;
};

template <class T, zNPCProjectileType projectileType, S32 maxProjectiles>
class zNPCProjectileBase : public zNPCProjectile
{
    static zNPCProjectileSystem<T, maxProjectiles>*& _GetSystem()
    {
        static zNPCProjectileSystem<T, maxProjectiles>* system = NULL;
        if (system == NULL) {
            system = new (eMemStaticType_0, eMemMgrTag_Lightweight) zNPCProjectileSystem<T, maxProjectiles>;
        }
        return system;
    }

public:
    static zNPCProjectileSystem<T, maxProjectiles>* GetSystem()
    {
        return _GetSystem();
    }

    static void Exit()
    {
        _GetSystem() = NULL;
    }

    zNPCProjectileBase() : zNPCProjectile(projectileType)
    {
    }

    virtual void Reset() {}
    virtual void Update(F32) {}
    virtual void Render() {}
    virtual void PostRender2d() const {}
    virtual void PostRender3d() const {}
    virtual void Explode(bool, const xEnt*) {}
    virtual void Destroy() {}
    virtual bool Setup(void*) { return false; }
    virtual bool LaunchFromEnt(xEnt*, const xVec3*, F32, xEnt*) { return false; }
};

#endif
