#include "AccelerationStructure.hpp"
#include "DeviceProcedures.hpp"
#include "RayTracingProperties.hpp"
#include "Vulkan/Device.hpp"
#include "Vulkan/Buffer.hpp"

namespace Vulkan::RT {

    namespace{
        uint64_t RoundUp(uint64_t size, uint64_t granularity)
        {
            const auto divUp = (size + granularity - 1) / granularity;
            return divUp * granularity;
        }
    }

    AccelerationStructure::AccelerationStructure(const DeviceProcedures &deviceProcedures, const RayTracingProperties& rayTracingProperties, VkBuildAccelerationStructureFlagsKHR flags)
        : m_Device(deviceProcedures.getDevice()), m_DeviceProcedures(deviceProcedures), m_RayTracingProperties(rayTracingProperties), m_Flags(flags)
    {

    }

    AccelerationStructure::~AccelerationStructure()
    {
        if (m_AccelerationStructure != VK_NULL_HANDLE)
        {
            m_DeviceProcedures.vkDestroyAccelerationStructureKHR(m_DeviceProcedures.getDevice().handle(), m_AccelerationStructure, nullptr);
            m_AccelerationStructure = VK_NULL_HANDLE;
        }
    }

    AccelerationStructure::AccelerationStructure(AccelerationStructure &&other) noexcept
        : m_Device(other.m_Device),
          m_DeviceProcedures(other.m_DeviceProcedures),
          m_RayTracingProperties(other.m_RayTracingProperties),
          m_Flags(other.m_Flags),
          m_BuildSizesInfo(other.m_BuildSizesInfo),
          m_BuildGeometryInfo(other.m_BuildGeometryInfo),
          m_AccelerationStructure(other.m_AccelerationStructure)
    {
        other.m_AccelerationStructure = VK_NULL_HANDLE;
    }

    VkAccelerationStructureBuildSizesInfoKHR AccelerationStructure::getBuildSizes(uint32_t *pMaxPrimitiveCounts) const
    {
        // Query both the size of the finished acceleration structure and the amount of scratch memory needed.
        VkAccelerationStructureBuildSizesInfoKHR sizeInfo = {};
	    sizeInfo.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_SIZES_INFO_KHR;

        m_DeviceProcedures.vkGetAccelerationStructureBuildSizesKHR(
            m_Device.handle(), 
            VK_ACCELERATION_STRUCTURE_BUILD_TYPE_DEVICE_KHR,
            &m_BuildGeometryInfo,
            pMaxPrimitiveCounts,
            &sizeInfo);

        // AccelerationStructure offset needs to be 256 bytes aligned (official Vulkan specs, don't ask me why).
        const uint64_t AccelerationStructureAlignment = 256;
        const uint64_t ScratchAlignment = m_RayTracingProperties.MinAccelerationStructureScratchOffsetAlignment();

        sizeInfo.accelerationStructureSize = RoundUp(sizeInfo.accelerationStructureSize, AccelerationStructureAlignment);
	    sizeInfo.buildScratchSize = RoundUp(sizeInfo.buildScratchSize, ScratchAlignment);

        return sizeInfo;
    }

    void AccelerationStructure::createAccelerationStructure(Buffer &resultBuffer, VkDeviceSize resultOffset)
    {
        VkAccelerationStructureCreateInfoKHR createInfo = {};
        createInfo.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_CREATE_INFO_KHR;
        createInfo.pNext = nullptr;
        createInfo.type = m_BuildGeometryInfo.type;
        createInfo.size = m_BuildSizesInfo.accelerationStructureSize;
        createInfo.buffer = resultBuffer.handle();
        createInfo.offset = resultOffset;

        Check(m_DeviceProcedures.vkCreateAccelerationStructureKHR(m_Device.handle(), &createInfo, nullptr, &m_AccelerationStructure),
            "create acceleration structure");
    }

    void AccelerationStructure::MemoryBarrier(VkCommandBuffer commandBuffer)
    {
        // Wait for the builder to complete by setting a barrier on the resulting buffer. This is
        // particularly important as the construction of the top-level hierarchy may be called right
        // afterwards, before executing the command list.
        VkMemoryBarrier memoryBarrier = {};
        memoryBarrier.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER;
        memoryBarrier.pNext = nullptr;
        memoryBarrier.srcAccessMask = VK_ACCESS_ACCELERATION_STRUCTURE_WRITE_BIT_KHR | VK_ACCESS_ACCELERATION_STRUCTURE_READ_BIT_KHR;
        memoryBarrier.dstAccessMask = VK_ACCESS_ACCELERATION_STRUCTURE_WRITE_BIT_KHR | VK_ACCESS_ACCELERATION_STRUCTURE_READ_BIT_KHR;

        vkCmdPipelineBarrier(
            commandBuffer,
            VK_PIPELINE_STAGE_ACCELERATION_STRUCTURE_BUILD_BIT_KHR,
            VK_PIPELINE_STAGE_ACCELERATION_STRUCTURE_BUILD_BIT_KHR,
            0, 1, &memoryBarrier, 0, nullptr, 0, nullptr);
    }
    
}