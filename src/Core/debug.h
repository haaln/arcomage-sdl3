#ifndef DEBUG_H
#define DEBUG_H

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

#endif // !DEBUG_H
