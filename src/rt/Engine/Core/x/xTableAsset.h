#ifndef XTABLEASSET_H
#define XTABLEASSET_H

#include "xBaseAsset.h"
#include "xstransvc.h"

struct xTableAsset : xBaseAsset
{
    U32 version;
    U32 numRows;
};

// GUESSED NAME
#define xTableAssetValidate_L(line, asset, asset_size, T, entry_type, type_name)                  \
do {                                                                                              \
    xASSERT_FMT_L((line), (asset).version == T::VERSION,                                          \
               "%s %s - Wrong version: %d (expected %d).  Get latest and repack.",                \
               type_name,                                                                         \
               xSTAssetName((void*)&(asset)),                                                     \
               (asset).version,                                                                   \
               T::VERSION);                                                                       \
    size_t expected_asset_size = sizeof(T) + (asset).numRows * sizeof(entry_type) +               \
                                 (asset).linkCount * sizeof(xLinkAsset);                          \
    xASSERT_FMT_L((line), (asset_size) == expected_asset_size,                                    \
               "%s %s - Wrong asset size: %d (expected %d).  Get latest and repack.",             \
               type_name,                                                                         \
               xSTAssetName((void*)&(asset)),                                                     \
               asset_size,                                                                        \
               expected_asset_size);                                                              \
} while (0)

// GUESSED NAME
#define xTableAssetValidate(asset, asset_size, T, entry_type, type_name)                          \
    xTableAssetValidate_L(__LINE__, asset, asset_size, T, entry_type, type_name)

#endif
