#pragma once

#include "DescriptorBinding.hpp"
#include <vector>

namespace Vulkan {

    class Device;

    class DescriptorPool {
    public:
        DescriptorPool(const Device& device, const std::vector<DescriptorBinding>& descriptorBindings, size_t maxSets);
        ~DescriptorPool();

        VULKAN_NON_COPIABLE(DescriptorPool)

        VkDescriptorPool handle() const { return m_DescriptorPool; }

        const Device& getDevice() const { return m_Device; }

    private:
        const Device& m_Device;
        VkDescriptorPool m_DescriptorPool = VK_NULL_HANDLE; 
    };

}