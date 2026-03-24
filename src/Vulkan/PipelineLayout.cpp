#include "PipelineLayout.hpp"
#include "Device.hpp"
#include "DescriptorSetLayout.hpp"


namespace Vulkan
{
    PipelineLayout::PipelineLayout(const Device &device, const DescriptorSetLayout &descriptorSetLayout)
        : m_Device(device)
    {
        VkDescriptorSetLayout descriptorSetLayouts[] = { descriptorSetLayout.handle() };

        VkPipelineLayoutCreateInfo pipelineLayoutInfo{};
        pipelineLayoutInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
        pipelineLayoutInfo.setLayoutCount = 1; // Optional
        pipelineLayoutInfo.pSetLayouts = descriptorSetLayouts; // Optional
        pipelineLayoutInfo.pushConstantRangeCount = 0; // Optional
        pipelineLayoutInfo.pPushConstantRanges = nullptr; // Optional

        Check(vkCreatePipelineLayout(device.handle(), &pipelineLayoutInfo, nullptr, &m_PipelineLayout),
            "create PipelineLayout");
    }

    PipelineLayout::~PipelineLayout()
    {
        if (m_PipelineLayout != VK_NULL_HANDLE)
        {
            vkDestroyPipelineLayout(m_Device.handle(), m_PipelineLayout, nullptr);
            m_PipelineLayout = VK_NULL_HANDLE;
        }
    }
}
