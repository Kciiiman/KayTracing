#pragma once

#include "Vulkan.hpp"

namespace Vulkan {
    
    class Device;

    class DeviceMemory{
    public:
        DeviceMemory(const Device& device, size_t size, uint32_t memoryTypeBits, VkMemoryAllocateFlags allocateFLags, VkMemoryPropertyFlags propertyFlags);
        ~DeviceMemory();

        VULKAN_NON_COPIABLE_BUT_MOVABLE(DeviceMemory)

        DeviceMemory(DeviceMemory&& other) noexcept;

        VkDeviceMemory handle() const { return m_DeviceMemory; }

        void* map(size_t offset, size_t size);
        void unMap();

    private:
        uint32_t findMemoryType(const uint32_t typeFilter, const VkMemoryPropertyFlags propertyFlags) const;

    private:
        const Device& m_Device;

        VkDeviceMemory m_DeviceMemory;
    };

}