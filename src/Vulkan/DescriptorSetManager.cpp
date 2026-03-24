#include "DescriptorSetManager.hpp"
#include "DescriptorPool.hpp"
#include "DescriptorSetLayout.hpp"
#include "DescriptorSets.hpp"
#include "Device.hpp"

#include <stdexcept>
#include <set>

namespace Vulkan {

    DescriptorSetManager::DescriptorSetManager(const Device &device, const std::vector<DescriptorBinding> &descriptorBindings, size_t maxSets)
    {
        std::map<uint32_t, VkDescriptorType> bindingTypes;

        for (const auto& binding : descriptorBindings)
        {
            if (!bindingTypes.insert(std::make_pair(binding.Binding, binding.Type)).second)
            {
                throw std::invalid_argument("binding collision");
            }
        }

        m_DescriptorPool = std::make_unique<Vulkan::DescriptorPool>(device, descriptorBindings, maxSets);
        m_DescriptorSetLayout = std::make_unique<Vulkan::DescriptorSetLayout>(device, descriptorBindings);
        m_DescriptorSets = std::make_unique<Vulkan::DescriptorSets>(*m_DescriptorPool, *m_DescriptorSetLayout, bindingTypes, maxSets);
    }

    DescriptorSetManager::~DescriptorSetManager()
    {
        m_DescriptorSets.reset();
        m_DescriptorSetLayout.reset();
        m_DescriptorPool.reset();
    }

}