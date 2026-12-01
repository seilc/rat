#ifndef ZCOMPONENTPOOL_H
#define ZCOMPONENTPOOL_H

#include "xDebug.h"
#include "xMemMgr.h"
#include "zCompParameters.h"

template <class T, class I, class O>
class zComponentPool
{
public:
    static void Initialize(S32 Size);
    static void DeInitialize();
    static I* AttachComponent(O* owner, zCompParameters* parameters);
    static S32 GetPoolSize();
    static S32 GetPoolUsage();
    static S32 GetMemUsage();
    static S32 GetMemUsagePerComponent();
    static zComponentPool* GetComponentPool();

private:
    zComponentPool();

    S32 FindNextUnused();

    S32 extraComponentMemUsage;
    S32 poolSize;
    T* components;
};

template <class T, class I, class O>
inline void zComponentPool<T, I, O>::Initialize(S32 Size)
{
    xASSERT_FMT_L(40, Size>0, "zComponentPool PoolSize is invalid. Check the template arguments.");

    zComponentPool* componentPool = GetComponentPool();
    componentPool->poolSize = Size;

    if (componentPool->components != NULL) {
        xFAIL_MSG_L(49, "This component pool is already initialized for this scene.");
        return;
    }

    componentPool->components = new (eMemStaticType_0, eMemMgrTag_Components) T[componentPool->poolSize];
    xASSERT_FMT_L(57, componentPool->components, "Not enough memory for pool.");

    for (S32 i = 0; i < componentPool->poolSize; i++) {
        componentPool->components[i].owner = NULL;
        componentPool->extraComponentMemUsage = componentPool->components[i].Initialize();
    }

#if (DEBUG || RELEASE) && !RT_FIRST_PLAYABLE
    T::AddStaticTweaks();
#endif
}

template <class T, class I, class O>
inline void zComponentPool<T, I, O>::DeInitialize()
{
    zComponentPool* componentPool = GetComponentPool();
    S32 size = componentPool->poolSize;

    for (S32 i = 0; i < size; i++) {
        if (componentPool->components[i].owner) {
            componentPool->components[i].Detach();
        }
    }

    componentPool->components = NULL;
    componentPool->poolSize = 0;
    componentPool->extraComponentMemUsage = 0;
}

template <class T, class I, class O>
inline I* zComponentPool<T, I, O>::AttachComponent(O* owner, zCompParameters* parameters)
{
    xASSERT_L(RT_FIRST_PLAYABLE ? 96 : 101, owner);

    zComponentPool* componentPool = GetComponentPool();

    if (componentPool->components == NULL) {
        xFAIL_MSG_L(RT_FIRST_PLAYABLE ? 105 : 110, "This Component Pool is not Initialized. The pool has no data!");
        return NULL;
    }

    S32 nextFreeSpace = componentPool->FindNextUnused();
    if (nextFreeSpace == -1) {
        xFAIL_MSG_L(RT_FIRST_PLAYABLE ? 112 : 117, "There is no component free. Not enough space in the pool. Please increase the pool size.");
        return NULL;
    }

    I* CurComponent = &componentPool->components[nextFreeSpace];
    CurComponent->Attach(owner, parameters);
    return CurComponent;
}

template <class T, class I, class O>
inline S32 zComponentPool<T, I, O>::GetPoolSize()
{
    zComponentPool* componentPool = GetComponentPool();
    return componentPool->poolSize;
}

template <class T, class I, class O>
inline S32 zComponentPool<T, I, O>::GetPoolUsage()
{
    zComponentPool* componentPool = GetComponentPool();
    S32 poolUsage = 0;
    for (S32 i = 0; i < componentPool->poolSize; i++) {
        if (componentPool->components[i].owner) {
            poolUsage++;
        }
    }
    return poolUsage;
}

template <class T, class I, class O>
inline S32 zComponentPool<T, I, O>::GetMemUsage()
{
    zComponentPool* componentPool = GetComponentPool();
    S32 poolAlloc = componentPool->poolSize * (S32)sizeof(T);
    S32 extraAlloc = componentPool->extraComponentMemUsage * componentPool->poolSize;
    S32 poolClassItSelf = sizeof(zComponentPool);
    return poolAlloc + extraAlloc + poolClassItSelf;
}

template <class T, class I, class O>
inline S32 zComponentPool<T, I, O>::GetMemUsagePerComponent()
{
    zComponentPool* componentPool = GetComponentPool();
    return componentPool->extraComponentMemUsage + sizeof(T);
}

template <class T, class I, class O>
inline zComponentPool<T, I, O>::zComponentPool()
{
    components = NULL;
    poolSize = 0;
    extraComponentMemUsage = 0;
}

template <class T, class I, class O>
inline zComponentPool<T, I, O>* zComponentPool<T, I, O>::GetComponentPool()
{
    static zComponentPool _componentPool;
    return &_componentPool;
}

template <class T, class I, class O>
inline S32 zComponentPool<T, I, O>::FindNextUnused()
{
    for (S32 i = 0; i < poolSize; i++) {
        if (components[i].owner == NULL) {
            return i;
        }
    }
    return -1;
}

#endif
