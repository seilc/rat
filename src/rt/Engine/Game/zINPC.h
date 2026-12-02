#ifndef ZINPC_H
#define ZINPC_H

#include "xBase.h"
#include "xEnt.h"
#include "zBase.h"
#include "zICompLogic.h"
#include "zICompNPCEntity.h"
#include "zNPCBase.h"

class zINPC
{
public:
    static bool IsNPCBase(xBase* base) { return base->baseType == eBaseTypeNPC; }

    static xEnt* GetNPCEnt(zNPCBase* base)
    {
#if DEBUG
        xASSERT_FMT_L(53, base->baseType == eBaseTypeNPC, "This function accepts a NPCBase");
#endif
        return base->GetEntityComponent();
    }

    static zICompLogic* GetNPCLogic(zNPCBase* base)
    {
#if DEBUG
        xASSERT_FMT_L(54, base->baseType == eBaseTypeNPC, "This function accepts a NPCBase");
#endif
        return base->GetLogicComponent();
    }

    static bool IsSpringboardNPC(zNPCBase* base)
    {
#if DEBUG
        xASSERT_FMT_L(56, base->baseType == eBaseTypeNPC, "This function accepts a NPCBase");
#endif
        return base->GetNPCType() == eNPCType_SpringBoard;
    }

    static bool IsNPCActive(zNPCBase* base)
    {
#if DEBUG
        xASSERT_FMT_L(57, base->baseType == eBaseTypeNPC, "This function accepts a NPCBase");
#endif
        return true;
    }

    static inline eNPCType GetNPCType(zNPCBase* base);

    static bool IsNPCEntity(xBase* base) { return base->baseType == eBaseTypeNPCEntity; }
    static bool IsInteractingNPC(xEnt* ent) { return IsNPCEntity(ent) && GetNPCType(ent) == eNPCType_SpringBoard; }

    static eNPCType GetNPCType(xEnt* ent)
    {
#if DEBUG
        xASSERT_FMT_L(65, ent->baseType == eBaseTypeNPCEntity, "This function accepts a NPCEntity");
#endif
        return ((zICompNPCEntity*)ent)->GetNPCType();
    }

    static zNPCBase* GetNPCBase(xEnt* ent)
    {
#if DEBUG
        xASSERT_FMT_L(66, ent->baseType == eBaseTypeNPCEntity, "This function accepts a NPCEntity");
#endif
        return ((zICompNPCEntity*)ent)->owner;
    }

    static zICompLogic* GetNPCLogic(xEnt* ent)
    {
#if DEBUG
        xASSERT_FMT_L(67, ent->baseType == eBaseTypeNPCEntity, "This function accepts a NPCEntity");
#endif
        return GetNPCBase(ent)->GetLogicComponent();
    }

    static inline bool IsSpringboardNPC(xEnt* ent);
    static inline bool IsNPCActive(xEnt* ent);

    static bool PushOffPlayer(xEnt* ent)
    {
#if DEBUG
        xASSERT_FMT_L(73, ent->baseType == eBaseTypeNPCEntity, "This function accepts a NPCEntity");
#endif
        return GetNPCType(ent) != eNPCType_SpringBoard;
    }

    static void NPCGetsDamage(xEnt* npcEnt, const zCombatDamageInfo& damageInfo)
    {
#if DEBUG
        xASSERT_FMT_L(79, npcEnt->baseType == eBaseTypeNPCEntity, "This function accepts a NPCEntity");
#endif
        GetNPCLogic(npcEnt)->NPCGetsDamage(damageInfo);
    }

    static void NPCGivesDamage(xEnt* npcEnt, xEnt* toEnt, const zCombatDamageInfo& damageInfo)
    {
#if DEBUG
        xASSERT_FMT_L(81, npcEnt->baseType == eBaseTypeNPCEntity, "This function accepts a NPCEntity");
#endif
        GetNPCLogic(npcEnt)->NPCGivesDamage(toEnt, damageInfo);
    }
};

#endif
