#pragma once

#include "Vulkan.hpp"

namespace Vulkan
{
    struct DescriptorBinding
	{
		uint32_t Binding; 
		uint32_t DescriptorCount; 
		VkDescriptorType Type; 
		VkShaderStageFlags Stage; 
        const VkSampler* ImmutableSamplers = nullptr;
	};
} 
