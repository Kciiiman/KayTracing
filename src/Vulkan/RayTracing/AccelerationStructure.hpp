#pragma once

#include "Vulkan/Vulkan.hpp"

namespace Vulkan {
    class Buffer;
    class Device;
    class DeviceMemory;
}

namespace Vulkan::RT {
    class DeviceProcedures;
    class RayTracingProperties;
}

namespace Vulkan::RT {

    class AccelerationStructure {
    public:
        AccelerationStructure(const DeviceProcedures& deviceProcedures, const RayTracingProperties& rayTracingProperties, VkBuildAccelerationStructureFlagsKHR flags = VK_BUILD_ACCELERATION_STRUCTURE_PREFER_FAST_TRACE_BIT_KHR);
        ~AccelerationStructure();

        AccelerationStructure(const AccelerationStructure&) = delete;
        AccelerationStructure& operator=(const AccelerationStructure&) = delete;
        AccelerationStructure& operator=(AccelerationStructure&&) = delete;
        AccelerationStructure(AccelerationStructure&& other) noexcept;

        VkAccelerationStructureKHR handle() const { return m_AccelerationStructure; }

        const Device& getDevice() const { return m_Device; }
        const DeviceProcedures& getDeviceProcedures() const { return m_DeviceProcedures; }
        const RayTracingProperties& getRayTracingProps() const { return m_RayTracingProperties; }
        VkAccelerationStructureBuildGeometryInfoKHR getBuildGeometry() const { return m_BuildGeometryInfo; }
        VkAccelerationStructureBuildSizesInfoKHR getBuildSizes() const { return m_BuildSizesInfo; }

        static void MemoryBarrier(VkCommandBuffer commandBuffer);

    protected:
        VkAccelerationStructureBuildSizesInfoKHR getBuildSizes(uint32_t* pMaxPrimitiveCounts) const;
        void createAccelerationStructure(Buffer& resultBuffer, VkDeviceSize resultOffset);


    protected:
        const DeviceProcedures& m_DeviceProcedures;
        const RayTracingProperties& m_RayTracingProperties;

        VkBuildAccelerationStructureFlagsKHR m_Flags;
		VkAccelerationStructureBuildGeometryInfoKHR m_BuildGeometryInfo{};
		VkAccelerationStructureBuildSizesInfoKHR m_BuildSizesInfo{};

    private:
        const Device& m_Device;

        VkAccelerationStructureKHR m_AccelerationStructure = VK_NULL_HANDLE;
    };

}