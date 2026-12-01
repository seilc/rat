#ifndef ZCOMPLOGICSWARMMEMBER_H
#define ZCOMPLOGICSWARMMEMBER_H

#include "zICompLogic.h"

class zCompLogicSwarmMember : public zICompLogic
{
public:
    zCompLogicSwarmMember() {}

    virtual void Attached() {}
    virtual void AllAttached() {}
    virtual void Detached() {}
#if RT_FIRST_PLAYABLE
    virtual void Reset() {}
#endif
    virtual void Update(xScene*, F32 dt);

#if (DEBUG || RELEASE) && !RT_FIRST_PLAYABLE
    static void AddStaticTweaks() {}
#endif
};

#endif
