#include "Texture.hpp"

#include "Utilities/stb_image.hpp"
#include <stdexcept>
#include <iostream>
#include <chrono>

Texture Texture::loadTexture(const std::string &filename, const Vulkan::SamplerConfig &samplerConfig)
{
    std::cout << "- loading '" << filename << "'... " << std::flush;
	const auto timer = std::chrono::high_resolution_clock::now();

	// Load the texture in normal host memory.
	int width, height, channels;
	const auto pixels = stbi_load(filename.c_str(), &width, &height, &channels, STBI_rgb_alpha);

	if (!pixels)
	{
		throw std::runtime_error("failed to load texture image '" + filename + "'");
	}

	const auto elapsed = std::chrono::duration<float, std::chrono::seconds::period>(std::chrono::high_resolution_clock::now() - timer).count();
	std::cout << "(" << width << " x " << height << " x " << channels << ") ";
	std::cout << elapsed << "s" << std::endl;

	return Texture(width, height, channels, pixels);
}


Texture::Texture(int width, int height, int channels, unsigned char* pixels)
	: m_Width(width), m_Height(height), m_Channels(channels), m_Data(pixels, stbi_image_free)
{

}
