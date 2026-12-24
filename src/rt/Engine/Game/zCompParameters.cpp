#include "xCommon.h"
#include "zCompParameters.h"

#include "xDebugTweak.h"

void zCompParameters::AddTweak(const char* parentName, const char* groupName, const char* name, F32* v, F32 vmin, F32 vmax)
{
    char buffer[256];
    sprintf(buffer, "%s|%s|%s", parentName, groupName, name);
    xTWEAK(buffer, v, vmin, vmax, NULL, NULL, DTF_BUFFER);
}

void zCompParameters::AddTweak(const char* parentName, const char* groupName, const char* name, bool* v)
{
    char buffer[256];
    sprintf(buffer, "%s|%s|%s", parentName, groupName, name);
    xTWEAK_BOOL(buffer, v, NULL, NULL, DTF_BUFFER);
}
