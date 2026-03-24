#pragma once

#include "CommandPool.hpp"
#include "Buffer.hpp"
#include "Device.hpp"
#include "DeviceMemory.hpp"

#include <cstring>
#include <memory>
#include <string>
#include <vector>

namespace Vulkan {

    class BufferUtils {
    public:
        template<class T>
        static void copyFromStagingBuffer(const CommandPool& commandPool, Buffer& dstBuffer, const std::vector<T>& content);

		template <class T>
		static void createDeviceBuffer(
			const CommandPool& commandPool,
			const char* name,
			VkBufferUsageFlags usage,
			const std::vector<T>& content,
			std::unique_ptr<Buffer>& buffer,
			std::unique_ptr<DeviceMemory>& memory);
    };

    template <class T>
    inline void BufferUtils::copyFromStagingBuffer(const CommandPool &commandPool, Buffer &dstBuffer, const std::vector<T> &content)
    {
		const auto& device = commandPool.getDevice();
		const VkDeviceSize contentSize = sizeof(content[0]) * content.size();
		
		auto stagingBuffer = std::make_unique<Buffer>(device, contentSize, VK_BUFFER_USAGE_TRANSFER_SRC_BIT);
		auto stagingBufferMemory = stagingBuffer->allocateMemory(VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);

		const auto data = stagingBufferMemory.map(0, contentSize);
		std::memcpy(data, content.data(), contentSize);
		stagingBufferMemory.unMap();

		dstBuffer.copyFrom(commandPool, *stagingBuffer, contentSize);

		stagingBuffer.reset();
    }

    template <class T>
    inline void BufferUtils::createDeviceBuffer(const CommandPool &commandPool, const char *name, VkBufferUsageFlags usage, const std::vector<T> &content, std::unique_ptr<Buffer> &buffer, std::unique_ptr<DeviceMemory> &memory)
    {
        const Device& device = commandPool.getDevice();
        const DebugUtils& debugUtils = device.getDebugUtils();
        const auto contentSize = sizeof(T) * (content.size() == 0 ? 1 : content.size());
		const VkMemoryAllocateFlags allocateFlags = usage & VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT
			? VK_MEMORY_ALLOCATE_DEVICE_ADDRESS_BIT
			: 0;

        buffer.reset(new Buffer(device, contentSize, VK_BUFFER_USAGE_TRANSFER_DST_BIT | usage));
		memory.reset(new DeviceMemory(buffer->allocateMemory(allocateFlags, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT)));

		debugUtils.setObjectName(buffer->handle(), (name + std::string(" Buffer")).c_str());
		debugUtils.setObjectName(memory->handle(), (name + std::string(" Memory")).c_str());

		copyFromStagingBuffer(commandPool, *buffer, content);
    }

}