#pragma once

#include "Application.hpp"
#include "Options.hpp"
#include "UserSettings.hpp"

#include "Vulkan/WindowConfig.hpp"
#include "Vulkan/Version.hpp"
#include "Vulkan/Strings.hpp"
#include "Vulkan/SwapChain.hpp"
#include "Vulkan/Enumerate.hpp"
#include "Vulkan/BaseRenderer.hpp"

#include <algorithm>
#include <cstdlib>
#include <iostream>


namespace
{
	UserSettings createUserSettings(const Options& options);
	void printVulkanSdkInformation();
	void printVulkanInstanceInformation(const Application& application);
	void printVulkanLayersInformation(const Application& application);
	void printVulkanDevices(const Application& application, const std::vector<uint32_t>& visible_devices);
	void printVulkanSwapChainInformation(const Application& application);
	void setVulkanDevice(Vulkan::BaseRenderer & baseRenderer, const std::vector<uint32_t>& visible_devices);
}

int main(int argc, const char* argv[])
{
	try
	{
		const Options options(argc, argv);
		const UserSettings userSettings = createUserSettings(options);
		const Vulkan::WindowConfig windowConfig
		{
			"KayTracer",
			options.Width,
			options.Height,
			options.Fullscreen,
			options.Fullscreen,
			!options.Fullscreen
		};

		Application application(userSettings, windowConfig, static_cast<VkPresentModeKHR>(options.PresentMode));

		printVulkanSdkInformation();
		printVulkanInstanceInformation(application);
		printVulkanLayersInformation(application);
		printVulkanDevices(application, options.VisibleDevices);

		setVulkanDevice(application, options.VisibleDevices);

		printVulkanSwapChainInformation(application);

		application.run();
		return EXIT_SUCCESS;

	}
	catch (const std::exception& e)
	{
		std::cerr << "Fatal error: " << e.what() << std::endl;
		return EXIT_FAILURE;
	}
	catch (...)
	{
		std::cerr << "Fatal error: unknown exception" << std::endl;
		return EXIT_FAILURE;
	}
}

namespace {

	UserSettings createUserSettings(const Options& options)
	{
		UserSettings userSettings;

		userSettings.SceneIndex = options.SceneIndex;

		userSettings.IsRayTraced = true;
		userSettings.AccumulateRays = true;
		userSettings.EnableNee = true;
		userSettings.EnableMis = true;
		userSettings.EnableSkybox = false;
		userSettings.AovMode = 0;
		userSettings.NumberOfSamples = options.Samples;
		userSettings.NumberOfBounces = options.Bounces;
		userSettings.MaxNumberOfSamples = options.MaxSamples;

		userSettings.ShowSettings = true;
		userSettings.ShowOverlay = true;

		userSettings.ShowHeatmap = false;
		userSettings.HeatmapScale = 1.5f;

		return userSettings;
	}

	void printVulkanSdkInformation()
	{
		std::cout << "Vulkan SDK Header Version: " << VK_HEADER_VERSION << std::endl;
		std::cout << std::endl;
	}

	void printVulkanInstanceInformation(const Application& application)
	{
		std::cout << "Vulkan Instance Extensions: " << std::endl;

		for (const auto& extension : application.getExtensions())
		{
			std::cout << "- " << extension.extensionName << " (" << Vulkan::Version(extension.specVersion) << ")" << std::endl;
		}

		std::cout << std::endl;
	}

	void printVulkanLayersInformation(const Application& application)
	{
		std::cout << "Vulkan Instance Layers: " << std::endl;

		for (const auto& layer : application.getLayers())
		{
			std::cout
				<< "- " << layer.layerName
				<< " (" << Vulkan::Version(layer.specVersion) << ")"
				<< " : " << layer.description << std::endl;
		}

		std::cout << std::endl;
	}

	void printVulkanDevices(const Application& application, const std::vector<uint32_t>& visible_devices)
	{
		std::cout << "Vulkan Devices: " << std::endl;

		for (const auto& device : application.getPhysicalDevices())
		{
			VkPhysicalDeviceDriverProperties driverProp{};
			driverProp.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DRIVER_PROPERTIES;

			VkPhysicalDeviceProperties2 deviceProp{};
			deviceProp.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2;
			deviceProp.pNext = &driverProp;

			vkGetPhysicalDeviceProperties2(device, &deviceProp);

			VkPhysicalDeviceFeatures features;
			vkGetPhysicalDeviceFeatures(device, &features);

			const auto& prop = deviceProp.properties;

			// Check whether device has been explicitly filtered out.
			if (!visible_devices.empty() && std::find(visible_devices.begin(), visible_devices.end(), prop.deviceID) == visible_devices.end())
			{
				break;
			}

			const Vulkan::Version vulkanVersion(prop.apiVersion);
			const Vulkan::Version driverVersion(prop.driverVersion, prop.vendorID);

			std::cout << "- [" << prop.deviceID << "] ";
			std::cout << Vulkan::Strings::VendorId(prop.vendorID) << " '" << prop.deviceName;
			std::cout << "' (";
			std::cout << Vulkan::Strings::DeviceType(prop.deviceType) << ": ";
			std::cout << "vulkan " << vulkanVersion << ", ";
			std::cout << "driver " << driverProp.driverName << " " << driverProp.driverInfo << " - " << driverVersion;
			std::cout << ")" << std::endl;
		}

		std::cout << std::endl;
	}

	void printVulkanSwapChainInformation(const Application& application)
	{
		const auto& swapChain = application.getSwapChain();

		std::cout << "Swap Chain: " << std::endl;
		std::cout << "- image count: " << swapChain.getSwapChainImages().size() << std::endl;
		std::cout << "- present mode: " << swapChain.getPresentMode() << std::endl;
		std::cout << std::endl;
	}

	void setVulkanDevice(Vulkan::BaseRenderer& baseRenderer, const std::vector<uint32_t>& visible_devices)
	{
		const auto& physicalDevices = baseRenderer.getPhysicalDevices();
		const auto result = std::find_if(physicalDevices.begin(), physicalDevices.end(), [&](const VkPhysicalDevice& device)
		{
			VkPhysicalDeviceProperties2 prop{};
			prop.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2;
			vkGetPhysicalDeviceProperties2(device, &prop);

			// Check whether device has been explicitly filtered out.
			if (!visible_devices.empty() && std::find(visible_devices.begin(), visible_devices.end(), prop.properties.deviceID) == visible_devices.end())
			{
				return false;
			}

			// We want a device with geometry shader support.
			VkPhysicalDeviceFeatures deviceFeatures;
			vkGetPhysicalDeviceFeatures(device, &deviceFeatures);

			if (!deviceFeatures.geometryShader)
			{
				return false;
			}

			// We want a device that supports the ray tracing extension.
			const auto extensions = Vulkan::getEnumerateVector(device, static_cast<const char*>(nullptr), vkEnumerateDeviceExtensionProperties);
			const auto hasRayTracing = std::any_of(extensions.begin(), extensions.end(), [](const VkExtensionProperties& extension) {
				return strcmp(extension.extensionName, VK_KHR_RAY_TRACING_PIPELINE_EXTENSION_NAME) == 0;
			});

			if (!hasRayTracing)
			{
				return false;
			}

			// We want a device with a graphics queue.
			const auto queueFamilies = Vulkan::getEnumerateVector(device, vkGetPhysicalDeviceQueueFamilyProperties);
			const auto hasGraphicsQueue = std::any_of(queueFamilies.begin(), queueFamilies.end(), [](const VkQueueFamilyProperties& queueFamily)
			{
				return queueFamily.queueCount > 0 && queueFamily.queueFlags & VK_QUEUE_GRAPHICS_BIT;
			});

			return hasGraphicsQueue;
		});


		if (result == physicalDevices.end())
		{
			throw std::runtime_error("cannot find a suitable device");
		}

		VkPhysicalDeviceProperties2 deviceProp{};
		deviceProp.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2;
		vkGetPhysicalDeviceProperties2(*result, &deviceProp);

		std::cout << "Setting Device [" << deviceProp.properties.deviceID << "]:" << std::endl;

		baseRenderer.setPhysicalDevice(*result);

		std::cout << std::endl;
	}

}