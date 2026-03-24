#pragma once

#include "AccelerationStructure.hpp"
#include "glm/glm.hpp"
#include <vector>

namespace Vulkan::RT {

    class BottomLevelAccelerationStructure;

	class TopLevelAccelerationStructure : public AccelerationStructure
	{
	public:
        TopLevelAccelerationStructure(
			const DeviceProcedures& deviceProcedures,
			const RayTracingProperties& rayTracingProperties,
			VkDeviceAddress instanceAddress, 
			uint32_t instancesCount);

        virtual ~TopLevelAccelerationStructure();
        
        TopLevelAccelerationStructure(const TopLevelAccelerationStructure&) = delete;
		TopLevelAccelerationStructure& operator = (const TopLevelAccelerationStructure&) = delete;
		TopLevelAccelerationStructure& operator = (TopLevelAccelerationStructure&&) = delete;
        
		TopLevelAccelerationStructure(TopLevelAccelerationStructure&& other) noexcept;

		void generate(
			VkCommandBuffer commandBuffer,
			Buffer& scratchBuffer,
			VkDeviceSize scratchOffset,
			Buffer& resultBuffer,
			VkDeviceSize resultOffset);

		static VkAccelerationStructureInstanceKHR createInstance(
			const BottomLevelAccelerationStructure& bottomLevelAs,
			const glm::mat4& transform,
			uint32_t instanceId,
			uint32_t hitGroupId);

    private:
		uint32_t m_InstancesCount;
		VkAccelerationStructureGeometryInstancesDataKHR m_GeoInstancesData{};
		VkAccelerationStructureGeometryKHR m_TopGeometry{};

    };

}