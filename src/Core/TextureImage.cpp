#include "TextureImage.hpp"
#include "Texture.hpp"
#include "Vulkan/Buffer.hpp"
#include "Vulkan/CommandPool.hpp"
#include "Vulkan/ImageView.hpp"
#include "Vulkan/Image.hpp"
#include "Vulkan/Sampler.hpp"

TextureImage::TextureImage(const Vulkan::CommandPool &commandPool, const Texture &texture)
{
	const VkDeviceSize imageSize = texture.getWidth() * texture.getHeight() * 4;
	const auto& device = commandPool.getDevice();

	auto stagingBuffer = std::make_unique<Vulkan::Buffer>(device, imageSize, VK_BUFFER_USAGE_TRANSFER_SRC_BIT);
	auto stagingBufferMemory = stagingBuffer->allocateMemory(VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);

	const auto data = stagingBufferMemory.map(0, imageSize);
	std::memcpy(data, texture.getData(), imageSize);
	stagingBufferMemory.unMap();

	m_Image = std::make_unique<Vulkan::Image>(device, VkExtent2D{ static_cast<uint32_t>(texture.getWidth()), static_cast<uint32_t>(texture.getHeight()) }, VK_FORMAT_R8G8B8A8_UNORM);
	m_DeviceMemory = std::make_unique<Vulkan::DeviceMemory>(m_Image->allocateMemory(VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT));
    m_ImageView = std::make_unique<Vulkan::ImageView>(device, m_Image->handle(), m_Image->getFormat(), VK_IMAGE_ASPECT_COLOR_BIT);
    m_Sampler = std::make_unique<Vulkan::Sampler>(device, Vulkan::SamplerConfig());

	m_Image->transitionImageLayout(commandPool, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
	m_Image->copyFrom(commandPool, *stagingBuffer);
	m_Image->transitionImageLayout(commandPool, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);

	stagingBuffer.reset();
}

TextureImage::~TextureImage()
{
    m_Sampler.reset();
	m_ImageView.reset();
	m_Image.reset();
	m_DeviceMemory.reset();
}
