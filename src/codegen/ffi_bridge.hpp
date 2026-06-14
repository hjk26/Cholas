#ifndef AERO_FFI_BRIDGE_HPP
#define AERO_FFI_BRIDGE_HPP

#include <string>
#include <vector>

struct FFIFunctionSignature {
    std::string foreign_module;
    std::string action_name;
    std::string runtime_type; // "cpp", "python", "java"
    std::vector<std::string> param_names;
};

class FFIBridgeGenerator {
public:
    FFIBridgeGenerator() = default;
    std::string generate_binding_layer(const FFIFunctionSignature& sig);
};

#endif // AERO_FFI_BRIDGE_HPP