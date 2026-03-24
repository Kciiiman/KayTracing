#pragma once

#include <cstring>
#include <exception>
#include <vector>

class Options {
public:
	class Help : public std::exception
	{
	public:

		Help() = default;
		~Help() = default;
	};

	Options(int argc, const char* argv[]);
	~Options() = default;

	// Renderer options.
	uint32_t Samples;
	uint32_t Bounces;
	uint32_t MaxSamples;

	// Scene options.
	uint32_t SceneIndex;

	// Vulkan options
	std::vector<uint32_t> VisibleDevices;

	// Window options
	uint32_t Width;
	uint32_t Height;
	uint32_t PresentMode;
	bool Fullscreen;
};

