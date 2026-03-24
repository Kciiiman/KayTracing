#pragma once

#include "Vulkan.hpp"

namespace Vulkan {

    class Instance;

    class DebugUtilsMessenger {
    public:
        DebugUtilsMessenger(const Instance& instance, VkDebugUtilsMessageSeverityFlagBitsEXT threshold = VK_DEBUG_UTILS_MESSAGE_SEVERITY_VERBOSE_BIT_EXT);
        ~DebugUtilsMessenger();

        VULKAN_NON_COPIABLE(DebugUtilsMessenger)

        VkResult CreateDebugUtilsMessengerEXT(VkInstance instance, const VkDebugUtilsMessengerCreateInfoEXT* pCreateInfo,
                const VkAllocationCallbacks* pAllocator, VkDebugUtilsMessengerEXT* pDebugMessenger);

        void DestroyDebugUtilsMessengerEXT(VkInstance instance, VkDebugUtilsMessengerEXT debugMessenger,
             const VkAllocationCallbacks* pAllocator);
    private:
        const Instance& m_Instance;
        VkDebugUtilsMessageSeverityFlagBitsEXT m_Threshold;
        VkDebugUtilsMessengerEXT m_DebugMessenger = VK_NULL_HANDLE;
    };
}