#ifndef ZICOMPONENT_H
#define ZICOMPONENT_H

#include "zCompParameters.h"

struct xBase;
struct xScene;

template <class T>
class zIComponent
{
public:
    T* owner;

    T* GetOwner() { xASSERT_L(37, owner); return owner; }

    virtual S32 Initialize() { return 0; }
    virtual void Attached() = 0;
    virtual void Detached() = 0;
#if RT_FIRST_PLAYABLE
    virtual void Reset() = 0;
#endif
    virtual void AllAttached() = 0;
    virtual void SetParameters(const zCompParameters* parameters) {}
    virtual void Update(xScene* xscn, F32 dt) = 0;
    virtual void PreUpdate(xScene* xscn, F32 dt) {}
    virtual void PostUpdate(xScene* xscn, F32 dt) {}
    virtual void DebugRender() {}
    virtual bool SystemEvent(xBase* from, xBase* to, U32 to_event, const F32* to_param, xBase* to_param_widget, U32 to_param_widget_id) { return false; }

    void Attach(T* owner, zCompParameters* parameters)
    {
        xASSERT_L(RT_FIRST_PLAYABLE ? 72 : 70, !this->owner);
        if (!this->owner) {
            this->owner = owner;
            if (parameters) {
                SetParameters(parameters);
            }
            Attached();
        }
    }

    void Detach()
    {
        if (owner) {
            Detached();
            owner = NULL;
        }
    }
};

#endif
