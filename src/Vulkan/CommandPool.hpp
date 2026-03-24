#pragma once

#include "Vulkan.hpp"

namespace Vulkan {
    
    class Device;

    class CommandPool {
    public:
        CommandPool(const Device& device, uint32_t queueFamilyIndex, bool allowReset = true);
        ~CommandPool();

        VULKAN_NON_COPIABLE(CommandPool)

        VkCommandPool handle() const { return m_CommandPool; }

        const Device& getDevice() const { return m_Device; }

    private:
        const Device& m_Device;

        VkCommandPool m_CommandPool = VK_NULL_HANDLE;
    };

}