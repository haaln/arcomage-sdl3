#ifndef _STACK_H
#define _STACK_H

#include <stddef.h>

struct StackAllocator {
    static StackAllocator *create_in_buffer(void *buffer, size_t bufferLength, size_t alignment = sizeof(void *));
    static StackAllocator *create_on_heap(size_t bufferLength, size_t alignment = sizeof(void *));

    void *allocate(size_t allocSize, size_t align = sizeof(void *));
    void deallocate(void *ptr);
    void clear();

    void *resize(void *ptr, size_t oldSize, size_t newSize, size_t alignment);

    size_t calc_padding_with_header(uintptr_t ptr, uintptr_t alignment, size_t headerSize);
    StackAllocator(size_t bufferLength, size_t alignment = sizeof(void *));

    struct StackHeader {
        size_t m_previousOffset;
        size_t pad;
    };

    void *m_buffer;
    size_t m_bufferLength;
    size_t m_offset;
    size_t m_alignment;
    size_t m_previousOffset;
    void *m_rawAllocation;
};

#endif // !_STACK_H
