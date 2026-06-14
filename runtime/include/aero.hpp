#ifndef AERO_RUNTIME_CORE_HPP
#define AERO_RUNTIME_CORE_HPP

#include <iostream>
#include <string>
#include <vector>

#define AERO_VERSION "2.0.0"

// Global initialization settings configuration structures
struct AeroRuntimeConfig {
    bool software_rendering_fallback = true;
    size_t global_memory_pool_bytes = 1024 * 1024 * 64; // 64MB Arena allocation default
};

inline void aero_core_init() {
    std::cout << "--- Aero Runtime Core Module Booted [V" << AERO_VERSION << "] ---\n";
}

#endif // AERO_RUNTIME_CORE_HPP