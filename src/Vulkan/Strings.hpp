#pragma once

#include "Vulkan.hpp"

namespace Vulkan
{

	class Strings
	{
	public:
        Strings() = delete;
        ~Strings() = delete;
        
        VULKAN_NON_COPIABLE(Strings)
		
        static const char* DeviceType(VkPhysicalDeviceType deviceType);
		static const char* VendorId(uint32_t vendorId);
	};

}
