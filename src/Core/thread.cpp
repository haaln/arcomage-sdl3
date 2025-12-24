#include "thread.h"

#include "stdint.h"
#include "stdio.h"
#include "stdlib.h"
#include <assert.h>
#include <stdatomic.h>
#include <threads.h>

u32 thread_get_id()
{
    u32 thread_id = -1;
#if defined(__x86_64__)
    asm("mov %%fs:0x10,%0" : "=r"(thread_id));
#else
    #error "Platform Unsupported"
#endif
    return thread_id;
}

i32 thread_get_current_id()
{
#ifdef _WIN32
    return GetCurrentThreadId();
#elif __linux__
    return (u64)pthread_self();
#else
    #error "Platform not supported"
#endif
}

u32 atomic_compare_exchange_u32(u32 volatile *value, u32 new_value, u32 expected)
{
#if _WIN32
    return InterlockedCompareExchange((volatile LONG *)value, (LONG)new_value, (LONG)expected);
#elif __linux__
    return (u32)__sync_val_compare_and_swap(value, expected, new_value);
#else
    #error "Platform not supported"
#endif
}

bool atomic_compare_and_swap_u64_bool(u64 volatile *value, u64 new_value, u64 expected)
{
#if _WIN32
    u64 old = *value;
    u64 new = InterlockedCompareExchange((volatile LONG64 *)value, (LONG64)new_value, (LONG64)expected);
    if(old == new) {
        return false;
    }
    return true;
#elif __linux__
    return __sync_bool_compare_and_swap(value, expected, new_value);
#else
    #error "Platform not supported"
#endif
}

u64 atomic_compare_and_swap_u64(u64 volatile *value, u64 new_value, u64 expected)
{
#if _WIN32
    return InterlockedCompareExchange((volatile LONG64 *)value, (LONG64)new_value, (LONG64)expected);
#elif __linux__
    u64 old = *value;
    __sync_bool_compare_and_swap(value, expected, new_value);
    return old;

#else
    #error "Platform not supported"
#endif
}

u64 atomic_exchange_u64(u64 volatile *value, u64 new_value)
{
#if _WIN32
    return InterlockedExchange64((__int64 volatile *)value, new_value);
#elif __linux__
    return __sync_lock_test_and_set(value, new_value);
#else
    #error "Platform not supported"
#endif
}

u64 atomic_add_u64(u64 volatile *value, u64 number)
{
#ifdef _WIN32
    return InterlockedExchangeAdd64((__int64 volatile *)value, number);
#elif __linux__
    return __sync_fetch_and_add(value, number);
#else
    #error "Platform not supported"
#endif
}

void thread_semaphore_release(task_queue_t *queue)
{
#ifdef _WIN32
    ReleaseSemaphore(Queue->semaphore_handle, 1, NULL);
#elif __linux__
    sem_post(&queue->semaphore_handle);
#else
    #error "Platform not supported"
#endif
}

void thread_semaphore_wait(task_queue_t *queue)
{
#ifdef _WIN32
    WaitForSingleObjectEx(Queue->semaphore_handle, INFINITE, FALSE);
#elif __linux__
    sem_wait(&queue->semaphore_handle);
#else
    #error "Platform not supported"
#endif
}

void thread_semaphore_create(task_queue_t *queue)
{
#ifdef _WIN32
    Queue->semaphore_handle = CreateSemaphore(NULL, 0, THREAD_COUNT, NULL);
#elif __linux__
    if(sem_init(&queue->semaphore_handle, 0, 0) != 0) {
        perror("Failed to initialize semaphore\n");
        exit(EXIT_FAILURE);
    }
#else
    #error "Platform not supported"
#endif
}

#ifdef CXX_IMPLEMENTATION
ThreadPool *ThreadPool::create(const ThreadPoolCreateInfo info)
{
    u64 total_arena_size = sizeof(ArenaAllocator) + info.scratchspace_per_thread;
    u64 thread_pool_size = sizeof(ThreadPool) + sizeof(ThreadWorker) * info.thread_count;

    ThreadPool *thread_pool = (ThreadPool *)info.arena->allocate(thread_pool_size);
    thread_pool->m_thread_count = info.thread_count;
    thread_pool->m_flags = info.flags;

    TaskQueue *queue = (TaskQueue *)info.arena->allocate(sizeof(TaskQueue));
    platform_set_atomic_u32(&queue->tasks_total, 0);
    platform_set_atomic_u32(&queue->tasks_completed, 0);
    platform_set_atomic_u32(&queue->current_task_idx, 0);
    platform_set_atomic_u32(&queue->next_task_idx, 0);
    queue->semaphore = platform_create_semaphore(0);
    thread_pool->m_queue = queue;

    for(u32 i = 0; i < info.thread_count; ++i) {
        ThreadWorker *worker = (ThreadWorker *)info.arena->allocate(sizeof(ThreadWorker));

        void *arena_mem = info.arena->allocate(total_arena_size);
        ArenaAllocator *arena = ArenaAllocator::create_in_buffer(arena_mem, info.scratchspace_per_thread);
        worker->scratch = arena;

    #if 0
        worker->local_queue = nullptr;
    #else
        void *tl_mem = info.arena->allocate(sizeof(TL_TaskQueue));
        worker->local_queue = (TL_TaskQueue *)tl_mem;
        worker->local_queue->semaphore = platform_create_semaphore(0);
        worker->local_queue->tasks_total = 0;
        worker->local_queue->tasks_completed = 0;
        worker->local_queue->current_task_idx = 0;
        worker->local_queue->next_task_idx = 0;
    #endif
        worker->pool = thread_pool;

        thread_pool->m_threads[i] = worker;

        worker->handle = platform_create_thread(static_thread_loop, NULL, (void *)worker);
    }

    return thread_pool;
}

/**
 * Task created by thread.
 */
void ThreadPool::add_local_task(CallbackFN callback, void *data)
{
    ASSERT("NOT IMPLEMENTED");
}

void ThreadPool::add_task(CallbackFN callback, void *data)
{
    u32 oldval = -1;
    u32 newval = -1;

    do {
        oldval = platform_get_atomic_u32(&m_queue->next_task_idx);
        newval = (oldval + 1) % MAX_TASKS;

        // queue full check
        if(newval == platform_get_atomic_u32(&m_queue->current_task_idx)) {
            asm volatile("pause" ::: "memory"); // or should we just try again?
        }

    } while(!platform_compare_and_swap_atomic_u32(&m_queue->next_task_idx, oldval, newval));

    ASSERT(oldval != -1 && newval != -1 && "unable to obtain read or write index");
    ASSERT(oldval != newval && "write index is same as next index");

    m_queue->tasks[oldval] = { .callback = callback, .data = data };

    platform_add_atomic_u32(&m_queue->tasks_total, 1);

    platform_signal_semamphore(m_queue->semaphore);
}

/**
 * NOTE: Mainly for synchronization during sensitive timelines (e.g. CPU/GPU fencing). Please don't remove me.
 * FIXME:NOT IMPLEMENTED
 */
void ThreadPool::complete_all_tasks()
{
    i32 i = 0;
    while(platform_get_atomic_u32(&m_queue->tasks_total) != platform_get_atomic_u32(&m_queue->tasks_completed)) {
        try_process_task(m_threads[i]);
        i = (i + 1) % m_thread_count;
    }

    clear_scratch_buffers();

    platform_set_atomic_u32(&m_queue->tasks_total, 0);
    platform_set_atomic_u32(&m_queue->tasks_completed, 0);
}

bool ThreadPool::try_process_task(ThreadWorker *worker)
{
    bool did_work = false;

    u32 orig_entry_to_read = platform_get_atomic_u32(&m_queue->current_task_idx);
    u32 new_entry_to_read = (orig_entry_to_read + 1) % MAX_TASKS; // FIXME: ABA

    if(orig_entry_to_read != platform_get_atomic_u32(&m_queue->next_task_idx)) {
        bool success =
            platform_compare_and_swap_atomic_u32(&m_queue->current_task_idx, orig_entry_to_read, new_entry_to_read);
        if(success) {
            Task task = m_queue->tasks[orig_entry_to_read];

            task.callback(task.data, worker->scratch);
            platform_add_atomic_u32(&m_queue->tasks_completed, 1);
            did_work = true;
        }
    }

    return did_work;
}

void *ThreadPool::thread_loop(ThreadWorker *worker)
{
    TaskQueue *queue = m_queue;
    while(true) {
        bool did_work = try_process_task(worker);
        if(!did_work) {
            platform_try_wait_semaphore(queue->semaphore);
        }
    }
    return nullptr;
}

int ThreadPool::static_thread_loop(void *arg)
{
    ThreadWorker *self = (ThreadWorker *)arg;
    self->pool->thread_loop(self);

    return 0;
}

void ThreadPool::clear_scratch_buffers()
{
    // TODO: Need to check if this is scalable and doesn't cause large spikes.
    for(i32 i = 0; i < m_thread_count; ++i) {
        m_threads[i]->scratch->clear();
    }
}
#else

void thread_add_task(task_queue_t *queue, task_callback_pfn *callback, void *data)
{
    u32 next_task_idx = (queue->next_task_idx + 1) % ARRAY_SIZE(queue->tasks);

    assert(next_task_idx != queue->current_task_idx);
    task_t *task = queue->tasks + queue->next_task_idx;
    task->callback = callback;
    task->data = data;
    queue->tasks_total = queue->tasks_total + 1;

    __atomic_thread_fence(__ATOMIC_SEQ_CST);

    queue->next_task_idx = next_task_idx;

    thread_semaphore_release(queue);
}

bool thread_process_next_task(task_queue_t *queue)
{
    bool should_sleep = false;
    u32 oldval = queue->current_task_idx;
    u32 newval = (oldval + 1) % MAX_TASKS;

    if(oldval != queue->next_task_idx) {
        u32 index = atomic_compare_exchange_u32(&queue->current_task_idx, newval, oldval);
        if(index == oldval) {
            task_t task = queue->tasks[index];

            task.callback(task.data);

            atomic_add_u64((volatile u64 *)&queue->tasks_completed, 1);
        }
    } else {
        should_sleep = true;
    }
    return should_sleep;
}

void *thread_process(void *arg)
{
    thread_worker_t *worker = (thread_worker_t *)arg;
    task_queue_t *queue = worker->queue;

    while(true) {
        if(thread_process_next_task(queue)) {
            thread_semaphore_wait(queue);
        }
    }
    return NULL;
}

void thread_complete_all_tasks(task_queue_t *queue)
{
    while(queue->tasks_total != queue->tasks_completed) {
        thread_process_next_task(queue);
    }

    queue->tasks_total = 0;
    queue->tasks_completed = 0;
}

void thread_create_task_queue(task_queue_t *queue, i64 thread_count, thread_worker_t *workers)
{
    queue->tasks_total = 0;
    queue->tasks_completed = 0;
    queue->next_task_idx = 0;
    queue->current_task_idx = 0;
    thread_semaphore_create(queue);
    #if __linux__

    #endif

    for(i64 thread_index = 0; thread_index < thread_count; ++thread_index) {
    #if (_WIN32)
        thread_worker_t *Startup = Startups + thread_index;
        DWORD thread_id;
        Startup->Queue = Queue;
        HANDLE ThreadHandle = CreateThread(NULL, 0, (LPTHREAD_START_ROUTINE)thread_process, Startup, 0, &thread_id);
        if(!ThreadHandle) {
            perror("Failed to create thread");
            exit(EXIT_FAILURE);
        }
        CloseHandle(ThreadHandle);
    #elif (__linux__)
        thread_worker_t *worker = workers + thread_index;
        worker->index = thread_index;
        worker->queue = queue;
        if(pthread_create(&worker->handle, NULL, thread_process, worker) != 0) {
            perror("Failed to create thread");
            exit(EXIT_FAILURE);
        }
    #endif
    }
}
#endif // !CXX_IMPLEMENTATION
