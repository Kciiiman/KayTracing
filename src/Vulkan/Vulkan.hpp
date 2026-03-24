#pragma once
#include <vulkan/vulkan.h>

namespace  Vulkan
{

    #define VULKAN_NON_COPIABLE(ClassName) \
        ClassName(const ClassName&) = delete; \
        ClassName& operator=(const ClassName&) = delete; \
        ClassName(ClassName&&) = delete; \
        ClassName& operator=(ClassName&&) = delete;

    #define VULKAN_NON_COPIABLE_BUT_MOVABLE(ClassName) \
        ClassName(const ClassName&) = delete; \
        ClassName& operator=(const ClassName&) = delete; 

    void Check(VkResult result, const char* operation);
    const char* ToString(VkResult result);
}
