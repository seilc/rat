#ifndef ZCOMPCOMBAT_H
#define ZCOMPCOMBAT_H

#include "zCombat.h"
#include "zCompParameters.h"
#include "zICompCombat.h"

class zCompCombatParams : public zCompParameters
{
public:
    zCompCombatParams() { SetDefaults(); }

    S32 hitPoints;
    xHierarchyBoundInitData* hierarchy;
    F32 masterRadius;
    zCombatAttack* attackTableStates;
    U16 stateCount;

    virtual void SetDefaults()
    {
        hitPoints = 100;
        hierarchy = NULL;
        masterRadius = 0.0f;
        attackTableStates = NULL;
        stateCount = 0;
    }
};

class zCompCombat : public zICompCombat
{
public:
    virtual S32 Initialize();
    virtual void Attached();
    virtual void Detached();
#if RT_FIRST_PLAYABLE
    virtual void Reset() {}
#endif
    virtual void AllAttached();
    virtual void SetParameters(const zCompParameters* parameters) { this->parameters = (const zCompCombatParams*)parameters; }
    virtual void Update(xScene*, F32) {}
    virtual void PreUpdate(xScene*, F32) {}
    virtual void PostUpdate(xScene*, F32 dt);
    virtual void DebugRender() {}
    virtual bool SystemEvent(xBase*, xBase*, U32, const F32*, xBase*, U32) { return false; }

#if (DEBUG || RELEASE) && !RT_FIRST_PLAYABLE
    static void AddStaticTweaks() {}
#endif
    bool InAttackRange(const xVec3&, U16); // UNUSED

private:
    inline const zCompCombatParams* Params(); // UNUSED

    const zCompCombatParams* parameters;
    zCombat combatData;
};

#endif
