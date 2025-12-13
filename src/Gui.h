#pragma once

#include "VulkanContext.h"
#include "Renderer.h"
#include "Simulation.h"
#include "Config.h"
#include <SDL2/SDL.h>
#include <imgui.h>
#include <imgui_impl_sdl2.h>
#include <imgui_impl_vulkan.h>
#include <functional>

/**
 * @brief Manages Dear ImGui integration with Vulkan
 * 
 * Provides UI controls for the simulation and inspector window
 * Uses C++17 features:
 * - std::optional for selected entity display
 * - std::function for callbacks
 */
class Gui {
public:
    struct Settings {
        bool show_controls{Config::GUI::DEFAULT_SHOW_CONTROLS};
        bool show_inspector{Config::GUI::DEFAULT_SHOW_INSPECTOR};
        bool show_stats{Config::GUI::DEFAULT_SHOW_STATS};
        
        // Simulation parameters
        float speed{Config::Simulation::DEFAULT_SPEED};
        int grid_width{Config::Simulation::DEFAULT_GRID_WIDTH};
        int grid_height{Config::Simulation::DEFAULT_GRID_HEIGHT};
        int max_lifetime{Config::Simulation::DEFAULT_MAX_LIFETIME};
    };

    Gui() = default;
    ~Gui() { cleanup(); }

    // Disable copy, enable move
    Gui(const Gui&) = delete;
    Gui& operator=(const Gui&) = delete;
    Gui(Gui&&) noexcept = default;
    Gui& operator=(Gui&&) noexcept = default;

    void initialize(SDL_Window* window, VulkanContext& context, Renderer& renderer);
    void cleanup();

    void newFrame();
    void render(VkCommandBuffer command_buffer);
    
    void renderUI(Simulation& simulation, const std::function<void()>& on_reset,
                  const std::function<void()>& on_randomize, const std::function<void()>& on_zoom_fit);

    void processEvent(const SDL_Event& event);

    [[nodiscard]] const Settings& getSettings() const noexcept { return m_settings; }
    [[nodiscard]] Settings& getSettings() noexcept { return m_settings; }

private:
    void renderControlPanel(Simulation& simulation, const std::function<void()>& on_reset,
                           const std::function<void()>& on_randomize, const std::function<void()>& on_zoom_fit);
    void renderInspector(Simulation& simulation);
    void renderStats(const Simulation& simulation);

    Settings m_settings;
    VkDescriptorPool m_imgui_descriptor_pool{VK_NULL_HANDLE};
    bool m_initialized{false};
};

