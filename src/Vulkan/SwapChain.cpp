#include "SwapChain.hpp"
#include "Surface.hpp"
#include "Enumerate.hpp"
#include "Device.hpp"
#include "Window.hpp"
#include "Instance.hpp"
#include "ImageView.hpp"

#define VK_USE_PLATFORM_WIN32_KHR
#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>
#include <algorithm>
#include <stdexcept>
#include <string>


namespace Vulkan {
    
    SwapChainSupportDetails SwapChainUtils::querySwapChainSupport(VkPhysicalDevice device, const Surface& surface)
    {
        SwapChainSupportDetails details;

        vkGetPhysicalDeviceSurfaceCapabilitiesKHR(device, surface.handle(), &details.capabilities);

        uint32_t formatCount;
        vkGetPhysicalDeviceSurfaceFormatsKHR(device, surface.handle(), &formatCount, nullptr);

        if (formatCount != 0) {
            details.formats.resize(formatCount);
            vkGetPhysicalDeviceSurfaceFormatsKHR(device, surface.handle(), &formatCount, details.formats.data());
        }

        uint32_t presentModeCount;
        vkGetPhysicalDeviceSurfacePresentModesKHR(device, surface.handle(), &presentModeCount, nullptr);

        if (presentModeCount != 0) {
            details.presentModes.resize(presentModeCount);
            vkGetPhysicalDeviceSurfacePresentModesKHR(device, surface.handle(), &presentModeCount, details.presentModes.data());
        }

        return details;
    }

    SwapChain::SwapChain(const Device& device, VkPresentModeKHR presentMode)
        : m_PhysicalDevice(device.getPhysicalDevice()), m_Device(device)
    {
        SwapChainSupportDetails swapChainSupport = SwapChainUtils::querySwapChainSupport(device.getPhysicalDevice(), device.getSurface());

        if (swapChainSupport.formats.empty() || swapChainSupport.presentModes.empty())
        {
            throw std::runtime_error("empty swap chain support");
        }

        VkSurfaceFormatKHR surfaceFormat = chooseSwapSurfaceFormat(swapChainSupport.formats);   // can change
        VkPresentModeKHR actualpresentMode = chooseSwapPresentMode(swapChainSupport.presentModes, presentMode);    // can change
        VkExtent2D extent = chooseSwapExtent(device.getSurface().getInstance().getWindow() , swapChainSupport.capabilities);
        uint32_t imageCount = chooseImageCount(swapChainSupport.capabilities);


        VkSwapchainCreateInfoKHR createInfo{};
        createInfo.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
        createInfo.surface = device.getSurface().handle();
        createInfo.minImageCount = imageCount;
        createInfo.imageFormat = surfaceFormat.format;
        createInfo.imageColorSpace = surfaceFormat.colorSpace;
        createInfo.imageExtent = extent;
        createInfo.imageArrayLayers = 1;
        createInfo.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT;

        createInfo.preTransform = swapChainSupport.capabilities.currentTransform;
        createInfo.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
        createInfo.presentMode = actualpresentMode;
        createInfo.clipped = VK_TRUE;
        createInfo.oldSwapchain = VK_NULL_HANDLE;


        if (device.getGraphicsFamilyIndex() != device.getPresentFamilyIndex()) {
            uint32_t queueFamilyIndices[] = { device.getGraphicsFamilyIndex(), device.getPresentFamilyIndex() };

            createInfo.imageSharingMode = VK_SHARING_MODE_CONCURRENT;
            createInfo.queueFamilyIndexCount = 2;
            createInfo.pQueueFamilyIndices = queueFamilyIndices;
        } else {
            createInfo.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
            createInfo.queueFamilyIndexCount = 0; // Optional
            createInfo.pQueueFamilyIndices = nullptr; // Optional
        }

        Check(vkCreateSwapchainKHR( m_Device.handle(), &createInfo, nullptr, &m_SwapChain),
            "create SwapChain!");

        m_MinImageCount = std::max(2u, swapChainSupport.capabilities.minImageCount);
        m_PresentMode = actualpresentMode;
        m_SwapChainImageFormat = surfaceFormat.format;
        m_SwapChainExtent = extent;
        m_SwapChainImages = getEnumerateVector(m_Device.handle(), m_SwapChain, vkGetSwapchainImagesKHR);
        m_SwapChainImageViews.reserve(m_SwapChainImages.size());

        for (const auto image : m_SwapChainImages)
        {
            m_SwapChainImageViews.push_back(std::make_unique<ImageView>(device, image, m_SwapChainImageFormat, VK_IMAGE_ASPECT_COLOR_BIT));
        }

        const auto& debugUtils = device.getDebugUtils();

        for (size_t i = 0; i != m_SwapChainImages.size(); ++i)
        {
            debugUtils.setObjectName(m_SwapChainImages[i], ("Swapchain Image #" + std::to_string(i)).c_str());
            debugUtils.setObjectName(m_SwapChainImageViews[i]->handle(), ("Swapchain ImageView #" + std::to_string(i)).c_str());
        }
    }

    SwapChain::~SwapChain()
    {
        m_SwapChainImageViews.clear();

        if (m_SwapChain != VK_NULL_HANDLE)
        {
            vkDestroySwapchainKHR(m_Device.handle(), m_SwapChain, nullptr);
            m_SwapChain = VK_NULL_HANDLE;
        }
    }

    VkSurfaceFormatKHR SwapChain::chooseSwapSurfaceFormat(const std::vector<VkSurfaceFormatKHR> &availableFormats)
    {
        if (availableFormats.size() == 1 && availableFormats[0].format == VK_FORMAT_UNDEFINED) 
        {
            return { VK_FORMAT_B8G8R8A8_UNORM, VK_COLOR_SPACE_SRGB_NONLINEAR_KHR };
        }

        for (const auto& format : availableFormats)
        {
            if (format.format == VK_FORMAT_B8G8R8A8_UNORM && format.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR)
            {
                return format;
            }
        }

        throw std::runtime_error("found no suitable surface format");
    }

    VkPresentModeKHR SwapChain::chooseSwapPresentMode(const std::vector<VkPresentModeKHR> &availablePresentModes, const VkPresentModeKHR presentMode)
    {
        // VK_PRESENT_MODE_IMMEDIATE_KHR specifies that the presentation engine does not wait for a vertical blanking period
        // to update the current image, meaning this mode may result in visible tearing. No internal queuing of presentation
        // requests is needed, as the requests are applied immediately.

        // VK_PRESENT_MODE_MAILBOX_KHR specifies that the presentation engine waits for the next vertical blanking period to
        // update the current image. Tearing cannot be observed. An internal single-entry queue is used to hold pending
        // presentation requests. If the queue is full when a new presentation request is received, the new request replaces
        // the existing entry, and any images associated with the prior entry become available for re-use by the application.
        // One request is removed from the queue and processed during each vertical blanking period in which the queue is non-empty.

        // VK_PRESENT_MODE_FIFO_KHR specifies that the presentation engine waits for the next vertical blanking period to update
        // the current image. Tearing cannot be observed. An internal queue is used to hold pending presentation requests.
        // New requests are appended to the end of the queue, and one request is removed from the beginning of the queue and
        // processed during each vertical blanking period in which the queue is non-empty. This is the only value of presentMode
        // that is required to be supported.

        // VK_PRESENT_MODE_FIFO_RELAXED_KHR specifies that the presentation engine generally waits for the next vertical blanking
        // period to update the current image. If a vertical blanking period has already passed since the last update of the current
        // image then the presentation engine does not wait for another vertical blanking period for the update, meaning this mode
        // may result in visible tearing in this case. This mode is useful for reducing visual stutter with an application that will
        // mostly present a new image before the next vertical blanking period, but may occasionally be late, and present a new
        // image just after the next vertical blanking period. An internal queue is used to hold pending presentation requests.
        // New requests are appended to the end of the queue, and one request is removed from the beginning of the queue and
        // processed during or after each vertical blanking period in which the queue is non-empty.


        switch (presentMode)
        {
        case VK_PRESENT_MODE_IMMEDIATE_KHR:
        case VK_PRESENT_MODE_MAILBOX_KHR:
        case VK_PRESENT_MODE_FIFO_KHR:
        case VK_PRESENT_MODE_FIFO_RELAXED_KHR:
            
            if (std::find(availablePresentModes.begin(), availablePresentModes.end(), presentMode) != availablePresentModes.end())
            {
                return presentMode;
            }

            break;

        default:
            throw std::out_of_range("unknown present mode");
        }

        // Fallback
        return VK_PRESENT_MODE_FIFO_KHR;
    }

    VkExtent2D SwapChain::chooseSwapExtent(const Window& window, const VkSurfaceCapabilitiesKHR &capabilities)
    {
        // Vulkan tells us to match the resolution of the window by setting the width and height in the currentExtent member.
        // However, some window managers do allow us to differ here and this is indicated by setting the width and height in
        // currentExtent to a special value: the maximum value of uint32_t. In that case we'll pick the resolution that best 
        // matches the window within the minImageExtent and maxImageExtent bounds.
        if (capabilities.currentExtent.width != std::numeric_limits<uint32_t>::max())
        {
            return capabilities.currentExtent;
        }

        auto actualExtent = window.getFramebufferSize();

        actualExtent.width = std::max(capabilities.minImageExtent.width, std::min(capabilities.maxImageExtent.width, actualExtent.width));
        actualExtent.height = std::max(capabilities.minImageExtent.height, std::min(capabilities.maxImageExtent.height, actualExtent.height));

        return actualExtent;
    }

    uint32_t SwapChain::chooseImageCount(const VkSurfaceCapabilitiesKHR &capabilities)
    {
        uint32_t imageCount = std::max(2u, capabilities.minImageCount);// +1; 
	
        if (capabilities.maxImageCount > 0 && imageCount > capabilities.maxImageCount)
        {
            imageCount = capabilities.maxImageCount;
        }

        return imageCount;
    }
}
