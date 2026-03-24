#pragma once

#include "Vulkan.hpp"

namespace Vulkan {

    class Device;

    class ImageView {
    public:
        ImageView(const Device& device, VkImage image, VkFormat format, VkImageAspectFlags aspectFlags);
        ~ImageView();

        VULKAN_NON_COPIABLE(ImageView)

        VkImageView handle() const { return m_ImageView; }

        const Device& getDevice() const { return m_Device; }

    private:
        const Device& m_Device;
        VkImageView m_ImageView = VK_NULL_HANDLE;
    };

}