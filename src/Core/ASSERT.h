#ifndef ASSERT_H
#define ASSERT_H

#include "Utils/log.h"
#include "signal.h"
#include "stdio.h"

#ifndef NDEBUG
    #if 0
        #define RED  "\x1B[31m"
        #define BOLD RED "\x1B[1m"
        #define NRM  "\x1B[0m"
        #define ASSERT(expr)                                                                                           \
            do {                                                                                                       \
                if(!(expr)) {                                                                                          \
                    printf(                                                                                            \
                        "[" RED "CRITICAL" NRM "] [" RED "ASSERT" NRM "] Failed `" #expr "` in  '%s' line %d %s\n",    \
                        __func__,                                                                                      \
                        __LINE__,                                                                                      \
                        __FILE__);                                                                                     \
                    raise(SIGABRT);                                                                                    \
                }                                                                                                      \
            } while(false)

        #define ASSERT_MESSAGE(expr, msg)                                                                              \
            do {                                                                                                       \
                if(!(expr)) {                                                                                          \
                    printf(                                                                                            \
                        "[" RED "CRITICAL" NRM "] [" RED "ASSERT" NRM "] Failed `" #expr "` in  %s  line %d %s: %s\n", \
                        __func__,                                                                                      \
                        __LINE__,                                                                                      \
                        __FILE__,                                                                                      \
                        msg);                                                                                          \
                    raise(SIGABRT);                                                                                    \
                }                                                                                                      \
            } while(false)
    #else
        #define ASSERT(expr)                                                                                           \
            do {                                                                                                       \
                if(!(expr)) {                                                                                          \
                    printf("[ASSERT] Failed `" #expr "` in  '%s' line %d %s\n", __func__, __LINE__, __FILE__);         \
                    raise(SIGABRT);                                                                                    \
                }                                                                                                      \
            } while(false)

        #define ASSERT_MESSAGE(expr, msg)                                                                              \
            do {                                                                                                       \
                if(!(expr)) {                                                                                          \
                    printf("[ASSERT] Failed `" #expr "` in  %s  line %d %s: %s\n", __func__, __LINE__, __FILE__, msg); \
                    raise(SIGABRT);                                                                                    \
                }                                                                                                      \
            } while(false)

    #endif

#else
    #define ASSERT(x)
    #define ASSERT_MESSAGE(condition, message)
#endif

#endif // !ASSERT_H
