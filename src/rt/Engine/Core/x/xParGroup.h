#ifndef XPARGROUP_H
#define XPARGROUP_H

#include "xPar.h"

struct xParGroup;
typedef void(*xParGroupRenderFunction)(void* data, xParGroup* ps); // GUESSED NAME

struct xParCmdTex;

// xParGroup::m_flags
// GUESSED NAMES
#define k_XPARGROUP_SHARED_PARS 0x2
#define k_XPARGROUP_NO_AGING 0x4
#define k_XPARGROUP_NO_BACK2LIFE 0x8
#define k_XPARGROUP_NO_STEALING 0x10

struct xParGroup
{
    xPar* m_root;
    xPar* m_dead;
    S32 m_num_of_particles;
    U8 m_alive;
    U8 m_killWhenDead;
    U8 m_active;
    U8 m_visible;
    U8 m_culled;
    U8 m_priority;
    U8 m_flags;
    U8 m_regidx;
    xParGroup* m_next;
    xParGroup* m_prev;
    xParGroupRenderFunction draw;
    xParCmdTex* m_cmdTex;
};

void xParGroupInit(xParGroup* ps);
void xParGroupSetAging(xParGroup* ps, S32 age);
void xParGroupSetBack2Life(xParGroup* ps, S32 b2l);
void xParGroupSetStealing(xParGroup* ps, S32 stealing); // UNUSED
void xParGroupSetVisibility(xParGroup* ps, S32 vis);
void xParGroupSetPriority(xParGroup* ps, U8 val);
void xParGroupRegister(xParGroup* ps);
void xParGroupUnregister(xParGroup* ps);
void xParGroupDispose(xParGroup* ps); // UNUSED
void xParGroupSetVisible(xParGroup* ps, U32 isVisible); // UNUSED
void xParGroupSetActive(xParGroup* ps, U32 isActive);
void xParGroupSetCulled(xParGroup* ps, U32 isCulled); // UNUSED
S32 xParGroupGetNumDeadPars(xParGroup* ps); // UNUSED
S32 xParGroupGetNumPars(xParGroup* ps); // UNUSED
U32 xParGroupIsAlive(xParGroup* ps); // UNUSED
void xParGroupKillAllParticles(xParGroup* ps);
void xParGroupAnimate(xParGroup* ps, F32 dt);
void xParGroupSetSortDistance(F32 sortDistance, U32 sortID);
void xParGroupAddParP(xParGroup* ps, xPar* p);
xPar* xParGroupAddPar(xParGroup* ps);
void xParGroupKillPar(xParGroup* ps, xPar* p);
void xParGroupAddParToDeadList(xParGroup* ps, xPar* p);
void xParGroupAllocPars(xParGroup* ps, S32 numPars); // UNUSED

#endif
