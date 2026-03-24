#include "Options.hpp"
#include "SceneList.hpp"

#include <cxxopts.hpp>
#include <iostream>

Options::Options(int argc, const char* argv[])
{
	cxxopts::Options options("options", "");
	options.add_options()
		// Renderer options
		("samples", "The number of ray samples per pixel.", cxxopts::value<uint32_t>(Samples)->default_value("1"))
		("bounces", "The general limit number of bounces per ray.", cxxopts::value<uint32_t>(Bounces)->default_value("16"))
		("max-samples", "The maximum samples per pixel.", cxxopts::value<uint32_t>(MaxSamples)->default_value("65536"))

		// Scene options
		("scene", "Explicitly set which Vulkan device ID is visible (can be repeated for multiple devices). If unspecified, all devices are visible.", cxxopts::value<uint32_t>(SceneIndex)->default_value("1"))

		// Vulkan options
		("visible-device", "Explicitly set which Vulkan device ID is visible (can be repeated for multiple devices). If unspecified, all devices are visible.", cxxopts::value<std::vector<uint32_t>>(VisibleDevices))

		// Window options
		("width", "The framebuffer width.", cxxopts::value<uint32_t>(Width)->default_value("1280"))
		("height", "The framebuffer height.", cxxopts::value<uint32_t>(Height)->default_value("720"))
		("present-mode", "The present mode (0 = Immediate, 1 = MailBox, 2 = FIFO, 3 = FIFORelaxed).", cxxopts::value<uint32_t>(PresentMode)->default_value("2"))
		("fullscreen", "Toggle fullscreen vs windowed (default: windowed).", cxxopts::value<bool>(Fullscreen)->default_value("false"))

		// Application options
		("h,help", "Display help message.");

	auto result = options.parse(argc, argv);

	if (result.count("help"))
	{
		std::cout << options.help() << std::endl;
		exit(0);
	}
}
