#include "Application.hpp"
#include "Vulkan/Window.hpp"
#include "Vulkan/Sampler.hpp"
#include "Vulkan/Device.hpp"
#include "Vulkan/SwapChain.hpp"
#include "Core/UniformBuffer.hpp"
#include "Core/Texture.hpp"
#include "Core/Scene.hpp"

#include "glm/gtc/matrix_transform.hpp"

#include <iostream>
#include <sstream>
#include <algorithm>

namespace
{
	const bool EnableValidationLayers =
#ifdef NDEBUG
		false;
#else
		true;
#endif
}

Application::Application(const UserSettings &userSettings, const Vulkan::WindowConfig &windowConfig, VkPresentModeKHR presentMode)
    : RayTracingRenderer(windowConfig, presentMode, EnableValidationLayers), m_UserSettings(userSettings)
{
    checkFramebufferSize();
}

Application::~Application()
{
    m_Scene.reset();
}

UniformBufferObject Application::getUniformBufferObject(VkExtent2D extent) const
{
    const auto& init = m_CameraInitialState;

	UniformBufferObject ubo = {};
	ubo.ModelView = m_ModelViewController.getModelView();
	ubo.Projection = glm::perspective(glm::radians(m_UserSettings.FieldOfView), extent.width / static_cast<float>(extent.height), 0.1f, 10000.0f);
	ubo.Projection[1][1] *= -1; // Inverting Y for Vulkan, https://matthewwellings.com/blog/the-new-vulkan-coordinate-system/
	ubo.ModelViewInverse = glm::inverse(ubo.ModelView);
	ubo.ProjectionInverse = glm::inverse(ubo.Projection);
	ubo.Aperture = m_UserSettings.Aperture;
	ubo.FocusDistance = m_UserSettings.FocusDistance;
	ubo.TotalNumberOfSamples = m_TotalNumberOfSamples;
	ubo.NumberOfSamples = m_NumberOfSamples;
	ubo.NumberOfBounces = m_UserSettings.NumberOfBounces;
	ubo.RandomSeed = 1;
	ubo.HasSky = m_UserSettings.EnableSkybox;
	ubo.ShowHeatmap = m_UserSettings.ShowHeatmap;
	ubo.HeatmapScale = m_UserSettings.HeatmapScale;
	ubo.EnableNee = m_UserSettings.EnableNee;
	ubo.EnableMis = m_UserSettings.EnableMis;
	ubo.AovMode = m_UserSettings.AovMode;

	return ubo;
}

void Application::setPhysicalDevice(VkPhysicalDevice physicalDevice, std::vector<const char *> &requiredExtensions, VkPhysicalDeviceFeatures &deviceFeatures, void *nextDeviceFeatures)
{
	// Required extensions.
	requiredExtensions.insert(requiredExtensions.end(),
		{
			// VK_KHR_SHADER_CLOCK is required for heatmap
			VK_KHR_SHADER_CLOCK_EXTENSION_NAME
		});
	
	// Opt-in into mandatory device features.
	VkPhysicalDeviceShaderClockFeaturesKHR shaderClockFeatures = {};
	shaderClockFeatures.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_CLOCK_FEATURES_KHR;
	shaderClockFeatures.pNext = nextDeviceFeatures;
	shaderClockFeatures.shaderSubgroupClock = true;
	
	deviceFeatures.fillModeNonSolid = true;
	deviceFeatures.samplerAnisotropy = true;
	deviceFeatures.shaderInt64 = true;

    RayTracingRenderer::setPhysicalDevice(physicalDevice, requiredExtensions, deviceFeatures, &shaderClockFeatures);
}

void Application::onDeviceSet()
{
    RayTracingRenderer::onDeviceSet();

	loadScene(m_UserSettings.SceneIndex);
	createAccelerationStructures();
}

void Application::createSwapChain()
{
    RayTracingRenderer::createSwapChain();

	m_UserInterface = std::make_unique<UserInterface>(getCommandPool(), getSwapChain(), getDepthBuffer(), m_UserSettings);
    m_ResetAccumulation = true;

    checkFramebufferSize();
}

void Application::deleteSwapChain()
{
	m_UserInterface.reset();
	RayTracingRenderer::deleteSwapChain();
}

void Application::drawFrame()
{
    // Check if the scene has been changed by the user.
	if (m_SceneIndex != static_cast<uint32_t>(m_UserSettings.SceneIndex))
	{
		getDevice().waitIdle();
		deleteSwapChain();
		deleteAccelerationStructures();
		loadScene(m_UserSettings.SceneIndex);
		createAccelerationStructures();
		createSwapChain();
		return;
	}

	// Check if the accumulation buffer needs to be reset.
	if (m_ResetAccumulation || 
		m_UserSettings.requiresAccumulationReset(m_PreviousSettings) || 
		!m_UserSettings.AccumulateRays)
	{
		m_TotalNumberOfSamples = 0;
		m_ResetAccumulation = false;
	}

	m_PreviousSettings = m_UserSettings;

    // Keep track of our sample count.
	m_NumberOfSamples = glm::clamp(m_UserSettings.MaxNumberOfSamples - m_TotalNumberOfSamples, 0u, m_UserSettings.NumberOfSamples);
	m_TotalNumberOfSamples += m_NumberOfSamples;

	BaseRenderer::drawFrame();
}

void Application::render(VkCommandBuffer commandBuffer, size_t currentFrame, uint32_t imageIndex)
{
    // Record delta time between calls to Render.
	const auto prevTime = m_Time;
	m_Time = getWindow().getTime();
	const auto timeDelta = m_Time - prevTime;

    // Update the camera position / angle.
	m_ResetAccumulation = m_ModelViewController.updateCamera(m_CameraInitialState.ControlSpeed, timeDelta);

    // Render the scene
	m_UserSettings.IsRayTraced
		? Vulkan::RT::RayTracingRenderer::render(commandBuffer, currentFrame, imageIndex)
		: Vulkan::BaseRenderer::render(commandBuffer, currentFrame, imageIndex);

     // Render the UI
	 Statistics stats = {};
	 stats.FramebufferSize = getWindow().getFramebufferSize();
	 stats.FrameRate = static_cast<float>(1 / timeDelta);

	 if (m_UserSettings.IsRayTraced)
	 {
		 const auto extent = getSwapChain().getSwapChainExtent();

		 stats.RayRate = static_cast<float>(
			 double(extent.width * extent.height) * m_NumberOfSamples
			 / (timeDelta * 1000000000));

		 stats.TotalSamples = m_TotalNumberOfSamples;
	 }

	 m_UserInterface->render(commandBuffer, getSwapChainFrameBuffer(imageIndex), stats);
}

void Application::onKey(int key, int scancode, int action, int mods)
{
     if (m_UserInterface->wantsToCaptureKeyboard())
	 {
		 return;
	 }

	if (action == GLFW_PRESS)
	{		
		switch (key)
		{
			case GLFW_KEY_ESCAPE: getWindow().close(); break;
			case GLFW_KEY_F1: m_UserSettings.ShowSettings = !m_UserSettings.ShowSettings; break;
			case GLFW_KEY_F2: m_UserSettings.ShowOverlay = !m_UserSettings.ShowOverlay; break;
			case GLFW_KEY_R: m_UserSettings.IsRayTraced = !m_UserSettings.IsRayTraced; break;
			case GLFW_KEY_H: m_UserSettings.ShowHeatmap = !m_UserSettings.ShowHeatmap; break;
			case GLFW_KEY_P: m_IsWireFrame = !m_IsWireFrame; break;
			default: break;
		}
	}

	// Camera motions
	m_ResetAccumulation |= m_ModelViewController.onKey(key, scancode, action, mods);
}

void Application::onCursorPosition(double xpos, double ypos)
{
	if (!hasSwapChain() ||
		m_UserInterface->wantsToCaptureKeyboard() || 
		m_UserInterface->wantsToCaptureMouse()
        )
	{
		return;
	}

	// Camera motions
	m_ResetAccumulation |= m_ModelViewController.onCursorPosition(xpos, ypos);
}

void Application::onMouseButton(int button, int action, int mods)
{
    if (!hasSwapChain() || 
		m_UserInterface->wantsToCaptureMouse()
    )
	{
		return;
	}

	// Camera motions
	m_ResetAccumulation |= m_ModelViewController.onMouseButton(button, action, mods);
}

void Application::onScroll(double xoffset, double yoffset)
{
    if (!hasSwapChain() ||
		 m_UserInterface->wantsToCaptureMouse()
        )
	{
		return;
	}

	const auto prevFov = m_UserSettings.FieldOfView;
	m_UserSettings.FieldOfView = std::clamp(
		static_cast<float>(prevFov - yoffset),
		UserSettings::FieldOfViewMinValue,
		UserSettings::FieldOfViewMaxValue);

	m_ResetAccumulation = prevFov != m_UserSettings.FieldOfView;
}

void Application::loadScene(uint32_t sceneIndex)
{
	auto [models, textures] = SceneList::AllScenes[sceneIndex].second(m_CameraInitialState);

	// If there are no texture, add a dummy one. It makes the pipeline setup a lot easier.
	if (textures.empty())
	{
		textures.push_back(Texture::loadTexture("../assets/textures/white.png", Vulkan::SamplerConfig()));
	}
	
	m_Scene.reset(new Scene(getCommandPool(), std::move(models), std::move(textures)));
	m_SceneIndex = sceneIndex;

	m_UserSettings.FieldOfView = m_CameraInitialState.FieldOfView;
	m_UserSettings.Aperture = m_CameraInitialState.Aperture;
	m_UserSettings.FocusDistance = m_CameraInitialState.FocusDistance;
	m_UserSettings.EnableSkybox = m_CameraInitialState.HasSky;

	m_ModelViewController.Reset(m_CameraInitialState.ModelView);

	m_ResetAccumulation = true;
}

void Application::checkFramebufferSize() const
{
    // Check the framebuffer size when requesting a fullscreen window, as it's not guaranteed to match.
	const auto& cfg = getWindow().getConfig();
	const auto fbSize = getWindow().getFramebufferSize();
	
	if (cfg.Fullscreen && (fbSize.width != cfg.Width || fbSize.height != cfg.Height))
	{
		std::ostringstream out;
		out << "framebuffer fullscreen size mismatch (requested: ";
		out << cfg.Width << "x" << cfg.Height;
		out << ", got: ";
		out << fbSize.width << "x" << fbSize.height << ")";
		
		throw  std::runtime_error(out.str());
	}
}