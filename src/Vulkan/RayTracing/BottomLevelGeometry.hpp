#pragma once

#include "Vulkan/Vulkan.hpp"

#include <vector>

class Scene;

namespace Vulkan::RT {

    class BottomLevelGeometry {
    public:
	
		size_t getSize() const { return m_Geometry.size(); }
		
		const std::vector<VkAccelerationStructureGeometryKHR>& getGeometry() const { return m_Geometry; }
		const std::vector<VkAccelerationStructureBuildRangeInfoKHR>& getBuildOffsetInfo() const { return m_BuildSizeInfo; }

		void addGeometryTriangles(
			const Scene& scene,
			uint32_t vertexOffset,
			uint32_t vertexCount,
			uint32_t indexOffset, 
			uint32_t indexCount,
			bool isOpaque);

		void addGeometryAabb(
			const Scene& scene,	
			uint32_t aabbOffset,
			uint32_t aabbCount,
			bool isOpaque);

    private:
		// The geometry to build, addresses of vertices and indices.
		std::vector<VkAccelerationStructureGeometryKHR> m_Geometry;
		
		// the number of elements to build and offsets
		std::vector<VkAccelerationStructureBuildRangeInfoKHR> m_BuildSizeInfo;
    };

}