#pragma once

#include "Vulkan.hpp"

namespace Vulkan {

	class Device;

	class Semaphore
	{
	public:
		Semaphore(const Device& device);
		~Semaphore();

        VULKAN_NON_COPIABLE_BUT_MOVABLE(Semaphore)
		
		Semaphore(Semaphore&& other) noexcept;

        VkSemaphore handle() const { return m_Semaphore; }

		const Device& getDevice() const { return m_Device; }

	private:
		const Device& m_Device;

        VkSemaphore m_Semaphore = VK_NULL_HANDLE;
	};

}