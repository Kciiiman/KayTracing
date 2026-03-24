#pragma once

#include "Vulkan.hpp"
#include <memory>
#include <vector>

namespace Vulkan {
 
    class Device;
    class Surface;
    class Window;
    class ImageView;

    struct SwapChainSupportDetails {
        VkSurfaceCapabilitiesKHR capabilities;
        std::vector<VkSurfaceFormatKHR> formats;
        std::vector<VkPresentModeKHR> presentModes;
    };

    namespace SwapChainUtils {
        SwapChainSupportDetails querySwapChainSupport(VkPhysicalDevice device, const Surface& surface);
    }

    class SwapChain {
    public:
        SwapChain(const Device& device, VkPresentModeKHR presentMode);
        ~SwapChain();

        VULKAN_NON_COPIABLE(SwapChain)

    public:
        VkSwapchainKHR handle() const { return m_SwapChain; }
        const Device& getDevice() const { return m_Device; }

		uint32_t getMinImageCount() const { return m_MinImageCount; }
        VkImage getSwapChainImage(uint32_t index) const { return m_SwapChainImages[index]; }
        const std::vector<VkImage>& getSwapChainImages() const { return m_SwapChainImages; }
		VkPresentModeKHR getPresentMode() const { return m_PresentMode; }
        VkFormat getSwapChainFormat() const { return m_SwapChainImageFormat; }
        VkExtent2D getSwapChainExtent() const { return m_SwapChainExtent; }
        const std::unique_ptr<ImageView>& getSwapChainImageView(uint32_t index) const { return m_SwapChainImageViews[index]; }
        const std::vector<std::unique_ptr<ImageView>>& getSwapChainImageViews() const { return m_SwapChainImageViews; }

    private:
        VkSurfaceFormatKHR chooseSwapSurfaceFormat(const std::vector<VkSurfaceFormatKHR>& availableFormats);
        VkPresentModeKHR chooseSwapPresentMode(const std::vector<VkPresentModeKHR>& availablePresentModes,  const VkPresentModeKHR presentMode);
        VkExtent2D chooseSwapExtent(const Window& window, const VkSurfaceCapabilitiesKHR& capabilities);
        uint32_t chooseImageCount(const VkSurfaceCapabilitiesKHR& capabilities);

    private:
        const VkPhysicalDevice& m_PhysicalDevice;
        const Device& m_Device;

        VkSwapchainKHR m_SwapChain = VK_NULL_HANDLE;
        uint32_t m_MinImageCount;
        VkPresentModeKHR m_PresentMode;
        VkFormat m_SwapChainImageFormat;
        VkExtent2D m_SwapChainExtent;
        std::vector<VkImage> m_SwapChainImages;
        std::vector<std::unique_ptr<ImageView>> m_SwapChainImageViews;   
    };



}