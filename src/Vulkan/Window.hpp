#pragma once

#include "WindowConfig.hpp"

#include "Vulkan.hpp"

#define VK_USE_PLATFORM_WIN32_KHR
#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>

#include <functional>

namespace Vulkan {

    class Window {
        public:
            Window(const WindowConfig& config);
            ~Window();

            // Window instance properties.
            GLFWwindow* handle() const { return m_Window; }
            const WindowConfig& getConfig() const { return m_Config; }
            float getContentScale() const;
            VkExtent2D getFramebufferSize() const;
            VkExtent2D getWindowSize() const;

            // Methods
            void close() const;
            void run() const;
            bool isMinimized() const;
            void waitForEvents() const;

            // Callbacks
            std::function<void()> drawFrame;
            std::function<void(int key, int scancode, int action, int mods)> onKey;
            std::function<void(double xpos, double ypos)> onCursorPosition;
            std::function<void(int button, int action, int mods)> onMouseButton;
            std::function<void(double xoffset, double yoffset)> onScroll;

            // GLFW instance properties (i.e. not bound to a window handler).
            const char* getKeyName(int key, int scancode) const;
            std::vector<const char*> getRequiredInstanceExtensions() const;
            double getTime() const;

        private:
            WindowConfig m_Config;
            GLFWwindow* m_Window;
    };
    
}