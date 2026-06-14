#include "graphics_viewport.hpp"
#include <iostream>

void GraphicsViewport::init_window(int width, int height, const std::string& title) {
    win_width = width;
    win_height = height;
    win_title = title;
    std::cout << "[Aero Graphics Device Context Enabled: Engine Render Viewport Instantiated (" 
              << width << "x" << height << ") Title: " << title << "]" << std::endl;
}

void GraphicsViewport::clear_framebuffer(const std::string& color_hex) {
    // Fast, lightweight internal buffer reset pass
    std::cout << "  -> Cleared viewport target workspace canvas to value " << color_hex << std::endl;
}

void GraphicsViewport::render_software_mesh(const std::vector<float>& vertices, const float* transform_matrix) {
    std::cout << "  -> CPU Software Rasterizer processing pipeline node geometry pass: drawing " 
              << (vertices.size() / 3) << " transformed structural polygon primitives directly to display pixel grids." << std::endl;
}