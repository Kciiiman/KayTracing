#pragma once

#include "Vulkan.hpp"
#include <string>
#include <vector>

namespace Vulkan {

    class Device;

    class ShaderModule {
    public:
        ShaderModule(const Device& device, const std::string& filename);
        ~ShaderModule();

        VULKAN_NON_COPIABLE(ShaderModule)

        VkShaderModule handle() const { return m_ShaderModule; }

        VkPipelineShaderStageCreateInfo createShaderStage(VkShaderStageFlagBits stage) const;

    private:
        std::vector<char> readFile(const std::string& filename);

    private:
        const Device& m_Device;
        VkShaderModule m_ShaderModule;
    };

}