#include "xCommon.h"
#include "xCounter.h"

#include "containers.h"
#include "xEnt.h"
#include "xPtankPool.h"
#include "xserializer.h"
#include "zEvent.h"
#include "zScene.h"
#include "zUICustomLevelManager.h"

namespace {

#if DEBUG || RELEASE
const char* get_asset_name(xCounterAsset* asset)
{
    const char* name = xSTAssetName(asset);
    if (name && *name != '\0') return name;

    static char buffer[16];
    sprintf(buffer, "0x%08X", asset->id);
    return buffer;
}

void on_update_counter_tweak(const tweak_info& info)
{
    xCounter& c = *(xCounter*)info.context;
    const char* msg_st = NULL;
    if (c.state == k_XCOUNTER_STATE_IDLE) msg_st = "Idle";
    else if (c.state == k_XCOUNTER_STATE_EXPIRED) msg_st = "{r=1}Expired{~:r}";
    else msg_st = "???";
    sprintf(c.stats, "{f=2}{w*.5}{h*.5}%d/%d %s %s", c.count, c.asset->count, msg_st,
            xBaseIsEnabled(&c) ? "Enabled" : "{r=1}Disabled{~:r}");
}

void add_tweaks(xCounter& counter)
{
    char prefix[128];
    sprintf(prefix, "Widgets|Counters|%s", get_asset_name(counter.asset));
    static tweak_callback cb_update = tweak_callback::create_update(on_update_counter_tweak);
    counter.stats[0] = '\0';
    xTWEAK_MESSAGE(prefix, counter.stats, &cb_update, &counter, DTF_READ_ONLY | DTF_BUFFER);
}
#else
void add_tweaks(xCounter& counter)
{
}
#endif

}

void xCounterInit()
{
    xTWEAK_REMOVE("Widgets|Counters");
}

void xCounterInit(void* b, void* asset)
{
    xCounterInit((xBase*)b, (xCounterAsset*)asset);
}

void xCounterInit(xBase* b, xCounterAsset* asset)
{
    xCounter* t = (xCounter*)b;

    xBaseInit(b, asset);

    t->eventFunc = xCounterEventCB;
    t->asset = asset;

    if (t->linkCount)
        t->link = (xLinkAsset*)((U8*)t->asset + sizeof(xCounterAsset));
    else
        t->link = NULL;

    t->state = k_XCOUNTER_STATE_IDLE;
    t->count = asset->count;

    add_tweaks(*t);
}

void xCounterReset(xBase* b)
{
    xCounter* t = (xCounter*)b;

    xVALIDATE_L(131, t);
    xVALIDATE_L(132, t->asset);

    xBaseInit(t, t->asset);

    if (t->linkCount) {
        t->link = (xLinkAsset*)((U8*)t->asset + sizeof(xCounterAsset));
    } else {
        t->link = NULL;
    }

    t->count = t->asset->count;
    t->state = k_XCOUNTER_STATE_IDLE;
}

void xCounterSave(xCounter* ent, xSerial* s)
{
    xBaseSave(ent, s);

    xASSERT_L(162, ent);
    xASSERT_L(163, s);

    s->Write(ent->state);
    s->Write(ent->count);
}

void xCounterLoad(xCounter* ent, xSerial* s)
{
    xBaseLoad(ent, s);

    xASSERT_L(184, ent);
    xASSERT_L(185, s);

    s->Read(&ent->state);
    s->Read(&ent->count);
}

void xCounterEventCB(xBase*, xBase* to, U32 toEvent, const F32* toParam, xBase* toParamWidget, U32)
{
    xCounter* t = (xCounter*)to;

    xASSERT_L(208, to);
    xASSERT_L(209, to->baseType == eBaseTypeCounter);

    switch (toEvent) {
    case eEventDecrement:
        t->count--;
        if (t->count <= 0) {
            zEntEvent(t, t, eEventExpired);
        }
        else if (t->count > 0 && t->count <= 20) {
            zEntEvent(t, t, eEventCount1 + (U32)(t->count - 1));
        }
        break;
    case eEventIncrement:
        t->count++;
        if (t->count <= 0) {
            zEntEvent(t, t, eEventExpired);
        }
        else if (t->count > 0 && t->count <= 20) {
            zEntEvent(t, t, eEventCount1 + (U32)(t->count - 1));
        }
        break;
    case eEventReset:
    case eEventDebugReset:
        t->state = k_XCOUNTER_STATE_IDLE;
        xASSERT_L(256, t->asset);
        t->count = t->asset->count;
        break;
    case eEventExpired:
        t->count = 0;
        t->state = k_XCOUNTER_STATE_EXPIRED;
        break;
    case eEventSetCount:
        if (toParamWidget && toParamWidget->baseType == eBaseTypeCounter) {
            xCounter* paramCounter = (xCounter*)toParamWidget;
            t->count = paramCounter->count;
        } else
            t->count = toParam[0];
        break;
    case eEventSetCounterToCurrentLevel:
        t->count = zUIIncrediblesGetCurrentSceneNumber();
        break;
    case eEventSetCounterToLevelStatus:
    {
        U32 level = ((xCounter*)toParamWidget)->count;
        if (zUIIncrediblesSceneIsCompleted(level))
            t->count = 2;
        else if (zUIIncrediblesSceneIsUnlocked(level))
            t->count = 1;
        else
            t->count = 0;
        break;
    }
    default:
        if (toEvent >= eEventCount1 && toEvent <= eEventCount20) {
            t->count = toEvent - (eEventCount1 - 1);
        }
        else if (toEvent == eEventCount0) {
            t->count = 0;
        }
        break;
    }
    return;
}

// UNUSED (reconstruction)
void xCounterUpdate(xBase* to, xScene* sc, F32)
{
    xASSERT(to);
    xASSERT(sc);

    xCounter* t = (xCounter*)to;

#if DEBUG
    xASSERT(t->baseType == eBaseTypeCounter);
#endif
}

static xtextbox::tag_type xCounterTag = { { "Counter", 7 }, xCounterParseTag, NULL, NULL }; // UNUSED (code from TSSM GC)

// UNUSED (code from TSSM GC)
void xCounterStartup()
{
    xtextbox::register_tags(&xCounterTag, 1);
}

// UNUSED (code from TSSM GC)
void xCounterParseTag(xtextbox::jot& j, const xtextbox&, const xtextbox&, const xtextbox::split_tag& splitTag)
{
    j.reset_flags();
    j.flag.invisible = j.flag.ethereal = true;
    if (splitTag.action.size != 1 || splitTag.action.text[0] != ':' || !splitTag.value.size)
        return;

    char buffer[64];
    const char* c = splitTag.value.text;
    while (c <= splitTag.value.text + splitTag.value.size && c) {
        if (*c == '}') break;
        c++;
    }

    U32 size = c - splitTag.value.text;
    U32 id = xStrHash(splitTag.value.text, size);
    if (!id) return;
    xCounter* counter = (xCounter*)zSceneFindObject(id);
    if (!counter) return;
    xASSERT(counter->baseType == eBaseTypeCounter);

    j.flag.insert = j.flag.dynamic = true;
    sprintf(buffer, "%d", counter->count);
    char* text = (char*)j.context;
    sprintf(text, "%.*s", 31, buffer);
    j.context_size = 32;
}
