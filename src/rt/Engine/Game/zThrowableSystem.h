#ifndef ZTHROWABLESYSTEM_H
#define ZTHROWABLESYSTEM_H

#include "types.h"

struct xEnt;
struct xVec3;
struct zShrapnelAsset;

typedef U32 (*zThrowableCollideCallback)(F32&, xEnt*, xEnt*, const xVec3*, const xVec3*, F32, F32, void*);
typedef U32 (*zThrowableDestroyCallback)(xEnt*, void*, bool);

S32 zThrowableSystemFindRunningThrow(const xEnt* object);

void zThrowableSystemRegister(U32 baseModel, U32 animCode, F32 minThrowSpeed, F32 maxThrowSpeed, F32 dropSpeed,
                              F32 maxThrowTime, F32 rotationRate, zThrowableCollideCallback collide, void* collideData,
                              zThrowableDestroyCallback destroy, void* destroyData, zShrapnelAsset* shrapnel,
                              const char* splashName, U32 flags, const xVec3* preferOffset, const xVec3* preferUp);
bool zThrowableSystemModelAddedBeforeSort(U32 model);

#endif
