#include "Window.hpp"
#include <stdexcept>
#include <iostream>

namespace Vulkan {

namespace
{
	void GlfwErrorCallback(const int error, const char* const description)
	{
		std::cerr << "ERROR: GLFW: " << description << " (code: " << error << ")" << std::endl;
	}

	void GlfwKeyCallback(GLFWwindow* window, const int key, const int scancode, const int action, const int mods)
	{
		auto* const this_ = static_cast<Window*>(glfwGetWindowUserPointer(window));
		if (this_->onKey)
		{
			this_->onKey(key, scancode, action, mods);
		}
	}

	void GlfwCursorPositionCallback(GLFWwindow* window, const double xpos, const double ypos)
	{
		auto* const this_ = static_cast<Window*>(glfwGetWindowUserPointer(window));
		if (this_->onCursorPosition)
		{
			this_->onCursorPosition(xpos, ypos);
		}
	}

	void GlfwMouseButtonCallback(GLFWwindow* window, const int button, const int action, const int mods)
	{
		auto* const this_ = static_cast<Window*>(glfwGetWindowUserPointer(window));
		if (this_->onMouseButton)
		{
			this_->onMouseButton(button, action, mods);
		}
	}

	void GlfwScrollCallback(GLFWwindow* window, const double xoffset, const double yoffset)
	{
		auto* const this_ = static_cast<Window*>(glfwGetWindowUserPointer(window));
		if (this_->onScroll)
		{
			this_->onScroll(xoffset, yoffset);
		}
	}
}

    Window::Window(const WindowConfig& config)
        : m_Config(config)
    {
        glfwSetErrorCallback(GlfwErrorCallback);

        if (!glfwInit())
        {
            throw std::runtime_error("glfwInit() failed");
        }

        if (!glfwVulkanSupported())
        {
            throw std::runtime_error("glfwVulkanSupported() failed");
        }
        
        glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
        glfwWindowHint(GLFW_RESIZABLE, config.Resizable ? GLFW_TRUE : GLFW_FALSE);

        auto* const monitor = config.Fullscreen ? glfwGetPrimaryMonitor() : nullptr;


       	m_Window = glfwCreateWindow(config.Width, config.Height, config.Title.c_str(), monitor, nullptr);
        if (m_Window == nullptr)
        {
            throw std::runtime_error("failed to create window");
        }

        if (config.CursorDisabled)
        {
            glfwSetInputMode(m_Window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
        }

        glfwSetWindowUserPointer(m_Window, this);
        glfwSetKeyCallback(m_Window, GlfwKeyCallback);
        glfwSetCursorPosCallback(m_Window, GlfwCursorPositionCallback);
        glfwSetMouseButtonCallback(m_Window, GlfwMouseButtonCallback);
        glfwSetScrollCallback(m_Window, GlfwScrollCallback);
    }

    Window::~Window()
    {
        if (m_Window != nullptr)
	    {
            glfwDestroyWindow(m_Window);
            m_Window = nullptr;
        }

        glfwTerminate();
        glfwSetErrorCallback(nullptr);
    }

    void Window::close() const
    {
        glfwSetWindowShouldClose(m_Window, 1);
    }

    void Window::run() const
    {
        glfwSetTime(0.0);
        while (!glfwWindowShouldClose(m_Window)) {

            glfwPollEvents();

            if(drawFrame)
            {
                drawFrame();
            }

        }
    }

    float Window::getContentScale() const
    {
        float xscale;
        float yscale;
        glfwGetWindowContentScale(m_Window, &xscale, &yscale);

        return xscale;
    }

    VkExtent2D Window::getFramebufferSize() const
    {
        int width, height;
        glfwGetFramebufferSize(m_Window, &width, &height);

        VkExtent2D extent = {
            static_cast<uint32_t>(width),
            static_cast<uint32_t>(height)
        };

        return extent;
    }

    VkExtent2D Window::getWindowSize() const
    {
        int width, height;
        glfwGetWindowSize(m_Window, &width, &height);
        return VkExtent2D{ static_cast<uint32_t>(width), static_cast<uint32_t>(height) };
    }

    bool Window::isMinimized() const
    {
        const VkExtent2D size = this->getFramebufferSize();
	    return size.height == 0 && size.width == 0;
    }

    void Window::waitForEvents() const
    {
        glfwWaitEvents();
    }

    const char *Window::getKeyName(int key, int scancode) const
    {
        return glfwGetKeyName(key, scancode);
    }

    std::vector<const char *> Window::getRequiredInstanceExtensions() const
    {
        uint32_t glfwExtensionCount = 0;
        const char** glfwExtensions = glfwGetRequiredInstanceExtensions(&glfwExtensionCount);
        return std::vector<const char*>(glfwExtensions, glfwExtensions + glfwExtensionCount);
    }

    double Window::getTime() const
    {
        return glfwGetTime();
    }
}