#pragma once

#include "Vulkan/BaseRenderer.hpp"
#include "RayTracingProperties.hpp"

namespace Vulkan
{
	class CommandBuffers;
	class Buffer;
	class DeviceMemory;
	class Image;
	class ImageView;
}

namespace Vulkan::RT {

    class DeviceProcedures;
    class RayTracingProperties;
    class BottomLevelAccelerationStructure;
    class TopLevelAccelerationStructure;
    class RayTracingPipeline;
    class ShaderBindingTable;

    class RayTracingRenderer : public BaseRenderer {
    public:
        VULKAN_NON_COPIABLE(RayTracingRenderer)

    protected:
        RayTracingRenderer(const Vulkan::WindowConfig& windowConfig, VkPresentModeKHR presentMode, bool enableValidationLayers);
        virtual ~RayTracingRenderer() override;

		virtual void setPhysicalDevice(VkPhysicalDevice physicalDevice,
			std::vector<const char*>& requiredExtensions,
			VkPhysicalDeviceFeatures& deviceFeatures,
			void* nextDeviceFeatures) override;
		virtual void onDeviceSet() override;
		virtual void createSwapChain() override;
		virtual void deleteSwapChain() override;
		virtual void render(VkCommandBuffer commandBuffer, size_t currentFrame, uint32_t imageIndex) override;

        void createAccelerationStructures();
		void deleteAccelerationStructures();

    private:
        void createBottomLevelStructures(VkCommandBuffer commandBuffer);
		void createTopLevelStructures(VkCommandBuffer commandBuffer);
		void createOutputImage();

    private:
        std::unique_ptr<DeviceProcedures> m_DeviceProcedures;
        std::unique_ptr<RayTracingProperties> m_RayTracingProperties;

        std::vector<BottomLevelAccelerationStructure> m_Blas;
        std::unique_ptr<Buffer> m_BottomBuffer;
		std::unique_ptr<DeviceMemory> m_BottomBufferMemory;
		std::unique_ptr<Buffer> m_BottomScratchBuffer;
		std::unique_ptr<DeviceMemory> m_BottomScratchBufferMemory;

        std::vector<TopLevelAccelerationStructure> m_Tlas;
        std::unique_ptr<Buffer> m_TopBuffer;
		std::unique_ptr<DeviceMemory> m_TopBufferMemory;
		std::unique_ptr<Buffer> m_TopScratchBuffer;
		std::unique_ptr<DeviceMemory> m_TopScratchBufferMemory;
        std::unique_ptr<Buffer> m_InstanceBuffer;
        std::unique_ptr<DeviceMemory> m_InstanceBufferMemory;

        std::unique_ptr<Image> m_AccumulationImage;
		std::unique_ptr<DeviceMemory> m_AccumulationImageMemory;
		std::unique_ptr<ImageView> m_AccumulationImageView;

		std::unique_ptr<Image> m_OutputImage;
		std::unique_ptr<DeviceMemory> m_OutputImageMemory;
		std::unique_ptr<ImageView> m_OutputImageView;

        std::unique_ptr<RayTracingPipeline> m_RayTracingPipeline;
        std::unique_ptr<ShaderBindingTable> m_ShaderBindingTable;
    };

}
