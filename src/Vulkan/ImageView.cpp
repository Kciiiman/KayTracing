#include "ImageView.hpp"

#include "Device.hpp"

namespace Vulkan {
    
    ImageView::ImageView(const Device& device, VkImage image, VkFormat format, VkImageAspectFlags aspectFlags)
        : m_Device(device)
    {
        VkImageViewCreateInfo createInfo = {};
        createInfo.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
        createInfo.image = image;
        createInfo.viewType = VK_IMAGE_VIEW_TYPE_2D;
        createInfo.format = format;
        createInfo.components.r = VK_COMPONENT_SWIZZLE_IDENTITY;
        createInfo.components.g = VK_COMPONENT_SWIZZLE_IDENTITY;
        createInfo.components.b = VK_COMPONENT_SWIZZLE_IDENTITY;
        createInfo.components.a = VK_COMPONENT_SWIZZLE_IDENTITY;
        createInfo.subresourceRange.aspectMask = aspectFlags;
        createInfo.subresourceRange.baseMipLevel = 0;
        createInfo.subresourceRange.levelCount = 1;
        createInfo.subresourceRange.baseArrayLayer = 0;
        createInfo.subresourceRange.layerCount = 1;

        Check(vkCreateImageView(device.handle(), &createInfo, nullptr, &m_ImageView),
            "create image view");
    }

    ImageView::~ImageView()
    {
        if (m_ImageView != VK_NULL_HANDLE)
        {
            vkDestroyImageView(m_Device.handle(), m_ImageView, nullptr);
            m_ImageView = VK_NULL_HANDLE;
        }
    }

}