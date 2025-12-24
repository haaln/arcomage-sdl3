#include "stack.h"

#include <stdint.h>
#include <string.h>

StackAllocator *StackAllocator::create_in_buffer(void *buffer, size_t bufferLength, size_t alignment)
{
    uintptr_t base = (uintptr_t)buffer;
    uintptr_t aligned = mem_align_forward(base, alignment);

    size_t alignment_offset = aligned - base;
    size_t header_size = align_forward(sizeof(StackAllocator), alignment);
    size_t required_space = alignment_offset + header_size;

    ASSERT(bufferLength >= required_space && "Buffer too small for header + alignment");

    u8 *arena_start = (u8 *)aligned + header_size;
    size_t stack_capacity = bufferLength - required_space;

#ifndef NDEBUG
    CLEAN_MEMORY((u8 *)arena_start, stack_capacity);
#endif

    StackAllocator *allocator = new((void *)aligned) StackAllocator(stack_capacity, alignment);

    allocator->m_buffer = arena_start;
    allocator->m_rawAllocation = nullptr;

    allocator->clear();

    return allocator;
}

StackAllocator *StackAllocator::create_on_heap(size_t bufferLength, size_t alignment)
{
    size_t header_size = align_forward(sizeof(ArenaAllocator), alignment);
    size_t total_required = header_size + bufferLength;

    void *raw = std::aligned_alloc(alignment, total_required);
    ASSERT(raw);

    StackAllocator *allocator = new(raw) StackAllocator(bufferLength, alignment);

    u8 *buffer_memory = (u8 *)allocator + header_size;
    allocator->m_buffer = buffer_memory;
    allocator->m_rawAllocation = raw;

    allocator->clear();

    return allocator;
}

StackAllocator::StackAllocator(size_t bufferLength, size_t alignment)
{
    m_bufferLength = bufferLength;
    m_alignment = alignment;
    m_offset = 0;
    m_previousOffset = 0;
}

size_t StackAllocator::calc_padding_with_header(uintptr_t ptr, uintptr_t alignment, size_t header_size)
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

void *StackAllocator::allocate(size_t alloc_size, size_t align)
{
    uintptr_t currentAddress;
    uintptr_t nextAddress;
    size_t padding;
    StackHeader *header;

    ASSERT(is_power_of_two(align));

    if(align > 128) {
        // As the padding is 8 bits (1 byte), the largest alignment that can
        // be used is 128 bytes
        align = 128;
    }

    currentAddress = (uintptr_t)m_buffer + (uintptr_t)m_offset;
    padding = calc_padding_with_header(currentAddress, (uintptr_t)align, sizeof(StackHeader));
    if(m_offset + padding + alloc_size > m_bufferLength) {
        return NULL; // OOM
    }
    m_offset += padding;

    nextAddress = currentAddress + (uintptr_t)padding;
    header = (StackHeader *)(nextAddress - sizeof(StackHeader));
    header->pad = (uint8_t)padding;

    m_offset += alloc_size;

    return memset((void *)nextAddress, 0, alloc_size);
}

void StackAllocator::deallocate(void *ptr)
{
    if(ptr != NULL) {
        uintptr_t start, end, currentAddress;
        StackHeader *header;
        size_t previousOffset;

        start = (uintptr_t)m_buffer;
        end = start + (uintptr_t)m_bufferLength;
        currentAddress = (uintptr_t)ptr;

        if(!(start <= currentAddress && currentAddress < end)) {
            ASSERT(0 && "Out of bounds memory address passed to stack allocator (free)");
            return;
        }

        if(currentAddress >= start + (uintptr_t)m_offset) {
            // Allow double free
            return;
        }

        header = (StackHeader *)(currentAddress - sizeof(StackHeader));
        previousOffset = (size_t)(currentAddress - (uintptr_t)header->pad - start);

        m_offset = previousOffset;
    }
}

void StackAllocator::clear()
{
    m_offset = 0;
}

void *StackAllocator::resize(void *ptr, size_t oldSize, size_t newSize, size_t align)
{
    if(ptr == NULL) {
        return allocate(newSize, align);
    } else if(newSize == 0) {
        deallocate(ptr);
        return NULL;
    } else {
        uintptr_t start;
        uintptr_t end;
        uintptr_t currentAddress;

        size_t minimumSize = oldSize < newSize ? oldSize : newSize;
        void *newPtr;

        start = (uintptr_t)m_buffer;
        end = start + (uintptr_t)m_bufferLength;
        currentAddress = (uintptr_t)ptr;
        if(!(start <= currentAddress && currentAddress < end)) {
            ASSERT(0 && "Out of bounds memory address passed to stack allocator (resize)");
            return NULL;
        }

        if(currentAddress >= start + (uintptr_t)m_offset) {
            // Treat as double free
            return NULL;
        }

        if(oldSize == newSize) {
            return ptr;
        }

        newPtr = allocate(newSize, align);
        memmove(newPtr, ptr, minimumSize);
        return newPtr;
    }
}
