#pragma once

#include "Vulkan.hpp"
#include <vector>
#include <map>

namespace Vulkan {

	class Buffer;
	class DescriptorPool;
	class DescriptorSetLayout;
	class ImageView;

    class DescriptorSets {
    public:
		DescriptorSets(
			const DescriptorPool& descriptorPool, 
			const DescriptorSetLayout& layout,
		    std::map<uint32_t, VkDescriptorType> bindingTypes, 
			size_t size);

		~DescriptorSets();

        VULKAN_NON_COPIABLE(DescriptorSets)

        VkDescriptorSet handle(size_t index) { return m_DescriptorSets[index]; }

		VkWriteDescriptorSet bind(size_t index, uint32_t binding, const VkDescriptorBufferInfo& bufferInfo, uint32_t count = 1) const;
		VkWriteDescriptorSet bind(size_t index, uint32_t binding, const VkDescriptorImageInfo& imageInfo, uint32_t count = 1) const;
		VkWriteDescriptorSet bind(size_t index, uint32_t binding, const VkWriteDescriptorSetAccelerationStructureKHR& structureInfo, uint32_t count = 1) const;

        void updateDescriptors(const std::vector<VkWriteDescriptorSet>& descriptorWrites);

    private:
        VkDescriptorType getBindingType(uint32_t binding) const;

    private:

        const DescriptorPool& m_DescriptorPool;
        std::map<uint32_t, VkDescriptorType> m_BindingTypes;

        std::vector<VkDescriptorSet> m_DescriptorSets;
    };

}