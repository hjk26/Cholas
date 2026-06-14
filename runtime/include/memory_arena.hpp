#ifndef AERO_MEMORY_ARENA_HPP
#define AERO_MEMORY_ARENA_HPP

#include <cstddef>
#include <cstdint>

class MemoryArena {
public:
    explicit MemoryArena(size_t capacity_bytes);
    ~MemoryArena();

    void* allocate(size_t size_bytes, size_t alignment = 8);
    void reset();
    size_t get_used_bytes() const;

private:
    uint8_t* buffer = nullptr;
    size_t capacity = 0;
    size_t offset = 0;
};

#endif // AERO_MEMORY_ARENA_HPP