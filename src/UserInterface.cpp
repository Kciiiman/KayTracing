#include "UserInterface.hpp"
#include "Vulkan/Strings.hpp"
#include "Vulkan/SwapChain.hpp"
#include "Vulkan/Device.hpp"
#include "Vulkan/Surface.hpp"
#include "Vulkan/Instance.hpp"
#include "Vulkan/Window.hpp"
#include "Vulkan/DescriptorBinding.hpp"
#include "Vulkan/DescriptorPool.hpp"
#include "Vulkan/RenderPass.hpp"
#include "Vulkan/SingleTimeCommands.hpp"
#include "Vulkan/FrameBuffer.hpp"

#include "UserSettings.hpp"
#include "SceneList.hpp"

#include "imgui.h"
#include "imgui_freetype.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_vulkan.h"

#include <stdexcept>

namespace
{
	void checkVulkanResultCallback(const VkResult err)
	{
		if (err != VK_SUCCESS)
		{
			throw std::runtime_error(std::string("ImGui Vulkan error (") + Vulkan::ToString(err) + ")");
		}
	}
}

UserInterface::UserInterface(const Vulkan::CommandPool& commandPool, const Vulkan::SwapChain& swapChain, const Vulkan::DepthBuffer& depthBuffer, UserSettings& userSettings)
	: m_UserSettings(userSettings)
{
	const auto& device = swapChain.getDevice();
	const auto& window = device.getSurface().getInstance().getWindow();

	// Initialise descriptor pool and render pass for ImGui.
	const std::vector<Vulkan::DescriptorBinding> descriptorBindings =
	{
		{0, 1, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 0},
	};

	m_DescriptorPool.reset(new Vulkan::DescriptorPool(device, descriptorBindings, 1));
	m_RenderPass.reset(new Vulkan::RenderPass(swapChain, depthBuffer, VK_ATTACHMENT_LOAD_OP_LOAD, VK_ATTACHMENT_LOAD_OP_LOAD));

	// Initialise ImGui
	IMGUI_CHECKVERSION();
	ImGui::CreateContext();

	// Initialise ImGui GLFW adapter
	if (!ImGui_ImplGlfw_InitForVulkan(window.handle(), true))
	{
		throw std::runtime_error("failed to initialise ImGui GLFW adapter");
	}

	// Initialise ImGui Vulkan adapter
	ImGui_ImplVulkan_InitInfo vulkanInit = {};
	vulkanInit.Instance = device.getSurface().getInstance().handle();
	vulkanInit.PhysicalDevice = device.getPhysicalDevice();
	vulkanInit.Device = device.handle();
	vulkanInit.QueueFamily = device.getGraphicsFamilyIndex();
	vulkanInit.Queue = device.getGraphicsQueue();
	vulkanInit.PipelineCache = nullptr;
	vulkanInit.DescriptorPool = m_DescriptorPool->handle();
	vulkanInit.RenderPass = m_RenderPass->handle();
	vulkanInit.MinImageCount = swapChain.getMinImageCount();
	vulkanInit.ImageCount = static_cast<uint32_t>(swapChain.getSwapChainImages().size());
	vulkanInit.Allocator = nullptr;
	vulkanInit.CheckVkResultFn = checkVulkanResultCallback;

	if (!ImGui_ImplVulkan_Init(&vulkanInit))
	{
		throw std::runtime_error("failed to initialise ImGui vulkan adapter");
	}

	auto& io = ImGui::GetIO();

	// No ini file.
	io.IniFilename = nullptr;

	// Window scaling and style.
	const auto scaleFactor = window.getContentScale();

	ImGui::StyleColorsDark();
	ImGui::GetStyle().ScaleAllSizes(scaleFactor);

	// Upload ImGui fonts (use ImGuiFreeType for better font rendering, see https://github.com/ocornut/imgui/tree/master/misc/freetype).
	io.Fonts->FontBuilderIO = ImGuiFreeType::GetBuilderForFreeType();
	if (!io.Fonts->AddFontFromFileTTF("../assets/fonts/Cousine-Regular.ttf", 13 * scaleFactor))
	{
		throw std::runtime_error("failed to load ImGui font");
	}

	Vulkan::SingleTimeCommands::submit(commandPool, [](VkCommandBuffer commandBuffer)
		{
			if (!ImGui_ImplVulkan_CreateFontsTexture())
			{
				throw std::runtime_error("failed to create ImGui font textures");
			}
		});
}

UserInterface::~UserInterface()
{
	ImGui_ImplVulkan_Shutdown();
	ImGui_ImplGlfw_Shutdown();
	ImGui::DestroyContext();
}

void UserInterface::render(VkCommandBuffer commandBuffer, const Vulkan::FrameBuffer& frameBuffer, const Statistics& statistics)
{
	ImGui_ImplGlfw_NewFrame();
	ImGui_ImplVulkan_NewFrame();
	ImGui::NewFrame();

	drawSettings();
	drawOverlay(statistics);
	//ImGui::ShowStyleEditor();
	ImGui::Render();

	VkRenderPassBeginInfo renderPassInfo = {};
	renderPassInfo.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
	renderPassInfo.renderPass = m_RenderPass->handle();
	renderPassInfo.framebuffer = frameBuffer.handle();
	renderPassInfo.renderArea.offset = { 0, 0 };
	renderPassInfo.renderArea.extent = m_RenderPass->getSwapChain().getSwapChainExtent();
	renderPassInfo.clearValueCount = 0;
	renderPassInfo.pClearValues = nullptr;

	vkCmdBeginRenderPass(commandBuffer, &renderPassInfo, VK_SUBPASS_CONTENTS_INLINE);
	ImGui_ImplVulkan_RenderDrawData(ImGui::GetDrawData(), commandBuffer);
	vkCmdEndRenderPass(commandBuffer);
}

bool UserInterface::wantsToCaptureKeyboard() const
{
	return ImGui::GetIO().WantCaptureKeyboard;
}

bool UserInterface::wantsToCaptureMouse() const
{
	return ImGui::GetIO().WantCaptureMouse;
}

void UserInterface::drawSettings()
{
	if (!getSettings().ShowSettings)
	{
		return;
	}

	const float distance = 10.0f;
	const ImVec2 pos = ImVec2(distance, distance);
	const ImVec2 posPivot = ImVec2(0.0f, 0.0f);
	ImGui::SetNextWindowPos(pos, ImGuiCond_Always, posPivot);

	const auto flags =
		ImGuiWindowFlags_AlwaysAutoResize |
		ImGuiWindowFlags_NoCollapse |
		ImGuiWindowFlags_NoMove |
		ImGuiWindowFlags_NoResize |
		ImGuiWindowFlags_NoSavedSettings;

	if (ImGui::Begin("Settings", &getSettings().ShowSettings, flags))
	{
		std::vector<const char*> scenes;
		for (const auto& scene : SceneList::AllScenes)
		{
			scenes.push_back(scene.first.c_str());
		}

		const auto& window = m_DescriptorPool->getDevice().getSurface().getInstance().getWindow();

		ImGui::Text("Help");
		ImGui::Separator();
		ImGui::BulletText("F1: toggle Settings.");
		ImGui::BulletText("F2: toggle Statistics.");
		ImGui::BulletText(
			"%c%c%c%c/SHIFT/CTRL: move camera.",
			std::toupper(window.getKeyName(GLFW_KEY_W, 0)[0]),
			std::toupper(window.getKeyName(GLFW_KEY_A, 0)[0]),
			std::toupper(window.getKeyName(GLFW_KEY_S, 0)[0]),
			std::toupper(window.getKeyName(GLFW_KEY_D, 0)[0]));
		ImGui::BulletText("L/R Mouse: rotate camera/scene.");
		ImGui::NewLine();

		ImGui::Text("Scene");
		ImGui::Separator();
		ImGui::PushItemWidth(-1);
		ImGui::Combo("##SceneList", &getSettings().SceneIndex, scenes.data(), static_cast<int>(scenes.size()));
		ImGui::PopItemWidth();
		ImGui::NewLine();

		ImGui::Text("Ray Tracing");
		ImGui::Separator();
		ImGui::Checkbox("Enable ray tracing", &getSettings().IsRayTraced);
		ImGui::Checkbox("Accumulate rays between frames", &getSettings().AccumulateRays);
		ImGui::Checkbox("Enable NEE", &getSettings().EnableNee);
		ImGui::Checkbox("Enable MIS", &getSettings().EnableMis);
		ImGui::Checkbox("Enable Skybox", &getSettings().EnableSkybox);
		const char* aovModes[] = { "None", "Direct Light", "Indirect Light", "Normal", "Albedo", "BSDF Params (R/M/T)", "IOR", "Material Model" };
		ImGui::Combo("AOV Mode", &getSettings().AovMode, aovModes, IM_ARRAYSIZE(aovModes));
		uint32_t min = 1, max = 128;
		ImGui::SliderScalar("Samples", ImGuiDataType_U32, &getSettings().NumberOfSamples, &min, &max);
		min = 1, max = 32;
		ImGui::SliderScalar("Bounces", ImGuiDataType_U32, &getSettings().NumberOfBounces, &min, &max);
		ImGui::NewLine();

		ImGui::Text("Camera");
		ImGui::Separator();
		ImGui::SliderFloat("FoV", &getSettings().FieldOfView, UserSettings::FieldOfViewMinValue, UserSettings::FieldOfViewMaxValue, "%.0f");
		ImGui::SliderFloat("Aperture", &getSettings().Aperture, 0.0f, 1.0f, "%.2f");
		ImGui::SliderFloat("Focus", &getSettings().FocusDistance, 0.1f, 20.0f, "%.1f");
		ImGui::NewLine();

		ImGui::Text("Profiler");
		ImGui::Separator();
		ImGui::Checkbox("Show heatmap", &getSettings().ShowHeatmap);
		ImGui::SliderFloat("Scaling", &getSettings().HeatmapScale, 0.10f, 10.0f, "%.2f", ImGuiSliderFlags_Logarithmic);
		ImGui::NewLine();
	}

	ImGui::End();
}

void UserInterface::drawOverlay(const Statistics& statistics)
{
	if (!getSettings().ShowOverlay)
	{
		return;
	}

	const auto& io = ImGui::GetIO();
	const float distance = 10.0f;
	const ImVec2 pos = ImVec2(io.DisplaySize.x - distance, distance);
	const ImVec2 posPivot = ImVec2(1.0f, 0.0f);
	ImGui::SetNextWindowPos(pos, ImGuiCond_Always, posPivot);
	ImGui::SetNextWindowBgAlpha(0.3f); // Transparent background

	const auto flags =
		ImGuiWindowFlags_AlwaysAutoResize |
		ImGuiWindowFlags_NoDecoration |
		ImGuiWindowFlags_NoFocusOnAppearing |
		ImGuiWindowFlags_NoMove |
		ImGuiWindowFlags_NoNav |
		ImGuiWindowFlags_NoSavedSettings;

	if (ImGui::Begin("Statistics", &getSettings().ShowOverlay, flags))
	{
		ImGui::Text("Statistics (%dx%d):", statistics.FramebufferSize.width, statistics.FramebufferSize.height);
		ImGui::Separator();
		ImGui::Text("Frame rate: %.1f fps", statistics.FrameRate);
		ImGui::Text("Primary ray rate: %.2f Gr/s", statistics.RayRate);
		ImGui::Text("Accumulated samples:  %u", statistics.TotalSamples);
	}
	ImGui::End();
}
