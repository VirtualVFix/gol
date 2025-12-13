#pragma once

#include "Camera.h"
#include "Grid.h"
#include "VulkanContext.h"
#include <array>
#include <glm/glm.hpp>
#include <vector>

/**
 * @brief Manages Vulkan rendering pipeline with instanced rendering
 *
 * Implements:
 * - Swapchain management with recreation on resize
 * - Graphics pipeline with instanced rendering
 * - Double buffering (frames in flight) for synchronization
 * - Dynamic instance buffer updates
 *
 * Uses C++17 features:
 * - std::array for fixed-size containers
 * - Structured bindings for tuple unpacking
 * - [[nodiscard]] for critical return values
 */
class Renderer {
public:
  static constexpr uint32_t MAX_FRAMES_IN_FLIGHT = 2;

  // Instance data for GPU (must match shader layout)
  struct InstanceData {
    glm::vec2 position; // World position
    glm::vec4 color;    // RGBA color
    float scale;        // Cell scale
    uint32_t state;     // 0 = dead, 1 = alive
    float padding[2];   // Alignment padding
  };

  explicit Renderer(VulkanContext &context) : m_context(context) {}
  ~Renderer() { cleanup(); }

  // Disable copy and move (has reference member)
  Renderer(const Renderer &) = delete;
  Renderer &operator=(const Renderer &) = delete;
  Renderer(Renderer &&) noexcept = default;
  Renderer &operator=(Renderer &&) noexcept = delete;

  void initialize(uint32_t width, uint32_t height);
  void cleanup();

  // Main rendering function
  void beginFrame();
  void endFrame();
  void beginRenderPass();
  void endRenderPass();
  void renderGrid(const Grid &grid, const Camera &camera);

  // Swapchain management
  void recreateSwapchain(uint32_t width, uint32_t height);
  void waitForFrame();

  // Getters for ImGui integration
  [[nodiscard]] VkRenderPass getRenderPass() const noexcept {
    return m_render_pass;
  }
  [[nodiscard]] VkCommandBuffer getCurrentCommandBuffer() const noexcept {
    return m_command_buffers[m_current_frame];
  }
  [[nodiscard]] uint32_t getCurrentFrame() const noexcept {
    return m_current_frame;
  }
  [[nodiscard]] uint32_t getImageIndex() const noexcept {
    return m_image_index;
  }

private:
  // Initialization helpers
  void createSwapchain();
  void createImageViews();
  void createRenderPass();
  void createFramebuffers();
  void createCommandPool();
  void createCommandBuffers();
  void createSyncObjects();
  void createDescriptorSetLayout();
  void createGraphicsPipeline();
  void createVertexBuffer();
  void createInstanceBuffer();
  void createUniformBuffers();
  void createDescriptorPool();
  void createDescriptorSets();

  // Cleanup helpers
  void cleanupSwapchain();

  // Update helpers
  void updateUniformBuffer(uint32_t current_image, const Camera &camera);
  void updateInstanceBuffer(const Grid &grid);

  // Utility
  [[nodiscard]] VkSurfaceFormatKHR chooseSwapSurfaceFormat(
      const std::vector<VkSurfaceFormatKHR> &available_formats) const;
  [[nodiscard]] VkPresentModeKHR chooseSwapPresentMode(
      const std::vector<VkPresentModeKHR> &available_present_modes) const;
  [[nodiscard]] VkExtent2D
  chooseSwapExtent(const VkSurfaceCapabilitiesKHR &capabilities) const;
  [[nodiscard]] uint32_t findMemoryType(uint32_t type_filter,
                                        VkMemoryPropertyFlags properties) const;
  [[nodiscard]] VkShaderModule
  createShaderModule(const std::vector<char> &code) const;

  void createBuffer(VkDeviceSize size, VkBufferUsageFlags usage,
                    VkMemoryPropertyFlags properties, VkBuffer &buffer,
                    VkDeviceMemory &buffer_memory);
  void copyBuffer(VkBuffer src_buffer, VkBuffer dst_buffer, VkDeviceSize size);

  // Uniform buffer object (matches shader)
  struct UniformBufferObject {
    alignas(16) glm::mat4 view_projection;
  };

  VulkanContext &m_context;

  // Swapchain
  VkSwapchainKHR m_swapchain{VK_NULL_HANDLE};
  std::vector<VkImage> m_swapchain_images;
  std::vector<VkImageView> m_swapchain_image_views;
  std::vector<VkFramebuffer> m_swapchain_framebuffers;
  VkFormat m_swapchain_image_format{};
  VkExtent2D m_swapchain_extent{};

  // Pipeline
  VkRenderPass m_render_pass{VK_NULL_HANDLE};
  VkDescriptorSetLayout m_descriptor_set_layout{VK_NULL_HANDLE};
  VkPipelineLayout m_pipeline_layout{VK_NULL_HANDLE};
  VkPipeline m_graphics_pipeline{VK_NULL_HANDLE};

  // Command buffers
  VkCommandPool m_command_pool{VK_NULL_HANDLE};
  std::vector<VkCommandBuffer> m_command_buffers;

  // Synchronization (double buffering)
  std::array<VkSemaphore, MAX_FRAMES_IN_FLIGHT> m_image_available_semaphores;
  std::array<VkSemaphore, MAX_FRAMES_IN_FLIGHT> m_render_finished_semaphores;
  std::array<VkFence, MAX_FRAMES_IN_FLIGHT> m_in_flight_fences;
  uint32_t m_current_frame{0};
  uint32_t m_image_index{0};

  // Vertex buffer (single quad for all instances)
  VkBuffer m_vertex_buffer{VK_NULL_HANDLE};
  VkDeviceMemory m_vertex_buffer_memory{VK_NULL_HANDLE};

  // Instance buffer (dynamic, updated each frame)
  VkBuffer m_instance_buffer{VK_NULL_HANDLE};
  VkDeviceMemory m_instance_buffer_memory{VK_NULL_HANDLE};
  uint32_t m_instance_count{0};
  uint32_t m_max_instance_count{0};

  // Uniform buffers (one per frame in flight)
  std::array<VkBuffer, MAX_FRAMES_IN_FLIGHT> m_uniform_buffers;
  std::array<VkDeviceMemory, MAX_FRAMES_IN_FLIGHT> m_uniform_buffers_memory;
  std::array<void *, MAX_FRAMES_IN_FLIGHT> m_uniform_buffers_mapped;

  // Descriptors
  VkDescriptorPool m_descriptor_pool{VK_NULL_HANDLE};
  std::array<VkDescriptorSet, MAX_FRAMES_IN_FLIGHT> m_descriptor_sets;

  uint32_t m_window_width{0};
  uint32_t m_window_height{0};
};
