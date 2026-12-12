#ifndef DEBUG_H
#define DEBUG_H
#ifdef __cplusplus
extern "C" {
#endif

#ifdef TRACY_ENABLE
    #define DebugRecordAlloc(ptr, count)        TracyAlloc(ptr, count)
    #define DebugRecordAllocN(ptr, count, name) TracyAllocN(ptr, count, name)
    #define DebugRecordFree(ptr)                TracyFree(ptr)
    #define DebugTimedBlock                     ZoneScoped
    #define DebugTimedBlockN(name)              ZoneScopedN(name)
#else
    #define DebugRecordAlloc(ptr, count)
    #define DebugRecordAllocN(ptr, count, name)
    #define DebugRecordFree(ptr)
    #define DebugTimedBlock
    #define DebugTimedBlockN(name)
#endif

#ifndef NDEBUG
    #if ((__clang__) || (__GNUC__) && (__x86_64__))
        #define breakpoint() asm volatile("int3; nop")
    #else
        #define breakpoint() DebugBreak()
    #endif
#else
    #define breakpoint()
#endif

#ifdef __cplusplus
}
#endif
#endif // !DEBUG_H
