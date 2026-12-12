#ifndef _STACK_H
#define _STACK_H
#ifdef __cplusplus
extern "C" {
#endif

#include <stddef.h>

typedef struct stack_t {
    void *buffer;
    size_t buffer_length;
    size_t offset;
    size_t alignment;
    size_t prev_offset;
    void *raw;
} stack_t;

stack_t *stack_init(size_t length, void *backing_buffer, size_t alignment);
void *stack_allocate(stack_t *stack, size_t allocSize, size_t align);
void stack_deallocate(stack_t *stack, void *ptr);
void stack_clear(stack_t *stack);
void *stack_resize(stack_t *stack, void *ptr, size_t oldSize, size_t newSize, size_t alignment);

#ifdef __cplusplus
}
#endif
#endif // !_STACK_H
