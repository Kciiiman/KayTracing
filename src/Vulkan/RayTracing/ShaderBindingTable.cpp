#include "ShaderBindingTable.hpp"
#include "DeviceProcedures.hpp"
#include "RayTracingPipeline.hpp"
#include "RayTracingProperties.hpp"

#include "Vulkan/Buffer.hpp"
#include "Vulkan/Device.hpp"
#include "Vulkan/DeviceMemory.hpp"

#include <algorithm>
#include <cstring>


namespace Vulkan::RT {

    namespace
    {
        size_t RoundUp(size_t size, size_t powerOf2Alignment)
        {
            return (size+powerOf2Alignment-1) & ~(powerOf2Alignment-1);
        }

        size_t getEntrySize(const RayTracingProperties& rayTracingProperties, const std::vector<ShaderBindingTable::Entry>& entries)
        {
            // Find the maximum number of parameters used by a single entry
            size_t maxArgs = 0;

            for (const auto& entry : entries)
            {
                maxArgs = std::max(maxArgs, entry.InlineData.size());
            }

            // A SBT entry is made of a program ID and a set of 4-byte parameters (see shaderRecordEXT).
            // Its size is ShaderGroupHandleSize (plus parameters) and must be aligned to ShaderGroupBaseAlignment.
            return RoundUp(rayTracingProperties.ShaderGroupHandleSize() + maxArgs, rayTracingProperties.ShaderGroupBaseAlignment());
        }

        size_t copyShaderData(
            uint8_t* const dst, 
            const RayTracingProperties& rayTracingProperties, 
            const std::vector<ShaderBindingTable::Entry>& entries, 
            const size_t entrySize, 
            const uint8_t* const shaderHandleStorage)
        {
            const auto handleSize = rayTracingProperties.ShaderGroupHandleSize();

            uint8_t* pDst = dst;

            for (const auto& entry : entries)
            {
                // Copy the shader identifier that was previously obtained with vkGetRayTracingShaderGroupHandlesKHR.
                std::memcpy(pDst, shaderHandleStorage + entry.GroupIndex * handleSize, handleSize);
                std::memcpy(pDst + handleSize, entry.InlineData.data(), entry.InlineData.size());

                pDst += entrySize;
            }

            return entries.size() * entrySize;
        }
    }

    ShaderBindingTable::ShaderBindingTable(const DeviceProcedures &deviceProcedures, const RayTracingPipeline &rayTracingPipeline, const RayTracingProperties &rayTracingProperties, const std::vector<Entry> &rayGenPrograms, const std::vector<Entry> &missPrograms, const std::vector<Entry> &hitGroups)
        : 	 m_RayGenEntrySize(getEntrySize(rayTracingProperties, rayGenPrograms)),
            m_MissEntrySize(getEntrySize(rayTracingProperties, missPrograms)),
            m_HitGroupEntrySize(getEntrySize(rayTracingProperties, hitGroups)),

            // sizes
            m_RayGenSize(rayGenPrograms.size() * m_RayGenEntrySize),
            m_MissSize(missPrograms.size() * m_MissEntrySize),
            m_HitGroupSize(hitGroups.size() * m_HitGroupEntrySize),

            // offsets
            m_RayGenOffset(0),
            m_MissOffset(m_RayGenSize),
            m_HitGroupOffset(m_RayGenSize + m_MissSize)
    {
        // Compute the size of the table.
        const size_t sbtSize = m_RayGenSize + m_MissSize + m_HitGroupSize;

        // Allocate buffer & memory.
        const auto& device = rayTracingProperties.getDevice();

        m_Buffer = std::make_unique<Buffer>(device, sbtSize, VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT | VK_BUFFER_USAGE_TRANSFER_SRC_BIT | VK_BUFFER_USAGE_SHADER_BINDING_TABLE_BIT_KHR);
        m_BufferMemory = std::make_unique<DeviceMemory>(m_Buffer->allocateMemory(VK_MEMORY_ALLOCATE_DEVICE_ADDRESS_BIT, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT));

        // Generate the table.
        const uint32_t handleSize = rayTracingProperties.ShaderGroupHandleSize();
        const size_t groupCount = rayGenPrograms.size() + missPrograms.size() + hitGroups.size();
        std::vector<uint8_t> shaderHandleStorage(groupCount * handleSize);

        Check(deviceProcedures.vkGetRayTracingShaderGroupHandlesKHR(
            device.handle(), 
            rayTracingPipeline.handle(), 
            0, static_cast<uint32_t>(groupCount),
            shaderHandleStorage.size(),
            shaderHandleStorage.data()), 
            "get ray tracing shader group handles");


        // Copy the shader identifiers followed by their resource pointers or root constants: 
        // first the ray generation, then the miss shaders, and finally the set of hit groups.
        auto* pData = static_cast<uint8_t*>(m_BufferMemory->map(0, sbtSize));

        pData += copyShaderData(pData, rayTracingProperties, rayGenPrograms, m_RayGenEntrySize, shaderHandleStorage.data());
        pData += copyShaderData(pData, rayTracingProperties, missPrograms, m_MissEntrySize, shaderHandleStorage.data());
                copyShaderData(pData, rayTracingProperties, hitGroups, m_HitGroupEntrySize, shaderHandleStorage.data());

        m_BufferMemory->unMap();
    }

    ShaderBindingTable::~ShaderBindingTable()
    {
        m_Buffer.reset();
        m_BufferMemory.reset();
    }
}