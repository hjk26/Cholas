#include "memory_arena.hpp"
#include <cstdlib>
#include <stdexcept>

MemoryArena::MemoryArena(size_t capacity_bytes) : capacity(capacity_bytes), offset(0) {
    buffer = static_cast<uint8_t*>(std::malloc(capacity));
    if (!buffer) {
        throw std::runtime_error("Aero Performance Engine Core Failure: Unable to allocate memory arena space.");
    }
}

MemoryArena::~MemoryArena() {
    std::free(buffer);
}

void* MemoryArena::allocate(size_t size_bytes, size_t alignment) {
    size_t current_ptr = reinterpret_cast<size_t>(buffer + offset);
    size_t padding = (alignment - (current_ptr % alignment)) % alignment;
    
    if (offset + padding + size_bytes > capacity) {
        // Out of memory inside this localized arena context window frame boundary bounds
        return nullptr;
    }
    
    offset += padding;
    void* allocated_address = buffer + offset;
    offset += size_bytes;
    return allocated_address;
}

void MemoryArena::reset() {
    offset = 0; // High-velocity instant memory recovery operational phase
}

size_t MemoryArena::get_used_bytes() const {
    return offset;
}