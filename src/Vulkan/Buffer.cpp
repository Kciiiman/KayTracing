#include "Buffer.hpp"
#include "Device.hpp"
#include "SingleTimeCommands.hpp"

namespace Vulkan {
    Buffer::Buffer(const Device &device, size_t size, VkBufferUsageFlags usage)
        : m_Device(device)
    {
        VkBufferCreateInfo bufferInfo = {};
        bufferInfo.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
        bufferInfo.size = size;
        bufferInfo.usage = usage;
        bufferInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

        Check(vkCreateBuffer(device.handle(), &bufferInfo, nullptr, &m_Buffer),
            "create buffer");
    }
    Buffer::~Buffer()
    {
        if (m_Buffer != VK_NULL_HANDLE)
        {
            vkDestroyBuffer(m_Device.handle(), m_Buffer, nullptr);
            m_Buffer = VK_NULL_HANDLE;
        }

    }

    VkMemoryRequirements Buffer::getMemoryRequirements() const
    {
        VkMemoryRequirements requirements;
        vkGetBufferMemoryRequirements(m_Device.handle(), m_Buffer, &requirements);
        return requirements;
    }

    DeviceMemory Buffer::allocateMemory(VkMemoryPropertyFlags propertyFlags)
    {
        return allocateMemory(0, propertyFlags);
    }

    DeviceMemory Buffer::allocateMemory(VkMemoryAllocateFlags allocateFlags, VkMemoryPropertyFlags propertyFlags)
    {
        const auto requirements = getMemoryRequirements();
        DeviceMemory memory(m_Device, requirements.size, requirements.memoryTypeBits, allocateFlags, propertyFlags);

        Check(vkBindBufferMemory(m_Device.handle(), m_Buffer, memory.handle(), 0),
            "bind buffer memory");

        return memory;
    }
    
    VkDeviceAddress Buffer::getDeviceAddress() const
    {
        VkBufferDeviceAddressInfo info = {};
        info.sType = VK_STRUCTURE_TYPE_BUFFER_DEVICE_ADDRESS_INFO;
        info.pNext = nullptr;
        info.buffer = m_Buffer;

        return vkGetBufferDeviceAddress(m_Device.handle(), &info);
    }

    void Buffer::copyFrom(const CommandPool &commandPool, const Buffer &src, VkDeviceSize size)
    {
        SingleTimeCommands::submit(commandPool, [&](VkCommandBuffer commandBuffer)
        {
            VkBufferCopy copyRegion = {};
            copyRegion.srcOffset = 0; // Optional
            copyRegion.dstOffset = 0; // Optional
            copyRegion.size = size;

            vkCmdCopyBuffer(commandBuffer, src.handle(), m_Buffer, 1, &copyRegion);
        });
    }
}