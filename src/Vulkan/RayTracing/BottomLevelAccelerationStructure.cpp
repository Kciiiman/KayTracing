#include "BottomLevelAccelerationStructure.hpp"
#include "DeviceProcedures.hpp"
#include "RayTracingProperties.hpp"
#include "Vulkan/Buffer.hpp"


namespace Vulkan::RT {
    
    BottomLevelAccelerationStructure::BottomLevelAccelerationStructure(const DeviceProcedures& deviceProcedures, const RayTracingProperties& rayTracingProperties, const BottomLevelGeometry& geometries)
        : AccelerationStructure(deviceProcedures, rayTracingProperties), m_BottomLevelGeometry(geometries)
    {
        m_BuildGeometryInfo.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_GEOMETRY_INFO_KHR;
	    m_BuildGeometryInfo.flags = m_Flags;
        m_BuildGeometryInfo.geometryCount = static_cast<uint32_t>(m_BottomLevelGeometry.getGeometry().size());  // geometry type
        m_BuildGeometryInfo.pGeometries = m_BottomLevelGeometry.getGeometry().data();
        m_BuildGeometryInfo.mode = VK_BUILD_ACCELERATION_STRUCTURE_MODE_BUILD_KHR;
        m_BuildGeometryInfo.type = VK_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL_KHR;
        m_BuildGeometryInfo.srcAccelerationStructure = nullptr;

        std::vector<uint32_t> maxPrimCount(m_BottomLevelGeometry.getBuildOffsetInfo().size());

        for (size_t i = 0; i != maxPrimCount.size(); ++i)
        {
            maxPrimCount[i] = m_BottomLevelGeometry.getBuildOffsetInfo()[i].primitiveCount;
        }
        
        m_BuildSizesInfo = getBuildSizes(maxPrimCount.data());
    }

    BottomLevelAccelerationStructure::~BottomLevelAccelerationStructure()
    {
    }

    BottomLevelAccelerationStructure::BottomLevelAccelerationStructure(BottomLevelAccelerationStructure &&other) noexcept
        : AccelerationStructure(std::move(other)), m_BottomLevelGeometry(std::move(other.m_BottomLevelGeometry))
    {
    }

    void BottomLevelAccelerationStructure::generate(VkCommandBuffer commandBuffer, Buffer &scratchBuffer, VkDeviceSize scratchOffset, Buffer &resultBuffer, VkDeviceSize resultOffset)
    {
        // Create the acceleration structure.
        createAccelerationStructure(resultBuffer, resultOffset);

        // Build the actual bottom-level acceleration structure
        const VkAccelerationStructureBuildRangeInfoKHR* pBuildOffsetInfo = m_BottomLevelGeometry.getBuildOffsetInfo().data();

        m_BuildGeometryInfo.dstAccelerationStructure = handle();
        m_BuildGeometryInfo.scratchData.deviceAddress = scratchBuffer.getDeviceAddress() + scratchOffset;

        m_DeviceProcedures.vkCmdBuildAccelerationStructuresKHR(commandBuffer, 1, &m_BuildGeometryInfo, &pBuildOffsetInfo);
    }

}