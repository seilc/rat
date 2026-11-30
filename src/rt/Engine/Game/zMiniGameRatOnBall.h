#ifndef ZMINIGAMERATONBALL_H
#define ZMINIGAMERATONBALL_H

#include "zMiniGameBase.h"

class zMiniGameRatOnBall : public zMiniGameBase
{
public:
    static void CreatePlayers(xDynAsset*);
    F32 GetArenaRadius();
    F32 GetArenaBufferRadius();
};

#endif
