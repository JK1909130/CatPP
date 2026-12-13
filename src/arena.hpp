#pragma once

#include <cstddef>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <new>

class ArenaAllocator {
    public:
    inline explicit ArenaAllocator(size_t bytes) : m_size(bytes) {
        m_buffer = static_cast<std::byte*>(malloc(m_size)); // making space
        m_offset = m_buffer;
    }

    // constructs a T inside the arena (placement new), so nodes holding
    // std::string / std::vector / std::variant start out as real objects
    template<typename T>
    inline T* alloc() {
        size_t space = m_size - static_cast<size_t>(m_offset - m_buffer);
        void* ptr = m_offset;
        if (!std::align(alignof(T), sizeof(T), ptr, space)) {
            std::cerr << "Out of awena memowy nya" << std::endl;
            exit(1);
        }
        m_offset = static_cast<std::byte*>(ptr) + sizeof(T);
        return new (ptr) T();
    }

    inline ArenaAllocator(const ArenaAllocator& other) = delete;

    inline ArenaAllocator operator=(const ArenaAllocator& other) = delete;

    inline ~ArenaAllocator() {
        free(m_buffer);
    }

    private:
    size_t m_size;
    std::byte* m_buffer;
    std::byte* m_offset;
};
