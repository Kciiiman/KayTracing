#pragma once

#include "Vulkan.hpp"

namespace Vulkan {

	class Device;
	class DescriptorSetLayout;

    class PipelineLayout {
    public:
        PipelineLayout(const Device& device, const DescriptorSetLayout& descriptorSetLayout);
		~PipelineLayout();

        VULKAN_NON_COPIABLE(PipelineLayout)

        VkPipelineLayout handle() const { return m_PipelineLayout; }
    
    private:
        const Device& m_Device;

        VkPipelineLayout m_PipelineLayout = VK_NULL_HANDLE;
    };

}