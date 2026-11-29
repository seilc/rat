#ifndef ZCONTEXTOBJECTCLIMBABLEROPE_H
#define ZCONTEXTOBJECTCLIMBABLEROPE_H

#include "xDynAsset.h"
#include "xEnt.h"
#include "zContextObject.h"

struct RwRaster;

class zCollidable : public xEnt
{
public:
    zCollidable();

    void SetupCollision(const xBox& box);
    void RemoveCollision(); // UNUSED
    void UpdateCollision(const xMat4x3& mat);
    void UpdateCollision(const xVec3& pos);
    void ClearFlags() { chkby = k_XENT_COLLTYPE_NONE; penby = k_XENT_COLLTYPE_NONE; }
    void RestoreFlags() { chkby = k_XENT_COLLTYPE_NPC | k_XENT_COLLTYPE_PC; penby = k_XENT_COLLTYPE_NPC | k_XENT_COLLTYPE_PC; }

protected:
    xMat4x3 collisionMat;
};

class zContextObjectClimbableRope : public zContextObject
{
public:
    struct Asset : xDynAsset
    {
        U32 mountObjectID;
        F32 length;
        F32 yaw;
        U32 textureID;
        F32 textureLength;

        enum { VERSION = 1 };
    };

#if DEBUG || RELEASE
    static void AddStaticTweaks();
#endif
    static void Init(xBase& data, xDynAsset& asset, size_t asset_size);
    static void RenderAll();

    zContextObjectClimbableRope(Asset* theAsset);

    bool Ascend(F32 dt);
    bool Descend(F32 dt);
    void SwingInput(F32 stickMagnitude);
    void UpdateClimberFrame();
    void Update(F32 dt);
    void Render() const;
    void Setup();
    const xVec3& GetPos() const;
    bool CanMount(zCommonPlayer* player, MountData& mountData, F32& priority) const;
    bool Mount(zCommonPlayer* player, MountData& mountData, F32 dt);
    void Dismount() { climberEnt = NULL; }
    zContextObjectType GetType() const { return ezContextObjectType_ClimbableRope; }
    void Reset();
    void ClearCollisionFlags();
    void RestoreCollisionFlags();
    F32 GetLength() const { return asset->length; }

protected:
    zCollidable collidables[2];
    Asset* asset;
    RwRaster* raster;
    union
    {
        xEnt* ent;
        xVec3 pos;
    };
    F32 swingAngle;
    F32 swingAngleVel;
    F32 swingInput;
    xMat3x3 orientation;
    xEnt* climberEnt;
    F32 climberRopePos;
    xVec3 climberHandPos;
    bool attachEnt;
};

#endif
