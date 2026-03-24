#pragma once

#include "Vulkan/Vulkan.hpp"

#include <memory>

namespace Vulkan
{
	class CommandPool;
	class DepthBuffer;
	class DescriptorPool;
	class FrameBuffer;
	class RenderPass;
	class SwapChain;
}

struct UserSettings;

struct Statistics
{
	VkExtent2D FramebufferSize;
	float FrameRate;
	float RayRate;
	uint32_t TotalSamples;
};


class UserInterface {
public:
	UserInterface(
		const Vulkan::CommandPool& commandPool,
		const Vulkan::SwapChain& swapChain,
		const Vulkan::DepthBuffer& depthBuffer,
		UserSettings& userSettings);
	~UserInterface();

	VULKAN_NON_COPIABLE(UserInterface)

	UserSettings& getSettings() { return m_UserSettings; }

	void render(VkCommandBuffer commandBuffer, const Vulkan::FrameBuffer& frameBuffer, const Statistics& statistics);

	bool wantsToCaptureKeyboard() const;
	bool wantsToCaptureMouse() const;


private:
	void drawSettings();
	void drawOverlay(const Statistics& statistics);

private:
	UserSettings& m_UserSettings;
	std::unique_ptr<Vulkan::DescriptorPool> m_DescriptorPool;
	std::unique_ptr<Vulkan::RenderPass> m_RenderPass;

};