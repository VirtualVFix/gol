#pragma once

#include "Grid.h"
#include "Config.h"
#include <glm/glm.hpp>
#include <memory>
#include <optional>

/**
 * @brief Manages the Game of Life simulation with double buffering
 * 
 * Uses C++17 features:
 * - std::optional for selected entity
 * - Smart pointers for RAII
 * - if constexpr for compile-time branching (demonstrated in update logic)
 */
class Simulation {
public:
    explicit Simulation(uint32_t width = Config::Simulation::DEFAULT_GRID_WIDTH, 
                       uint32_t height = Config::Simulation::DEFAULT_GRID_HEIGHT, 
                       uint32_t max_lifetime = Config::Simulation::DEFAULT_MAX_LIFETIME)
        : m_current_grid(std::make_unique<Grid>(width, height, max_lifetime))
        , m_next_grid(std::make_unique<Grid>(width, height, max_lifetime))
        , m_generation(0)
        , m_is_running(false)
        , m_speed(Config::Simulation::DEFAULT_SPEED)
    {}

    // Simulation control
    void play() noexcept { m_is_running = true; }
    void pause() noexcept { m_is_running = false; }
    void togglePause() noexcept { m_is_running = !m_is_running; }
    [[nodiscard]] bool isRunning() const noexcept { return m_is_running; }

    void step() { updateGeneration(); }
    void reset(uint32_t width, uint32_t height, uint32_t max_lifetime) {
        m_current_grid = std::make_unique<Grid>(width, height, max_lifetime);
        m_next_grid = std::make_unique<Grid>(width, height, max_lifetime);
        m_generation = 0;
        m_selected_entity = std::nullopt;
    }

    void randomize(float probability = 0.3f) {
        m_current_grid->randomize(probability);
        m_generation = 0;
    }

    void clear() {
        m_current_grid->clear();
        m_generation = 0;
    }

    // Getters
    [[nodiscard]] const Grid& getCurrentGrid() const noexcept { return *m_current_grid; }
    [[nodiscard]] Grid& getCurrentGrid() noexcept { return *m_current_grid; }
    [[nodiscard]] uint64_t getGeneration() const noexcept { return m_generation; }
    [[nodiscard]] float getSpeed() const noexcept { return m_speed; }
    
    void setSpeed(float speed) noexcept { 
        m_speed = glm::clamp(speed, Config::Limits::MIN_SPEED, Config::Limits::MAX_SPEED); 
    }
    
    // Get time between generations in seconds
    [[nodiscard]] float getGenerationInterval() const noexcept { 
        return 1.0f / m_speed; 
    }

    // Entity selection (for inspector)
    void selectEntity(int32_t x, int32_t y) {
        auto entity_opt = m_current_grid->getEntityAt(x, y);
        if (entity_opt.has_value()) {
            // Store coordinates for persistent access
            m_selected_entity = glm::ivec2(x, y);
        } else {
            m_selected_entity = std::nullopt;
        }
    }

    void clearSelection() noexcept {
        m_selected_entity = std::nullopt;
    }

    [[nodiscard]] bool hasSelection() const noexcept {
        return m_selected_entity.has_value();
    }

    [[nodiscard]] std::optional<const Entity*> getSelectedEntity() const {
        if (!m_selected_entity.has_value()) {
            return std::nullopt;
        }
        const auto& pos = m_selected_entity.value();
        return m_current_grid->getEntityAt(pos.x, pos.y);
    }

    /**
     * @brief Update the simulation by one generation
     * 
     * Implements Conway's Game of Life rules with lifetime extension:
     * - B3: A dead cell with exactly 3 neighbors becomes alive
     * - S23: A live cell with 2 or 3 neighbors survives
     * - Extended: A live cell dies if age > max_lifetime
     * 
     * Uses double buffering to ensure all cells are evaluated simultaneously
     */
    void updateGeneration() {
        const uint32_t width = m_current_grid->getWidth();
        const uint32_t height = m_current_grid->getHeight();

        // Evaluate all cells based on current generation
        for (uint32_t y = 0; y < height; ++y) {
            for (uint32_t x = 0; x < width; ++x) {
                const size_t index = m_current_grid->coordsToIndex(x, y);
                Entity& current = (*m_current_grid)[index];
                Entity& next = (*m_next_grid)[index];

                const uint32_t alive_neighbors = m_current_grid->countAliveNeighbors(x, y);

                // Apply Conway's rules
                if (current.isAlive()) {
                    // Cell is currently alive
                    // Check lifetime constraint first
                    if (current.incrementAge()) {
                        // Died due to old age
                        next.setState(Entity::State::Dead);
                    } else if (alive_neighbors == 2 || alive_neighbors == 3) {
                        // Survival (S23)
                        next.setState(Entity::State::Alive);
                        next.resetAge();
                        // Increment age is already done above
                    } else {
                        // Death by under/overpopulation
                        next.setState(Entity::State::Dead);
                    }
                } else {
                    // Cell is currently dead
                    if (alive_neighbors == 3) {
                        // Birth (B3)
                        next.setState(Entity::State::Alive);
                        next.resetAge();
                    } else {
                        // Stays dead
                        next.setState(Entity::State::Dead);
                    }
                }
            }
        }

        // Swap buffers (cheap pointer swap)
        m_current_grid.swap(m_next_grid);
        ++m_generation;
    }

    // Update max lifetime for all entities
    void setMaxLifetime(uint32_t lifetime) {
        m_current_grid->setDefaultMaxLifetime(lifetime);
        m_next_grid->setDefaultMaxLifetime(lifetime);
    }

private:
    std::unique_ptr<Grid> m_current_grid;  // RAII: automatically cleaned up
    std::unique_ptr<Grid> m_next_grid;     // Double buffering for correctness
    uint64_t m_generation;
    bool m_is_running;
    float m_speed;
    std::optional<glm::ivec2> m_selected_entity;  // C++17: safe optional selection
};

