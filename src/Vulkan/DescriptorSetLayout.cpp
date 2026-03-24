#include "DescriptorSetLayout.hpp"
#include "Device.hpp"

namespace Vulkan {

    DescriptorSetLayout::DescriptorSetLayout(const Device &device, const std::vector<DescriptorBinding> &descriptorBindings)
        : m_Device(device)
    {
        std::vector<VkDescriptorSetLayoutBinding> layoutBindings;

        for (const auto& binding : descriptorBindings)
        {
            VkDescriptorSetLayoutBinding b = {};
            b.binding = binding.Binding;
            b.descriptorCount = binding.DescriptorCount;
            b.descriptorType = binding.Type;
            b.stageFlags = binding.Stage;
            b.pImmutableSamplers = binding.ImmutableSamplers;

            layoutBindings.push_back(b);
        }

        VkDescriptorSetLayoutCreateInfo layoutInfo = {};
        layoutInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
        layoutInfo.bindingCount = static_cast<uint32_t>(layoutBindings.size());
        layoutInfo.pBindings = layoutBindings.data();

        Check(vkCreateDescriptorSetLayout(m_Device.handle(), &layoutInfo, nullptr, &m_DescriptorSetLayout),
            "create descriptorSetLayout");
    }

    DescriptorSetLayout::~DescriptorSetLayout()
    {
        if (m_DescriptorSetLayout != VK_NULL_HANDLE)
        {
            vkDestroyDescriptorSetLayout(m_Device.handle(), m_DescriptorSetLayout, nullptr);
            m_DescriptorSetLayout = VK_NULL_HANDLE;
        }
    }

}