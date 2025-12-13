#pragma once

#include "Entity.h"
#include <vector>
#include <optional>
#include <random>

/**
 * @brief Manages a 2D grid of entities using a contiguous vector for cache efficiency
 * 
 * Uses C++17 features:
 * - std::optional for safe entity access
 * - Data-oriented design with contiguous storage
 * - [[nodiscard]] for critical return values
 */
class Grid {
public:
    Grid(uint32_t width, uint32_t height, uint32_t default_max_lifetime = 100)
        : m_width(width), m_height(height), m_default_max_lifetime(default_max_lifetime) {
        initializeGrid();
    }

    // Getters
    [[nodiscard]] uint32_t getWidth() const noexcept { return m_width; }
    [[nodiscard]] uint32_t getHeight() const noexcept { return m_height; }
    [[nodiscard]] size_t getEntityCount() const noexcept { return m_entities.size(); }

    // Access entity by index (flat array access for performance)
    [[nodiscard]] Entity& operator[](size_t index) noexcept { return m_entities[index]; }
    [[nodiscard]] const Entity& operator[](size_t index) const noexcept { return m_entities[index]; }

    // Access entity by coordinates (returns std::optional for safety)
    [[nodiscard]] std::optional<Entity*> getEntityAt(int32_t x, int32_t y) noexcept {
        if (x < 0 || y < 0 || x >= static_cast<int32_t>(m_width) || y >= static_cast<int32_t>(m_height)) {
            return std::nullopt;
        }
        return &m_entities[y * m_width + x];
    }

    [[nodiscard]] std::optional<const Entity*> getEntityAt(int32_t x, int32_t y) const noexcept {
        if (x < 0 || y < 0 || x >= static_cast<int32_t>(m_width) || y >= static_cast<int32_t>(m_height)) {
            return std::nullopt;
        }
        return &m_entities[y * m_width + x];
    }

    // Convert 2D coordinates to flat index
    [[nodiscard]] size_t coordsToIndex(int32_t x, int32_t y) const noexcept {
        return y * m_width + x;
    }

    // Get contiguous data pointer for rendering
    [[nodiscard]] const Entity* data() const noexcept { return m_entities.data(); }
    [[nodiscard]] Entity* data() noexcept { return m_entities.data(); }

    // Count alive neighbors (Conway's rules use Moore neighborhood)
    [[nodiscard]] uint32_t countAliveNeighbors(int32_t x, int32_t y) const noexcept {
        uint32_t count = 0;
        
        // Check all 8 neighbors
        for (int32_t dy = -1; dy <= 1; ++dy) {
            for (int32_t dx = -1; dx <= 1; ++dx) {
                // Skip the center cell
                if (dx == 0 && dy == 0) continue;
                
                int32_t nx = x + dx;
                int32_t ny = y + dy;
                
                // Boundary check
                if (nx >= 0 && ny >= 0 && nx < static_cast<int32_t>(m_width) && ny < static_cast<int32_t>(m_height)) {
                    if (m_entities[coordsToIndex(nx, ny)].isAlive()) {
                        ++count;
                    }
                }
            }
        }
        
        return count;
    }

    // Randomize the grid with a given probability
    void randomize(float alive_probability = 0.3f) {
        std::random_device rd;
        std::mt19937 gen(rd());
        std::uniform_real_distribution<float> dis(0.0f, 1.0f);

        for (auto& entity : m_entities) {
            if (dis(gen) < alive_probability) {
                entity.setState(Entity::State::Alive);
                entity.resetAge();
            } else {
                entity.setState(Entity::State::Dead);
            }
        }
    }

    // Clear the grid
    void clear() {
        for (auto& entity : m_entities) {
            entity.setState(Entity::State::Dead);
        }
    }

    // Resize the grid (recreates all entities)
    void resize(uint32_t new_width, uint32_t new_height) {
        m_width = new_width;
        m_height = new_height;
        initializeGrid();
    }

    // Set default max lifetime for all entities
    void setDefaultMaxLifetime(uint32_t lifetime) {
        m_default_max_lifetime = lifetime;
        for (auto& entity : m_entities) {
            entity.setMaxLifetime(lifetime);
        }
    }

private:
    void initializeGrid() {
        m_entities.clear();
        m_entities.reserve(m_width * m_height);
        
        for (uint32_t y = 0; y < m_height; ++y) {
            for (uint32_t x = 0; x < m_width; ++x) {
                m_entities.emplace_back(
                    static_cast<int32_t>(x),
                    static_cast<int32_t>(y),
                    Entity::State::Dead,
                    m_default_max_lifetime
                );
            }
        }
    }

    uint32_t m_width;
    uint32_t m_height;
    uint32_t m_default_max_lifetime;
    std::vector<Entity> m_entities;  // Contiguous storage for cache efficiency
};

