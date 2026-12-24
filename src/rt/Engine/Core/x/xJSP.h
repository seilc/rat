#ifndef XJSP_H
#define XJSP_H

#include "xClumpColl.h"
#include "xColor.h"
#include "xVec3.h"

#define XJSP_MAX_NODE_LIGHTS 8 // GUESSED NAME

// xJSPNodeInfo::nodeFlags
// GUESSED NAMES
#define k_XJSPNODEINFO_DECAL 0x2
#define k_XJSPNODEINFO_DOUBLE_SIDED 0x4

struct xJSPNodeInfo
{
    S32 originalMatIndex;
    U16 nodeFlags;
    S16 sortOrder;
};

struct xJSPNodeTreeBranch
{
    U16 leftNode;
    U16 rightNode;
    U8 leftType;
    U8 rightType;
    U16 coord;
    F32 leftValue;
    F32 rightValue;
};

struct xJSPNodeTreeLeaf
{
    S32 nodeIndex;
    S32 leafCount;
    RwBBox box;
};

struct xJSPNodeTree
{
    S32 numBranchNodes;
    xJSPNodeTreeBranch* branchNodes;
    S32 numLeafNodes;
    xJSPNodeTreeLeaf* leafNodes;
};

struct xJSPMiniLightTie
{
    RwLLLink lightInWorldSector;
    RpLight* light;
};

struct xJSPNodeLight
{
    RpAtomic* atomic;
    S32 lightCount;
    RpTie dummyTie;
    RpWorldSector dummySector;
    xJSPMiniLightTie dummyLightTie[XJSP_MAX_NODE_LIGHTS];
};

struct xJSPHeader
{
    char idtag[4];
    U32 version;
    U32 jspNodeCount;
    RpClump* clump;
    xClumpCollBSPTree* colltree;
    xJSPNodeInfo* jspNodeList;
    U32 stripVecCount;
    RwV3d* stripVecList;
    U16 vertDataFlags;
    U16 vertDataStride;
    xJSPNodeTree* nodetree;
    xJSPNodeLight* nodelight;
};

typedef S32(*xJSPLeafNodeCallback)(xJSPHeader*, xJSPNodeTreeLeaf*, RwBBox*, void*); // GUESSED NAME

xJSPHeader* xJSP_StreamRead(RwStream* stream, U32); // UNUSED
U32 get_matid(const xJSPHeader* jsp, U32 old_mat_id, U32 jspAssetID);
void xJSP_MultiStreamRead(void* data, U32 size, xJSPHeader** jsp, U32 assetID);
void xJSP_Destroy(xJSPHeader* jsp);
xJSPNodeTree* xJSPNodeTreeBuild(xJSPHeader* jsp);
xJSPHeader* xJSP_ForAllBoxLeafNodeIntersections(xJSPHeader* hdr, RwBBox* box, xJSPLeafNodeCallback callBack, void* data);
void xJSP_RemoveLocalLight(xJSPHeader* jsp, RpLight* light); // UNUSED
void xJSP_ApplyLocalLight(xJSPHeader* jsp, RpLight* light);
void xJSP_ClearLocalLight(xJSPHeader* jsp);
xVec3* xJSP_GetTriangleVertData(xJSPHeader* jsp, xClumpCollBSPTriangle* tri, xColor* color, xVec3* normal, F32* uv); // UNUSED

#endif
