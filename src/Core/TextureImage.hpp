#pragma once

#include <memory>

namespace Vulkan
{
	class CommandPool;
	class DeviceMemory;
	class Image;
	class ImageView;
	class Sampler;
}

class Texture;

class TextureImage 
{
public:
    TextureImage(const Vulkan::CommandPool& commandPool, const Texture& texture);
    ~TextureImage();

    TextureImage(const TextureImage&) = delete;
    TextureImage(TextureImage&&) = delete;
    TextureImage& operator = (const TextureImage&) = delete;
    TextureImage& operator = (TextureImage&&) = delete;

    const Vulkan::ImageView& getImageView() const { return *m_ImageView; }
    const Vulkan::Sampler& getSampler() const { return *m_Sampler; }

private:

    std::unique_ptr<Vulkan::Image> m_Image;
    std::unique_ptr<Vulkan::DeviceMemory> m_DeviceMemory;
    std::unique_ptr<Vulkan::ImageView> m_ImageView;
    std::unique_ptr<Vulkan::Sampler> m_Sampler;
};