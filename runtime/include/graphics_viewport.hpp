#ifndef AERO_GRAPHICS_VIEWPORT_HPP
#define AERO_GRAPHICS_VIEWPORT_HPP

#include <string>
#include <vector>

class GraphicsViewport {
public:
    GraphicsViewport() = default;
    void init_window(int width, int height, const std::string& title);
    void clear_framebuffer(const std::string& color_hex);
    void render_software_mesh(const std::vector<float>& vertices, const float* transform_matrix);
    
private:
    int win_width = 800;
    int win_height = 600;
    std::string win_title = "";
};

#endif // AERO_GRAPHICS_VIEWPORT_HPP