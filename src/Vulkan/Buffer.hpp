#pragma once

#include "Vulkan.hpp"
#include "DeviceMemory.hpp"

namespace Vulkan {
    
    class CommandPool;
    class Device;

    class Buffer {
    public:
        Buffer(const Device& device, size_t size, VkBufferUsageFlags usage);
        ~Buffer();

        VULKAN_NON_COPIABLE(Buffer)

		VkBuffer handle() const { return m_Buffer; }

		VkMemoryRequirements getMemoryRequirements() const;
		DeviceMemory allocateMemory(VkMemoryPropertyFlags propertyFlags);
		DeviceMemory allocateMemory(VkMemoryAllocateFlags allocateFlags, VkMemoryPropertyFlags propertyFlags);
		VkDeviceAddress getDeviceAddress() const;
        
        void copyFrom(const CommandPool& commandPool, const Buffer& src, VkDeviceSize size);

    private:
        const Device& m_Device;
        
        VkBuffer m_Buffer;
    };

}