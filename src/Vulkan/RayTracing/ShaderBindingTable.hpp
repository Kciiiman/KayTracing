#pragma once

#include "Vulkan/Vulkan.hpp"
#include "Vulkan/Buffer.hpp"

#include <memory>
#include <vector>

namespace Vulkan
{
	class Buffer;
	class Device;
	class DeviceMemory;
}

namespace Vulkan::RT {

	class DeviceProcedures;
	class RayTracingPipeline;
	class RayTracingProperties;

    class ShaderBindingTable {
    public:
        struct Entry
		{
			uint32_t GroupIndex;
			std::vector<unsigned char> InlineData;
		};

		ShaderBindingTable(
			const DeviceProcedures& deviceProcedures,
			const RayTracingPipeline& rayTracingPipeline,
			const RayTracingProperties& rayTracingProperties,
			const std::vector<Entry>& rayGenPrograms,
			const std::vector<Entry>& missPrograms,
			const std::vector<Entry>& hitGroups);

		~ShaderBindingTable();

        VULKAN_NON_COPIABLE(ShaderBindingTable)

		const Buffer& getBuffer() const { return *m_Buffer; }

		VkDeviceAddress getRayGenDeviceAddress() const { return getBuffer().getDeviceAddress() + getRayGenOffset(); }
		VkDeviceAddress getMissDeviceAddress() const { return getBuffer().getDeviceAddress() + getMissOffset(); }
		VkDeviceAddress getHitGroupDeviceAddress() const { return getBuffer().getDeviceAddress() + getHitGroupOffset(); }

		size_t getRayGenOffset() const { return m_RayGenOffset; }
		size_t getMissOffset() const { return m_MissOffset; }
		size_t getHitGroupOffset() const { return m_HitGroupOffset; }

		size_t getRayGenSize() const { return m_RayGenSize; }
		size_t getMissSize() const { return m_MissSize; }
		size_t getHitGroupSize() const { return m_HitGroupSize; }

		size_t getRayGenEntrySize() const { return m_RayGenEntrySize; }
		size_t getMissEntrySize() const { return m_MissEntrySize; }
		size_t getHitGroupEntrySize() const { return m_HitGroupEntrySize; }

    private:
		const size_t m_RayGenEntrySize;
		const size_t m_MissEntrySize;
		const size_t m_HitGroupEntrySize;

		const size_t m_RayGenSize;
		const size_t m_MissSize;
		const size_t m_HitGroupSize;

		const size_t m_RayGenOffset;
		const size_t m_MissOffset;
		const size_t m_HitGroupOffset;

		std::unique_ptr<Buffer> m_Buffer;
		std::unique_ptr<DeviceMemory> m_BufferMemory;
    };

}