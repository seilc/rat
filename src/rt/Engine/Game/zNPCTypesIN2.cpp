#include "xCommon.h"
#include "zNPCTypesIN2.h"

#include "xBase.h"
#include "xEntMotion.h"
#include "xPtankPool.h"
#include "zNPCTypes.h"

const zNPCTypeInfoIN2* zNPCTypesGetInfo()
{
    static const zNPCTypeInfoIN2 info[] = {
        { NPC_TYPE_THIEF, NULL, NULL, NULL, NULL, NULL },
        { NPC_TYPE_CHEF, NULL, NULL, NULL, NULL, NULL },
        {}
    };

    return info;
}
