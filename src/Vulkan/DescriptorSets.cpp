#include "DescriptorSets.hpp"
#include "DescriptorSetLayout.hpp"
#include "DescriptorPool.hpp"
#include "Device.hpp"
#include <stdexcept>

namespace Vulkan {
    DescriptorSets::DescriptorSets(const DescriptorPool &descriptorPool, const DescriptorSetLayout &layout, std::map<uint32_t, VkDescriptorType> bindingTypes, size_t size)
        : m_DescriptorPool(descriptorPool), m_BindingTypes(bindingTypes)
    {
        std::vector<VkDescriptorSetLayout> layouts(size, layout.handle());

        VkDescriptorSetAllocateInfo allocInfo = {};
        allocInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
        allocInfo.descriptorPool = descriptorPool.handle();
        allocInfo.descriptorSetCount = static_cast<uint32_t>(size);
        allocInfo.pSetLayouts = layouts.data();
        
        m_DescriptorSets.resize(size);

        Check(vkAllocateDescriptorSets(descriptorPool.getDevice().handle(), &allocInfo, m_DescriptorSets.data()), 
            "create DescriptorSets");
    }

    DescriptorSets::~DescriptorSets()
    {
    }

    VkWriteDescriptorSet DescriptorSets::bind(size_t index, uint32_t binding, const VkDescriptorBufferInfo &bufferInfo, uint32_t count) const
    {
        VkWriteDescriptorSet descriptorWrite = {};
        descriptorWrite.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
        descriptorWrite.dstSet = m_DescriptorSets[index];
        descriptorWrite.dstBinding = binding;
        descriptorWrite.dstArrayElement = 0;
        descriptorWrite.descriptorType = getBindingType(binding);
        descriptorWrite.descriptorCount = count;
        descriptorWrite.pBufferInfo = &bufferInfo;

        return descriptorWrite;
    }

    VkWriteDescriptorSet DescriptorSets::bind(size_t index, uint32_t binding, const VkDescriptorImageInfo &imageInfo, uint32_t count) const
    {
        VkWriteDescriptorSet descriptorWrite = {};
        descriptorWrite.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
        descriptorWrite.dstSet = m_DescriptorSets[index];
        descriptorWrite.dstBinding = binding;
        descriptorWrite.dstArrayElement = 0;
        descriptorWrite.descriptorType = getBindingType(binding);
        descriptorWrite.descriptorCount = count;
        descriptorWrite.pImageInfo = &imageInfo;

        return descriptorWrite;
    }

    VkWriteDescriptorSet DescriptorSets::bind(size_t index, uint32_t binding, const VkWriteDescriptorSetAccelerationStructureKHR &structureInfo, uint32_t count) const
    {
        VkWriteDescriptorSet descriptorWrite = {};
        descriptorWrite.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
        descriptorWrite.dstSet = m_DescriptorSets[index];
        descriptorWrite.dstBinding = binding;
        descriptorWrite.dstArrayElement = 0;
        descriptorWrite.descriptorType = getBindingType(binding);
        descriptorWrite.descriptorCount = count;
        descriptorWrite.pNext = &structureInfo;

        return descriptorWrite;
    }

    void DescriptorSets::updateDescriptors(const std::vector<VkWriteDescriptorSet> &descriptorWrites)
    {
        vkUpdateDescriptorSets(m_DescriptorPool.getDevice().handle(),
        static_cast<uint32_t>(descriptorWrites.size()),
        descriptorWrites.data(), 0, nullptr);
    }

    VkDescriptorType DescriptorSets::getBindingType(uint32_t binding) const
    {
        const auto it = m_BindingTypes.find(binding);
        if (it == m_BindingTypes.end())
        {
            throw std::invalid_argument("binding not found");
        }

        return it->second;
    }
}