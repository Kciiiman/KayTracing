#include "ShaderModule.hpp"
#include "Device.hpp"
#include <fstream>
#include <stdexcept>

namespace Vulkan {

    ShaderModule::ShaderModule(const Device &device, const std::string &filename)
        : m_Device(device)
    {
        std::vector<char> ShaderCode = readFile(filename);

        VkShaderModuleCreateInfo createInfo{};
        createInfo.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
        createInfo.codeSize = ShaderCode.size();
        createInfo.pCode = reinterpret_cast<const uint32_t*>(ShaderCode.data());

        Check(vkCreateShaderModule(device.handle(), &createInfo, nullptr, &m_ShaderModule),
            "create ShaderModule");
    }

    ShaderModule::~ShaderModule()
    {
        if (m_ShaderModule != VK_NULL_HANDLE)
        {
            vkDestroyShaderModule(m_Device.handle(), m_ShaderModule, nullptr);
            m_ShaderModule = VK_NULL_HANDLE;
        }
    }

    VkPipelineShaderStageCreateInfo ShaderModule::createShaderStage(VkShaderStageFlagBits stage) const
    {
        VkPipelineShaderStageCreateInfo ShaderStageInfo{};
        ShaderStageInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
        ShaderStageInfo.stage = stage;
        ShaderStageInfo.module = m_ShaderModule;
        ShaderStageInfo.pName = "main";

        return ShaderStageInfo;
    }

    std::vector<char> ShaderModule::readFile(const std::string &filename)
    {
        std::ifstream file(filename, std::ios::ate | std::ios::binary);

        if (!file.is_open())
        {
            throw std::runtime_error("failed to open file '" + filename + "'");
        }

        const auto fileSize = static_cast<size_t>(file.tellg());
        std::vector<char> buffer(fileSize);

        file.seekg(0);
        file.read(buffer.data(), fileSize);
        file.close();

        return buffer;
    }
}