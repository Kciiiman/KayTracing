#include "Semaphore.hpp"

#include "Device.hpp"

namespace Vulkan {

    Semaphore::Semaphore(const Device &device)
        : m_Device(device)
    {
        VkSemaphoreCreateInfo semaphoreInfo = {};
        semaphoreInfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;

        Check(vkCreateSemaphore(device.handle(), &semaphoreInfo, nullptr, &m_Semaphore),
            "create semaphores");
    }

    Semaphore::~Semaphore()
    {
        if (m_Semaphore != VK_NULL_HANDLE)
        {
            vkDestroySemaphore(m_Device.handle(), m_Semaphore, nullptr);
            m_Semaphore = VK_NULL_HANDLE;
        }
    }

    Semaphore::Semaphore(Semaphore &&other) noexcept
        : m_Device(other.m_Device), m_Semaphore(other.m_Semaphore)
    {
        other.m_Semaphore = VK_NULL_HANDLE;
    }
}