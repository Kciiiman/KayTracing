#include "Surface.hpp"

#include "Window.hpp"
#include "Instance.hpp"

#define VK_USE_PLATFORM_WIN32_KHR
#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>

namespace Vulkan {

    Surface::Surface(const Instance &instance)
        : m_Instance(instance)
    {
        Check(glfwCreateWindowSurface(instance.handle(), instance.getWindow().handle(), nullptr, &m_Surface),
		"create window surface");
    }

    Surface::~Surface()
    {
        if (m_Surface != VK_NULL_HANDLE)
        {
            vkDestroySurfaceKHR(m_Instance.handle(), m_Surface, nullptr);
            m_Surface = VK_NULL_HANDLE;
        }
    }

}