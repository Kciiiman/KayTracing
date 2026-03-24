#pragma once

#include "DescriptorBinding.hpp"
#include <memory>
#include <vector>

namespace Vulkan {

    class Device;
    class DescriptorPool;
    class DescriptorSetLayout;
    class DescriptorSets;

    class DescriptorSetManager {
    public:
        DescriptorSetManager(const Device& device, const std::vector<DescriptorBinding>& descriptorBindings, size_t maxSets);
		~DescriptorSetManager();

        VULKAN_NON_COPIABLE(DescriptorSetManager)

        const DescriptorPool& getDescriptorPool() const { return *m_DescriptorPool; }
        const DescriptorSetLayout& getDescriptorSetLayout() const { return *m_DescriptorSetLayout; }
        DescriptorSets& getDescriptorSets() const { return *m_DescriptorSets; }

    private:
        std::unique_ptr<DescriptorPool> m_DescriptorPool;
        std::unique_ptr<DescriptorSetLayout> m_DescriptorSetLayout;
        std::unique_ptr<DescriptorSets> m_DescriptorSets;
    };

}