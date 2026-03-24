#include "DeviceMemory.hpp"
#include "Device.hpp"

#include <stdexcept>

namespace Vulkan {

    DeviceMemory::DeviceMemory(const Device &device, size_t size, uint32_t memoryTypeBits, VkMemoryAllocateFlags allocateFLags, VkMemoryPropertyFlags propertyFlags)
        : m_Device(device)
    {
        VkMemoryAllocateFlagsInfo flagsInfo = {};
        flagsInfo.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_FLAGS_INFO;
        flagsInfo.pNext = nullptr;
        flagsInfo.flags = allocateFLags;
        
        VkMemoryAllocateInfo allocInfo = {};
        allocInfo.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
        allocInfo.pNext = &flagsInfo;
        allocInfo.allocationSize = size;
        allocInfo.memoryTypeIndex = findMemoryType(memoryTypeBits, propertyFlags);

        Check(vkAllocateMemory(device.handle(), &allocInfo, nullptr, &m_DeviceMemory),
            "allocate memory");
    }

    DeviceMemory::~DeviceMemory()
    {
        if (m_DeviceMemory != VK_NULL_HANDLE)
        {
            vkFreeMemory(m_Device.handle(), m_DeviceMemory, nullptr);
            m_DeviceMemory = VK_NULL_HANDLE;
        }
    }

    DeviceMemory::DeviceMemory(DeviceMemory&& other) noexcept
        : m_Device(other.m_Device), m_DeviceMemory(other.m_DeviceMemory)
    {
        other.m_DeviceMemory = VK_NULL_HANDLE;
    }

    void *DeviceMemory::map(size_t offset, size_t size)
    {
        void* data;
        Check(vkMapMemory(m_Device.handle(), m_DeviceMemory, offset, size, 0, &data),
            "map memory");

        return data;
    }

    void DeviceMemory::unMap()
    {
        vkUnmapMemory(m_Device.handle(), m_DeviceMemory);
    }

    uint32_t DeviceMemory::findMemoryType(const uint32_t typeFilter, const VkMemoryPropertyFlags propertyFlags) const
    {
        VkPhysicalDeviceMemoryProperties memProperties;
        vkGetPhysicalDeviceMemoryProperties(m_Device.getPhysicalDevice(), &memProperties);

        for (uint32_t i = 0; i != memProperties.memoryTypeCount; ++i)
        {
            if ((typeFilter & (1 << i)) && (memProperties.memoryTypes[i].propertyFlags & propertyFlags) == propertyFlags)
            {
                return i;
            }
        }

        throw std::runtime_error("failed to find suitable memory type");
    }
}


