#ifndef ASSERT_H
#define ASSERT_H
#ifdef __cplusplus
extern "C" {
#endif

#include <stdbool.h>

#ifndef NDEBUG
    #include <stdio.h>

    #define ASSERT(expr)                                                                                               \
        do {                                                                                                           \
            if(!(expr)) {                                                                                              \
                printf("[ASSERT] Failed `" #expr "` in  '%s' line %d %s\n", __func__, __LINE__, __FILE__);             \
                asm volatile("int3; nop");                                                                             \
            }                                                                                                          \
        } while(false)

    #define ASSERT_MESSAGE(expr, msg)                                                                                  \
        do {                                                                                                           \
            if(!(expr)) {                                                                                              \
                printf("[ASSERT] Failed `" #expr "` in  %s  line %d %s: %s\n", __func__, __LINE__, __FILE__, msg);     \
                asm volatile("int3; nop");                                                                             \
            }                                                                                                          \
        } while(false)

#else
    #define ASSERT(x)
    #define ASSERT_MESSAGE(condition, message)
#endif

#ifdef __cplusplus
}
#endif
#endif
