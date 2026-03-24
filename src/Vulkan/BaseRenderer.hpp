#pragma once

#include "Vulkan.hpp"
#include "FrameBuffer.hpp"

#include <memory>
#include <vector>

class Scene;
struct UniformBufferObject;
class UniformBuffer;

namespace Vulkan {

    class WindowConfig;
    class Window;
    class Instance;
    class Surface;
    class DebugUtilsMessenger;
    class Device;
    class SwapChain;
    class GraphicsPipeline;
    class DepthBuffer;
    class CommandPool;
    class CommandBuffers;
    class FrameBuffer;
    class Semaphore;
    class Fence;
    class Buffer;


    class BaseRenderer {
    public:
        virtual ~BaseRenderer();

        const std::vector<VkExtensionProperties>& getExtensions() const;
        const std::vector<VkLayerProperties>& getLayers() const;
        const std::vector<VkPhysicalDevice>& getPhysicalDevices() const;

        const SwapChain& getSwapChain() const { return *m_SwapChain; }
        const Window& getWindow() const { return *m_Window; }

        bool hasSwapChain() const { return m_SwapChain.operator bool();}

        void setPhysicalDevice(VkPhysicalDevice physicalDevice);
        void run();

    protected:
        BaseRenderer(const Vulkan::WindowConfig& windowConfig, VkPresentModeKHR presentMode, bool enableValidationLayers);

        const Device& getDevice() const { return *m_Device; }
        const CommandPool& getCommandPool() { return *m_CommandPool; }
        const DepthBuffer& getDepthBuffer() const { return *m_DepthBuffer; }
        const std::vector<UniformBuffer>& getUniformBuffers() const { return m_UniformBuffers; }
        const GraphicsPipeline& getGraphicsPipeline() const { return *m_GraphicsPipeline; }
        const FrameBuffer& getSwapChainFrameBuffer(const size_t i) const { return m_SwapChainFrameBuffers[i]; }

    protected:
        virtual const Scene& getScene() const = 0;
        virtual UniformBufferObject getUniformBufferObject(VkExtent2D extent) const = 0;

        virtual void setPhysicalDevice(
            VkPhysicalDevice physicalDevice, 
            std::vector<const char*>& requiredExtensions, 
            VkPhysicalDeviceFeatures& deviceFeatures,
            void* nextDeviceFeatures);

        virtual void onDeviceSet();
        virtual void createSwapChain();
        virtual void deleteSwapChain();
        virtual void drawFrame();
        virtual void render(VkCommandBuffer commandBuffer, size_t currentFrame, uint32_t imageIndex);
        virtual void onKey(int key, int scancode, int action, int mods) { }
        virtual void onCursorPosition(double xpos, double ypos) { }
        virtual void onMouseButton(int button, int action, int mods) { }
        virtual void onScroll(double xoffset, double yoffset) { }

        bool m_IsWireFrame = false;

    private:
        void recreateSwapChain();
        void updateUniformBuffer();
        
    private:
        size_t m_CurrentFrame = 0;
        const VkPresentModeKHR m_PresentMode;

        std::unique_ptr<Vulkan::Window> m_Window;
        std::unique_ptr<Vulkan::Instance> m_Instance;
        std::unique_ptr<Vulkan::DebugUtilsMessenger> m_DebugUtilsMessenger;
        std::unique_ptr<Vulkan::Surface> m_Surface;
        std::unique_ptr<Vulkan::Device> m_Device;
        std::unique_ptr<Vulkan::SwapChain> m_SwapChain;
        std::vector<UniformBuffer> m_UniformBuffers;
        std::unique_ptr<Vulkan::DepthBuffer> m_DepthBuffer;
        std::unique_ptr<Vulkan::GraphicsPipeline> m_GraphicsPipeline;
        std::vector<Vulkan::FrameBuffer> m_SwapChainFrameBuffers;
        std::unique_ptr<Vulkan::CommandPool> m_CommandPool;
        std::unique_ptr<Vulkan::CommandBuffers> m_CommandBuffers;
        std::vector<Vulkan::Semaphore> m_ImageAvailableSemaphores;
        std::vector<Vulkan::Semaphore> m_RenderFinishedSemaphores;
        std::vector<Vulkan::Fence> m_InFlightFences;
        std::unique_ptr<UniformBufferObject> m_Ubo;
    };


}

