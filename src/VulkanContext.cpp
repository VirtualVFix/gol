#include "VulkanContext.h"
#include <cstring>
#include <iostream>
#include <set>
#include <stdexcept>
#include <string>

void VulkanContext::initialize(SDL_Window *window, bool enable_validation) {
  m_validation_enabled = enable_validation;
  createInstance(window, enable_validation);
  createSurface(window);
  pickPhysicalDevice();
  createLogicalDevice();
}

void VulkanContext::cleanup() {
  if (m_device != VK_NULL_HANDLE) {
    vkDestroyDevice(m_device, nullptr);
    m_device = VK_NULL_HANDLE;
  }

  if (m_surface != VK_NULL_HANDLE) {
    vkDestroySurfaceKHR(m_instance, m_surface, nullptr);
    m_surface = VK_NULL_HANDLE;
  }

  if (m_debug_messenger != VK_NULL_HANDLE && m_validation_enabled) {
    auto func = (PFN_vkDestroyDebugUtilsMessengerEXT)vkGetInstanceProcAddr(
        m_instance, "vkDestroyDebugUtilsMessengerEXT");
    if (func != nullptr) {
      func(m_instance, m_debug_messenger, nullptr);
    }
    m_debug_messenger = VK_NULL_HANDLE;
  }

  if (m_instance != VK_NULL_HANDLE) {
    vkDestroyInstance(m_instance, nullptr);
    m_instance = VK_NULL_HANDLE;
  }
}

void VulkanContext::createInstance(SDL_Window *window, bool enable_validation) {
  if (enable_validation && !checkValidationLayerSupport()) {
    std::cerr << "Warning: Validation layers requested but not available. "
                 "Disabling validation.\n";
    m_validation_enabled = false;
    enable_validation = false;
  }

  VkApplicationInfo app_info{};
  app_info.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
  app_info.pApplicationName = "Conway's Game of Life";
  app_info.applicationVersion = VK_MAKE_VERSION(1, 0, 0);
  app_info.pEngineName = "No Engine";
  app_info.engineVersion = VK_MAKE_VERSION(1, 0, 0);
  app_info.apiVersion = VK_API_VERSION_1_2;

  VkInstanceCreateInfo create_info{};
  create_info.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
  create_info.pApplicationInfo = &app_info;

  // Get required extensions (including SDL2 and platform-specific)
  auto extensions = getRequiredExtensions(window, enable_validation);
  create_info.enabledExtensionCount = static_cast<uint32_t>(extensions.size());
  create_info.ppEnabledExtensionNames = extensions.data();

#ifdef __APPLE__
  // CRITICAL: Enable portability enumeration for MoltenVK
  // This prevents VK_ERROR_INCOMPATIBLE_DRIVER on macOS
  create_info.flags |= VK_INSTANCE_CREATE_ENUMERATE_PORTABILITY_BIT_KHR;
#endif

  // Enable validation layers if requested
  VkDebugUtilsMessengerCreateInfoEXT debug_create_info{};
  if (enable_validation) {
    create_info.enabledLayerCount =
        static_cast<uint32_t>(m_validation_layers.size());
    create_info.ppEnabledLayerNames = m_validation_layers.data();

    // Setup debug messenger creation info
    debug_create_info.sType =
        VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT;
    debug_create_info.messageSeverity =
        VK_DEBUG_UTILS_MESSAGE_SEVERITY_VERBOSE_BIT_EXT |
        VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT |
        VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT;
    debug_create_info.messageType =
        VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT |
        VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT |
        VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT;
    debug_create_info.pfnUserCallback = debugCallback;

    create_info.pNext = &debug_create_info;
  } else {
    create_info.enabledLayerCount = 0;
    create_info.pNext = nullptr;
  }

  VkResult result = vkCreateInstance(&create_info, nullptr, &m_instance);
  if (result != VK_SUCCESS) {
    throw std::runtime_error("Failed to create Vulkan instance! Error code: " +
                             std::to_string(result));
  }

  // Create debug messenger
  if (enable_validation) {
    auto func = (PFN_vkCreateDebugUtilsMessengerEXT)vkGetInstanceProcAddr(
        m_instance, "vkCreateDebugUtilsMessengerEXT");
    if (func != nullptr) {
      result =
          func(m_instance, &debug_create_info, nullptr, &m_debug_messenger);
      if (result != VK_SUCCESS) {
        std::cerr << "Warning: Failed to create debug messenger\n";
      }
    }
  }

  std::cout << "Vulkan instance created successfully\n";
}

void VulkanContext::createSurface(SDL_Window *window) {
  if (!SDL_Vulkan_CreateSurface(window, m_instance, &m_surface)) {
    throw std::runtime_error("Failed to create Vulkan surface: " +
                             std::string(SDL_GetError()));
  }
}

void VulkanContext::pickPhysicalDevice() {
  uint32_t device_count = 0;
  vkEnumeratePhysicalDevices(m_instance, &device_count, nullptr);

  if (device_count == 0) {
    throw std::runtime_error("Failed to find GPUs with Vulkan support!");
  }

  std::vector<VkPhysicalDevice> devices(device_count);
  vkEnumeratePhysicalDevices(m_instance, &device_count, devices.data());

  // Pick the first suitable device
  for (const auto &device : devices) {
    if (isDeviceSuitable(device)) {
      m_physical_device = device;
      break;
    }
  }

  if (m_physical_device == VK_NULL_HANDLE) {
    throw std::runtime_error("Failed to find a suitable GPU!");
  }

  VkPhysicalDeviceProperties device_properties;
  vkGetPhysicalDeviceProperties(m_physical_device, &device_properties);
  std::cout << "Selected GPU: " << device_properties.deviceName << "\n";
}

void VulkanContext::createLogicalDevice() {
  m_queue_families = findQueueFamilies(m_physical_device);

  std::vector<VkDeviceQueueCreateInfo> queue_create_infos;
  std::set<uint32_t> unique_queue_families = {
      m_queue_families.graphics_family.value(),
      m_queue_families.present_family.value()};

  float queue_priority = 1.0f;
  for (uint32_t queue_family : unique_queue_families) {
    VkDeviceQueueCreateInfo queue_create_info{};
    queue_create_info.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
    queue_create_info.queueFamilyIndex = queue_family;
    queue_create_info.queueCount = 1;
    queue_create_info.pQueuePriorities = &queue_priority;
    queue_create_infos.push_back(queue_create_info);
  }

  VkPhysicalDeviceFeatures device_features{};
  // Enable any required features here (e.g., fillModeNonSolid for wireframe)

  VkDeviceCreateInfo create_info{};
  create_info.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
  create_info.queueCreateInfoCount =
      static_cast<uint32_t>(queue_create_infos.size());
  create_info.pQueueCreateInfos = queue_create_infos.data();
  create_info.pEnabledFeatures = &device_features;
  create_info.enabledExtensionCount =
      static_cast<uint32_t>(m_device_extensions.size());
  create_info.ppEnabledExtensionNames = m_device_extensions.data();

  // Validation layers (deprecated for devices, but for compatibility)
  if (m_validation_enabled) {
    create_info.enabledLayerCount =
        static_cast<uint32_t>(m_validation_layers.size());
    create_info.ppEnabledLayerNames = m_validation_layers.data();
  } else {
    create_info.enabledLayerCount = 0;
  }

  VkResult result =
      vkCreateDevice(m_physical_device, &create_info, nullptr, &m_device);
  if (result != VK_SUCCESS) {
    throw std::runtime_error("Failed to create logical device! Error code: " +
                             std::to_string(result));
  }

  // Get queue handles
  vkGetDeviceQueue(m_device, m_queue_families.graphics_family.value(), 0,
                   &m_graphics_queue);
  vkGetDeviceQueue(m_device, m_queue_families.present_family.value(), 0,
                   &m_present_queue);

  std::cout << "Vulkan logical device created successfully\n";
}

bool VulkanContext::checkValidationLayerSupport() const {
  uint32_t layer_count;
  vkEnumerateInstanceLayerProperties(&layer_count, nullptr);

  std::vector<VkLayerProperties> available_layers(layer_count);
  vkEnumerateInstanceLayerProperties(&layer_count, available_layers.data());

  for (const char *layer_name : m_validation_layers) {
    bool layer_found = false;

    for (const auto &layer_properties : available_layers) {
      if (strcmp(layer_name, layer_properties.layerName) == 0) {
        layer_found = true;
        break;
      }
    }

    if (!layer_found) {
      return false;
    }
  }

  return true;
}

std::vector<const char *>
VulkanContext::getRequiredExtensions(SDL_Window *window,
                                     bool enable_validation) const {
  // Get SDL2 required extensions
  uint32_t sdl_extension_count = 0;
  if (!SDL_Vulkan_GetInstanceExtensions(window, &sdl_extension_count,
                                        nullptr)) {
    throw std::runtime_error("Failed to get SDL Vulkan extensions count");
  }

  std::vector<const char *> extensions(sdl_extension_count);
  if (!SDL_Vulkan_GetInstanceExtensions(window, &sdl_extension_count,
                                        extensions.data())) {
    throw std::runtime_error("Failed to get SDL Vulkan extensions");
  }

  // Add debug utils extension if validation is enabled
  if (enable_validation) {
    extensions.push_back(VK_EXT_DEBUG_UTILS_EXTENSION_NAME);
  }

#ifdef __APPLE__
  // CRITICAL: Enable portability enumeration extension for MoltenVK
  extensions.push_back(VK_KHR_PORTABILITY_ENUMERATION_EXTENSION_NAME);
  extensions.push_back(VK_KHR_GET_PHYSICAL_DEVICE_PROPERTIES_2_EXTENSION_NAME);
#endif

  return extensions;
}

VulkanContext::QueueFamilyIndices
VulkanContext::findQueueFamilies(VkPhysicalDevice device) const {
  QueueFamilyIndices indices;

  uint32_t queue_family_count = 0;
  vkGetPhysicalDeviceQueueFamilyProperties(device, &queue_family_count,
                                           nullptr);

  std::vector<VkQueueFamilyProperties> queue_families(queue_family_count);
  vkGetPhysicalDeviceQueueFamilyProperties(device, &queue_family_count,
                                           queue_families.data());

  uint32_t i = 0;
  for (const auto &queue_family : queue_families) {
    // Check for graphics support
    if (queue_family.queueFlags & VK_QUEUE_GRAPHICS_BIT) {
      indices.graphics_family = i;
    }

    // Check for present support
    VkBool32 present_support = false;
    vkGetPhysicalDeviceSurfaceSupportKHR(device, i, m_surface,
                                         &present_support);
    if (present_support) {
      indices.present_family = i;
    }

    if (indices.isComplete()) {
      break;
    }

    i++;
  }

  return indices;
}

bool VulkanContext::isDeviceSuitable(VkPhysicalDevice device) const {
  QueueFamilyIndices indices = findQueueFamilies(device);
  bool extensions_supported = checkDeviceExtensionSupport(device);

  // Check swapchain support
  bool swapchain_adequate = false;
  if (extensions_supported) {
    uint32_t format_count, present_mode_count;
    vkGetPhysicalDeviceSurfaceFormatsKHR(device, m_surface, &format_count,
                                         nullptr);
    vkGetPhysicalDeviceSurfacePresentModesKHR(device, m_surface,
                                              &present_mode_count, nullptr);
    swapchain_adequate = (format_count > 0) && (present_mode_count > 0);
  }

  return indices.isComplete() && extensions_supported && swapchain_adequate;
}

bool VulkanContext::checkDeviceExtensionSupport(VkPhysicalDevice device) const {
  uint32_t extension_count;
  vkEnumerateDeviceExtensionProperties(device, nullptr, &extension_count,
                                       nullptr);

  std::vector<VkExtensionProperties> available_extensions(extension_count);
  vkEnumerateDeviceExtensionProperties(device, nullptr, &extension_count,
                                       available_extensions.data());

  std::set<std::string> required_extensions(m_device_extensions.begin(),
                                            m_device_extensions.end());

  for (const auto &extension : available_extensions) {
    required_extensions.erase(extension.extensionName);
  }

  return required_extensions.empty();
}

VKAPI_ATTR VkBool32 VKAPI_CALL VulkanContext::debugCallback(
    VkDebugUtilsMessageSeverityFlagBitsEXT message_severity,
    VkDebugUtilsMessageTypeFlagsEXT message_type,
    const VkDebugUtilsMessengerCallbackDataEXT *callback_data,
    void *user_data) {

  (void)message_type;
  (void)user_data;

  // Only print warnings and errors
  if (message_severity >= VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT) {
    std::cerr << "Vulkan validation layer: " << callback_data->pMessage << "\n";
  }

  return VK_FALSE;
}
