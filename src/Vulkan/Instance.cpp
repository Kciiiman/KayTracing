#include "Instance.hpp"
#include "Version.hpp"
#include "Enumerate.hpp"
#include "SwapChain.hpp"
#include "Window.hpp"

#include <stdexcept>
#include <iostream>
#include <sstream>
#include <set>

#define VK_USE_PLATFORM_WIN32_KHR
#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>

namespace Vulkan {
    Instance::Instance(const Window &window, const std::vector<const char *> &validationLayers, uint32_t vulkanVersion)
        : m_Window(window), m_ValidationLayers(validationLayers)
    {
        // Check the minimum version.
        checkVulkanMinimumVersion(vulkanVersion);

        // Get the list of required extensions.
        auto extensions = window.getRequiredInstanceExtensions();

        // Check the validation layers and add them to the list of required extensions.
	    checkVulkanValidationLayerSupport(validationLayers);

        if (!validationLayers.empty())
        {
            extensions.push_back(VK_EXT_DEBUG_UTILS_EXTENSION_NAME);
        }

        // Create the Vulkan instance.
        VkApplicationInfo appInfo = {};
        appInfo.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
        appInfo.pApplicationName = "RayTracer";
        appInfo.applicationVersion = VK_MAKE_VERSION(1, 0, 0);
        appInfo.pEngineName = "No Engine";
        appInfo.engineVersion = VK_MAKE_VERSION(1, 0, 0);
        appInfo.apiVersion = vulkanVersion;

        VkInstanceCreateInfo createInfo = {};
        createInfo.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
        createInfo.pApplicationInfo = &appInfo;
        createInfo.enabledExtensionCount = static_cast<uint32_t>(extensions.size());
        createInfo.ppEnabledExtensionNames = extensions.data();
        createInfo.enabledLayerCount = static_cast<uint32_t>(validationLayers.size());
        createInfo.ppEnabledLayerNames = validationLayers.data();

        Check(vkCreateInstance(&createInfo, nullptr, &m_Instance),
		    "create instance");

        getVulkanPhysicalDevices();
        getVulkanLayers();
        getVulkanExtensions();
    }

    Instance::~Instance()
    {
        if (m_Instance != VK_NULL_HANDLE)
        {
            vkDestroyInstance(m_Instance, nullptr);
            m_Instance = VK_NULL_HANDLE;
        }
    }

    void Instance::getVulkanExtensions()
    {
        getEnumerateVector(static_cast<const char*>(nullptr), vkEnumerateInstanceExtensionProperties, m_Extensions);
    }

    void Instance::getVulkanLayers()
    {
        getEnumerateVector(vkEnumerateInstanceLayerProperties, m_Layers);
    }

    void Instance::getVulkanPhysicalDevices()
    {
        getEnumerateVector(m_Instance, vkEnumeratePhysicalDevices, m_PhysicalDevices);

        if (m_PhysicalDevices.empty())
        {
            throw std::runtime_error("found no Vulkan physical devices");
        }
    }

    void Instance::checkVulkanMinimumVersion(uint32_t minVersion)
    {
        uint32_t version;
        Check(vkEnumerateInstanceVersion(&version),
            "query instance version");

        if (minVersion > version)
        {
            std::ostringstream out;
            out << "minimum required version not found (required " << Version(minVersion);
            out << ", found " << Version(version) << ")";

            throw std::runtime_error(out.str());
        }
    }

    void Instance::checkVulkanValidationLayerSupport(const std::vector<const char *> &validationLayers)
    {
        const auto availableLayers = getEnumerateVector(vkEnumerateInstanceLayerProperties);

        for (const char* layer : validationLayers)
        {
            auto result = std::find_if(availableLayers.begin(), availableLayers.end(), [layer](const VkLayerProperties& layerProperties)
            {
                return strcmp(layer, layerProperties.layerName) == 0;
            });

            if (result == availableLayers.end())
            {
                throw std::runtime_error("could not find the requested validation layer: '" + std::string(layer) + "'");
            }
        }
    }
}