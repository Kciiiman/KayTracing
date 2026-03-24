#pragma once

#include "Vulkan.hpp"
#include <vector>

namespace Vulkan {

    class CommandPool;

    class CommandBuffers {
    public:
        CommandBuffers(const CommandPool& commandPool, uint32_t size);
        ~CommandBuffers();

        VULKAN_NON_COPIABLE(CommandBuffers)

		uint32_t size() const { return static_cast<uint32_t>(m_CommandBuffers.size()); }
		VkCommandBuffer& operator [] (const size_t i) { return m_CommandBuffers[i]; }

		VkCommandBuffer beginRecord(size_t i);
		void endRecord(size_t i);

    private:
        const CommandPool& m_CommandPool;

        std::vector<VkCommandBuffer> m_CommandBuffers;
    };

}