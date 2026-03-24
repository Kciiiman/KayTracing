#include "BaseRenderer.hpp"
#include "Window.hpp"
#include "Instance.hpp"
#include "DebugUtilsMessenger.hpp"
#include "Surface.hpp"
#include "Device.hpp"
#include "CommandPool.hpp"
#include "SwapChain.hpp"
#include "GraphicsPipeline.hpp"
#include "DepthBuffer.hpp"
#include "CommandBuffers.hpp"
#include "Fence.hpp"
#include "Semaphore.hpp"
#include "RenderPass.hpp"
#include "DescriptorSetManager.hpp"
#include "DescriptorSets.hpp"
#include "PipelineLayout.hpp"
#include "Buffer.hpp"

#include "Core/UniformBuffer.hpp"
#include "Core/Scene.hpp"
#include "Core/Model.hpp"

#include <stdexcept>
#include <array>

namespace Vulkan {

    BaseRenderer::BaseRenderer(const WindowConfig &windowConfig, VkPresentModeKHR presentMode, bool enableValidationLayers)
        : m_PresentMode(presentMode)
    {
        const auto validationLayers = enableValidationLayers
            ? std::vector<const char*>{"VK_LAYER_KHRONOS_validation"}
            : std::vector<const char*>();

        m_Window = std::make_unique<Window>(windowConfig);
        m_Instance = std::make_unique<Instance>(*m_Window, validationLayers, VK_API_VERSION_1_2);
        m_DebugUtilsMessenger =  enableValidationLayers ? std::make_unique<DebugUtilsMessenger>(*m_Instance, VK_DEBUG_UTILS_MESSAGE_SEVERITY_VERBOSE_BIT_EXT) : nullptr;
        m_Surface = std::make_unique<Surface>(*m_Instance);
    }

    BaseRenderer::~BaseRenderer()
    {
        BaseRenderer::deleteSwapChain();

        m_CommandPool.reset();
        m_Device.reset();
        m_Surface.reset();
        m_DebugUtilsMessenger.reset();
        m_Instance.reset();
        m_Window.reset();
    }

    const std::vector<VkExtensionProperties> &BaseRenderer::getExtensions() const
    {
        return m_Instance->getExtensions();
    }

    const std::vector<VkLayerProperties> &BaseRenderer::getLayers() const
    {
        return m_Instance->getLayers();
    }

    const std::vector<VkPhysicalDevice> &BaseRenderer::getPhysicalDevices() const
    {
        return m_Instance->getPhysicalDevices();
    }

    void BaseRenderer::setPhysicalDevice(VkPhysicalDevice physicalDevice)
    {
        if (m_Device)
	    {
            throw std::logic_error("physical device has already been set");
        }

        std::vector<const char*> requiredExtensions = 
        {
            // VK_KHR_swapchain
            VK_KHR_SWAPCHAIN_EXTENSION_NAME
        };

        VkPhysicalDeviceFeatures deviceFeatures = {};
        
        setPhysicalDevice(physicalDevice, requiredExtensions, deviceFeatures, nullptr);
        onDeviceSet();

        // Create swap chain and command buffers.
        createSwapChain();
    }

    void BaseRenderer::run()
    {
        if (!m_Device)
        {
            throw std::logic_error("physical device has not been set");
        }

        m_CurrentFrame = 0;

        m_Window->drawFrame = [this]() { drawFrame(); };
        m_Window->onKey = [this](const int key, const int scancode, const int action, const int mods) { onKey(key, scancode, action, mods); };
        m_Window->onCursorPosition = [this](const double xpos, const double ypos) { onCursorPosition(xpos, ypos); };
        m_Window->onMouseButton = [this](const int button, const int action, const int mods) { onMouseButton(button, action, mods); };
        m_Window->onScroll = [this](const double xoffset, const double yoffset) { onScroll(xoffset, yoffset); };

        m_Window->run();
        m_Device->waitIdle();
    }

    void BaseRenderer::setPhysicalDevice(VkPhysicalDevice physicalDevice, std::vector<const char *> &requiredExtensions, VkPhysicalDeviceFeatures &deviceFeatures, void *nextDeviceFeatures)
    {
        m_Device = std::make_unique<Device>(physicalDevice, *m_Surface, requiredExtensions, deviceFeatures, nextDeviceFeatures);
        m_CommandPool = std::make_unique<CommandPool>(*m_Device, m_Device->getGraphicsFamilyIndex(), true);
    }

    void BaseRenderer::onDeviceSet()
    {
    }

    void BaseRenderer::createSwapChain()
    {
        // Wait until the window is visible.
        while(m_Window->isMinimized())
        {
            m_Window->waitForEvents();
        }

        m_SwapChain = std::make_unique<SwapChain>(*m_Device, m_PresentMode);
        m_DepthBuffer = std::make_unique<DepthBuffer>(*m_CommandPool, m_SwapChain->getSwapChainExtent());

        for (size_t i = 0; i != m_SwapChain->getSwapChainImageViews().size(); ++i)
        {
            m_ImageAvailableSemaphores.emplace_back(*m_Device);
            m_RenderFinishedSemaphores.emplace_back(*m_Device);
            m_InFlightFences.emplace_back(*m_Device, true);
            m_UniformBuffers.emplace_back(*m_Device);
        }

        m_GraphicsPipeline = std::make_unique<GraphicsPipeline>(*m_SwapChain, *m_DepthBuffer, m_UniformBuffers, getScene(), m_IsWireFrame);

        for (const auto& imageView : m_SwapChain->getSwapChainImageViews())
        {
            m_SwapChainFrameBuffers.emplace_back(*imageView, m_GraphicsPipeline->getRenderPass());
        }

        m_CommandBuffers = std::make_unique<CommandBuffers>(*m_CommandPool, static_cast<uint32_t>(m_SwapChainFrameBuffers.size()));
    }

    void BaseRenderer::deleteSwapChain()
    {
        m_CommandBuffers.reset();
        m_SwapChainFrameBuffers.clear();
        m_GraphicsPipeline.reset();
        m_UniformBuffers.clear();
        m_InFlightFences.clear();
        m_RenderFinishedSemaphores.clear();
        m_ImageAvailableSemaphores.clear();
        m_DepthBuffer.reset();
        m_SwapChain.reset();
    }

    void BaseRenderer::drawFrame()
    {
        constexpr auto noTimeout = std::numeric_limits<uint64_t>::max();

        Fence& inFlightFence = m_InFlightFences[m_CurrentFrame];
        const auto imageAvailableSemaphore = m_ImageAvailableSemaphores[m_CurrentFrame].handle();

        inFlightFence.wait(noTimeout);

        uint32_t imageIndex;
        VkResult result = vkAcquireNextImageKHR(m_Device->handle(), m_SwapChain->handle(),
            UINT64_MAX, m_ImageAvailableSemaphores[m_CurrentFrame].handle(), VK_NULL_HANDLE, &imageIndex);

        if (result == VK_ERROR_OUT_OF_DATE_KHR || result == VK_SUBOPTIMAL_KHR || m_IsWireFrame != m_GraphicsPipeline->isWireFrame()) {
            recreateSwapChain();
            return;
        } else if (result != VK_SUCCESS && result != VK_SUBOPTIMAL_KHR) {
            throw std::runtime_error("failed to acquire swap chain image!");
        }

        const auto commandBuffer = m_CommandBuffers->beginRecord(m_CurrentFrame);
        render(commandBuffer, m_CurrentFrame, imageIndex);
        m_CommandBuffers->endRecord(m_CurrentFrame);

        updateUniformBuffer();

        VkSubmitInfo submitInfo{};
        submitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;

        VkCommandBuffer commandBuffers[]{ commandBuffer };
        VkSemaphore waitSemaphores[] = { imageAvailableSemaphore };
        VkPipelineStageFlags waitStages[] = { VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT };

        const auto renderFinishedSemaphore = m_RenderFinishedSemaphores[imageIndex].handle();
        VkSemaphore signalSemaphores[] = { renderFinishedSemaphore };

        submitInfo.waitSemaphoreCount = 1;
        submitInfo.pWaitSemaphores = waitSemaphores;
        submitInfo.pWaitDstStageMask = waitStages;
        submitInfo.commandBufferCount = 1;
        submitInfo.pCommandBuffers = commandBuffers;
        submitInfo.signalSemaphoreCount = 1;
        submitInfo.pSignalSemaphores = signalSemaphores;

        inFlightFence.reset();

        Vulkan::Check(vkQueueSubmit(m_Device->getGraphicsQueue(), 1, &submitInfo, inFlightFence.handle()),
            "submit draw CommandBuffer");

        VkSwapchainKHR swapChains[] = { m_SwapChain->handle() };
        VkPresentInfoKHR presentInfo = {};
        presentInfo.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;
        presentInfo.waitSemaphoreCount = 1;
        presentInfo.pWaitSemaphores = signalSemaphores;
        presentInfo.swapchainCount = 1;
        presentInfo.pSwapchains = swapChains;
        presentInfo.pImageIndices = &imageIndex;
        presentInfo.pResults = nullptr; // Optional

        result = vkQueuePresentKHR(m_Device->getPresentQueue(), &presentInfo);

        if (result == VK_ERROR_OUT_OF_DATE_KHR || result == VK_SUBOPTIMAL_KHR)
        {
            recreateSwapChain();
            return;
        }
        
        if (result != VK_SUCCESS)
        {
            throw std::runtime_error("failed to present swap chain image!");
        }

        m_CurrentFrame = (m_CurrentFrame + 1) % m_InFlightFences.size();
    }

    void BaseRenderer::render(VkCommandBuffer commandBuffer, size_t currentFrame, uint32_t imageIndex)
    {
        std::array<VkClearValue, 2> clearValues = {};
        clearValues[0].color = {0.0f, 0.0f, 0.0f, 1.0f};
        clearValues[1].depthStencil = {1.0f, 0};

        VkRenderPassBeginInfo renderPassInfo{};
        renderPassInfo.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
        renderPassInfo.renderPass = m_GraphicsPipeline->getRenderPass().handle();
        renderPassInfo.framebuffer = m_SwapChainFrameBuffers[imageIndex].handle();
        renderPassInfo.renderArea.offset = {0, 0};
        renderPassInfo.renderArea.extent = m_SwapChain->getSwapChainExtent();
        renderPassInfo.clearValueCount = static_cast<uint32_t>(clearValues.size());
        renderPassInfo.pClearValues = clearValues.data();

        vkCmdBeginRenderPass(commandBuffer, &renderPassInfo, VK_SUBPASS_CONTENTS_INLINE);

		const auto& scene = getScene();

		VkDescriptorSet descriptorSets[] = { m_GraphicsPipeline->getDescriptorSet(currentFrame) };
		VkBuffer vertexBuffers[] = { scene.getVertexBuffer().handle() };
		const VkBuffer indexBuffer = scene.getIndexBuffer().handle();
		VkDeviceSize offsets[] = { 0 };

        vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, m_GraphicsPipeline->handle());
        vkCmdBindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, m_GraphicsPipeline->getPipelineLayout().handle(), 0, 1, descriptorSets, 0, nullptr);
        vkCmdBindVertexBuffers(commandBuffer, 0, 1, vertexBuffers, offsets);
        vkCmdBindIndexBuffer(commandBuffer, indexBuffer, 0, VK_INDEX_TYPE_UINT32);

		uint32_t vertexOffset = 0;
		uint32_t indexOffset = 0;

        for (const auto& model : scene.getModels())
		{
			const auto vertexCount = static_cast<uint32_t>(model.getNumberOfVertices());
			const auto indexCount = static_cast<uint32_t>(model.getNumberOfIndices());

            // vkCmdDraw(commandBuffer, static_cast<uint32_t>(vertices.size()), 1, 0, 0);
			vkCmdDrawIndexed(commandBuffer, indexCount, 1, indexOffset, vertexOffset, 0);

			vertexOffset += vertexCount;
			indexOffset += indexCount;
		}
        
        vkCmdEndRenderPass(commandBuffer);
    }

    void BaseRenderer::recreateSwapChain()
    {
        m_Device->waitIdle();
        deleteSwapChain();
        createSwapChain();
    }

    void BaseRenderer::updateUniformBuffer()
    {
        m_UniformBuffers[m_CurrentFrame].setValue(getUniformBufferObject(m_SwapChain->getSwapChainExtent()));
    }
}
