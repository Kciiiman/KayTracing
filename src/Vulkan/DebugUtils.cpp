#include "DebugUtils.hpp"

#include <stdexcept>

namespace Vulkan {

    DebugUtils::DebugUtils(VkInstance instance)
        : m_vkSetDebugUtilsObjectNameEXT(reinterpret_cast<PFN_vkSetDebugUtilsObjectNameEXT>(vkGetInstanceProcAddr(instance, "vkSetDebugUtilsObjectNameEXT")))
    {
    #if !ANDROID
    #ifndef NDEBUG
        if (m_vkSetDebugUtilsObjectNameEXT == nullptr)
        {
            throw std::runtime_error("failed to get address of 'vkSetDebugUtilsObjectNameEXT'");
        }
    #endif
    #endif
    }

}

