#pragma once

#include "Vulkan.hpp"

namespace Vulkan {

    class ImageView;
    class RenderPass;

    class FrameBuffer {
    public:
        FrameBuffer(const ImageView& imageView, const RenderPass& renderPass);
        ~FrameBuffer();

        VULKAN_NON_COPIABLE_BUT_MOVABLE(FrameBuffer)

        FrameBuffer(FrameBuffer&& other) noexcept;

        VkFramebuffer handle() const { return m_FrameBuffer; }

    private:

        const ImageView& m_ImageView;
        const RenderPass& m_RenderPass;

        VkFramebuffer m_FrameBuffer = VK_NULL_HANDLE;

    };

}