#ifndef UTIL_THREADS
#define UTIL_THREADS

/**
 * Utility for multithreading, this is a lock-free single-producer multiple-consumer utility.
 * Highly experimental. This is a simple and general threading utility meant for general purpose computing, it is not
 * adapted for NUMA architectures, nor will it be. Please do not use this in production.
 *
 *
 * Things that could be done:
 * - Create high priority queue and low priority queue mechanism.
 * - work-stealing.
 * - futexes.
 * - thread-local storage.
 * - CPU pinning.
 */

#ifdef _WIN32
    #define WIN32_LEAN_AND_MEAN
    #include <windows.h>
#elif (__linux__)
    #include <pthread.h>
    #include <semaphore.h>
#else
    #error "Platform not supported"
#endif

#include "Core/types.h"

#ifdef __STDC_NO_THREADS__
    #error "threads are required for this program to run"
#endif

#ifndef THREAD_COUNT
    #define THREAD_COUNT               3
    #define THREAD_LOW_PRIORITY_COUNT  1
    #define THREAD_HIGH_PRIORITY_COUNT 2
#endif

#ifndef ARRAY_SIZE
    #define ARRAY_SIZE(array) (sizeof(array) / sizeof((array)[0]))
#endif

#define MAX_TASKS 256

#ifdef CXX_IMPLEMENTATION
typedef enum ThreadScratchFlags : u8 {
    SCRATCH_FIXED = 0x1,        //
    SCRATCH_RESET_FRAME = 0x2,  // Either reset every frame or after task.
    SCRATCH_POWER_OF_TWO = 0x4, //
} ThreadScratchFlags;

struct ThreadPoolCreateInfo {
    ArenaAllocator *arena;
    u64 scratchspace_per_thread;
    u32 thread_count;
    b8 flags; // NOT IMPLEMENTED.
};

struct ThreadPool {
    struct ThreadWorker;

    typedef void(CallbackFN)(void *data, ArenaAllocator *tl_allocator);
    void add_task(CallbackFN callback, void *data);
    void complete_all_tasks();
    bool try_process_task(ThreadWorker *worker);
    void *thread_loop(ThreadWorker *worker);
    void clear_scratch_buffers();

    struct Task {
        CallbackFN *callback;
        void *data;
    };

    struct TaskQueue {
        atomic_u32 tasks_total;
        atomic_u32 tasks_completed;
        atomic_u32 current_task_idx;
        atomic_u32 next_task_idx;
        Semaphore *semaphore;
        Task tasks[MAX_TASKS];
    };

    struct TL_TaskQueue {
        u32 volatile tasks_total;
        u32 volatile tasks_completed;
        u32 volatile current_task_idx;
        u32 volatile next_task_idx;
        Semaphore *semaphore;
        Task tasks[MAX_TASKS];
    };

    struct ThreadWorker {
        ThreadPool *pool;
        TL_TaskQueue *local_queue;
        ThreadHandle *handle;
        ArenaAllocator *scratch;
        u32 index;
    };

    static ThreadPool *create(const ThreadPoolCreateInfo info);

  private:
    void add_local_task(CallbackFN callback, void *data);

    struct WorkScheduler {
        TaskQueue *global_queue;
        ThreadWorker *workers;
    };

    static int static_thread_loop(void *self);

    b8 m_flags; // NOT IMPLEMENTED.
    u32 m_thread_count;
    TaskQueue *m_queue = nullptr; // Global queue where workers come to get tasks.
    ThreadWorker *m_threads[];    // Flexible array of total worker threads.
};
#else

struct task_queue_t;
typedef void(task_callback_pfn)(void *data);

typedef struct task_t {
    task_callback_pfn *callback;
    void *data;
} task_t;

    #if (_WIN32)
using semaphore_t = HANDLE;
    #elif (__linux__)
using semaphore_t = sem_t;
    #else
        #error "Platform not supported"
    #endif

typedef struct task_queue_t {
    u32 volatile tasks_total;
    u32 volatile tasks_completed;
    u32 volatile current_task_idx;
    u32 volatile next_task_idx;
    semaphore_t semaphore_handle;
    task_t tasks[MAX_TASKS];
} task_queue_t;

typedef struct thread_worker_t {
    // task_queue_t *local_queue;
    task_queue_t *queue;
    u64 handle;
    u64 index;
} thread_worker_t;

i32 thread_get_current_id();
u32 thread_get_id();

u32 atomic_compare_exchange_u32(u32 volatile *value, u32 new_value, u32 expected);
u64 atomic_compare_and_swap_u64(u64 volatile *value, u64 new_value, u64 expected);
bool atomic_compare_and_swap_u64_bool(u64 volatile *value, u64 new_value, u64 expected);
u64 atomic_exchange_u64(u64 volatile *value, u64 new_value);
u64 atomic_add_u64(u64 volatile *value, u64 number);

void thread_semaphore_release(task_queue_t *queue);
void thread_semaphore_wait(task_queue_t *queue);
void thread_semaphore_create(task_queue_t *queue);

void thread_add_task(task_queue_t *queue, task_callback_pfn *callback, void *data);
void thread_complete_all_tasks(task_queue_t *queue);
bool thread_process_next_task(task_queue_t *queue);
void thread_create_task_queue(task_queue_t *queue, i64 thread_count, thread_worker_t *startups);
void *thread_process(void *arg);

#endif // !CXX_IMPLEMENTATION

#endif // UTIL_THREADS
