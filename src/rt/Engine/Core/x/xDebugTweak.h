#ifndef XDEBUGTWEAK_H
#define XDEBUGTWEAK_H

#include "xString.h"

struct tweak_info;
typedef struct xColor_tag xColor;

struct tweak_callback
{
    // GUESSED NAMES
    typedef void(*event_callback)(const tweak_info&);
    typedef void(*convert_callback)(const tweak_info&, void*);

    event_callback on_change;
    event_callback on_select;
    event_callback on_unselect;
    event_callback on_start_edit;
    event_callback on_stop_edit;
    event_callback on_expand;
    event_callback on_collapse;
    event_callback on_update;
    convert_callback convert_mem_to_tweak;
    convert_callback convert_tweak_to_mem;

    static tweak_callback create(event_callback on_change, event_callback on_select = NULL, event_callback on_unselect = NULL, event_callback on_start_edit = NULL, event_callback on_stop_edit = NULL, event_callback on_expand = NULL, event_callback on_collapse = NULL, event_callback on_update = NULL, convert_callback convert_mem_to_tweak = NULL, convert_callback convert_tweak_to_mem = NULL)
    {
        tweak_callback cb = { on_change, on_select, on_unselect, on_start_edit, on_stop_edit,
                              on_expand, on_collapse, on_update,
                              convert_mem_to_tweak, convert_tweak_to_mem };
        return cb;
    }
    static tweak_callback create_change(event_callback on_change)
    { tweak_callback cb = { on_change, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL }; return cb; }

    static tweak_callback create_edit(event_callback on_start_edit, event_callback on_stop_edit)
    { tweak_callback cb = { NULL, NULL, NULL, on_start_edit, on_stop_edit, NULL, NULL, NULL, NULL, NULL }; return cb; }

    static tweak_callback create_expand(event_callback on_expand, event_callback on_collapse = NULL)
    { tweak_callback cb = { NULL, NULL, NULL, NULL, NULL, on_expand, on_collapse, NULL, NULL, NULL }; return cb; }

    static tweak_callback create_update(event_callback on_update)
    { tweak_callback cb = { NULL, NULL, NULL, NULL, NULL, NULL, NULL, on_update, NULL, NULL }; return cb; }

    static tweak_callback create_converter(convert_callback convert_mem_to_tweak, convert_callback convert_tweak_to_mem)
    { tweak_callback cb = { NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, convert_mem_to_tweak, convert_tweak_to_mem }; return cb; }
};

// tweak_info::flags
enum
{
    // GUESSED NAMES, except DTF_BUFFER
    DTF_READ_ONLY = 0x1,
    DTF_BUFFER = 0x2,
    DTF_NO_LOAD = 0x4,
    DTF_NO_SCALE_NAME = 0x8,
    DTF_NO_SCALE_VALUE = 0x10,
    DTF_CHECKED = 0x20,
    DTF_EXPANDED = 0x100,
    DTF_ERASED = 0x200,
    DTF_SELECTED = 0x400,
    DTF_CHANGED = 0x800
};

struct tweak_info
{
    substr name;
    void* value;
    const tweak_callback* cb;
    void* context;
    U8 type;
    U8 value_size;
    U16 flags;
    union
    {
        struct
        {
            S32 value_def;
            S32 value_min;
            S32 value_max;
        } int_context;
        struct
        {
            U32 value_def;
            U32 value_min;
            U32 value_max;
        } uint_context;
        struct
        {
            F32 value_def;
            F32 value_min;
            F32 value_max;
        } float_context;
        struct
        {
            bool value_def;
        } bool_context;
        struct
        {
            U32 value_def;
            U32 labels_size;
            const char** labels;
            void* values;
        } select_context;
        struct
        {
            U32 value_def;
            U32 mask;
        } flag_context;
        struct
        {
            U8 pad[16];
        } all_context;
    };
};

typedef bool(*xDebugRemoveTweaksCallback)(const tweak_info&, void*); // GUESSED NAME

#if DEBUG || RELEASE
void xDebugTweak_StaticReset();
void* xDebugTweak_StaticAlloc(U32 size);
tweak_callback* xDebugTweakChainCallbacks(const tweak_callback& cb1, const tweak_callback& cb2);
void debug_mode_tweak_begin();
void debug_mode_tweak_end();
void debug_mode_tweak();
void xDebugTweakSceneEnter(); // UNUSED
void xDebugTweakSceneExit(); // UNUSED
void xDebugTweakUpdate(F32 dt);
void xDebugTweakRender();
void xDebugTweakList(); // UNUSED
void xDebugResetTweaks();
tweak_info* xDebugGetTweak(const char* name);
tweak_info* xDebugGetTweak(const substr& name);
tweak_info* xDebugGetParentTweak(const tweak_info& info);
tweak_info* xDebugGetFirstChildTweak(const tweak_info& info); // UNUSED
tweak_info* xDebugGetNextSiblingTweak(const tweak_info& info); // UNUSED
void xDebugSelectTweak(const char* name);
void xDebugExpandTweak(const char* name);
void xDebugCollapseTweak(const char* name); // UNUSED
tweak_info* xDebugGetSelectedTweak();
bool xDebugTweakSelected(const char* name);
bool xDebugTweakExpanded(const char* name); // UNUSED

void xDebugAddTweak(const char* name, S32* v, S32 vmin, S32 vmax, const tweak_callback* cb, void* context, U32 flags);
void xDebugAddTweak(const char* name, S16* v, S16 vmin, S16 vmax, const tweak_callback* cb, void* context, U32 flags);
void xDebugAddTweak(const char* name, S8* v, S8 vmin, S8 vmax, const tweak_callback* cb, void* context, U32 flags);
void xDebugAddTweak(const char* name, U32* v, U32 vmin, U32 vmax, const tweak_callback* cb, void* context, U32 flags);
void xDebugAddTweak(const char* name, U16* v, U16 vmin, U16 vmax, const tweak_callback* cb, void* context, U32 flags);
void xDebugAddTweak(const char* name, U8* v, U8 vmin, U8 vmax, const tweak_callback* cb, void* context, U32 flags);
void xDebugAddTweak(const char* name, F32* v, F32 vmin, F32 vmax, const tweak_callback* cb, void* context, U32 flags);
void xDebugAddTweak(const char* name, size_t* v, size_t vmin, size_t vmax, const tweak_callback* cb, void* context, U32 flags);
void xDebugAddSelectTweak(const char* name, S32* v, const char** labels, const S32* values, U32 labels_size, const tweak_callback* cb, void* context, U32 flags);
void xDebugAddSelectTweak(const char* name, S16* v, const char** labels, const S16* values, U32 labels_size, const tweak_callback* cb, void* context, U32 flags); // UNUSED
void xDebugAddSelectTweak(const char* name, S8* v, const char** labels, const S8* values, U32 labels_size, const tweak_callback* cb, void* context, U32 flags);
void xDebugAddSelectTweak(const char* name, U32* v, const char** labels, const U32* values, U32 labels_size, const tweak_callback* cb, void* context, U32 flags);
void xDebugAddSelectTweak(const char* name, U16* v, const char** labels, const U16* values, U32 labels_size, const tweak_callback* cb, void* context, U32 flags);
void xDebugAddSelectTweak(const char* name, U8* v, const char** labels, const U8* values, U32 labels_size, const tweak_callback* cb = NULL, void* context = NULL, U32 flags = DTF_BUFFER);
void xDebugAddSelectTweak(const char* name, F32* v, const char** labels, const F32* values, U32 labels_size, const tweak_callback* cb, void* context, U32 flags);
void xDebugAddFlagTweak(const char* name, U32* v, U32 mask, const tweak_callback* cb = NULL, void* context = NULL, U32 flags = DTF_BUFFER);
void xDebugAddFlagTweak(const char* name, U16* v, U16 mask, const tweak_callback* cb, void* context, U32 flags); // UNUSED
void xDebugAddFlagTweak(const char* name, U8* v, U8 mask, const tweak_callback* cb, void* context, U32 flags);
U32 xDebugCountChildTweaks(const tweak_info& info);
void xDebugAddTweak(const char* name, xVec3* v, const tweak_callback* cb, void* context, U32 flags);
void xDebugAddTweak(const char* name, xColor* v, const tweak_callback* cb, void* context, U32 flags);
void xDebugAddBranchTweak(const char* name, const tweak_callback* cb, void* context, U32 flags = DTF_BUFFER);
void xDebugAddTweak(const char* name, bool* v, const tweak_callback* cb, void* context, U32 flags);
void xDebugAddTweak(const char* name, const char* message, const tweak_callback* cb, void* context, U32 flags);

void _auto_tweak_branch(const char* prefix, const char* name, const tweak_callback* cb, void* context, U32 flags);
void _auto_tweak(const char* prefix, const char* name, S32* v, S32 vmin, S32 vmax, const tweak_callback* cb, void* context, U32 flags, bool process);
void _auto_tweak(const char* prefix, const char* name, S16* v, S16 vmin, S16 vmax, const tweak_callback* cb, void* context, U32 flags, bool process);
void _auto_tweak(const char* prefix, const char* name, S8* v, S8 vmin, S8 vmax, const tweak_callback* cb, void* context, U32 flags, bool process); // UNUSED
void _auto_tweak(const char* prefix, const char* name, U32* v, U32 vmin, U32 vmax, const tweak_callback* cb, void* context, U32 flags, bool process);
void _auto_tweak(const char* prefix, const char* name, U16* v, U16 vmin, U16 vmax, const tweak_callback* cb, void* context, U32 flags, bool process);
void _auto_tweak(const char* prefix, const char* name, U8* v, U8 vmin, U8 vmax, const tweak_callback* cb, void* context, U32 flags, bool process);
void _auto_tweak(const char* prefix, const char* name, F32* v, F32 vmin, F32 vmax, const tweak_callback* cb, void* context, U32 flags, bool process);
void _auto_tweak_select(const char* prefix, const char* name, U32* v, const char** labels, const U32* values, U32 labels_size, const tweak_callback* cb, void* context, U32 flags, bool process);
void _auto_tweak_select(const char* prefix, const char* name, U16* v, const char** labels, const U16* values, U32 labels_size, const tweak_callback* cb, void* context, U32 flags, bool process); // UNUSED
void _auto_tweak_select(const char* prefix, const char* name, U8* v, const char** labels, const U8* values, U32 labels_size, const tweak_callback* cb, void* context, U32 flags, bool process);
void _auto_tweak_select(const char* prefix, const char* name, S32* v, const char** labels, const S32* values, U32 labels_size, const tweak_callback* cb, void* context, U32 flags, bool process);
void _auto_tweak_select(const char* prefix, const char* name, S16* v, const char** labels, const S16* values, U32 labels_size, const tweak_callback* cb, void* context, U32 flags, bool process); // UNUSED
void _auto_tweak_select(const char* prefix, const char* name, S8* v, const char** labels, const S8* values, U32 labels_size, const tweak_callback* cb, void* context, U32 flags, bool process); // UNUSED
void _auto_tweak_select(const char* prefix, const char* name, F32* v, const char** labels, const F32* values, U32 labels_size, const tweak_callback* cb, void* context, U32 flags, bool process); // UNUSED
void _auto_tweak_flag(const char* prefix, const char* name, U32* v, U32 mask, const tweak_callback* cb, void* context, U32 flags);
void _auto_tweak_flag(const char* prefix, const char* name, U16* v, U16 mask, const tweak_callback* cb, void* context, U32 flags); // UNUSED
void _auto_tweak_flag(const char* prefix, const char* name, U8* v, U8 mask, const tweak_callback* cb, void* context, U32 flags);
void _auto_tweak(const char* prefix, const char* name, xVec3* v, const tweak_callback* cb, void* context, U32 flags, bool process);
void _auto_tweak(const char* prefix, const char* name, xColor* v, const tweak_callback* cb, void* context, U32 flags, bool process);
void _auto_tweak(const char* prefix, const char* name, bool* v, const tweak_callback* cb, void* context, U32 flags, bool process);
void _auto_tweak(const char* prefix, const char* name, const char* message, const tweak_callback* cb, void* context, U32 flags = 0, bool process = false);

void tweak_rtod(const tweak_info& info, void* value);
void tweak_dtor(const tweak_info& info, void* value);
void tweak_acos(const tweak_info& info, void* value);
void tweak_cos(const tweak_info& info, void* value);
void tweak_force_lt(const tweak_info& info);
void tweak_force_gt(const tweak_info& info);
void tweak_force_lteq(const tweak_info& info);
void tweak_force_gteq(const tweak_info& info);
void tweak_force_multiple(const tweak_info& info); // UNUSED

extern const tweak_callback cb_tweak_force_lt;
extern const tweak_callback cb_tweak_force_gt;
extern const tweak_callback cb_tweak_force_lteq;
extern const tweak_callback cb_tweak_force_gteq;
extern const tweak_callback cb_tweak_convert_degrees;
extern const tweak_callback cb_tweak_convert_cos;

#define MAX_TWEAK_BLEND_MODES 11 // GUESSED NAME

extern const char* tweak_blend_mode_labels[MAX_TWEAK_BLEND_MODES];
extern const U32 tweak_blend_mode_values[MAX_TWEAK_BLEND_MODES];

void xDebugRemoveTweak(const substr& name);
void xDebugRemoveTweaks(const substr& name, xDebugRemoveTweaksCallback cb, void* context);

inline void xDebugAddFlagTweak(const char* name, S32* v, S32 mask, const tweak_callback* cb, void* context, U32 flags)
{
    xDebugAddFlagTweak(name, (U32*)v, (U32)mask, cb, context, flags);
}

inline void xDebugRemoveTweak(const char* name)
{ xDebugRemoveTweak(substr::create(name, strlen(name))); }

inline void xDebugRemoveTweaks(const char* name, xDebugRemoveTweaksCallback cb = NULL, void* context = NULL)
{ xDebugRemoveTweaks(substr::create(name, strlen(name)), cb, context); }

inline void _auto_tweak_flag(const char* prefix, const char* name, S32* v, S32 mask, const tweak_callback* cb, void* context, U32 flags)
{ _auto_tweak_flag(prefix, name, (U32*)v, (U32)mask, cb, context, flags); }

template <class T, class T2>
inline void _t_auto_tweak(const char* prefix, const char* name, T* v, T2 vmin, T2 vmax, const tweak_callback* cb, void* context, U32 flags, bool process)
{ _auto_tweak(prefix, name, v, vmin, vmax, cb, context, flags, process); }

template <class T, class T2>
inline void _t_auto_tweak_select(const char* prefix, const char* name, T* v, const char** labels, const T* values, T2 labels_size, const tweak_callback* cb, void* context, U32 flags, bool process)
{ _auto_tweak_select(prefix, name, v, labels, values, labels_size, cb, context, flags, process); }

template <class T, class T2>
inline void _t_auto_tweak_flag(const char* prefix, const char* name, T* v, T2 mask, const tweak_callback* cb, void* context, U32 flags)
{ _auto_tweak_flag(prefix, name, v, mask, cb, context, flags); }

template <>
inline void _t_auto_tweak(const char* prefix, const char* name, bool* v, S32 vmin, S32 vmax, const tweak_callback* cb, void* context, U32 flags, bool process)
{ _auto_tweak(prefix, name, v, cb, context, flags, process); }

template <>
inline void _t_auto_tweak(const char* prefix, const char* name, xVec3* v, S32 vmin, S32 vmax, const tweak_callback* cb, void* context, U32 flags, bool process)
{ _auto_tweak(prefix, name, v, cb, context, flags, process); }

template <>
inline void _t_auto_tweak(const char* prefix, const char* name, xColor* v, S32 vmin, S32 vmax, const tweak_callback* cb, void* context, U32 flags, bool process)
{ _auto_tweak(prefix, name, v, cb, context, flags, process); }

// GUESSED NAMES
#define xTWEAK(name, v, vmin, vmax, cb, context, flags) xDebugAddTweak(name, v, vmin, vmax, cb, context, flags)
#define xTWEAK_SELECT(name, v, labels, values, labels_size, cb, context, flags) xDebugAddSelectTweak(name, v, labels, values, labels_size, cb, context, flags)
#define xTWEAK_FLAG(name, v, mask, cb, context, flags) xDebugAddFlagTweak(name, v, mask, cb, context, flags)
#define xTWEAK_BRANCH(name, cb, context, flags) xDebugAddBranchTweak(name, cb, context, flags)
#define xTWEAK_BOOL(name, v, cb, context, flags) xDebugAddTweak(name, v, cb, context, flags)
#define xTWEAK_VEC3(name, v, cb, context, flags) xDebugAddTweak(name, v, cb, context, flags)
#define xTWEAK_COLOR(name, v, cb, context, flags) xDebugAddTweak(name, v, cb, context, flags)
#define xTWEAK_MESSAGE(name, message, cb, context, flags) xDebugAddTweak(name, message, cb, context, flags)
#define xTWEAK_REMOVE(name) xDebugRemoveTweak(name)

// GUESSED NAMES
#define xAUTOTWEAK(prefix, name, v, vmin, vmax, cb, context, flags, process) _t_auto_tweak(prefix, name, v, vmin, vmax, cb, context, flags, process)
#define xAUTOTWEAK_BOOL(prefix, name, v, cb, context, flags, process) _t_auto_tweak(prefix, name, v, 0, 0, cb, context, flags, process)
#define xAUTOTWEAK_SELECT(prefix, name, v, labels, values, labels_size, cb, context, flags, process) _t_auto_tweak_select(prefix, name, v, labels, values, labels_size, cb, context, flags, process)
#define xAUTOTWEAK_FLAG(prefix, name, v, mask, cb, context, flags) _t_auto_tweak_flag(prefix, name, v, mask, cb, context, flags)
#define xAUTOTWEAK_MESSAGE(prefix, name, message, cb, context, flags, process) _auto_tweak(prefix, name, message, cb, context, flags, process)
#define xAUTOTWEAK_MEMBER(prefix, o, m, vmin, vmax, cb, context, flags, process) xAUTOTWEAK(prefix, _xSTR(o m), &o m, vmin, vmax, cb, context, flags, process)
#define xAUTOTWEAK_BOOL_MEMBER(prefix, o, m, cb, context, flags, process) xAUTOTWEAK_BOOL(prefix, _xSTR(o m), &o m, cb, context, flags, process)
#define xAUTOTWEAK_SELECT_MEMBER(prefix, o, m, labels, values, labels_size, cb, context, flags, process) xAUTOTWEAK_SELECT(prefix, _xSTR(o m), &o m, labels, values, labels_size, cb, context, flags, process)
#define xAUTOTWEAK_VAR(prefix, v, vmin, vmax, cb, context, flags, process) xAUTOTWEAK(prefix, #v, &v, vmin, vmax, cb, context, flags, process)
#define xAUTOTWEAK_BOOL_VAR(prefix, v, cb, context, flags, process) xAUTOTWEAK_BOOL(prefix, #v, &v, cb, context, flags, process)
#define xAUTOTWEAK_SELECT_VAR(prefix, v, labels, values, labels_size, cb, context, flags, process) xAUTOTWEAK_SELECT(prefix, #v, &v, labels, values, labels_size, cb, context, flags, process)

// GUESSED NAME
#define xTEMPTWEAKS_BEGIN(prefix_name)                                                            \
    static bool _temp_tweaks_registered = false;                                                  \
    if (!_temp_tweaks_registered) {                                                               \
        _temp_tweaks_registered = true;                                                           \
        const char* prefix_name = "Temp|";

#define xTEMPTWEAKS_END } // GUESSED NAME

#else
inline void xDebugAddTweak(const char*, const S32*, S32, S32, const tweak_callback*, void*, U32) {}
inline void xDebugAddTweak(const char*, const U32*, U32, U32, const tweak_callback*, void*, U32) {}
inline void xDebugAddTweak(const char*, const U8*, U8, U8, const tweak_callback*, void*, U32) {}
inline void xDebugAddTweak(const char*, const F32*, F32, F32, const tweak_callback*, void*, U32) {}
inline void xDebugAddBranchTweak(const char*, const tweak_callback*, void*, U32 = DTF_BUFFER) {}

inline void xDebugRemoveTweak(const char*) {}
inline void xDebugRemoveTweaks(const char*, xDebugRemoveTweaksCallback = NULL, void* = NULL) {}

inline void xDebugSelectTweak(const char*) {}

// GUESSED NAMES
#define xTWEAK(name, v, vmin, vmax, cb, context, flags) xDebugAddTweak(name, v, vmin, vmax, cb, context, flags)
#define xTWEAK_SELECT(name, v, labels, values, labels_size, cb, context, flags)
#define xTWEAK_FLAG(name, v, mask, cb, context, flags)
#define xTWEAK_BRANCH(name, cb, context, flags)
#define xTWEAK_BOOL(name, v, cb, context, flags)
#define xTWEAK_VEC3(name, v, cb, context, flags)
#define xTWEAK_COLOR(name, v, cb, context, flags)
#define xTWEAK_MESSAGE(name, message, cb, context, flags)
#define xTWEAK_REMOVE(name) xDebugRemoveTweak(name)

// GUESSED NAMES
#define xAUTOTWEAK(prefix, name, v, vmin, vmax, cb, context, flags, process)
#define xAUTOTWEAK_BOOL(prefix, name, v, cb, context, flags, process)
#define xAUTOTWEAK_SELECT(prefix, name, v, labels, values, labels_size, cb, context, flags, process)
#define xAUTOTWEAK_FLAG(prefix, name, v, mask, cb, context, flags)
#define xAUTOTWEAK_MESSAGE(prefix, name, message, cb, context, flags, process)
#define xAUTOTWEAK_MEMBER(prefix, o, m, vmin, vmax, cb, context, flags, process)
#define xAUTOTWEAK_BOOL_MEMBER(prefix, o, m, cb, context, flags, process)
#define xAUTOTWEAK_SELECT_MEMBER(prefix, o, m, labels, values, labels_size, cb, context, flags, process)
#define xAUTOTWEAK_VAR(prefix, v, vmin, vmax, cb, context, flags, process)
#define xAUTOTWEAK_BOOL_VAR(prefix, v, cb, context, flags, process)
#define xAUTOTWEAK_SELECT_VAR(prefix, v, labels, values, labels_size, cb, context, flags, process)
#endif

#endif
