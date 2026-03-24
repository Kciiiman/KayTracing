#pragma once

#include "Vulkan.hpp"
#include "DebugUtils.hpp"
#include <vector>

namespace Vulkan {
    
    class Surface;

    class Device
    {
    public:        
		Device(
			const VkPhysicalDevice& physicalDevice, 
			const Surface& surface, 
			const std::vector<const char*>& requiredExtensions,
			const VkPhysicalDeviceFeatures& deviceFeatures,
			const void* nextDeviceFeatures);
        ~Device();

        VULKAN_NON_COPIABLE(Device)

        VkDevice handle() const { return m_Device; }
		VkPhysicalDevice getPhysicalDevice() const { return m_PhysicalDevice; }
        const Surface& getSurface() const { return m_Surface; }
        const DebugUtils& getDebugUtils() const { return m_DebugUtils; }

		uint32_t getGraphicsFamilyIndex() const { return m_GraphicsFamilyIndex; }
		//uint32_t ComputeFamilyIndex() const { return computeFamilyIndex_; }
		uint32_t getPresentFamilyIndex() const { return m_PresentFamilyIndex; }
		//uint32_t TransferFamilyIndex() const { return transferFamilyIndex_; }
		
		VkQueue getGraphicsQueue() const { return m_GraphicsQueue; }
		//VkQueue ComputeQueue() const { return computeQueue_; }
		VkQueue getPresentQueue() const { return m_PresentQueue; }
		//VkQueue TransferQueue() const { return transferQueue_; }


        void waitIdle() const;

    private:
        void checkRequiredExtensions(VkPhysicalDevice physicalDevice, const std::vector<const char*>& requiredExtensions) const;

    private:
		const Surface& m_Surface;
		VkPhysicalDevice m_PhysicalDevice;
        VkDevice m_Device = VK_NULL_HANDLE;
        DebugUtils m_DebugUtils;

		uint32_t m_GraphicsFamilyIndex {};
		//uint32_t computeFamilyIndex_{};
		uint32_t m_PresentFamilyIndex{};
		//uint32_t transferFamilyIndex_{};

		VkQueue m_GraphicsQueue{};
		//VkQueue computeQueue_{};
		VkQueue m_PresentQueue{};
		//VkQueue transferQueue_{};
    };
    
}