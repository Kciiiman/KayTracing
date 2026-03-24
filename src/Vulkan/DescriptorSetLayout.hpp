#pragma once

#include "DescriptorBinding.hpp"
#include <vector>

namespace Vulkan {

    class Device;

    class DescriptorSetLayout {
    public:
        DescriptorSetLayout(const Device& device, const std::vector<DescriptorBinding>& descriptorBindings);
        ~DescriptorSetLayout();

        VULKAN_NON_COPIABLE(DescriptorSetLayout)

        VkDescriptorSetLayout handle() const { return m_DescriptorSetLayout; }

    private:
        const Device& m_Device;
        VkDescriptorSetLayout m_DescriptorSetLayout = VK_NULL_HANDLE;

    };

}