#include "Application.h"
#include "Config.h"
#include <iostream>
#include <chrono>

Application::Application(uint32_t width, uint32_t height, const char* title)
    : m_window_width(width)
    , m_window_height(height)
{
    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        throw std::runtime_error("Failed to initialize SDL: " + std::string(SDL_GetError()));
    }

    m_window = SDL_CreateWindow(
        title,
        SDL_WINDOWPOS_CENTERED,
        SDL_WINDOWPOS_CENTERED,
        width,
        height,
        SDL_WINDOW_VULKAN | SDL_WINDOW_RESIZABLE
    );

    if (!m_window) {
        SDL_Quit();
        throw std::runtime_error("Failed to create window: " + std::string(SDL_GetError()));
    }

    initialize();
}

Application::~Application() {
    cleanup();
    
    if (m_window) {
        SDL_DestroyWindow(m_window);
    }
    
    SDL_Quit();
}

void Application::initialize() {
    // Initialize Vulkan context
    m_context = std::make_unique<VulkanContext>();
    m_context->initialize(m_window, true);  // Enable validation layers

    // Initialize renderer
    m_renderer = std::make_unique<Renderer>(*m_context);
    m_renderer->initialize(m_window_width, m_window_height);

    // Initialize simulation with Config defaults
    m_simulation = std::make_unique<Simulation>(
        Config::Simulation::DEFAULT_GRID_WIDTH,
        Config::Simulation::DEFAULT_GRID_HEIGHT,
        Config::Simulation::DEFAULT_MAX_LIFETIME
    );
    m_simulation->randomize(Config::Simulation::RANDOM_FILL_PERCENTAGE);

    // Initialize camera
    m_camera = std::make_unique<Camera>(
        static_cast<float>(m_window_width),
        static_cast<float>(m_window_height)
    );
    
    // Zoom to fit the initial grid
    zoomToFit();

    // Initialize GUI (Settings struct now uses Config defaults automatically)
    m_gui = std::make_unique<Gui>();
    m_gui->initialize(m_window, *m_context, *m_renderer);

    std::cout << "Application initialized successfully\n";
}

void Application::cleanup() {
    if (m_context) {
        m_context->waitIdle();
    }

    m_gui.reset();
    m_renderer.reset();
    m_simulation.reset();
    m_camera.reset();
    m_context.reset();
}

void Application::run() {
    m_running = true;
    
    auto last_time = std::chrono::high_resolution_clock::now();
    
    while (m_running) {
        auto current_time = std::chrono::high_resolution_clock::now();
        float delta_time = std::chrono::duration<float>(current_time - last_time).count();
        last_time = current_time;

        processEvents();
        
        if (!m_minimized) {
            update(delta_time);
            render();
        }
    }

    m_context->waitIdle();
}

void Application::processEvents() {
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
        // Let ImGui process events first
        m_gui->processEvent(event);
        
        ImGuiIO& io = ImGui::GetIO();

        switch (event.type) {
            case SDL_QUIT:
                m_running = false;
                break;

            case SDL_WINDOWEVENT:
                if (event.window.event == SDL_WINDOWEVENT_RESIZED ||
                    event.window.event == SDL_WINDOWEVENT_SIZE_CHANGED) {
                    m_window_width = event.window.data1;
                    m_window_height = event.window.data2;
                    
                    if (m_window_width > 0 && m_window_height > 0) {
                        m_renderer->recreateSwapchain(m_window_width, m_window_height);
                        m_camera->setViewportSize(
                            static_cast<float>(m_window_width),
                            static_cast<float>(m_window_height)
                        );
                        m_minimized = false;
                    } else {
                        m_minimized = true;
                    }
                } else if (event.window.event == SDL_WINDOWEVENT_MINIMIZED) {
                    m_minimized = true;
                } else if (event.window.event == SDL_WINDOWEVENT_RESTORED) {
                    m_minimized = false;
                }
                break;

            case SDL_MOUSEBUTTONDOWN:
                if (!io.WantCaptureMouse && event.button.button == SDL_BUTTON_LEFT) {
                    handleMouseClick(event.button.x, event.button.y);
                } else if (!io.WantCaptureMouse && event.button.button == SDL_BUTTON_RIGHT) {
                    m_mouse_dragging = true;
                    m_last_mouse_x = event.button.x;
                    m_last_mouse_y = event.button.y;
                }
                break;

            case SDL_MOUSEBUTTONUP:
                if (event.button.button == SDL_BUTTON_RIGHT) {
                    m_mouse_dragging = false;
                }
                break;

            case SDL_MOUSEMOTION:
                if (!io.WantCaptureMouse && m_mouse_dragging) {
                    int dx = event.motion.x - m_last_mouse_x;
                    int dy = event.motion.y - m_last_mouse_y;
                    handleMouseDrag(dx, dy);
                    m_last_mouse_x = event.motion.x;
                    m_last_mouse_y = event.motion.y;
                }
                break;

            case SDL_MOUSEWHEEL:
                if (!io.WantCaptureMouse) {
                    handleMouseWheel(event.wheel.y);
                }
                break;

            case SDL_KEYDOWN:
                if (!io.WantCaptureKeyboard) {
                    switch (event.key.keysym.sym) {
                        case SDLK_SPACE:
                            m_simulation->togglePause();
                            break;
                        case SDLK_s:
                            if (!m_simulation->isRunning()) {
                                m_simulation->step();
                            }
                            break;
                        case SDLK_r:
                            randomizeSimulation();
                            break;
                        case SDLK_c:
                            m_simulation->clear();
                            break;
                        case SDLK_f:
                            zoomToFit();
                            break;
                        case SDLK_ESCAPE:
                            m_running = false;
                            break;
                    }
                }
                break;
        }
    }
}

void Application::update(float delta_time) {
    // Fixed timestep simulation update
    if (m_simulation->isRunning()) {
        m_simulation_accumulator += delta_time;
        float generation_interval = m_simulation->getGenerationInterval();

        while (m_simulation_accumulator >= generation_interval) {
            m_simulation->updateGeneration();
            m_simulation_accumulator -= generation_interval;
        }
    }
}

void Application::render() {
    // Start ImGui frame
    m_gui->newFrame();

    // Build GUI for this frame
    m_gui->renderUI(
        *m_simulation,
        [this]() { resetSimulation(); },
        [this]() { randomizeSimulation(); },
        [this]() { zoomToFit(); }
    );

    // Begin Vulkan frame
    m_renderer->beginFrame();
    
    // Begin render pass
    m_renderer->beginRenderPass();
    
    // Render the grid
    m_renderer->renderGrid(m_simulation->getCurrentGrid(), *m_camera);
    
    // Render ImGui on top
    VkCommandBuffer cmd = m_renderer->getCurrentCommandBuffer();
    m_gui->render(cmd);
    
    // End render pass and frame
    m_renderer->endRenderPass();
    m_renderer->endFrame();
}

void Application::handleMouseClick(int x, int y) {
    // Convert screen coordinates to world coordinates using ray casting
    glm::vec2 world_pos = m_camera->screenToWorld(
        static_cast<float>(x),
        static_cast<float>(y)
    );

    // Convert world coordinates to grid indices
    // Grid cells are centered at integer coordinates
    int grid_x = static_cast<int>(std::round(world_pos.x));
    int grid_y = static_cast<int>(std::round(world_pos.y));

    // Check if the click is within grid bounds
    const Grid& grid = m_simulation->getCurrentGrid();
    if (grid_x >= 0 && grid_y >= 0 &&
        grid_x < static_cast<int>(grid.getWidth()) &&
        grid_y < static_cast<int>(grid.getHeight())) {
        
        m_simulation->selectEntity(grid_x, grid_y);
        m_gui->getSettings().show_inspector = true;
        
        std::cout << "Selected entity at (" << grid_x << ", " << grid_y << ")\n";
    } else {
        // Clicked outside the grid
        m_simulation->clearSelection();
        m_gui->getSettings().show_inspector = false;
    }
}

void Application::handleMouseDrag(int dx, int dy) {
    // Convert screen delta to world delta
    // The camera zoom affects the conversion rate
    float world_dx = -dx / m_camera->getZoom();
    float world_dy = -dy / m_camera->getZoom();

    m_camera->pan(glm::vec2(world_dx, world_dy));
}

void Application::handleMouseWheel(int delta) {
    // Zoom in/out based on wheel delta
    // Clamp delta to prevent extreme jumps from fast scrolling
    int clamped_delta = std::max(Config::MouseWheel::ZOOM_DELTA_CLAMP_MIN, 
                                 std::min(Config::MouseWheel::ZOOM_DELTA_CLAMP_MAX, delta));
    
    // Use logarithmic scaling for smoother zoom at all levels
    float current_zoom = m_camera->getZoom();
    float zoom_multiplier = 1.0f + (clamped_delta * Config::MouseWheel::ZOOM_STEP_MULTIPLIER);
    float new_zoom = current_zoom * zoom_multiplier;
    
    m_camera->setZoom(new_zoom);
}

void Application::resetSimulation() {
    const auto& settings = m_gui->getSettings();
    m_simulation->reset(
        settings.grid_width,
        settings.grid_height,
        settings.max_lifetime
    );
    m_simulation->randomize(Config::Simulation::RANDOM_FILL_PERCENTAGE);
    zoomToFit();
}

void Application::randomizeSimulation() {
    m_simulation->randomize(Config::Simulation::RANDOM_FILL_PERCENTAGE);
}

void Application::zoomToFit() {
    const Grid& grid = m_simulation->getCurrentGrid();
    
    // Calculate bounding box of the grid
    // Grid cells are centered at integer coordinates from (0,0) to (width-1, height-1)
    float min_x = -0.5f;
    float max_x = grid.getWidth() - 0.5f;
    float min_y = -0.5f;
    float max_y = grid.getHeight() - 0.5f;

    m_camera->zoomToFit(min_x, max_x, min_y, max_y, 0.1f);
}

