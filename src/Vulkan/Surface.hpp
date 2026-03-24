#pragma once

#include "Vulkan.hpp"

namespace Vulkan {

    class Instance;
    class Window;

    class Surface {
    public:
        Surface(const Instance& instance);
        ~Surface();

        VULKAN_NON_COPIABLE(Surface)

        VkSurfaceKHR handle() const { return m_Surface; }
        const Instance& getInstance() const { return m_Instance; }

    private:
        const Instance& m_Instance;
        VkSurfaceKHR m_Surface = VK_NULL_HANDLE;
    };

}