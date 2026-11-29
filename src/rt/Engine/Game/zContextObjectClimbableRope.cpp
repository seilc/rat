#include "xCommon.h"
#include "zContextObjectClimbableRope.h"

#include "xColor.h"
#include "xDebugGraph.h"
#include "xDebugTweak.h"
#include "xDraw.h"
#include "xGrid.h"
#include "xIM.h"
#include "xQuickCull.h"
#include "xRenderState.h"
#include "xstransvc.h"
#include "zCommonPlayer.h"
#include "zGlobals.h"
#include "zGrid.h"
#include "zOtherAsset.h"
#include "zScene.h"

#include <string.h>

namespace
{
    xTWEAKABLE F32 ROPE_RADIUS = 0.1f;
    xTWEAKABLE S32 ROPE_SEGMENTS = 8;
    xTWEAKABLE F32 SPEED_Y_MIN = 1.0f;
    xTWEAKABLE F32 SPEED_XZ_MIN = 7.0f;
    xTWEAKABLE F32 MOUNT_RADIUS = 2.0f;
    xTWEAKABLE F32 DIR_COS = -0.9f;
    xTWEAKABLE F32 Y_ABOVE = 1.0f;
    xTWEAKABLE F32 Y_BELOW = 0.5f;
    xTWEAKABLE F32 SWING_DIST = 3.0f;
    xTWEAKABLE F32 SPEED_UP = 3.0f;
    xTWEAKABLE F32 SPEED_DOWN = 4.0f;
    xTWEAKABLE xVec3 GRAB_POINT_UP = { 0.0f, 2.077f, 0.146f };
    xTWEAKABLE xVec3 GRAB_POINT_DOWN = { 0.0f, 0.0f, 0.146f };
    xTWEAKABLE F32 SWING_PERIOD = 1.5f;
    xTWEAKABLE F32 SWING_ANGULAR_FREQ = 2.0f * PI / SWING_PERIOD;
    xTWEAKABLE F32 SWING_ANGLE_MAX = PI / 2;
    xTWEAKABLE F32 SWING_INPUT_ACCEL = 3.0f * PI;
    xTWEAKABLE F32 SWING_DAMPEN_K = 1.0f;
    xTWEAKABLE F32 SWING_DAMPEN_K_FREE = 2.5f;

#if DEBUG || RELEASE
    void RecalcAngFreq(const tweak_info&)
    {
        SWING_ANGULAR_FREQ = 2.0f * PI / SWING_PERIOD;
    }
#endif
} // namespace

zCollidable::zCollidable()
{
    memset(this, 0, sizeof(xEnt));
    baseType = eBaseTypeCollidable;
    xMat4x3Identity(&collisionMat);
    model = NULL;
}

void zCollidable::SetupCollision(const xBox& box)
{
    flags = k_XENT_IS_VISIBLE;
    flags |= k_XENT_NO_SHADOW;
    chkby = k_XENT_COLLTYPE_NPC | k_XENT_COLLTYPE_PC;
    penby = k_XENT_COLLTYPE_NPC | k_XENT_COLLTYPE_PC;
    baseFlags = k_XBASE_IS_ENTITY | k_XBASE_IS_ENABLED;
    collType = k_XENT_COLLTYPE_DYN;
    xGridBoundInit(&gridb, this);
    bound.type = k_XBOUNDTYPE_OBB;
    bound.box.box = box;
    bound.box.center.x = 0.5f * (box.upper.x + box.lower.x);
    bound.box.center.y = 0.5f * (box.upper.y + box.lower.y);
    bound.box.center.z = 0.5f * (box.upper.z + box.lower.z);
    bound.mat = &collisionMat;
}

void zCollidable::UpdateCollision(const xMat4x3& mat)
{
    xMat3x3Copy(&collisionMat, &mat);
    UpdateCollision(mat.pos);
}

void zCollidable::UpdateCollision(const xVec3& pos)
{
    xVec3 dpos;
    dpos.Sub(pos, collisionMat.pos);
    bound.box.center.Add(dpos);

    collisionMat.pos = pos;

    xQuickCullForBound(&bound.qcd, &bound);
#if DEBUG
    xQuickCullDebugRegister(&bound.qcd);
#endif
    zGridUpdateEnt(this);
}

#if DEBUG || RELEASE
void zContextObjectClimbableRope::AddStaticTweaks()
{
    zContextObject::AddStaticTweaks();
    const char* prefix = "Player|Context Objects|Climbable Rope|";
    xAUTOTWEAK(prefix, "ROPE_RADIUS", &ROPE_RADIUS, 0.0f, 1.0f, NULL, NULL, 0, true);
    xAUTOTWEAK(prefix, "ROPE_SEGMENTS", &ROPE_SEGMENTS, 1, 32, NULL, NULL, 0, true);
    xAUTOTWEAK(prefix, "SPEED_Y_MIN", &SPEED_Y_MIN, 0.0f, 1000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK(prefix, "SPEED_XZ_MIN", &SPEED_XZ_MIN, 0.0f, 1000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK(prefix, "MOUNT_RADIUS", &MOUNT_RADIUS, 0.0f, 1000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK(prefix, "DIR_COS", &DIR_COS, 0.0f, 180.0f, &cb_tweak_convert_cos, NULL, 0, true);
    xAUTOTWEAK(prefix, "Y_ABOVE", &Y_ABOVE, 0.0f, 100.0f, NULL, NULL, 0, true);
    xAUTOTWEAK(prefix, "Y_BELOW", &Y_BELOW, 0.0f, 100.0f, NULL, NULL, 0, true);
    xAUTOTWEAK(prefix, "SPEED_UP", &SPEED_UP, 0.0f, 10000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK(prefix, "SPEED_DOWN", &SPEED_DOWN, 0.0f, 10000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK(prefix, "GRAB_POINT_UP", &GRAB_POINT_UP, 0, 0, NULL, NULL, 0, true);
    xAUTOTWEAK(prefix, "GRAB_POINT_DOWN", &GRAB_POINT_DOWN, 0, 0, NULL, NULL, 0, true);
    xAUTOTWEAK(prefix, "SWING_INPUT_ACCEL", &SWING_INPUT_ACCEL, 0.0f, 1000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK(prefix, "SWING_DAMPEN_K", &SWING_DAMPEN_K, 0.0f, 1000.0f, NULL, NULL, 0, true);
    xAUTOTWEAK(prefix, "SWING_DAMPEN_K_FREE", &SWING_DAMPEN_K_FREE, 0.0f, 1000.0f, NULL, NULL, 0, true);
    static const tweak_callback recalcAngFreqCB = { RecalcAngFreq };
    xAUTOTWEAK(prefix, "SWING_PERIOD", &SWING_PERIOD, 0.0f, 1000.0f, &recalcAngFreqCB, NULL, 0, true);
}
#endif

bool zContextObjectClimbableRope::Ascend(F32 dt)
{
    climberRopePos -= dt * SPEED_UP;
    if (climberRopePos <= 0.0f) {
        climberRopePos = 0.0f;
        return true;
    }

    return false;
}

bool zContextObjectClimbableRope::Descend(F32 dt)
{
    climberRopePos += dt * SPEED_DOWN;
    if (climberRopePos >= GetLength()) {
        climberRopePos = GetLength();
        return true;
    }

    return false;
}

void zContextObjectClimbableRope::SwingInput(F32 stickMagnitude)
{
    swingInput = stickMagnitude;
}

void zContextObjectClimbableRope::UpdateClimberFrame()
{
    xVec3 newPos = climberHandPos;
    newPos.Sub(GRAB_POINT_UP);
    climberEnt->frame->dpos.Sub(newPos, climberEnt->frame->mat.pos);
}

void zContextObjectClimbableRope::Update(F32 dt)
{
    F32 swingAngleMax = SWING_ANGLE_MAX;
    if (climberRopePos > SWING_DIST) {
        swingAngleMax = MIN(itan(SWING_DIST / climberRopePos), SWING_ANGLE_MAX);
    }

    F32 gravityAcceleration = -xsqr(SWING_ANGULAR_FREQ) * swingAngle;
    F32 acceleration = gravityAcceleration + swingInput * SWING_INPUT_ACCEL * swingAngleMax;
    F32 newVel = swingAngleVel + acceleration * dt;
    F32 maxVel = SWING_ANGULAR_FREQ * swingAngleMax * xsqrt(MAX(0.0f, 1.0f - xsqr(swingAngle / swingAngleMax)));

    if (xfeq0(maxVel)) {
        newVel = swingAngleVel + gravityAcceleration * dt;
    } else {
        newVel = CLAMP(newVel, -maxVel, maxVel);
    }

    if (xfeq0(swingInput)) {
        if (climberEnt) {
            newVel *= 1.0f - SWING_DAMPEN_K * dt;
        } else {
            newVel *= 1.0f - SWING_DAMPEN_K_FREE * dt;
        }
    }

    F32 prevSwingAngle = swingAngle;
    swingAngle += dt * ((swingAngleVel + newVel) / 2.0f);

    if (climberEnt && climberEnt->model) {
        climberEnt->model->Anim->Single->BilinearLerp[0] = 1.0f + swingAngle / SWING_ANGLE_MAX;
        xprintf("LERP IS %f\n", climberEnt->model->Anim->Single->BilinearLerp[0]);
    }

    swingAngleVel = newVel;

    swingInput = 0.0f;

    xVec3 ropeUp;
    ropeUp.Scale(orientation.up, icos(swingAngle));
    ropeUp.AddScale(orientation.right, -isin(swingAngle));

    climberHandPos = GetPos();
    climberHandPos.AddScale(ropeUp, -climberRopePos);

    xBBox& topBox = collidables[0].bound.box;
    topBox.box.lower.y = -climberRopePos;
    topBox.center.y = 0.5f * (topBox.box.upper.y + topBox.box.lower.y);

    xMat4x3 topMat;
    topMat.up = ropeUp;
    topMat.at = orientation.at;
    topMat.right.cross(topMat.up, topMat.at);
    topMat.right.normalize();
    topMat.pos = GetPos();
    collidables[0].UpdateCollision(topMat);

    xBBox& bottomBox = collidables[1].bound.box;
    bottomBox.box.lower.y = climberRopePos - GetLength();
    bottomBox.center.y = 0.5f * (bottomBox.box.upper.y + bottomBox.box.lower.y);
    collidables[1].UpdateCollision(climberHandPos);

    xDrawSetColor(g_RED);
    for (S32 i = 0; i < 2; i++) {
        xBoundDraw(&collidables[i].bound);
    }

    xDebugGraphAdd("SwingAngleMax", swingAngleMax);
    xDebugGraphAdd("SwingAngle", swingAngle);
    xDebugGraphAdd("SwingAngleMin", -swingAngleMax);
}

void zContextObjectClimbableRope::Render() const
{
    S32 vertexCount = (ROPE_SEGMENTS + 1) * 4;

    xIMLockContext lock;
    xIMLock(lock, XIM_TRISTRIP, vertexCount);
    xIMVertexIterator currentVertex(lock);

    F32 swingAngleCos = icos(swingAngle);
    F32 swingAngleSin = isin(swingAngle);
    F32 swingAngleTan = itan(swingAngle);

    xVec3 topUp;
    topUp.Scale(orientation.up, swingAngleCos);
    topUp.AddScale(orientation.right, -swingAngleSin);

    xVec3 topRight;
    topRight.cross(topUp, orientation.at);
    topRight.normalize();

    F32 bottomAngle = swingAngle / 2.0f;
    F32 bottomAngleCos = icos(bottomAngle);
    F32 bottomAngleSin = isin(bottomAngle);

    xVec3 bottomUp;
    bottomUp.Scale(orientation.up, bottomAngleCos);
    bottomUp.AddScale(orientation.right, -bottomAngleSin);

    xVec3 bottomRight;
    bottomRight.cross(bottomUp, orientation.at);
    bottomRight.normalize();

    for (S32 i = 0; i <= ROPE_SEGMENTS; i++) {
        F32 fraction = (F32)i / ROPE_SEGMENTS;
        F32 angle = asset->yaw + 2.0f * PI * fraction;
        F32 sinRadius = ROPE_RADIUS * isin(angle);
        F32 cosRadius = ROPE_RADIUS * icos(angle);

        xVec3 topPos = GetPos();
        topPos.AddScale(orientation.at, sinRadius);
        topPos.AddScale(topRight, cosRadius);

        *currentVertex.color = g_WHITE;
        *currentVertex.pos = topPos;
        currentVertex.uv->x = fraction;
        currentVertex.uv->y = 0.0f;
        currentVertex.Next();

        xVec3 bottomPos = climberHandPos;
        bottomPos.AddScale(orientation.at, sinRadius);
        bottomPos.AddScale(bottomRight, cosRadius);

        *currentVertex.pos = bottomPos;
        *currentVertex.color = g_WHITE;
        currentVertex.uv->x = fraction;
        currentVertex.uv->y = climberRopePos / asset->textureLength;
        currentVertex.Next();
    }

    xVec3 endPos = climberHandPos;
    endPos.y -= GetLength() - climberRopePos;

    for (S32 i = 0; i <= ROPE_SEGMENTS; i++) {
        F32 fraction = (F32)i / ROPE_SEGMENTS;
        F32 angle = asset->yaw + 2.0f * PI * fraction;
        F32 sinRadius = ROPE_RADIUS * isin(angle);
        F32 cosRadius = ROPE_RADIUS * icos(angle);

        xVec3 bottomPos = climberHandPos;
        bottomPos.AddScale(orientation.at, sinRadius);
        bottomPos.AddScale(bottomRight, cosRadius);

        *currentVertex.pos = bottomPos;
        *currentVertex.color = g_WHITE;
        currentVertex.uv->x = fraction;
        currentVertex.uv->y = climberRopePos / asset->textureLength;
        currentVertex.Next();

        *currentVertex.pos = endPos;
        currentVertex.pos->AddScale(orientation.at, sinRadius);
        currentVertex.pos->AddScale(orientation.right, cosRadius);
        *currentVertex.color = g_WHITE;
        currentVertex.uv->x = fraction;
        currentVertex.uv->y = GetLength() / asset->textureLength;
        currentVertex.Next();
    }

    xIMRender(lock, NULL, 0);
    xIMUnlock(lock);
}

void zContextObjectClimbableRope::RenderAll()
{
    U32 count = globals.sceneCur->baseCount[eBaseTypeClimbableRope];
    zContextObjectClimbableRope* ropeList = (zContextObjectClimbableRope*)globals.sceneCur->baseList[eBaseTypeClimbableRope];
    bool* rendered = (bool*)xMEMPUSHTEMP_L(count, 0, 371);
    memset(rendered, 0, count);

    for (U32 i = 0; i < count; i++) {
        if (rendered[i]) {
            continue;
        }

        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, ropeList[i].raster);
        ropeList[i].Render();
        rendered[i] = true;

        for (U32 j = i + 1; j < count; j++) {
            if (ropeList[j].raster == ropeList[i].raster) {
                ropeList[j].Render();
                rendered[j] = true;
            }
        }
    }

    xMEMPOPTEMP(rendered);
}

zContextObjectClimbableRope::zContextObjectClimbableRope(Asset* theAsset)
{
    asset = theAsset;
    asset->yaw = (PI / 180.0f) * asset->yaw;
    xMat3x3Rot(&orientation, &xVec3::m_UnitAxisY, asset->yaw);
    xBaseInit(this, asset);
}

void zContextObjectClimbableRope::Init(xBase& data, xDynAsset& asset, size_t asset_size)
{
    xDynAssetValidate_L(407, asset, asset_size, Asset, "Context Object:Climbable Rope");
    new (&data) zContextObjectClimbableRope((Asset*)&asset);
}

void zContextObjectClimbableRope::Setup()
{
    U32 size = 0;
    void* posAsset = xSTFindAsset(asset->mountObjectID, &size);
    if (size == sizeof(xVec3)) {
        attachEnt = false;
        pos = *(xVec3*)posAsset;
    }
    else if (((location_asset*)posAsset)->valid()) {
        attachEnt = false;
        pos = ((location_asset*)posAsset)->loc;
    } else {
        attachEnt = true;
        ent = (xEnt*)zSceneFindObject(asset->mountObjectID);
    }

    RwTexture* texture = NULL;
    // BUG: shadows the outer texture
    if (asset->textureID)
        RwTexture* texture = (RwTexture*)xSTFindAsset(asset->textureID, NULL);
    if (texture) {
        raster = RwTextureGetRaster(texture);
    }

    xBox box;
    box.upper.x = ROPE_RADIUS;
    box.upper.y = 0.0f;
    box.upper.z = ROPE_RADIUS;
    box.lower.x = -ROPE_RADIUS;
    box.lower.y = -asset->length;
    box.lower.z = -ROPE_RADIUS;
    collidables[0].SetupCollision(box);

    box.lower.y = 0.0f;
    collidables[1].SetupCollision(box);

    Reset();
}

const xVec3& zContextObjectClimbableRope::GetPos() const
{
    if (attachEnt) {
        return *xEntGetPos(ent);
    }

    return pos;
}

bool zContextObjectClimbableRope::CanMount(zCommonPlayer* player, MountData& mountData, F32& priority) const
{
    xVec3 playerPos;
    xMat4x3ToWorld(&playerPos, &player->frame->mat, &GRAB_POINT_UP);

    const xVec3& ropePos = GetPos();
    if (playerPos.y > Y_ABOVE + ropePos.y) {
        return false;
    }

    if (playerPos.y < ropePos.y - asset->length - Y_BELOW) {
        return false;
    }

    xVec3 dir;
    dir.Sub(ropePos, playerPos);
    dir.y = 0.0f;

    F32 length2 = dir.length2();
    if (!xfeq0(length2) && dir.dot(player->frame->mat.at) / xsqrt(length2) < DIR_COS) {
        return false;
    }

    F32 currPriority = GetPriority(length2);
    if (length2 < xsqr(MOUNT_RADIUS) && currPriority < priority) {
        priority = currPriority;
        return true;
    }

    return false;
}

bool zContextObjectClimbableRope::Mount(zCommonPlayer* player, MountData& mountData, F32 dt)
{
    bool match = MatchOrientation(player->frame, asset->yaw, dt);

    xVec3 playerPos;
    xMat4x3ToWorld(&playerPos, &player->frame->mat, &GRAB_POINT_UP);

    xDrawSetColor(g_PINK);
    xDrawSphere(&playerPos, 0.3f);
    const xVec3& ropePos = GetPos();
    xVec3& dpos = player->frame->dpos;

    xVec3 diff;
    diff.Sub(ropePos, playerPos);

    F32 minUpDpos = SPEED_Y_MIN * dt;
    if (diff.y - dpos.y > asset->length && dpos.y < minUpDpos) {
        dpos.y = MIN(minUpDpos, diff.y - asset->length);
    }

    diff.y = 0.0f;
    F32 diffXZLength2 = diff.length2();
    F32 dposXZLength2 = xsqr(dpos.x) + xsqr(dpos.z);
    F32 minTranslation2 = xsqr(SPEED_XZ_MIN * dt);
    dpos.x = 0.0f;
    dpos.z = 0.0f;

    if (!xfeq0(diffXZLength2)) {
        if (diffXZLength2 < MAX(minTranslation2, dposXZLength2)) {
            dpos.Add(diff);
        } else {
            dpos.AddScale(diff, xsqrt(MAX(minTranslation2, dposXZLength2) / diffXZLength2));
            return false;
        }
    }

    if (match) {
        climberHandPos.Add(playerPos, dpos);
        climberRopePos = climberHandPos.Distance(ropePos);
        climberEnt = player;
        return true;
    }

    return false;
}

void zContextObjectClimbableRope::Reset()
{
    climberRopePos = GetLength();
    climberHandPos = GetPos();
    climberHandPos.y -= GetLength();
    swingInput = 0.0f;
    swingAngle = 0.0f;
    swingAngleVel = 0.0f;
    climberEnt = NULL;
}

void zContextObjectClimbableRope::ClearCollisionFlags()
{
    for (S32 i = 0; i < 2; i++) {
        collidables[i].ClearFlags();
    }
}

void zContextObjectClimbableRope::RestoreCollisionFlags()
{
    for (S32 i = 0; i < 2; i++) {
        collidables[i].RestoreFlags();
    }
}
