#pragma once

#include <string>

namespace Vulkan
{
    struct WindowConfig {
        std::string Title = "KayTracer";
        uint32_t Width = 800;
        uint32_t Height = 600;
        bool CursorDisabled = false;
		bool Fullscreen = false;
        bool Resizable = true;
    };
}

