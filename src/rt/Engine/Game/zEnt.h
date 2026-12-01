#ifndef ZENT_H
#define ZENT_H

#include "xEnt.h"

struct xModelAssetParam;
struct zReactiveAnimationData;
struct zReactiveGenre;
struct zScene;
struct zSimpleMgr;

struct zEnt : xEnt
{
    xAnimTable* atbl;
};

struct zEntAnimData
{
    union
    {
        struct
        {
            zReactiveAnimationData* reactiveAnimationData;
            zReactiveGenre* reactGenre;
            zSimpleMgr* smgrExtra;
        };
        struct
        {
            void* anim;
            F32 animTime;
        };
    };

    void SetAnim(void* ptr)
    {
        anim = ptr;
    }

    void ClearAnim()
    {
        anim = NULL;
    }

    void ClearTime()
    {
        animTime = 0.0f;
    }
};

void zEntInit(zEnt* ent, xEntAsset* asset, U32 type);
void zEntSetup(zEnt* ent);
void zEntSave(zEnt* ent, xSerial* s);
void zEntLoad(zEnt* ent, xSerial* s);
void zEntReset(zEnt* ent);
void zEntUpdate(zEnt* ent, zScene* scene, F32 elapsedSec);
void zEntRender(zEnt* ent); // UNUSED
void zEntEventAll(xBase* from, U32 fromEvent, U32 toEvent, F32* toParam = NULL);
void zEntEventAllOfType(xBase* from, U32 fromEvent, U32 toEvent, F32* toParam, U32 type);
void zEntEventAll(U32 toEvent); // UNUSED
void zEntEventAllOfType(U32 toEvent, U32 type);
xModelInstance* zEntRecurseModelInfo(void* info, xEnt* ent);
void zEntParseModelInfo(xEnt* ent, U32 assetID);
void zEntAnimEventCore(xModelInstance* model, xAnimTable* atbl, U32 animEvent, const F32* animParam, xEnt*);
void zEntAnimEvent(zEnt* ent, U32 animEvent, const F32* animParam);
xAnimTable* xEnt_AnimTable_AutoEventSmall(); // UNUSED
void zEntAnimEvent_AutoAnim(zEnt* ent, U32 animEvent, const F32* animParam);
xModelAssetParam* zEntGetModelParams(U32 assetID, U16* size);
xModelAssetParam* zParamGetNext(xModelAssetParam* param, U16* size);
char* zParamGetString(xModelAssetParam* param, U32 size, const char* tok, const char* def = NULL);
char* zParamGetString(xModelAssetParam* param, U32 size, char* tok, char* def);
S32 zParamGetInt(xModelAssetParam* param, U32 size, const char* tok, S32 def);
S32 zParamGetInt(xModelAssetParam* param, U32 size, char* tok, S32 def);
F32 zParamGetFloat(xModelAssetParam* param, U32 size, const char* tok, F32 def);
F32 zParamGetFloat(xModelAssetParam* param, U32 size, char* tok, F32 def);
S32 zParamGetFloatList(xModelAssetParam* param, U32 size, const char* tok, S32 count, F32* def, F32* result); // UNUSED
S32 zParamGetFloatList(xModelAssetParam* param, U32 size, char* tok, S32 count, F32* def, F32* result); // UNUSED
S32 zParamGetVector(xModelAssetParam* param, U32 size, const char* tok, xVec3 def, xVec3* result); // UNUSED
S32 zParamGetVector(xModelAssetParam* param, U32 size, char* tok, xVec3 def, xVec3* result); // UNUSED
void zEntGetShadowParams(xEnt* ent, xVec3* center, xVec3* radius, F32* strength, xEntShadow::radius_enum rtype);
void zEntGetShadowParams(xEnt* ent, xVec3* center, F32* radius, F32* strength, xEntShadow::radius_enum rtype);
void zEntSetOrientation(const xMat4x3& mat, RwMatrix* modelmat, bool use_world_up);

#if DEBUG || RELEASE
void zEventDebugLog(xBase* from, U32 fromEvent, xBase* to, U32 toEvent, const F32*);
void zEventDebugModeCB();
#endif

#endif
