#include "stack.h"

#include "Core/ASSERT.h"
#include "Core/mem.h"

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

typedef struct stack_header_t {
    size_t prev_offset;
    size_t pad;
} stack_header_t;

static size_t calc_padding_with_header(uintptr_t ptr, uintptr_t alignment, size_t header_size)
{
    uintptr_t p;
    uintptr_t a;
    uintptr_t modulo;
    uintptr_t padding;
    uintptr_t needed_space;

    ASSERT(is_power_of_two(alignment));

    p = ptr;
    a = alignment;
    modulo = p & (a - 1); // (p % a) as it assumes alignment is a power of two

    padding = 0;
    needed_space = 0;

    if(modulo != 0) { // Same logic as 'align_forward'
        padding = a - modulo;
    }

    needed_space = (uintptr_t)header_size;

    if(padding < needed_space) {
        needed_space -= padding;

        if((needed_space & (a - 1)) != 0) {
            padding += a * (1 + (needed_space / a));
        } else {
            padding += a * (needed_space / a);
        }
    }

    return (size_t)padding;
}

stack_t *stack_init(size_t length, void *backing_buffer, size_t alignment)
{
    stack_t *stack = NULL;

    if(backing_buffer) {
        uintptr_t base = (uintptr_t)backing_buffer;
        uintptr_t aligned = mem_align_forward(base, (u32)alignment);
        size_t alignment_offset = (size_t)(aligned - base);
        size_t header_size = align_forward(sizeof(stack_t), alignment);
        size_t required_space = alignment_offset + header_size;

        ASSERT(length >= required_space && "Buffer too small for header + alignment");

        stack = (stack_t *)aligned;
        stack->buffer = (void *)(aligned + header_size);
        stack->buffer_length = length - required_space;
        stack->raw = NULL;
    } else {
        size_t header_size = align_forward(sizeof(stack_t), alignment);
        size_t total_size = header_size + length + alignment;

        void *raw = malloc(total_size);
        ASSERT(raw && "malloc returned NULL");

        uintptr_t aligned = mem_align_forward((uintptr_t)raw, (u32)alignment);

        stack = (stack_t *)aligned;
        stack->buffer = (void *)(aligned + header_size);
        stack->buffer_length = length;
        stack->raw = raw;
    }

    stack->alignment = alignment;
    stack->offset = 0;
    stack->prev_offset = 0;

    return stack;
}

void *stack_allocate(stack_t *stack, size_t alloc_size, size_t align)
{
    uintptr_t current_addr;
    uintptr_t next_address;
    size_t padding;
    stack_header_t *header;

    ASSERT(is_power_of_two(align));

    if(align > 128) {
        // As the padding is 8 bits (1 byte), the largest alignment that can
        // be used is 128 bytes
        align = 128;
    }

    current_addr = (uintptr_t)stack->buffer + (uintptr_t)stack->offset;
    padding = calc_padding_with_header(current_addr, (uintptr_t)align, sizeof(stack_header_t));
    if(stack->offset + padding + alloc_size > stack->buffer_length) {
        return NULL; // OOM
    }
    stack->offset += padding;

    next_address = current_addr + (uintptr_t)padding;
    header = (stack_header_t *)(next_address - sizeof(stack_header_t));
    header->pad = padding;

    stack->offset += alloc_size;

    return memset((void *)next_address, 0, alloc_size);
}

void stack_deallocate(stack_t *stack, void *ptr)
{
    if(ptr != NULL) {
        uintptr_t start, end, current_address;
        stack_header_t *header;
        size_t previous_offset;

        start = (uintptr_t)stack->buffer;
        end = start + (uintptr_t)stack->buffer_length;
        current_address = (uintptr_t)ptr;

        if(!(start <= current_address && current_address < end)) {
            ASSERT(0 && "Out of bounds memory address passed to stack allocator (free)");
            return;
        }

        if(current_address >= start + (uintptr_t)stack->offset) {
            // Allow double free
            return;
        }

        header = (stack_header_t *)(current_address - sizeof(stack_header_t));
        previous_offset = (size_t)(current_address - (uintptr_t)header->pad - start);

        stack->offset = previous_offset;
    }
}

void stack_clear(stack_t *stack)
{
    stack->offset = 0;
}

void *stack_resize(stack_t *stack, void *ptr, size_t old_size, size_t new_size, size_t align)
{
    if(ptr == NULL) {
        return stack_allocate(stack, new_size, align);
    } else if(new_size == 0) {
        stack_deallocate(stack, ptr);
        return NULL;
    } else {
        uintptr_t start;
        uintptr_t end;
        uintptr_t current_address;

        size_t minimum_size = old_size < new_size ? old_size : new_size;
        void *new_ptr;

        start = (uintptr_t)stack->buffer;
        end = start + (uintptr_t)stack->buffer_length;
        current_address = (uintptr_t)ptr;
        if(!(start <= current_address && current_address < end)) {
            ASSERT(0 && "Out of bounds memory address passed to stack allocator (resize)");
            return NULL;
        }

        if(current_address >= start + (uintptr_t)stack->offset) {
            // Treat as double free
            return NULL;
        }

        if(old_size == new_size) {
            return ptr;
        }

        new_ptr = stack_allocate(stack, new_size, align);
        memmove(new_ptr, ptr, minimum_size);
        return new_ptr;
    }
}
