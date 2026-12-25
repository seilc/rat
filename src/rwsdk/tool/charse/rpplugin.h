#ifndef RPPLUGIN_H
#define RPPLUGIN_H

#include "rwcore.h"

#define rwPLUGIN_ID 0x180
#define rwPLUGIN_ERRFUNC _rwdb_CriterionCharset

#ifdef __cplusplus
extern "C" {
#endif

#ifdef RWDEBUG
RwChar* _rwdb_CriterionCharset(RwInt32 code, ...);
#endif

#ifdef __cplusplus
}
#endif

#endif
