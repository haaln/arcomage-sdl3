#ifndef FUTEX_H
#define FUTEX_H

#include "Core/types.h"
#include <stdatomic.h>

extern "C" {

typedef enum FUTEX_VAL {
    FUTEX_UNLOCKED,    // Futex is available.
    FUTEX_LOCKED,      // Futex is locked.
    FUTEX_LOCKED_WAIT, // Futex is locked, and there are others waiting on it.
} FUTEX_VAL;

typedef struct futex_t {
    _Atomic(i32) value;
} futex_t;

i32 futex_unlock(futex_t *futex);
i32 futex_lock(futex_t *futex);

i32 futex_wait(futex_t *f, i32 expected); // Platform specific
i32 futex_wake(futex_t *f, i32 count);    // Platform specific

void futex_init(futex_t *f, i32 initial_value);
i32 futex_load(futex_t *f);
void futex_store(futex_t *f, i32 v);
i32 futex_ref_inc(futex_t *f);
i32 futex_ref_dec(futex_t *f);
i32 futex_compare_exchange(futex_t *f, i32 *expected, i32 desired);

} // extern "C"

#endif // !FUTEX_H
