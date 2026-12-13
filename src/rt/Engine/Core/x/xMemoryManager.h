#ifndef XMEMORYMANAGER_H
#define XMEMORYMANAGER_H

#include "xMemory.h"

#if DEBUG || RELEASE
// GUESSED NAME
#define _xMEMORYMANAGER_ASSERT(line, cond, condstr)                                               \
do {                                                                                              \
    if (!(cond)) {                                                                                \
        iprintf("assert: %d (%s#%d)\n", condstr, __FILE__, (line));                               \
        while (1);                                                                                \
    }                                                                                             \
} while (0)

// GUESSED NAMES
#define xMEMORYMANAGER_ASSERT(cond) _xMEMORYMANAGER_ASSERT(__LINE__, cond, #cond)
#define xMEMORYMANAGER_ASSERT_L(line, cond) _xMEMORYMANAGER_ASSERT(line, cond, #cond)
#else
// GUESSED NAMES
#define xMEMORYMANAGER_ASSERT(cond)
#define xMEMORYMANAGER_ASSERT_L(line, cond)
#endif

enum { xMEMORYOPT_ALIGN_MASK = 0x3C, xMEMORYOPT_ALIGN_SHIFT = 2 };

class xMemoryManager
{
public:
    xMemoryManager() {}

    bool Owns(const void* pointer) const { return pointer >= arenaStart && pointer < arenaEnd; }

    void* GetArenaStart() const { return arenaStart; }
    void* GetArenaEnd() const { return arenaEnd; }
    U32 GetSize() const { return size; }

#if DEBUG || RELEASE
    U32 GetCallsToAllocate() const { return callsToAllocate; }
    U32 GetCallsToReallocate() const { return callsToReallocate; }
    U32 GetCallsToFree() const { return callsToFree; }
    U32 GetDebugOverhead() const { return debugOverhead; }
#endif

    U32 GetDebugDataSize() const { return debugDataSize; }
    bool IsDebugging() const { return debugDataSize != 0; }

    U32 GetBlockSize(void* pointer) const;
    bool InActiveList(const void* pointer, U32) const; // UNUSED
    bool IsValidPointer(const void* pointer) const;
    void DumpActiveList() const;
    void ValidateActiveList() const; // UNUSED

#if DEBUG || RELEASE
    void* Allocate(U32 size, U32 options, const char* file, const char* function, S32 line);
#else
    void* Allocate(U32 size, U32 options);
#endif

    void Free(void* pointer);

#if DEBUG || RELEASE
    void* Reallocate(void* pointer, U32 size, U32 options, const char* file, const char* function, S32 line);
#else
    void* Reallocate(void* pointer, U32 size, U32 options);
#endif

protected:
    void DoInit(void* start, U32 size, bool debugging);

#if DEBUG || RELEASE
    virtual void* DoAllocate(U32 size, U32 options, const char*, const char*, S32) = 0;
#else
    virtual void* DoAllocate(U32 size, U32 options) = 0;
#endif

    virtual void DoFree(void* pointer) = 0;

#if DEBUG || RELEASE
    virtual void* DoReallocate(void* pointer, U32 size, U32 options, const char* file, const char* function, S32 line);
#else
    virtual void* DoReallocate(void* pointer, U32 size, U32 options);
#endif

    virtual U32 DoGetBlockSize(void* pointer) const = 0;

#if DEBUG || RELEASE
    virtual void HandleOutOfMemory(U32 size, U32 options, const char* file, const char* function, S32 line);
#else
    virtual void HandleOutOfMemory(U32 size, U32 options);
#endif

private:
    struct DebugAllocationHeader
    {
        static const U32 NUM_MAGIC = 1;
        static const U32 MAGIC = 0xDEADBEEF;

        const char* file;
        S32 line;
        const char* function;
        U32 size;
        DebugAllocationHeader* prev;
        DebugAllocationHeader* next;
        xMemoryManager* manager;
        U32 magic[NUM_MAGIC];
    };

    struct DebugAllocationTrailer
    {
        static const U32 NUM_MAGIC = 8;
        static const U32 MAGIC = 0x31173D0D;

        U32 magic[NUM_MAGIC];
    };

    void* arenaStart;
    void* arenaEnd;
    U32 size;
#if DEBUG || RELEASE
    U32 callsToAllocate;
    U32 callsToReallocate;
    U32 callsToFree;
#endif
    const char* lastFile;
    const char* lastFunction;
    S32 lastLine;
    U32 debugDataSize;
    DebugAllocationHeader* activeList;
#if DEBUG || RELEASE
    U32 debugOverhead;
#endif

    void* SetupDebugBlock(void* memory, U32 size, const char* file, const char* function, S32 line);
    void* RemoveDebugBlock(void* memory, U32* size);
};

#endif
