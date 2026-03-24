#pragma once

#include "Vulkan.hpp"

namespace Vulkan {

    class Device;
    class DeviceMemory;
    class CommandPool;
    class Buffer;

    class Image {
    public:
        Image(const Device& device, VkExtent2D extent, VkFormat format,
            VkImageTiling tiling = VK_IMAGE_TILING_OPTIMAL,
            VkImageUsageFlags usage = VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT);
        ~Image();

        VULKAN_NON_COPIABLE(Image)

        VkImage handle() const { return m_Image; } 
        VkExtent2D getExtent() const { return m_Extent; }
        VkFormat getFormat() const { return m_Format; }

		VkMemoryRequirements getMemoryRequirements() const;
        DeviceMemory allocateMemory(VkMemoryPropertyFlags properties) const;

		void transitionImageLayout(const CommandPool& commandPool, VkImageLayout newLayout);
		void copyFrom(const CommandPool& commandPool, const Buffer& buffer);

    private:
        const Device& m_Device;

        VkImage m_Image = VK_NULL_HANDLE;
		VkImageLayout m_ImageLayout = VK_IMAGE_LAYOUT_UNDEFINED;
		VkExtent2D m_Extent;
		VkFormat m_Format;
    };

}