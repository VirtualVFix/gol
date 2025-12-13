#pragma once

#include "Config.h"
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

/**
 * @brief Orthographic camera with zoom-to-fit functionality
 * 
 * Handles Vulkan's Y-flip convention (Y points down in clip space)
 * Uses C++17 features:
 * - [[nodiscard]] for matrix getters
 * - constexpr where applicable
 */
class Camera {
public:
    Camera(float viewport_width, float viewport_height)
        : m_viewport_width(viewport_width)
        , m_viewport_height(viewport_height)
        , m_position(0.0f, 0.0f, 0.0f)
        , m_zoom(1.0f)
    {
        updateProjectionMatrix();
    }

    // Getters
    [[nodiscard]] const glm::mat4& getProjectionMatrix() const noexcept { return m_projection; }
    [[nodiscard]] const glm::mat4& getViewMatrix() const noexcept { return m_view; }
    [[nodiscard]] glm::mat4 getViewProjectionMatrix() const noexcept { return m_projection * m_view; }
    [[nodiscard]] const glm::vec3& getPosition() const noexcept { return m_position; }
    [[nodiscard]] float getZoom() const noexcept { return m_zoom; }

    // Setters
    void setPosition(const glm::vec3& position) {
        m_position = position;
        updateViewMatrix();
    }

    void setZoom(float zoom) {
        m_zoom = glm::clamp(zoom, Config::Limits::MIN_ZOOM, Config::Limits::MAX_ZOOM);
        updateProjectionMatrix();
    }

    // Pan the camera
    void pan(const glm::vec2& delta) {
        m_position.x += delta.x;
        m_position.y += delta.y;
        updateViewMatrix();
    }

    // Zoom in/out
    void zoom(float delta) {
        m_zoom += delta;
        m_zoom = glm::clamp(m_zoom, Config::Limits::MIN_ZOOM, Config::Limits::MAX_ZOOM);
        updateProjectionMatrix();
    }

    // Update viewport size (e.g., on window resize)
    void setViewportSize(float width, float height) {
        m_viewport_width = width;
        m_viewport_height = height;
        updateProjectionMatrix();
    }

    /**
     * @brief Zoom to fit a bounding box in the viewport
     * 
     * Calculates the optimal zoom and position to fit the entire grid
     * while maintaining aspect ratio.
     * 
     * @param min_x Minimum X coordinate of the bounding box
     * @param max_x Maximum X coordinate of the bounding box
     * @param min_y Minimum Y coordinate of the bounding box
     * @param max_y Maximum Y coordinate of the bounding box
     * @param padding Optional padding factor (default 0.1 = 10% padding)
     */
    void zoomToFit(float min_x, float max_x, float min_y, float max_y, float padding = 0.1f) {
        // Calculate bounding box dimensions
        float bbox_width = max_x - min_x;
        float bbox_height = max_y - min_y;

        if (bbox_width <= 0.0f || bbox_height <= 0.0f) {
            return; // Invalid bounding box
        }

        // Add padding
        bbox_width *= (1.0f + padding);
        bbox_height *= (1.0f + padding);

        // Calculate zoom to fit both dimensions
        float zoom_x = m_viewport_width / bbox_width;
        float zoom_y = m_viewport_height / bbox_height;

        // Use the smaller zoom to ensure everything fits
        m_zoom = glm::min(zoom_x, zoom_y);
        m_zoom = glm::clamp(m_zoom, Config::Limits::MIN_ZOOM, Config::Limits::MAX_ZOOM);

        // Center the camera on the bounding box
        m_position.x = (min_x + max_x) * 0.5f;
        m_position.y = (min_y + max_y) * 0.5f;

        updateProjectionMatrix();
        updateViewMatrix();
    }

    /**
     * @brief Convert screen coordinates to world coordinates
     * 
     * Used for mouse picking / ray casting
     * 
     * @param screen_x Screen X coordinate (0 = left edge)
     * @param screen_y Screen Y coordinate (0 = top edge)
     * @return World coordinates
     */
    [[nodiscard]] glm::vec2 screenToWorld(float screen_x, float screen_y) const {
        // Convert screen coordinates to NDC [-1, 1]
        float ndc_x = (2.0f * screen_x) / m_viewport_width - 1.0f;
        float ndc_y = (2.0f * screen_y) / m_viewport_height - 1.0f;

        // Create NDC point in clip space
        glm::vec4 clip_coords(ndc_x, ndc_y, 0.0f, 1.0f);

        // Transform to world space
        glm::mat4 inv_vp = glm::inverse(getViewProjectionMatrix());
        glm::vec4 world_coords = inv_vp * clip_coords;

        return glm::vec2(world_coords.x, world_coords.y);
    }

private:
    void updateProjectionMatrix() {
        // Calculate orthographic bounds based on viewport and zoom
        float half_width = (m_viewport_width / m_zoom) * 0.5f;
        float half_height = (m_viewport_height / m_zoom) * 0.5f;

        // Create orthographic projection
        // Note: Vulkan clip space has Y pointing down, but we handle it here
        m_projection = glm::ortho(
            -half_width, half_width,    // left, right
            -half_height, half_height,  // bottom, top
            -1.0f, 1.0f                 // near, far
        );

        // Flip Y axis for Vulkan (Y points down in Vulkan clip space)
        // This is the standard way to handle Vulkan's coordinate system
        m_projection[1][1] *= -1.0f;
    }

    void updateViewMatrix() {
        // Create view matrix (camera looking down the -Z axis)
        m_view = glm::translate(glm::mat4(1.0f), -m_position);
    }

    float m_viewport_width;
    float m_viewport_height;
    glm::vec3 m_position;
    float m_zoom;
    glm::mat4 m_projection{1.0f};
    glm::mat4 m_view{1.0f};
};

