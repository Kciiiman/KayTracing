#pragma once
#include "Vulkan/Vulkan.hpp"
#include "Vulkan/RayTracing/RayTracingRenderer.hpp"
#include "UserSettings.hpp"
#include "SceneList.hpp"
#include "UserInterface.hpp"
#include "ModelViewController.hpp"

class Application : public Vulkan::RT::RayTracingRenderer {
public:
    Application(const UserSettings& userSettings, const Vulkan::WindowConfig& windowConfig, VkPresentModeKHR presentMode);
    ~Application();

    VULKAN_NON_COPIABLE(Application)

protected:

	virtual const Scene& getScene() const override { return *m_Scene; }
	virtual UniformBufferObject getUniformBufferObject(VkExtent2D extent) const override;

	virtual void setPhysicalDevice(
		VkPhysicalDevice physicalDevice, 
		std::vector<const char*>& requiredExtensions, 
		VkPhysicalDeviceFeatures& deviceFeatures, 
		void* nextDeviceFeatures) override;

	virtual void onDeviceSet() override;
	virtual void createSwapChain() override;
	virtual void deleteSwapChain() override;
	virtual void drawFrame() override;
	virtual void render(VkCommandBuffer commandBuffer, size_t currentFrame, uint32_t imageIndex) override;

	virtual void onKey(int key, int scancode, int action, int mods) override;
	virtual void onCursorPosition(double xpos, double ypos) override;
	virtual void onMouseButton(int button, int action, int mods) override;
	virtual void onScroll(double xoffset, double yoffset) override;

private:
	void loadScene(uint32_t sceneIndex);
	void checkFramebufferSize() const;

private:
    uint32_t m_SceneIndex;
	UserSettings m_UserSettings;
	UserSettings m_PreviousSettings;
	SceneList::CameraInitialState m_CameraInitialState;
    ModelViewController m_ModelViewController;

    std::unique_ptr<Scene> m_Scene;
	std::unique_ptr<UserInterface> m_UserInterface;

	double m_Time;

	uint32_t m_TotalNumberOfSamples;
	uint32_t m_NumberOfSamples;
	bool m_ResetAccumulation;
};