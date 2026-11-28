#ifndef ZFMV_H
#define ZFMV_H

#include "types.h"

enum eFMVFile
{
    eFMVFile_NoMovie,
    eFMVFile_HeavyIronLOGO,
    eFMVFile_PixarLOGO,
    eFMVFile_DisneyLOGO,
    eFMVFile_THQLOGO = 5,
    eFMVFile_D3,
    eFMVFile_PROMO1,
    eFMVFile_PROMO2,
    eFMVFile_PROMO3,
    eFMVFile_AttractMode1,
    eFMVFile_AttractMode2,
    eFMVFile_AttractMode3,
    eFMVFile_AttractMode4,
    eFMVFile_AttractMode5,
    eFMVFile_Title,
    eFMVFile_Intro,
    eFMVFile_IntroText,
    eFMVFile_ut_o = 51,
    eFMVFile_dd_o,
    eFMVFile_dd_e,
    eFMVFile_b1_o,
    eFMVFile_b1_e,
    eFMVFile_mm_e,
    eFMVFile_rf_o,
    eFMVFile_b2_o,
    eFMVFile_b2_e,
    eFMVFile_uw_o,
    eFMVFile_dg_o,
    eFMVFile_uw_e,
    eFMVFile_cc_o,
    eFMVFile_cc_e,
    eFMVFile_b3_o,
    eFMVFile_b3_e,
    eFMVFile_bb_e,
    eFMVFile_ut_e,
    eFMVFile_ChunkBot = 151,
    eFMVFile_TrenchBot,
    eFMVFile_GrubBot,
    eFMVFile_DrillBot,
    eFMVFile_Excavator,
    eFMVFile_WarkerBot,
    eFMVFile_Bonus1 = 201,
    eFMVFile_Bonus2,
    eFMVFile_Bonus3,
    eFMVFile_Bonus4,
    eFMVFile_Bonus5,
    eFMVFile_Bonus6,
    eFMVFile_Bonus7,
    eFMVFile_Bonus8,
    eFMVFile_Bonus9,
    eFMVFile_Bonus10,
    eFMVFile_Bonus11,
    eFMVFile_Bonus12,
    eFMVFileCount
};

struct zFMVFile
{
    eFMVFile fmvCode;
    const char* fileName;
    U32 subtitleID;
};

static const zFMVFile zFMVFileTable[] = {
    { eFMVFile_NoMovie, "", 0 },
    { eFMVFile_HeavyIronLOGO, "FMV\\V1", 0 },
    { eFMVFile_PixarLOGO, "FMV\\V2", 0 },
    { eFMVFile_DisneyLOGO, "FMV\\V3", 0 },
    { eFMVFile_THQLOGO, "FMV\\V5", 0 },
    { eFMVFile_D3, "FMV\\V6", 0 },
    { eFMVFile_PROMO1, "FMV\\V7", 0 },
    { eFMVFile_PROMO2, "FMV\\V8", 0 },
    { eFMVFile_PROMO3, "FMV\\V9", 0 },
    { eFMVFile_AttractMode1, "FMV\\V10", 0 },
    { eFMVFile_AttractMode2, "FMV\\Attract2", 0 },
    { eFMVFile_AttractMode3, "FMV\\Attract3", 0 },
    { eFMVFile_AttractMode4, "FMV\\Attract4", 0 },
    { eFMVFile_AttractMode5, "FMV\\Attract5", 0 },
    { eFMVFile_Title, "FMV\\Title", 0 },
    { eFMVFile_Intro, "FMV\\V16", 0 },
    { eFMVFile_IntroText, "FMV\\V17", 0 },
    { eFMVFile_ut_o, "FMV\\ut_o", 0 },
    { eFMVFile_dd_o, "FMV\\dd_o", 0 },
    { eFMVFile_dd_e, "FMV\\dd_e", 0 },
    { eFMVFile_b1_o, "FMV\\b1_o", 0 },
    { eFMVFile_b1_e, "FMV\\b1_e", 0 },
    { eFMVFile_mm_e, "FMV\\mm_e", 0 },
    { eFMVFile_rf_o, "FMV\\rf_o", 0 },
    { eFMVFile_b2_o, "FMV\\b2_o", 0 },
    { eFMVFile_b2_e, "FMV\\b2_e", 0 },
    { eFMVFile_uw_o, "FMV\\uw_o", 0 },
    { eFMVFile_dg_o, "FMV\\dg_o", 0 },
    { eFMVFile_uw_e, "FMV\\uw_e", 0 },
    { eFMVFile_cc_o, "FMV\\cc_o", 0 },
    { eFMVFile_cc_e, "FMV\\cc_e", 0 },
    { eFMVFile_b3_o, "FMV\\b3_o", 0 },
    { eFMVFile_b3_e, "FMV\\b3_e", 0 },
    { eFMVFile_bb_e, "FMV\\bb_e", 0 },
    { eFMVFile_ut_e, "FMV\\ut_e", 0 },
    { eFMVFile_ChunkBot, "FMV\\Chunk", 0 },
    { eFMVFile_TrenchBot, "FMV\\Trench", 0 },
    { eFMVFile_GrubBot, "FMV\\Grub", 0 },
    { eFMVFile_DrillBot, "FMV\\Drill", 0 },
    { eFMVFile_Excavator, "FMV\\Excav", 0 },
    { eFMVFile_WarkerBot, "FMV\\Warker", 0 },
    { eFMVFile_Bonus1, "FMV\\Promo4", 0 },
    { eFMVFile_Bonus2, "FMV\\Reward", 0 },
    { eFMVFile_Bonus3, "FMV\\Promo5", 0 },
    { eFMVFile_Bonus4, "FMV\\Promo6", 0 },
    { eFMVFile_Bonus5, "FMV\\Promo7", 0 },
    { eFMVFile_Bonus6, "FMV\\Promo8", 0 },
    { eFMVFile_Bonus7, "FMV\\Promo9", 0 },
    { eFMVFile_Bonus8, "FMV\\Promo10", 0 },
    { eFMVFile_Bonus9, "FMV\\Promo11", 0 },
    { eFMVFile_Bonus10, "FMV\\Promo12", 0 },
    { eFMVFile_Bonus11, "FMV\\Promo13", 0 },
    { eFMVFile_Bonus12, "FMV\\Promo14", 0 }
};

const zFMVFile* zFMVFileGetFile(eFMVFile fmvId);
const char* zFMVFileGetName(eFMVFile fmvId);
U32 zFMVPlay(const char* name, U32 buttons, F32 time, U32 uSubtitlesAID = 0, bool skippable = true,
             bool lockController = false, bool displayDemoBlink = false);

#endif
