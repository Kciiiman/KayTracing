#pragma once

#include "Vulkan/Vulkan.hpp"
#include "Model.hpp"
#include "Texture.hpp"
#include <memory>
#include <vector>

namespace Vulkan
{
	class Buffer;
	class CommandPool;
	class DeviceMemory;
	class Image;
}

class TextureImage;

class Scene {
public:
    Scene(const Vulkan::CommandPool& commandPool, std::vector<Model>&& models, std::vector<Texture>&& textures);
    ~Scene();

    Scene(const Scene&) = delete;
    Scene(Scene&&) = delete;
    Scene& operator = (const Scene&) = delete;
    Scene& operator = (Scene&&) = delete;

    const std::vector<Model>& getModels() const { return m_Models; }
    bool hasProcedurals() const { return static_cast<bool>(m_ProceduralBuffer); }

    const Vulkan::Buffer& getVertexBuffer() const { return *m_VertexBuffer; }
    const Vulkan::Buffer& getIndexBuffer() const { return *m_IndexBuffer; }
    const Vulkan::Buffer& getMaterialBuffer() const { return *m_MaterialBuffer; }
    const Vulkan::Buffer& getOffsetsBuffer() const { return *m_OffsetBuffer; }
    const Vulkan::Buffer& getAabbBuffer() const { return *m_AabbBuffer; }
    const Vulkan::Buffer& getProceduralBuffer() const { return *m_ProceduralBuffer; }
    const std::vector<VkImageView> getTextureImageViews() const { return m_TextureImageViewHandles; }
    const std::vector<VkSampler> getTextureSamplers() const { return m_TextureSamplerHandles; }
    const Vulkan::Buffer& getLightTrianglesBuffer() const { return *m_LightTrianglesBuffer; }
    const Vulkan::Buffer& getLightCdfBuffer() const { return *m_LightCdfBuffer; }
    const Vulkan::Buffer& getLightInfoBuffer() const { return *m_LightInfoBuffer; }

private:
    std::vector<Model> m_Models;
    std::vector<Texture> m_Textures;

    std::unique_ptr<Vulkan::Buffer> m_VertexBuffer;
    std::unique_ptr<Vulkan::DeviceMemory> m_VertexBufferMemory;

    std::unique_ptr<Vulkan::Buffer> m_IndexBuffer;
    std::unique_ptr<Vulkan::DeviceMemory> m_IndexBufferMemory;

    std::unique_ptr<Vulkan::Buffer> m_MaterialBuffer;
    std::unique_ptr<Vulkan::DeviceMemory> m_MaterialBufferMemory;

    std::unique_ptr<Vulkan::Buffer> m_OffsetBuffer;
    std::unique_ptr<Vulkan::DeviceMemory> m_OffsetBufferMemory;

    std::unique_ptr<Vulkan::Buffer> m_AabbBuffer;
    std::unique_ptr<Vulkan::DeviceMemory> m_AabbBufferMemory;

    std::unique_ptr<Vulkan::Buffer> m_ProceduralBuffer;
    std::unique_ptr<Vulkan::DeviceMemory> m_ProceduralBufferMemory;

    std::vector<std::unique_ptr<TextureImage>> m_TextureImages;
    std::vector<VkImageView> m_TextureImageViewHandles;
    std::vector<VkSampler> m_TextureSamplerHandles;

    std::unique_ptr<Vulkan::Buffer> m_LightTrianglesBuffer;
    std::unique_ptr<Vulkan::DeviceMemory> m_LightTrianglesBufferMemory;

    std::unique_ptr<Vulkan::Buffer> m_LightCdfBuffer;
    std::unique_ptr<Vulkan::DeviceMemory> m_LightCdfBufferMemory;

    std::unique_ptr<Vulkan::Buffer> m_LightInfoBuffer;
    std::unique_ptr<Vulkan::DeviceMemory> m_LightInfoBufferMemory;
};
