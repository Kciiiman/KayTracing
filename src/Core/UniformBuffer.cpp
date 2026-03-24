#include "UniformBuffer.hpp"

#include "Vulkan/Device.hpp"
#include "Vulkan/Buffer.hpp"
#include "Vulkan/DeviceMemory.hpp"

UniformBuffer::UniformBuffer(const Vulkan::Device& device)
{
    VkDeviceSize bufferSize = sizeof(UniformBufferObject);
 
    m_Buffer = std::make_unique<Vulkan::Buffer>(device, bufferSize, VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT);
    m_DeviceMemory = std::make_unique<Vulkan::DeviceMemory>(m_Buffer->allocateMemory(VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT));
}

UniformBuffer::~UniformBuffer()
{
    m_Buffer.reset();
    m_DeviceMemory.reset();
}

UniformBuffer::UniformBuffer(UniformBuffer&& other) noexcept
    : m_Buffer(std::move(other.m_Buffer)),
      m_DeviceMemory(std::move(other.m_DeviceMemory))
{

}

void UniformBuffer::setValue(const UniformBufferObject &ubo)
{
    void *data = m_DeviceMemory->map(0, sizeof(ubo));
    std::memcpy(data, &ubo, sizeof(ubo));
    m_DeviceMemory->unMap();
}
