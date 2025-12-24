#include "futex.h"

#include <assert.h>

i32 futex_lock(futex_t *futex)
{
    i32 expected = FUTEX_UNLOCKED;
    i32 newval = FUTEX_LOCKED;
    if(atomic_compare_exchange_strong(&futex->value, &expected, newval)) {
        return 0; // futex acquired.
    }

    for(;;) {
        i32 futex_val = atomic_load(&futex->value);
        if(futex_val == FUTEX_LOCKED_WAIT || atomic_compare_exchange_strong(&futex->value, &futex_val, 2) == 0) {
            // TODO: Ideally we want to use semaphores to signal that the futex is available.

            for(i32 spin = 0; spin < 100; ++spin) {
                if(atomic_load(&futex->value) == 0) {
                    i32 zero = FUTEX_UNLOCKED;
                    if(atomic_compare_exchange_strong(&futex->value, &zero, FUTEX_LOCKED_WAIT)) return 0;
                }
                asm volatile("pause");
            }

            i32 res = futex_wait(futex, FUTEX_LOCKED_WAIT);
            if(res == EINTR) continue; // FIXME: Unix native.

        } else {
            continue;
        }
    }
    assert(!"Unreachable");
}

i32 futex_unlock(futex_t *futex)
{
    i32 prev = atomic_exchange(&futex->value, 0);

    if(prev == FUTEX_UNLOCKED) return 0; // unlocking unlocked mutex

    if(prev == FUTEX_LOCKED_WAIT) {
        // there may be waiters, wake one
        i32 w = futex_wake(futex, 1);
        if(w != 0) return w; // -errno
    }
    // if prev == 1, no waiters, nothing to do
    return 0;
}

void futex_init(futex_t *f, i32 initial_value)
{
    atomic_init(&f->value, initial_value);
}

i32 futex_load(futex_t *f)
{
    return atomic_load_explicit(&f->value, memory_order_acquire);
}

void futex_store(futex_t *f, i32 v)
{
    atomic_store_explicit(&f->value, v, memory_order_release);
}

i32 futex_ref_inc(futex_t *f)
{
    return atomic_fetch_add_explicit(&f->value, 1, memory_order_acq_rel);
}

i32 futex_ref_dec(futex_t *f)
{
    return atomic_fetch_sub_explicit(&f->value, 1, memory_order_acq_rel);
}

i32 futex_compare_exchange(futex_t *f, i32 *expected, i32 desired)
{
    return atomic_compare_exchange_strong_explicit(
        &f->value, expected, desired, memory_order_acq_rel, memory_order_acquire);
}

#if defined(__linux__)
    /* -----------------------
                Linux
       ----------------------- */
    #include <linux/futex.h>
    #include <sys/syscall.h>
    #include <unistd.h>

i32 futex_wait(futex_t *f, i32 expected)
{
    return syscall(SYS_futex, &f->value, FUTEX_WAIT | FUTEX_PRIVATE_FLAG, expected, NULL, NULL, 0);
}

i32 futex_wake(futex_t *f, i32 count)
{
    return syscall(SYS_futex, &f->value, FUTEX_WAKE | FUTEX_PRIVATE_FLAG, count, NULL, NULL, 0);
}

#elif defined(_WIN32)
    /* -----------------------
               Windows
       ----------------------- */
    #include <windows.h>

i32 futex_wait(futex_t *f, i32 expected)
{
    i32 cur = expected;
    WaitOnAddress((volatile void *)&f->value, &cur, sizeof(cur), INFINITE);
    return cur;
}

i32 futex_wake(futex_t *f, i32 count)
{
    if(count == 1)
        WakeByAddressSingle((void *)&f->value);
    else
        WakeByAddressAll((void *)&f->value);

    return 0;
}

#elif defined(__APPLE__)
    /* -----------------------
                 MAC
       ----------------------- */
    // macOS / iOS: use ulock (undocumented but stable)
    #include <errno.h>
    #include <sys/ulock.h>

void futex_wait(futex_t *f, i32 expected)
{
    u32 val = expected;
    i32 rv = __ulock_wait(UL_COMPARE_AND_WAIT | ULF_NO_ERRNO, &f->value, val, 0);
    (void)rv;
}

void futex_wake(futex_t *f, i32 count)
{
    __ulock_wake(UL_COMPARE_AND_WAIT | ULF_NO_ERRNO, &f->value, count);
}

#else
    /* -----------------------
                POSIX
       ----------------------- */
    #include <pthread.h>

typedef struct {
    pthread_mutex_t m;
    pthread_cond_t c;
} futex_fallback_t;

futex_fallback_t g_fallback = { PTHREAD_MUTEX_INITIALIZER, PTHREAD_COND_INITIALIZER };

void futex_wait(futex_t *f, i32 expected)
{
    pthread_mutex_lock(&g_fallback.m);
    while(atomic_load(&f->value) == expected)
        pthread_cond_wait(&g_fallback.c, &g_fallback.m);
    pthread_mutex_unlock(&g_fallback.m);
}

void futex_wake(futex_t *f, i32 count)
{
    pthread_mutex_lock(&g_fallback.m);
    if(count == 1)
        pthread_cond_signal(&g_fallback.c);
    else
        pthread_cond_broadcast(&g_fallback.c);
    pthread_mutex_unlock(&g_fallback.m);
}
#endif
