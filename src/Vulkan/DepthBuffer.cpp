#include "DepthBuffer.hpp"
#include "Instance.hpp"
#include "Device.hpp"
#include "CommandPool.hpp"
#include "DeviceMemory.hpp"
#include "Image.hpp"
#include "ImageView.hpp"

#include <vector>
#include <stdexcept>

namespace Vulkan {

	namespace Utils
	{
		VkFormat findSupportedFormat(const Device& device, const std::vector<VkFormat>& candidates, const VkImageTiling tiling, const VkFormatFeatureFlags features)
		{
			for (auto format : candidates)
			{
				VkFormatProperties props;
				vkGetPhysicalDeviceFormatProperties(device.getPhysicalDevice(), format, &props);

				if (tiling == VK_IMAGE_TILING_LINEAR && (props.linearTilingFeatures & features) == features)
				{
					return format;
				}

				if (tiling == VK_IMAGE_TILING_OPTIMAL && (props.optimalTilingFeatures & features) == features)
				{
					return format;
				}
			}

			throw std::runtime_error("failed to find supported format!");
		}

		VkFormat findDepthFormat(const Device& device)
		{
			return findSupportedFormat(
				device,
				{ VK_FORMAT_D32_SFLOAT, VK_FORMAT_D32_SFLOAT_S8_UINT, VK_FORMAT_D24_UNORM_S8_UINT },
				VK_IMAGE_TILING_OPTIMAL,
				VK_FORMAT_FEATURE_DEPTH_STENCIL_ATTACHMENT_BIT
			);
		}
	}

    DepthBuffer::DepthBuffer(CommandPool &commandPool, VkExtent2D extent)
        : m_Format(Utils::findDepthFormat(commandPool.getDevice()))
    {
        const Device& device = commandPool.getDevice();

		m_Image = std::make_unique<Image>(device, extent, m_Format, VK_IMAGE_TILING_OPTIMAL, VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT);
		m_DeviceMemory = std::make_unique<DeviceMemory>(m_Image->allocateMemory(VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT));
        m_ImageView = std::make_unique<ImageView>(device, m_Image->handle(), m_Format, VK_IMAGE_ASPECT_DEPTH_BIT);

		m_Image->transitionImageLayout(commandPool, VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL);
    }

    DepthBuffer::~DepthBuffer()
    {
        m_ImageView.reset();
        m_Image.reset();
        m_DeviceMemory.reset();
    }

}