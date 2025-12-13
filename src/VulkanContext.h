#pragma once

#include <SDL2/SDL.h>
#include <SDL2/SDL_vulkan.h>
#include <optional>
#include <vector>
#include <vulkan/vulkan.h>

/**
 * @brief Manages Vulkan instance, physical device, logical device, and queues
 *
 * Handles platform-specific requirements:
 * - macOS: MoltenVK portability extensions
 * - Windows: Native Vulkan
 *
 * Uses C++17 features:
 * - std::optional for queue family indices
 * - [[nodiscard]] for critical return values
 * - RAII wrapper pattern
 */
class VulkanContext {
public:
  struct QueueFamilyIndices {
    std::optional<uint32_t> graphics_family;
    std::optional<uint32_t> present_family;

    [[nodiscard]] bool isComplete() const {
      return graphics_family.has_value() && present_family.has_value();
    }
  };

  VulkanContext() = default;
  ~VulkanContext() { cleanup(); }

  // Disable copy and move (has const members)
  VulkanContext(const VulkanContext &) = delete;
  VulkanContext &operator=(const VulkanContext &) = delete;
  VulkanContext(VulkanContext &&) noexcept = default;
  VulkanContext &operator=(VulkanContext &&) noexcept = delete;

  void initialize(SDL_Window *window, bool enable_validation = true);
  void cleanup();

  // Getters
  [[nodiscard]] VkInstance getInstance() const noexcept { return m_instance; }
  [[nodiscard]] VkPhysicalDevice getPhysicalDevice() const noexcept {
    return m_physical_device;
  }
  [[nodiscard]] VkDevice getDevice() const noexcept { return m_device; }
  [[nodiscard]] VkQueue getGraphicsQueue() const noexcept {
    return m_graphics_queue;
  }
  [[nodiscard]] VkQueue getPresentQueue() const noexcept {
    return m_present_queue;
  }
  [[nodiscard]] VkSurfaceKHR getSurface() const noexcept { return m_surface; }
  [[nodiscard]] const QueueFamilyIndices &getQueueFamilies() const noexcept {
    return m_queue_families;
  }

  // Wait for device to be idle
  void waitIdle() const { vkDeviceWaitIdle(m_device); }

private:
  void createInstance(SDL_Window *window, bool enable_validation);
  void createSurface(SDL_Window *window);
  void pickPhysicalDevice();
  void createLogicalDevice();

  [[nodiscard]] bool checkValidationLayerSupport() const;
  [[nodiscard]] std::vector<const char *>
  getRequiredExtensions(SDL_Window *window, bool enable_validation) const;
  [[nodiscard]] QueueFamilyIndices
  findQueueFamilies(VkPhysicalDevice device) const;
  [[nodiscard]] bool isDeviceSuitable(VkPhysicalDevice device) const;
  [[nodiscard]] bool checkDeviceExtensionSupport(VkPhysicalDevice device) const;

  static VKAPI_ATTR VkBool32 VKAPI_CALL
  debugCallback(VkDebugUtilsMessageSeverityFlagBitsEXT message_severity,
                VkDebugUtilsMessageTypeFlagsEXT message_type,
                const VkDebugUtilsMessengerCallbackDataEXT *callback_data,
                void *user_data);

  VkInstance m_instance{VK_NULL_HANDLE};
  VkPhysicalDevice m_physical_device{VK_NULL_HANDLE};
  VkDevice m_device{VK_NULL_HANDLE};
  VkSurfaceKHR m_surface{VK_NULL_HANDLE};
  VkQueue m_graphics_queue{VK_NULL_HANDLE};
  VkQueue m_present_queue{VK_NULL_HANDLE};
  VkDebugUtilsMessengerEXT m_debug_messenger{VK_NULL_HANDLE};

  QueueFamilyIndices m_queue_families;
  bool m_validation_enabled{false};

  // Required device extensions
  const std::vector<const char *> m_device_extensions = {
      VK_KHR_SWAPCHAIN_EXTENSION_NAME,
#ifdef __APPLE__
      "VK_KHR_portability_subset" // Required for MoltenVK
#endif
  };

  const std::vector<const char *> m_validation_layers = {
      "VK_LAYER_KHRONOS_validation"};
};
