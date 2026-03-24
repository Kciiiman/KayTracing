#pragma once

#include "Vulkan/Sampler.hpp"

#include <memory>
#include <string>

class Texture {
    public:
        static Texture loadTexture(const std::string& filename, const Vulkan::SamplerConfig& samplerConfig);

    public:
        Texture() = default;
        ~Texture() = default;

        Texture(const Texture&) = default;
        Texture(Texture&&) = default;
        Texture& operator=(const Texture&) = delete;
        Texture& operator=(Texture&&) = delete;

        const unsigned char* getData() const { return m_Data.get(); }
        int getWidth() const { return m_Width; }
        int getHeight() const { return m_Height; }
        int getChannels() const { return m_Channels; }

    private:
        Texture(int width, int height, int channels, unsigned char* pixels);

    private:
		Vulkan::SamplerConfig m_SamplerConfig;
		int m_Width;
		int m_Height;
		int m_Channels;
		std::unique_ptr<unsigned char, void (*) (void*)> m_Data;
};