#pragma once
#include "Vulkan.hpp"

#include <memory>
#include <vector>

class Scene;
class UniformBuffer;

namespace Vulkan {

    class DepthBuffer;
    class SwapChain;
    class DescriptorSetManager;
    class PipelineLayout;
    class RenderPass;

    class GraphicsPipeline {
    public:
        GraphicsPipeline(const SwapChain& swapChain, const DepthBuffer& depthBuffer, 
            const std::vector<UniformBuffer>& uniformBuffers, const Scene& scene,
            bool isWireFrame = false);
        ~GraphicsPipeline();

        VULKAN_NON_COPIABLE(GraphicsPipeline)   

        VkPipeline handle() const { return m_GraphicsPipeline; }
        const DescriptorSetManager& getDescriptorSetManager() const { return *m_DescriptorSetManager; }
        const PipelineLayout& getPipelineLayout() const { return *m_PipelineLayout; }
        const RenderPass& getRenderPass() const { return *m_RenderPass; }
        VkDescriptorSet getDescriptorSet(size_t index) const;

        bool isWireFrame() const { return m_IsWireFrame; }
        
    private:
        const SwapChain& m_SwapChain;

        VkPipeline m_GraphicsPipeline = VK_NULL_HANDLE;

        bool m_IsWireFrame;

        std::unique_ptr<Vulkan::DescriptorSetManager> m_DescriptorSetManager;
        std::unique_ptr<Vulkan::PipelineLayout> m_PipelineLayout;
        std::unique_ptr<Vulkan::RenderPass> m_RenderPass;

    };

}