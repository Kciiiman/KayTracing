#include "CommandBuffers.hpp"
#include "Device.hpp"
#include "CommandPool.hpp"

namespace Vulkan {

    CommandBuffers::CommandBuffers(const CommandPool &commandPool, uint32_t size)
        : m_CommandPool(commandPool)
    {
        VkCommandBufferAllocateInfo allocInfo = {};
        allocInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
        allocInfo.commandPool = commandPool.handle();
        allocInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
        allocInfo.commandBufferCount = size;

        m_CommandBuffers.resize(size);

        Check(vkAllocateCommandBuffers(commandPool.getDevice().handle(), &allocInfo, m_CommandBuffers.data()),
            "allocate CommandBuffers");
    }

    CommandBuffers::~CommandBuffers()
    {
        if (!m_CommandBuffers.empty())
        {
            vkFreeCommandBuffers(m_CommandPool.getDevice().handle(), m_CommandPool.handle(), static_cast<uint32_t>(m_CommandBuffers.size()), m_CommandBuffers.data());
            m_CommandBuffers.clear();
        }
    }

    VkCommandBuffer CommandBuffers::beginRecord(size_t i)
    {
        VkCommandBufferBeginInfo beginInfo{};
        beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
        beginInfo.flags = VK_COMMAND_BUFFER_USAGE_SIMULTANEOUS_USE_BIT;
        beginInfo.pInheritanceInfo = nullptr; // Optional

        Check(vkBeginCommandBuffer(m_CommandBuffers[i], &beginInfo)
            , "begin record CommandBuffer");

        return m_CommandBuffers[i];
    }

    void CommandBuffers::endRecord(size_t i)
    {
        Check(vkEndCommandBuffer(m_CommandBuffers[i]),
		    "record command buffer");
    }
}