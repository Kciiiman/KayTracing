#include "FrameBuffer.hpp"
#include "Device.hpp"
#include "SwapChain.hpp"
#include "ImageView.hpp"
#include "RenderPass.hpp"
#include "DepthBuffer.hpp"
#include "ImageView.hpp"

#include <array>
#include <iostream>

namespace Vulkan {

    FrameBuffer::FrameBuffer(const ImageView& imageView, const RenderPass& renderPass)
        : m_ImageView(imageView), m_RenderPass(renderPass)
    {

        std::array<VkImageView, 2> attachments =
        {
            imageView.handle(),
            renderPass.getDepthBuffer().getImageView().handle()
        };

        VkFramebufferCreateInfo framebufferInfo = {};
        framebufferInfo.sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO;
        framebufferInfo.renderPass = renderPass.handle();
        framebufferInfo.attachmentCount = static_cast<uint32_t>(attachments.size());
        framebufferInfo.pAttachments = attachments.data();
        framebufferInfo.width = renderPass.getSwapChain().getSwapChainExtent().width;
        framebufferInfo.height = renderPass.getSwapChain().getSwapChainExtent().height;
        framebufferInfo.layers = 1;

        Check(vkCreateFramebuffer(m_ImageView.getDevice().handle(), &framebufferInfo, nullptr, &m_FrameBuffer),
            "create framebuffer");

    }

    FrameBuffer::~FrameBuffer()
    {
        if (m_FrameBuffer != VK_NULL_HANDLE)
        {
            vkDestroyFramebuffer(m_ImageView.getDevice().handle(), m_FrameBuffer, nullptr);
            m_FrameBuffer = VK_NULL_HANDLE;
        }
    }

    FrameBuffer::FrameBuffer(FrameBuffer &&other) noexcept
        : m_ImageView(other.m_ImageView), m_RenderPass(other.m_RenderPass), m_FrameBuffer(other.m_FrameBuffer)
    {
        other.m_FrameBuffer = VK_NULL_HANDLE;
    }
}