#pragma once

/**
 * @file Config.h
 * @brief Centralized configuration for Conway's Game of Life
 *
 * All adjustable parameters, limits, and default values are defined here
 * for easy tuning and maintenance.
 */

namespace Config {

// =============================================================================
// SIMULATION DEFAULTS
// =============================================================================

namespace Simulation {
constexpr int DEFAULT_GRID_WIDTH = 256;
constexpr int DEFAULT_GRID_HEIGHT = 256;
constexpr int DEFAULT_MAX_LIFETIME = 16;
constexpr float DEFAULT_SPEED = 10.0f;         // generations per second
constexpr float RANDOM_FILL_PERCENTAGE = 0.3f; // 30% alive cells
} // namespace Simulation

// =============================================================================
// SIMULATION LIMITS
// =============================================================================

namespace Limits {
// Grid size constraints
constexpr int MIN_GRID_WIDTH = 10;
constexpr int MAX_GRID_WIDTH = 512;
constexpr int MIN_GRID_HEIGHT = 10;
constexpr int MAX_GRID_HEIGHT = 512;

// Lifetime constraints
constexpr int MIN_LIFETIME = 1;
constexpr int MAX_LIFETIME = 512;

// Speed constraints (generations per second)
constexpr float MIN_SPEED = 0.1f;
constexpr float MAX_SPEED = 100.0f;

// Zoom constraints
constexpr float MIN_ZOOM = 1.5f;
constexpr float MAX_ZOOM = 10.0f;
} // namespace Limits

// =============================================================================
// MOUSE WHEEL SENSITIVITY
// =============================================================================

namespace MouseWheel {
// Mouse wheel scroll multipliers for UI controls
constexpr float SPEED_MULTIPLIER = 0.5f; // ±0.5 gen/s per scroll
constexpr int GRID_SIZE_MULTIPLIER = 2;  // ±2 cells per scroll
constexpr int LIFETIME_MULTIPLIER = 5;   // ±5 generations per scroll

// Mouse wheel zoom settings
constexpr int ZOOM_DELTA_CLAMP_MIN = -3; // Prevent extreme zoom jumps
constexpr int ZOOM_DELTA_CLAMP_MAX = 3;
constexpr float ZOOM_STEP_MULTIPLIER = 0.1f; // 10% zoom change per tick
} // namespace MouseWheel

// =============================================================================
// CAMERA SETTINGS
// =============================================================================

namespace Camera {
constexpr float DEFAULT_ZOOM = 1.0f;
constexpr float ZOOM_TO_FIT_PADDING = 0.1f; // 10% padding around grid
} // namespace Camera

// =============================================================================
// RENDERING SETTINGS
// =============================================================================

namespace Rendering {
constexpr float CELL_SCALE = 1.0f;      // No gap between cells
constexpr int MAX_FRAMES_IN_FLIGHT = 2; // Double buffering
} // namespace Rendering

// =============================================================================
// GUI SETTINGS
// =============================================================================

namespace GUI {
// Default visibility
constexpr bool DEFAULT_SHOW_CONTROLS = true;
constexpr bool DEFAULT_SHOW_INSPECTOR = false;
constexpr bool DEFAULT_SHOW_STATS = true;
} // namespace GUI

// =============================================================================
// COLOR SETTINGS
// =============================================================================

namespace Colors {
// Cell colors (RGBA)
struct CellColor {
  float r, g, b, a;
};

// Dead cell color
constexpr CellColor DEAD_CELL = {0.1f, 0.1f, 0.1f, 1.0f}; // Dark gray

// Alive cell color interpolation (young to old)
constexpr CellColor YOUNG_CELL = {0.2f, 0.8f, 0.3f, 1.0f}; // Green
constexpr CellColor OLD_CELL = {1.0f, 0.2f, 0.3f, 1.0f};   // Red
} // namespace Colors

} // namespace Config
