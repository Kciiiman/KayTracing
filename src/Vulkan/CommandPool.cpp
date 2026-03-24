#include "CommandPool.hpp"

#include "Instance.hpp"
#include "Device.hpp"

namespace Vulkan {
    CommandPool::CommandPool(const Device& device, uint32_t queueFamilyIndex, bool allowReset)
        : m_Device(device)
    {
        VkCommandPoolCreateInfo poolInfo{};
        poolInfo.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
        poolInfo.flags = allowReset ? VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT : 0;
        poolInfo.queueFamilyIndex = queueFamilyIndex;

        Check(vkCreateCommandPool(device.handle(), &poolInfo, nullptr, &m_CommandPool),
            "create CommandPool");
    }
    CommandPool::~CommandPool()
    {
        if (m_CommandPool != VK_NULL_HANDLE)
        {
            vkDestroyCommandPool(m_Device.handle(), m_CommandPool, nullptr);
            m_CommandPool = VK_NULL_HANDLE;
        }
    }
}