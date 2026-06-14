@echo off
echo Building Chola 2.0 Compiler Core...
g++ -std=c++20 -O3 -I src -I runtime/include src/main.cpp src/lexer.cpp src/parser.cpp src/analyzer.cpp src/codegen/native.cpp src/codegen/ffi_bridge.cpp runtime/src/memory_arena.cpp runtime/src/math_3d.cpp runtime/src/graphics_viewport.cpp -o chola.exe
if %errorlevel% equ 0 (
    echo Toolchain Compiled! Use chola.exe to process source code files.
)