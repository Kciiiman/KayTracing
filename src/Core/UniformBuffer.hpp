#pragma once

#include "glm/glm.hpp"

#include <memory>

namespace  Vulkan{
    class Device;
    class Buffer;
    class DeviceMemory;
}

struct UniformBufferObject
{
    glm::mat4 ModelView;
    glm::mat4 Projection;
    glm::mat4 ModelViewInverse;
    glm::mat4 ProjectionInverse;
    float Aperture;
    float FocusDistance;
    float HeatmapScale;
    uint32_t TotalNumberOfSamples;
    uint32_t NumberOfSamples;
    uint32_t NumberOfBounces;
    uint32_t RandomSeed;
    uint32_t HasSky; // bool
    uint32_t ShowHeatmap; // bool
	uint32_t EnableNee; // bool
	uint32_t EnableMis; // bool
	uint32_t AovMode;
};


class UniformBuffer {
public:
    UniformBuffer(const Vulkan::Device& device);
    ~UniformBuffer();

    UniformBuffer(const UniformBuffer&) = delete;
    UniformBuffer(UniformBuffer&& ohter) noexcept;
    UniformBuffer& operator = (const UniformBuffer&) = delete;
    UniformBuffer& operator = (UniformBuffer&&) = delete;

    const Vulkan::Buffer& getBuffer() const { return *m_Buffer; }
    
    void setValue(const UniformBufferObject& ubo);

private:
    std::unique_ptr<Vulkan::Buffer> m_Buffer;
    std::unique_ptr<Vulkan::DeviceMemory> m_DeviceMemory;

};