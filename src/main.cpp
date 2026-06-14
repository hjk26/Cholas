#include "lexer.hpp"
#include "parser.hpp"
#include "analyzer.hpp"
#include "codegen/native.hpp"
#include <iostream>
#include <fstream>
#include <sstream>
#include <filesystem>

namespace fs = std::filesystem;

void print_usage() {
    std::cout << "Chola Development Framework Environment Interface Driver v2.0.0\n";
    std::cout << "Usage Execution Directive:\n";
    std::cout << "  chola <source_file.chola>                 (Compiles to match source filename)\n";
    std::cout << "  chola <source_file.chola> -o <out_name>   (Compiles to custom binary name)\n";
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        print_usage();
        return 1;
    }

    std::string filename = "";
    std::string custom_output = "";

    // Parse command line arguments manually
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "-o") {
            if (i + 1 < argc) {
                custom_output = argv[++i];
            } else {
                std::cerr << "Execution Block Failure: \"-o\" flag requires a target output name.\n";
                return 1;
            }
        } else {
            filename = arg;
        }
    }

    if (filename.empty()) {
        std::cerr << "Execution Block Failure: No input source file provided.\n";
        print_usage();
        return 1;
    }

    std::ifstream file(filename);
    if (!file.is_open()) {
        std::cerr << "Execution Block Failure: Could not open source module file '" << filename << "'\n";
        return 1;
    }

    // Determine final binary name based on your input path
    fs::path input_path(filename);
    std::string binary_name = "";

    if (!custom_output.empty()) {
        binary_name = custom_output;
    } else {
        // Grab the raw filename without ".chola" or directory prefixes
        binary_name = input_path.stem().string();
    }

    std::stringstream buffer;
    buffer << file.rdbuf();
    std::string source_content = buffer.str();

    std::cout << "--- Chola Compiler Core Active ---\n";
    
    Lexer lexer(source_content);
    std::vector<Token> tokens = lexer.tokenize();

    Parser parser(tokens);
    auto ast_root = parser.parse();

    SemanticAnalyzer analyzer;
    std::cout << "Step 3: Commencing Layman Type-Inference Validation Tracking Passes...\n";
    if (!analyzer.analyze(ast_root)) {
        std::cerr << ">> Compilation aborted due to semantic validation failures.\n";
        return 1;
    }

    std::cout << "Step 4: Translating syntax nodes into low-latency C++20 targets...\n";
    NativeCodeGen codegen;
    std::string compiled_cpp = codegen.generate(ast_root);

    // Keep intermediate code isolated to its own build-step filename
    std::string intermediate_filename = binary_name + "_intermediate.cpp";
    std::ofstream out_file(intermediate_filename);
    out_file << compiled_cpp;
    out_file.close();

    std::cout << "Step 5: Emitting unified executable package binary constructs via host backend tools...\n";
    
    // Construct target native build string dynamically
    std::string build_cmd = "g++ -std=c++20 -O3 " + intermediate_filename + " -o " + binary_name;
#ifdef _WIN32
    // If user didn't specify an extension on Windows, auto-add .exe
    if (fs::path(binary_name).extension().string() != ".exe") {
        build_cmd += ".exe";
    }
#endif

    int sys_result = std::system(build_cmd.c_str());
    
    // Clean up temporary workspace intermediate code translation file automatically
    fs::remove(intermediate_filename);

    if (sys_result == 0) {
        std::cout << ">> Compilation Cycle Success! Standalone Application Package created safely: '";
#ifdef _WIN32
        if (fs::path(binary_name).extension().string() != ".exe") {
            std::cout << binary_name << ".exe'\n";
        } else {
            std::cout << binary_name << "'\n";
        }
#else
        std::cout << binary_name << "'\n";
#endif
    }
    return sys_result;
}