#pragma once

#include "Vulkan.hpp"
#include <memory>

namespace Vulkan {

    class CommandPool;
	class Device;
	class DeviceMemory;
	class Image;
	class ImageView;

    class DepthBuffer {
    public:
        DepthBuffer(CommandPool& commandPool, VkExtent2D extent);
        ~DepthBuffer();

        VULKAN_NON_COPIABLE(DepthBuffer)

        const Image& getImage() const { return *m_Image; }
        const DeviceMemory& getDeviceMemory() const { return *m_DeviceMemory; }
        const ImageView& getImageView() const { return *m_ImageView; }
        VkFormat getFormat() const { return m_Format; }

		static bool hasStencilComponent(const VkFormat format)
		{
			return format == VK_FORMAT_D32_SFLOAT_S8_UINT || format == VK_FORMAT_D24_UNORM_S8_UINT;
		}

    private:

		const VkFormat m_Format;
		std::unique_ptr<Image> m_Image;
		std::unique_ptr<DeviceMemory> m_DeviceMemory;
		std::unique_ptr<ImageView> m_ImageView;
    };


}