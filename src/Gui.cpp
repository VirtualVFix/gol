#include "Gui.h"
#include "Config.h"
#include <iostream>

void Gui::initialize(SDL_Window* window, VulkanContext& context, Renderer& renderer) {
    // Setup Dear ImGui context
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;

    // Setup style
    ImGui::StyleColorsDark();

    // Create descriptor pool for ImGui
    VkDescriptorPoolSize pool_sizes[] = {
        { VK_DESCRIPTOR_TYPE_SAMPLER, 1000 },
        { VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1000 },
        { VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, 1000 },
        { VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1000 },
        { VK_DESCRIPTOR_TYPE_UNIFORM_TEXEL_BUFFER, 1000 },
        { VK_DESCRIPTOR_TYPE_STORAGE_TEXEL_BUFFER, 1000 },
        { VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 1000 },
        { VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1000 },
        { VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC, 1000 },
        { VK_DESCRIPTOR_TYPE_STORAGE_BUFFER_DYNAMIC, 1000 },
        { VK_DESCRIPTOR_TYPE_INPUT_ATTACHMENT, 1000 }
    };

    VkDescriptorPoolCreateInfo pool_info{};
    pool_info.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
    pool_info.flags = VK_DESCRIPTOR_POOL_CREATE_FREE_DESCRIPTOR_SET_BIT;
    pool_info.maxSets = 1000;
    pool_info.poolSizeCount = static_cast<uint32_t>(std::size(pool_sizes));
    pool_info.pPoolSizes = pool_sizes;

    if (vkCreateDescriptorPool(context.getDevice(), &pool_info, nullptr, &m_imgui_descriptor_pool) != VK_SUCCESS) {
        throw std::runtime_error("Failed to create ImGui descriptor pool!");
    }

    // Setup Platform/Renderer backends
    ImGui_ImplSDL2_InitForVulkan(window);
    
    ImGui_ImplVulkan_InitInfo init_info{};
    init_info.Instance = context.getInstance();
    init_info.PhysicalDevice = context.getPhysicalDevice();
    init_info.Device = context.getDevice();
    init_info.QueueFamily = context.getQueueFamilies().graphics_family.value();
    init_info.Queue = context.getGraphicsQueue();
    init_info.PipelineCache = VK_NULL_HANDLE;
    init_info.DescriptorPool = m_imgui_descriptor_pool;
    init_info.MinImageCount = 2;
    init_info.ImageCount = 2;
    init_info.Allocator = nullptr;
    init_info.CheckVkResultFn = nullptr;
    
    // Pipeline info - RenderPass, Subpass, and MSAASamples moved here in newer ImGui
    init_info.PipelineInfoMain.RenderPass = renderer.getRenderPass();
    init_info.PipelineInfoMain.Subpass = 0;
    init_info.PipelineInfoMain.MSAASamples = VK_SAMPLE_COUNT_1_BIT;

    ImGui_ImplVulkan_Init(&init_info);

    // Font texture is now automatically handled by ImGui backend

    m_initialized = true;
    std::cout << "GUI initialized successfully\n";
}

void Gui::cleanup() {
    if (m_initialized) {
        ImGui_ImplVulkan_Shutdown();
        ImGui_ImplSDL2_Shutdown();
        ImGui::DestroyContext();
        m_initialized = false;
    }

    if (m_imgui_descriptor_pool != VK_NULL_HANDLE) {
        // Note: We don't destroy the descriptor pool here as it's handled by Vulkan context cleanup
        m_imgui_descriptor_pool = VK_NULL_HANDLE;
    }
}

void Gui::newFrame() {
    ImGui_ImplVulkan_NewFrame();
    ImGui_ImplSDL2_NewFrame();
    ImGui::NewFrame();
}

void Gui::render(VkCommandBuffer command_buffer) {
    ImGui::Render();
    ImGui_ImplVulkan_RenderDrawData(ImGui::GetDrawData(), command_buffer);
}

void Gui::processEvent(const SDL_Event& event) {
    ImGui_ImplSDL2_ProcessEvent(&event);
}

void Gui::renderUI(Simulation& simulation, const std::function<void()>& on_reset,
                   const std::function<void()>& on_randomize, const std::function<void()>& on_zoom_fit) {
    if (m_settings.show_controls) {
        renderControlPanel(simulation, on_reset, on_randomize, on_zoom_fit);
    }
    
    if (m_settings.show_inspector && simulation.hasSelection()) {
        renderInspector(simulation);
    }
    
    if (m_settings.show_stats) {
        renderStats(simulation);
    }
}

void Gui::renderControlPanel(Simulation& simulation, const std::function<void()>& on_reset,
                             const std::function<void()>& on_randomize, const std::function<void()>& on_zoom_fit) {
    ImGui::Begin("Control Panel", &m_settings.show_controls);

    ImGui::Text("Conway's Game of Life");
    ImGui::Separator();

    // Play/Pause controls
    if (simulation.isRunning()) {
        if (ImGui::Button("Pause")) {
            simulation.pause();
        }
        if (ImGui::IsItemHovered()) {
            ImGui::SetTooltip("Pause simulation (Hotkey: SPACE)");
        }
    } else {
        if (ImGui::Button("Play")) {
            simulation.play();
        }
        if (ImGui::IsItemHovered()) {
            ImGui::SetTooltip("Start automatic simulation (Hotkey: SPACE)");
        }
    }
    
    ImGui::SameLine();
    if (ImGui::Button("Step")) {
        simulation.step();
    }
    if (ImGui::IsItemHovered()) {
        ImGui::SetTooltip("Advance one generation manually (Hotkey: S when paused)");
    }

    ImGui::Separator();

    // Speed control with mouse wheel support
    m_settings.speed = simulation.getSpeed();
    if (ImGui::SliderFloat("Speed (gen/s)", &m_settings.speed, 
                          Config::Limits::MIN_SPEED, Config::Limits::MAX_SPEED, "%.1f")) {
        simulation.setSpeed(m_settings.speed);
    }
    if (ImGui::IsItemHovered() && ImGui::GetIO().MouseWheel != 0.0f) {
        m_settings.speed += ImGui::GetIO().MouseWheel * Config::MouseWheel::SPEED_MULTIPLIER;
        m_settings.speed = std::max(Config::Limits::MIN_SPEED, 
                                   std::min(Config::Limits::MAX_SPEED, m_settings.speed));
        simulation.setSpeed(m_settings.speed);
    }
    if (ImGui::IsItemHovered()) {
        ImGui::SetTooltip("Simulation speed: How many generations per second to calculate.\n"
                         "Higher = faster evolution, Lower = easier to observe.\n"
                         "Use mouse wheel to adjust (±%.1f per tick)", 
                         Config::MouseWheel::SPEED_MULTIPLIER);
    }

    ImGui::Separator();

    // Grid parameters
    ImGui::Text("Grid Configuration");
    
    // Width control with mouse wheel support
    ImGui::InputInt("Width", &m_settings.grid_width);
    if (ImGui::IsItemHovered() && ImGui::GetIO().MouseWheel != 0.0f) {
        m_settings.grid_width += static_cast<int>(ImGui::GetIO().MouseWheel * Config::MouseWheel::GRID_SIZE_MULTIPLIER);
    }
    m_settings.grid_width = std::max(Config::Limits::MIN_GRID_WIDTH, 
                                    std::min(Config::Limits::MAX_GRID_WIDTH, m_settings.grid_width));
    if (ImGui::IsItemHovered()) {
        ImGui::SetTooltip("Grid width: Number of cells horizontally (%d-%d).\n"
                         "Larger grids = more complex patterns but lower performance.\n"
                         "Use mouse wheel to adjust (±%d per tick)",
                         Config::Limits::MIN_GRID_WIDTH, Config::Limits::MAX_GRID_WIDTH,
                         Config::MouseWheel::GRID_SIZE_MULTIPLIER);
    }
    
    // Height control with mouse wheel support
    ImGui::InputInt("Height", &m_settings.grid_height);
    if (ImGui::IsItemHovered() && ImGui::GetIO().MouseWheel != 0.0f) {
        m_settings.grid_height += static_cast<int>(ImGui::GetIO().MouseWheel * Config::MouseWheel::GRID_SIZE_MULTIPLIER);
    }
    m_settings.grid_height = std::max(Config::Limits::MIN_GRID_HEIGHT, 
                                     std::min(Config::Limits::MAX_GRID_HEIGHT, m_settings.grid_height));
    if (ImGui::IsItemHovered()) {
        ImGui::SetTooltip("Grid height: Number of cells vertically (%d-%d).\n"
                         "Larger grids = more complex patterns but lower performance.\n"
                         "Use mouse wheel to adjust (±%d per tick)",
                         Config::Limits::MIN_GRID_HEIGHT, Config::Limits::MAX_GRID_HEIGHT,
                         Config::MouseWheel::GRID_SIZE_MULTIPLIER);
    }
    
    // Max Lifetime control with mouse wheel support
    ImGui::InputInt("Max Lifetime", &m_settings.max_lifetime);
    if (ImGui::IsItemHovered() && ImGui::GetIO().MouseWheel != 0.0f) {
        m_settings.max_lifetime += static_cast<int>(ImGui::GetIO().MouseWheel * Config::MouseWheel::LIFETIME_MULTIPLIER);
    }
    m_settings.max_lifetime = std::max(Config::Limits::MIN_LIFETIME, 
                                      std::min(Config::Limits::MAX_LIFETIME, m_settings.max_lifetime));
    if (ImGui::IsItemHovered()) {
        ImGui::SetTooltip("Max Lifetime: Maximum generations a cell can live (%d-%d).\n"
                         "Controls how long cells survive before dying of old age.\n"
                         "Color changes from green (young) to red (old).\n"
                         "Use mouse wheel to adjust (±%d per tick)",
                         Config::Limits::MIN_LIFETIME, Config::Limits::MAX_LIFETIME,
                         Config::MouseWheel::LIFETIME_MULTIPLIER);
    }

    if (ImGui::Button("Apply & Reset")) {
        simulation.setMaxLifetime(m_settings.max_lifetime);
        on_reset();
    }
    if (ImGui::IsItemHovered()) {
        ImGui::SetTooltip("Apply grid configuration and reset simulation.\n"
                         "Creates a new grid with specified dimensions.\n"
                         "Initializes with random 30%% alive cells.");
    }

    ImGui::SameLine();
    if (ImGui::Button("Randomize")) {
        on_randomize();
    }
    if (ImGui::IsItemHovered()) {
        ImGui::SetTooltip("Randomize current grid (Hotkey: R)\n"
                         "Fills 30%% of cells with random alive entities.");
    }

    ImGui::Separator();

    // Camera controls
    if (ImGui::Button("Zoom to Fit")) {
        on_zoom_fit();
    }
    if (ImGui::IsItemHovered()) {
        ImGui::SetTooltip("Zoom camera to fit entire grid (Hotkey: F)\n"
                         "Centers and scales view to show all cells.");
    }

    ImGui::Separator();

    // View options
    ImGui::Checkbox("Show Inspector", &m_settings.show_inspector);
    if (ImGui::IsItemHovered()) {
        ImGui::SetTooltip("Show/hide Entity Inspector panel.\n"
                         "Click on cells to inspect their properties.");
    }
    
    ImGui::Checkbox("Show Stats", &m_settings.show_stats);
    if (ImGui::IsItemHovered()) {
        ImGui::SetTooltip("Show/hide Statistics panel.\n"
                         "Displays generation count, alive cells, and FPS.");
    }

    ImGui::End();
}

void Gui::renderInspector(Simulation& simulation) {
    ImGui::Begin("Entity Inspector", &m_settings.show_inspector);

    auto entity_opt = simulation.getSelectedEntity();
    if (entity_opt.has_value()) {
        const Entity* entity = entity_opt.value();
        
        ImGui::Text("Selected Entity");
        ImGui::Separator();
        
        ImGui::Text("Position: (%d, %d)", entity->getX(), entity->getY());
        
        const char* status = entity->isAlive() ? "Alive" : "Dead";
        ImVec4 status_color = entity->isAlive() ? ImVec4(0.0f, 1.0f, 0.0f, 1.0f) : ImVec4(1.0f, 0.0f, 0.0f, 1.0f);
        ImGui::TextColored(status_color, "Status: %s", status);
        
        ImGui::Text("Age: %u", entity->getAge());
        ImGui::Text("Max Lifetime: %u", entity->getMaxLifetime());
        
        // Progress bar for lifetime
        if (entity->getMaxLifetime() > 0) {
            float progress = static_cast<float>(entity->getAge()) / static_cast<float>(entity->getMaxLifetime());
            ImGui::ProgressBar(progress, ImVec2(-1, 0), "");
        }

        ImGui::Separator();
        ImGui::Text("Click outside to deselect");
    } else {
        ImGui::Text("No entity selected");
        simulation.clearSelection();
        m_settings.show_inspector = false;
    }

    ImGui::End();
}

void Gui::renderStats(const Simulation& simulation) {
    ImGui::SetNextWindowPos(ImVec2(10, 10), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowBgAlpha(0.35f);
    
    ImGuiWindowFlags window_flags = ImGuiWindowFlags_NoDecoration | 
                                     ImGuiWindowFlags_AlwaysAutoResize |
                                     ImGuiWindowFlags_NoSavedSettings | 
                                     ImGuiWindowFlags_NoFocusOnAppearing | 
                                     ImGuiWindowFlags_NoNav;
    
    ImGui::Begin("Stats", &m_settings.show_stats, window_flags);
    
    ImGui::Text("Generation: %llu", simulation.getGeneration());
    ImGui::Text("Grid: %ux%u", simulation.getCurrentGrid().getWidth(), simulation.getCurrentGrid().getHeight());
    ImGui::Text("Entities: %zu", simulation.getCurrentGrid().getEntityCount());
    
    // Count alive entities
    uint32_t alive_count = 0;
    const Grid& grid = simulation.getCurrentGrid();
    for (size_t i = 0; i < grid.getEntityCount(); i++) {
        if (grid[i].isAlive()) {
            alive_count++;
        }
    }
    ImGui::Text("Alive: %u (%.1f%%)", alive_count, 
                100.0f * alive_count / static_cast<float>(grid.getEntityCount()));
    
    ImGui::Text("FPS: %.1f", ImGui::GetIO().Framerate);
    
    ImGui::End();
}

