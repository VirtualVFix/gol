#pragma once

#include "VulkanContext.h"
#include "Renderer.h"
#include "Simulation.h"
#include "Camera.h"
#include "Gui.h"
#include <SDL2/SDL.h>
#include <memory>

/**
 * @brief Main application class that orchestrates the Game of Life
 * 
 * Manages:
 * - Main loop with fixed timestep for simulation
 * - Window and event handling
 * - Mouse picking / ray casting
 * - Integration of all components
 * 
 * Uses C++17 features:
 * - std::unique_ptr for RAII
 * - Structured bindings for event handling
 */
class Application {
public:
    Application(uint32_t width = 1280, uint32_t height = 720, const char* title = "Conway's Game of Life");
    ~Application();

    // Disable copy, enable move
    Application(const Application&) = delete;
    Application& operator=(const Application&) = delete;
    Application(Application&&) noexcept = default;
    Application& operator=(Application&&) noexcept = default;

    void run();

private:
    void initialize();
    void cleanup();
    
    void processEvents();
    void update(float delta_time);
    void render();
    
    // Mouse picking
    void handleMouseClick(int x, int y);
    void handleMouseDrag(int dx, int dy);
    void handleMouseWheel(int delta);
    
    // Callbacks for GUI
    void resetSimulation();
    void randomizeSimulation();
    void zoomToFit();

    SDL_Window* m_window{nullptr};
    uint32_t m_window_width;
    uint32_t m_window_height;
    bool m_running{false};
    bool m_minimized{false};

    // Core components (using unique_ptr for explicit ownership and RAII)
    std::unique_ptr<VulkanContext> m_context;
    std::unique_ptr<Renderer> m_renderer;
    std::unique_ptr<Simulation> m_simulation;
    std::unique_ptr<Camera> m_camera;
    std::unique_ptr<Gui> m_gui;

    // Mouse state
    bool m_mouse_dragging{false};
    int m_last_mouse_x{0};
    int m_last_mouse_y{0};

    // Timing for fixed timestep simulation
    float m_simulation_accumulator{0.0f};
};

