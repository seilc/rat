#ifndef RPPLUGIN_H
#define RPPLUGIN_H

#include "rwcore.h"

#define rwPLUGIN_ID 0x195
#define rwPLUGIN_ERRFUNC _rwdb_CriterionQuat

#ifdef __cplusplus
extern "C" {
#endif

#ifdef RWDEBUG
RwChar* _rwdb_CriterionQuat(RwInt32 code, ...);
#endif

#ifdef __cplusplus
}
#endif

#endif
