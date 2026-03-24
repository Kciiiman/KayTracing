#pragma once

#include "AccelerationStructure.hpp"
#include "BottomLevelGeometry.hpp"

class Procedural;
class Scene;

namespace Vulkan::RT {

    class BottomLevelAccelerationStructure : public AccelerationStructure {
    public:
        BottomLevelAccelerationStructure(
			const DeviceProcedures& deviceProcedures, 
			const RayTracingProperties& rayTracingProperties, 
			const BottomLevelGeometry& geometries);
        ~BottomLevelAccelerationStructure();

		BottomLevelAccelerationStructure(const BottomLevelAccelerationStructure&) = delete;
		BottomLevelAccelerationStructure& operator = (const BottomLevelAccelerationStructure&) = delete;
		BottomLevelAccelerationStructure& operator = (BottomLevelAccelerationStructure&&) = delete;

		BottomLevelAccelerationStructure(BottomLevelAccelerationStructure&& other) noexcept;
    

        void generate(
			VkCommandBuffer commandBuffer,
			Buffer& scratchBuffer,
			VkDeviceSize scratchOffset,
			Buffer& resultBuffer,
			VkDeviceSize resultOffset);

        private:
            BottomLevelGeometry m_BottomLevelGeometry;
    };

}