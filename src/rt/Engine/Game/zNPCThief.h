#ifndef ZNPCTHIEF_H
#define ZNPCTHIEF_H

#include "zNPCBase.h"

struct xAnimTable;

class zNPCThief : public zNPCBase
{
public:
#if (DEBUG || RELEASE) && !RT_FIRST_PLAYABLE
    static void AddTweaks(const char* branchString);
#endif
    static void CreateAnimTable(xAnimTable* table);
    static void InitCombatDamage();

    virtual bool Activate();
#if !RT_FIRST_PLAYABLE
    virtual void Deactivate();
#endif
    virtual void Update(xScene* xscn, F32 dt);
    virtual void Render();
};

#endif
