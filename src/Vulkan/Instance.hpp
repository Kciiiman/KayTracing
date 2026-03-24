#pragma once

#include "Vulkan.hpp"

#include <vector>
#include <optional>
#include <string>
#include <memory>

namespace Vulkan {
    
    class Window;

    class Instance
    {
    public:        
      Instance(const Window& window, const std::vector<const char*>& validationLayers, uint32_t vulkanVersion);
      ~Instance();
      
      VULKAN_NON_COPIABLE(Instance)

      VkInstance handle() const { return m_Instance; }
      const Window& getWindow() const { return m_Window; }

      const std::vector<VkExtensionProperties>& getExtensions() const { return m_Extensions; }
      const std::vector<VkLayerProperties>& getLayers() const { return m_Layers; }
      const std::vector<VkPhysicalDevice>& getPhysicalDevices() const { return m_PhysicalDevices; }
      const std::vector<const char*>& getValidationLayers() const { return m_ValidationLayers; }

    private:
      void getVulkanExtensions();
      void getVulkanLayers();
      void getVulkanPhysicalDevices();

      static void checkVulkanMinimumVersion(uint32_t minVersion);
      static void checkVulkanValidationLayerSupport(const std::vector<const char*>& validationLayers);

    private:
      const Window& m_Window;
      VkInstance m_Instance;

      const std::vector<const char*> m_ValidationLayers;
      std::vector<VkExtensionProperties> m_Extensions;
      std::vector<VkLayerProperties> m_Layers;
      std::vector<VkPhysicalDevice> m_PhysicalDevices;
    };

}