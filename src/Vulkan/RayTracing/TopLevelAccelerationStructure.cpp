#include "TopLevelAccelerationStructure.hpp"
#include "DeviceProcedures.hpp"
#include "RayTracingProperties.hpp"
#include "BottomLevelAccelerationStructure.hpp"
#include "Vulkan/Device.hpp"
#include "Vulkan/Buffer.hpp"


namespace Vulkan::RT {

    TopLevelAccelerationStructure::TopLevelAccelerationStructure(const DeviceProcedures &deviceProcedures, const RayTracingProperties &rayTracingProperties, VkDeviceAddress instanceAddress, uint32_t instancesCount)
        : AccelerationStructure(deviceProcedures, rayTracingProperties), m_InstancesCount(instancesCount)
    {
        // Create VkAccelerationStructureGeometryInstancesDataKHR. This wraps a device pointer to the above uploaded instances.
        m_GeoInstancesData.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_INSTANCES_DATA_KHR;
        m_GeoInstancesData.arrayOfPointers = VK_FALSE;
        m_GeoInstancesData.data.deviceAddress = instanceAddress;

        // Put the above into a VkAccelerationStructureGeometryKHR. We need to put the
        // instances struct in a union and label it as instance data.
        m_TopGeometry.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_KHR;
        m_TopGeometry.geometryType = VK_GEOMETRY_TYPE_INSTANCES_KHR;
        m_TopGeometry.geometry.instances = m_GeoInstancesData;

        m_BuildGeometryInfo.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_GEOMETRY_INFO_KHR;
        m_BuildGeometryInfo.flags = m_Flags;
        m_BuildGeometryInfo.geometryCount = 1;
        m_BuildGeometryInfo.pGeometries = &m_TopGeometry;
        m_BuildGeometryInfo.mode = VK_BUILD_ACCELERATION_STRUCTURE_MODE_BUILD_KHR;
        m_BuildGeometryInfo.type = VK_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL_KHR;
        m_BuildGeometryInfo.srcAccelerationStructure = nullptr;

        m_BuildSizesInfo = getBuildSizes(&m_InstancesCount);
    }

    TopLevelAccelerationStructure::~TopLevelAccelerationStructure()
    {

    }

    TopLevelAccelerationStructure::TopLevelAccelerationStructure(TopLevelAccelerationStructure &&other) noexcept
    	: AccelerationStructure(std::move(other)), m_InstancesCount(other.m_InstancesCount)
    {

    }

    void TopLevelAccelerationStructure::generate(VkCommandBuffer commandBuffer, Buffer &scratchBuffer, VkDeviceSize scratchOffset, Buffer &resultBuffer, VkDeviceSize resultOffset)
    {
        // Create the acceleration structure.
        createAccelerationStructure(resultBuffer, resultOffset);

        // Build the actual bottom-level acceleration structure
        VkAccelerationStructureBuildRangeInfoKHR buildOffsetInfo = {};
        buildOffsetInfo.primitiveCount = m_InstancesCount;
        
        const VkAccelerationStructureBuildRangeInfoKHR* pBuildOffsetInfo = &buildOffsetInfo;

        m_BuildGeometryInfo.dstAccelerationStructure = handle();
        m_BuildGeometryInfo.scratchData.deviceAddress = scratchBuffer.getDeviceAddress() + scratchOffset;

        m_DeviceProcedures.vkCmdBuildAccelerationStructuresKHR(commandBuffer, 1, &m_BuildGeometryInfo, &pBuildOffsetInfo);
    }

    VkAccelerationStructureInstanceKHR TopLevelAccelerationStructure::createInstance(const BottomLevelAccelerationStructure &bottomLevelAs, const glm::mat4 &transform, uint32_t instanceId, uint32_t hitGroupId)
    {
        const auto& device = bottomLevelAs.getDevice();
        const auto& deviceProcedure = bottomLevelAs.getDeviceProcedures();

        VkAccelerationStructureDeviceAddressInfoKHR addressInfo = {};
        addressInfo.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_DEVICE_ADDRESS_INFO_KHR;
        addressInfo.accelerationStructure = bottomLevelAs.handle();
        
        const VkDeviceAddress address = deviceProcedure.vkGetAccelerationStructureDeviceAddressKHR(device.handle(), &addressInfo);

        VkAccelerationStructureInstanceKHR instance = {};
        instance.instanceCustomIndex = instanceId;
        instance.mask = 0xFF; // The visibility mask is always set of 0xFF, but if some instances would need to be ignored in some cases, this flag should be passed by the application.
        instance.instanceShaderBindingTableRecordOffset = hitGroupId; // Set the hit group index, that will be used to find the shader code to execute when hitting the geometry.
        instance.flags = VK_GEOMETRY_INSTANCE_TRIANGLE_FACING_CULL_DISABLE_BIT_KHR; // Disable culling - more fine control could be provided by the application
        instance.accelerationStructureReference = address;

        // The instance.transform value only contains 12 values, corresponding to a 4x3 matrix,
        // hence saving the last row that is anyway always (0,0,0,1).
        // Since the matrix is row-major, we simply copy the first 12 values of the original 4x4 matrix
        std::memcpy(&instance.transform, &transform, sizeof(instance.transform));

        return instance;
    }

}