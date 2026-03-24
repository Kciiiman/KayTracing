#include "DescriptorPool.hpp"

#include "Device.hpp"

namespace Vulkan {

    DescriptorPool::DescriptorPool(const Device& device, const std::vector<DescriptorBinding>& descriptorBindings, size_t maxSets)
        : m_Device(device)
    {
        std::vector<VkDescriptorPoolSize> poolSizes;

        for (const auto& binding : descriptorBindings)
        {
            poolSizes.push_back(
                VkDescriptorPoolSize{
                    binding.Type,
                     static_cast<uint32_t>(binding.DescriptorCount*maxSets 
                    )}
            );
        }

        VkDescriptorPoolCreateInfo poolInfo = {};
        poolInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
        poolInfo.flags = VK_DESCRIPTOR_POOL_CREATE_FREE_DESCRIPTOR_SET_BIT;
        poolInfo.poolSizeCount = static_cast<uint32_t>(poolSizes.size());
        poolInfo.pPoolSizes = poolSizes.data();
        poolInfo.maxSets = static_cast<uint32_t>(maxSets);  

        Check(vkCreateDescriptorPool(m_Device.handle(), &poolInfo, nullptr, &m_DescriptorPool),
                "create DescriptorPool");
    }

    DescriptorPool::~DescriptorPool()
    {
        if (m_DescriptorPool != VK_NULL_HANDLE)
        {
            vkDestroyDescriptorPool(m_Device.handle(), m_DescriptorPool, nullptr);
            m_DescriptorPool = VK_NULL_HANDLE;
        }
    }
}