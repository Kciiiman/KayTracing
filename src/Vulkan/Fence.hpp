#pragma once

#include "Vulkan.hpp"

namespace Vulkan {

    class Device;

	class Fence {
	public:
		Fence(const Device& device, bool signaled = true);
		~Fence();

        VULKAN_NON_COPIABLE_BUT_MOVABLE(Fence)

		Fence(Fence&& other) noexcept;

		VkFence handle() const { return m_Fence; }

		const Device& getDevice() const { return m_Device; }
	
		void reset();
		void wait(uint64_t timeout);

	private:
		const Device& m_Device;

		VkFence m_Fence = VK_NULL_HANDLE;
	};

}