#include "Fence.hpp"

#include "Device.hpp"

namespace Vulkan {

    Fence::Fence(const Device &device, bool signaled)
        : m_Device(device)
    {
        VkFenceCreateInfo fenceInfo = {};
        fenceInfo.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
        fenceInfo.flags = signaled ? VK_FENCE_CREATE_SIGNALED_BIT : 0;

        Check(vkCreateFence(device.handle(), &fenceInfo, nullptr, &m_Fence),
            "create fence");
    }

    Fence::~Fence()
    {
        if (m_Fence != VK_NULL_HANDLE)
        {
            vkDestroyFence(m_Device.handle(), m_Fence, nullptr);
            m_Fence = VK_NULL_HANDLE;
        }
    }

    Fence::Fence(Fence &&other) noexcept
        : m_Device(other.m_Device), m_Fence(other.m_Fence)
    {
        other.m_Fence = VK_NULL_HANDLE;
    }

    void Fence::reset()
    {
        Check(vkResetFences(m_Device.handle(), 1, &m_Fence),
            "reset fence");
    }

    void Fence::wait(uint64_t timeout)
    {
        Check(vkWaitForFences(m_Device.handle(), 1, &m_Fence, VK_TRUE, timeout),
            "wait for fence");
    }
}