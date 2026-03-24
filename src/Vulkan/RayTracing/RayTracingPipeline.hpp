#pragma once

#include "Vulkan/Vulkan.hpp"
#include <memory>
#include <vector>

class Scene;
class UniformBuffer;

namespace Vulkan {
    class DescriptorSetManager;
	class ImageView;
	class PipelineLayout;
	class SwapChain;
}

namespace Vulkan::RT {

	class DeviceProcedures;
	class TopLevelAccelerationStructure;

    class RayTracingPipeline {
    public:
        RayTracingPipeline(
			const DeviceProcedures& deviceProcedures,
			const SwapChain& swapChain,
			const TopLevelAccelerationStructure& accelerationStructure,
			const ImageView& accumulationImageView,
			const ImageView& outputImageView,
			const std::vector<UniformBuffer>& uniformBuffers,
			const Scene& scene);
		~RayTracingPipeline();
    
        VULKAN_NON_COPIABLE(RayTracingPipeline)

        VkPipeline handle() const { return m_RayTracingPipeline; }

        uint32_t getRayGenShaderIndex() const { return m_RayGenIndex; }
		uint32_t getMissShaderIndex() const { return m_MissIndex; }
		uint32_t getShadowMissShaderIndex() const { return m_ShadowMissIndex; }
		uint32_t getTriangleHitGroupIndex() const { return m_TriangleHitGroupIndex; }
		uint32_t getProceduralHitGroupIndex() const { return m_ProceduralHitGroupIndex; }

        const DescriptorSetManager& getDescriptorSetManager() const { return *m_DescriptorSetManager; }
        const PipelineLayout& getPipelineLayout() const { return *m_PipelineLayout; }
        VkDescriptorSet getDescriptorSet(size_t index) const;

    private:
        const SwapChain& m_SwapChain;

        VkPipeline m_RayTracingPipeline = VK_NULL_HANDLE;

        std::unique_ptr<Vulkan::DescriptorSetManager> m_DescriptorSetManager;
        std::unique_ptr<Vulkan::PipelineLayout> m_PipelineLayout;
        
		uint32_t m_RayGenIndex;
		uint32_t m_MissIndex;
		uint32_t m_ShadowMissIndex;
		uint32_t m_TriangleHitGroupIndex;
		uint32_t m_ProceduralHitGroupIndex;
    };

}