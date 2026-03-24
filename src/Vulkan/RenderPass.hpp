#pragma once

#include "Vulkan.hpp"
#include <vector>

namespace Vulkan {

    class Instance;
    class SwapChain;
    class DepthBuffer;

    class RenderPass {
    public:
        RenderPass(const SwapChain& swapChain, const DepthBuffer& depthBuffer, VkAttachmentLoadOp colorBufferLoadOp, VkAttachmentLoadOp depthBufferLoadOp);
        ~RenderPass();

        VULKAN_NON_COPIABLE(RenderPass)

        VkRenderPass handle() const { return m_RenderPass; }

        const SwapChain& getSwapChain() const { return m_SwapChain; }
        const DepthBuffer& getDepthBuffer() const { return m_DepthBuffer; }

    private:
        VkFormat findSupportedFormat(const std::vector<VkFormat>& candidates, VkImageTiling tiling, VkFormatFeatureFlags features);
        VkFormat findDepthFormat();


    private:
        const SwapChain& m_SwapChain;
        const DepthBuffer& m_DepthBuffer;

        VkRenderPass m_RenderPass = VK_NULL_HANDLE;
    };

}