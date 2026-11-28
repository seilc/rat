#include "xCommon.h"
#include "zEditorLink.h"

#include "containers.h"
#include "xDebug.h"
#include "xEnt.h"
#include "xFile.h"
#include "xString.h"
#include "xstransvc.h"
#include "xTRC.h"
#include "zPad.h"
#include "zPlayerContainer.h"

void zEditorLinkInit()
{
    xDebugModeAdd("DM_EDITORLINK", zEditorLinkInitCB);
}

void zEditorLinkRefresh()
{
    xFile file;
    char asset_name[256];
    iFileOpen("UPDATED.TXT", IFILE_READ | IFILE_WRITE, &file);

    U32 asset_size = iFileGetSize(&file);
    if (asset_size != 0) {
        iFileRead(&file, asset_name, asset_size);
        iFileClose(&file);

        asset_name[asset_size] = '\0';

        U32 asset_id = xStrHash(asset_name);
        U32 asset_size;
        U32* ingame_asset = (U32*)xSTFindAsset(asset_id, &asset_size);

        char asset_filename[256];
        sprintf(asset_filename, "%d.ASS", asset_id);
        iFileLoad(asset_filename, ingame_asset, &asset_size, 0);
    } else {
        iFileClose(&file);
    }
}

void zEditorLinkInitCB()
{
    xprintf("Hit X to refresh data\n");
    
    if (zPad::GetDebugPad()->Pressed(k_XPAD_A)) {
        zEditorLinkRefresh();
    }
}

void zEditorLinkUpdate()
{
    S32 i = -1;
    xTRCPadGetPadPort(i, TRC_PadActive);

    if ((mPad[i].on & (k_XPAD_L1 | k_XPAD_L2 | k_XPAD_L3 | k_XPAD_R1 | k_XPAD_R2 | k_XPAD_R3)) ==
        (k_XPAD_L1 | k_XPAD_L2 | k_XPAD_L3 | k_XPAD_R1 | k_XPAD_R2 | k_XPAD_R3)) {
        zEditorLinkRefresh();
    }
}
