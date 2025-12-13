#pragma once

#include <cstdint>

/**
 * @brief Represents a single cell in Conway's Game of Life
 * 
 * Uses C++17 features:
 * - enum class for type-safe state representation
 * - [[nodiscard]] to prevent ignoring return values
 * - constexpr for compile-time evaluation
 */
class Entity {
public:
    enum class State : uint8_t {
        Dead = 0,
        Alive = 1
    };

    // Constructor with C++17 default member initializers
    Entity() = default;
    explicit Entity(int32_t x, int32_t y, State state = State::Dead, uint32_t max_lifetime = 100)
        : m_x(x), m_y(y), m_state(state), m_age(0), m_max_lifetime(max_lifetime) {}

    // Getters (marked [[nodiscard]] to enforce return value usage)
    [[nodiscard]] constexpr int32_t getX() const noexcept { return m_x; }
    [[nodiscard]] constexpr int32_t getY() const noexcept { return m_y; }
    [[nodiscard]] constexpr State getState() const noexcept { return m_state; }
    [[nodiscard]] constexpr uint32_t getAge() const noexcept { return m_age; }
    [[nodiscard]] constexpr uint32_t getMaxLifetime() const noexcept { return m_max_lifetime; }
    [[nodiscard]] constexpr bool isAlive() const noexcept { return m_state == State::Alive; }

    // Setters
    void setState(State state) noexcept { m_state = state; }
    void setMaxLifetime(uint32_t lifetime) noexcept { m_max_lifetime = lifetime; }
    
    // Increment age (returns true if entity should die due to lifetime)
    [[nodiscard]] bool incrementAge() noexcept {
        if (m_state == State::Alive) {
            ++m_age;
            return m_age > m_max_lifetime;
        }
        return false;
    }

    // Reset age when entity becomes alive
    void resetAge() noexcept { m_age = 0; }

    // For rendering: get color based on age (normalized 0-1)
    [[nodiscard]] float getNormalizedAge() const noexcept {
        if (m_max_lifetime == 0) return 0.0f;
        return static_cast<float>(m_age) / static_cast<float>(m_max_lifetime);
    }

private:
    int32_t m_x{0};
    int32_t m_y{0};
    State m_state{State::Dead};
    uint32_t m_age{0};
    uint32_t m_max_lifetime{100};
};

