#ifndef UTIL_MEM
#define UTIL_MEM
#ifdef __cplusplus
extern "C" {
#endif

#include <Core/ASSERT.h>
#include <Core/types.h>
#include <stddef.h>
#include <string.h>

/**
 * CLEAN CODE everyone!!!
 *
 * POISON_MEMORY is another name for Tagged/"Unclean"/Not-usable memory,
 * but poison is more ominous and cool sounding.
 */
#define CLEAN_MEMORY(buffer, size)  memset(buffer, 0, size)
#define POISON_MEMORY(buffer, size) memset(buffer, 0xDD, size)

#define KiB(value) (value * 1024UL)
#define MiB(value) (value * 1024UL * 1024UL)
#define GiB(value) (value * 1024UL * 1024UL * 1024UL)

#define ALIGN8(value)  ((value + 7) & ~7)
#define ALIGN16(value) ((value + 15) & ~15)

static inline size_t align_forward(size_t value, size_t align)
{
    ASSERT(align && ((align & (align - 1)) == 0) && "Memory is not aligned to power of two");
    return (value + align - 1) & ~(align - 1);
}

static inline bool is_power_of_two(size_t x)
{
    return (x & (x - 1)) == 0;
}

static inline uintptr_t mem_align_forward(uintptr_t addr, u32 align)
{
    uintptr_t p, a, modulo;

    ASSERT(is_power_of_two(align));

    p = addr;
    a = (uintptr_t)align;
    modulo = p & (a - 1);

    if(modulo != 0) {
        p += a - modulo;
    }
    return p;
}

#ifdef __cplusplus
}
#endif
#endif // UTIL_MEM
