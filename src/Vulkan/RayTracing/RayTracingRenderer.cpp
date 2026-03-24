#include "RayTracingRenderer.hpp"
#include "DeviceProcedures.hpp"
#include "RayTracingPipeline.hpp"
#include "ShaderBindingTable.hpp"
#include "BottomLevelGeometry.hpp"
#include "BottomLevelAccelerationStructure.hpp"
#include "TopLevelAccelerationStructure.hpp"

#include "Vulkan/SwapChain.hpp"
#include "Vulkan/Image.hpp"
#include "Vulkan/ImageView.hpp"
#include "Vulkan/ImageMemoryBarrier.hpp"
#include "Vulkan/PipelineLayout.hpp"
#include "Vulkan/SingleTimeCommands.hpp"
#include "Vulkan/BufferUtils.hpp"

#include "Core/Scene.hpp"
#include "Core/Model.hpp"
#include "Core/Vertex.hpp"

#include <chrono>
#include <iostream>

namespace Vulkan::RT {

    namespace
    {
        template <class TAccelerationStructure>
        VkAccelerationStructureBuildSizesInfoKHR getTotalRequirements(const std::vector<TAccelerationStructure>& accelerationStructures)
        {
            VkAccelerationStructureBuildSizesInfoKHR total{};

            for (const auto& accelerationStructure : accelerationStructures)
            {
                total.accelerationStructureSize += accelerationStructure.getBuildSizes().accelerationStructureSize;
                total.buildScratchSize += accelerationStructure.getBuildSizes().buildScratchSize;
                total.updateScratchSize += accelerationStructure.getBuildSizes().updateScratchSize;
            }

            return total;
        }
    }

    RayTracingRenderer::RayTracingRenderer(const Vulkan::WindowConfig &windowConfig, VkPresentModeKHR presentMode, bool enableValidationLayers)
        : BaseRenderer(windowConfig, presentMode, enableValidationLayers)
    {
    }

    RayTracingRenderer::~RayTracingRenderer()
    {
        RayTracingRenderer::deleteSwapChain();
        deleteAccelerationStructures();

        m_RayTracingProperties.reset();
        m_DeviceProcedures.reset();
    }

    void RayTracingRenderer::setPhysicalDevice(VkPhysicalDevice physicalDevice, std::vector<const char *> &requiredExtensions, VkPhysicalDeviceFeatures &deviceFeatures, void *nextDeviceFeatures)
    {
        // Required extensions.
        requiredExtensions.insert(requiredExtensions.end(),
        {	
            VK_KHR_DEFERRED_HOST_OPERATIONS_EXTENSION_NAME,
            VK_KHR_ACCELERATION_STRUCTURE_EXTENSION_NAME,
            VK_KHR_RAY_TRACING_PIPELINE_EXTENSION_NAME
        });

        // Required device features.
        deviceFeatures.shaderStorageImageWriteWithoutFormat = VK_TRUE;

        VkPhysicalDeviceBufferDeviceAddressFeatures bufferDeviceAddressFeatures = {};
        bufferDeviceAddressFeatures.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_BUFFER_DEVICE_ADDRESS_FEATURES;
        bufferDeviceAddressFeatures.pNext = nextDeviceFeatures;
        bufferDeviceAddressFeatures.bufferDeviceAddress = true;

        VkPhysicalDeviceDescriptorIndexingFeatures indexingFeatures = {};
        indexingFeatures.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DESCRIPTOR_INDEXING_FEATURES;
        indexingFeatures.pNext = &bufferDeviceAddressFeatures;
        indexingFeatures.runtimeDescriptorArray = true;
        indexingFeatures.shaderSampledImageArrayNonUniformIndexing = true;

        VkPhysicalDeviceAccelerationStructureFeaturesKHR accelerationStructureFeatures = {};
        accelerationStructureFeatures.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ACCELERATION_STRUCTURE_FEATURES_KHR;
        accelerationStructureFeatures.pNext = &indexingFeatures;
        accelerationStructureFeatures.accelerationStructure = true;
        
        VkPhysicalDeviceRayTracingPipelineFeaturesKHR rayTracingFeatures = {};
        rayTracingFeatures.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_TRACING_PIPELINE_FEATURES_KHR;
        rayTracingFeatures.pNext = &accelerationStructureFeatures;
        rayTracingFeatures.rayTracingPipeline = true;

        BaseRenderer::setPhysicalDevice(physicalDevice, requiredExtensions, deviceFeatures, &rayTracingFeatures);
    }

    void RayTracingRenderer::onDeviceSet()
    {
        BaseRenderer::onDeviceSet();
        m_DeviceProcedures = std::make_unique<DeviceProcedures>(getDevice());
        m_RayTracingProperties = std::make_unique<RayTracingProperties>(getDevice());
    }

    void RayTracingRenderer::createSwapChain()
    {
        BaseRenderer::createSwapChain();

        createOutputImage();

        m_RayTracingPipeline = std::make_unique<RayTracingPipeline>(*m_DeviceProcedures, getSwapChain(), m_Tlas[0], *m_AccumulationImageView, *m_OutputImageView, getUniformBuffers(), getScene());

        const std::vector<ShaderBindingTable::Entry> rayGenPrograms = { {m_RayTracingPipeline->getRayGenShaderIndex(), {}} };
        const std::vector<ShaderBindingTable::Entry> missPrograms = { {m_RayTracingPipeline->getMissShaderIndex(), {}}, {m_RayTracingPipeline->getShadowMissShaderIndex(), {}} };
        const std::vector<ShaderBindingTable::Entry> hitGroups = { {m_RayTracingPipeline->getTriangleHitGroupIndex(), {}}, {m_RayTracingPipeline->getProceduralHitGroupIndex(), {}} };

        m_ShaderBindingTable = std::make_unique<ShaderBindingTable>(*m_DeviceProcedures, *m_RayTracingPipeline, *m_RayTracingProperties, rayGenPrograms, missPrograms, hitGroups);
    }

    void RayTracingRenderer::deleteSwapChain()
    {
        m_ShaderBindingTable.reset();
        m_RayTracingPipeline.reset();
        m_OutputImageView.reset();
        m_OutputImage.reset();
        m_OutputImageMemory.reset();
        m_AccumulationImageView.reset();
        m_AccumulationImage.reset();
        m_AccumulationImageMemory.reset();

        BaseRenderer::deleteSwapChain();
    }

    void RayTracingRenderer::render(VkCommandBuffer commandBuffer, size_t currentFrame, uint32_t imageIndex)
    {
        const auto extent = getSwapChain().getSwapChainExtent();

        VkDescriptorSet descriptorSets[] = { m_RayTracingPipeline->getDescriptorSet(currentFrame) };

        VkImageSubresourceRange subresourceRange = {};
        subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
        subresourceRange.baseMipLevel = 0;
        subresourceRange.levelCount = 1;
        subresourceRange.baseArrayLayer = 0;
        subresourceRange.layerCount = 1;

        // Acquire destination images for rendering.
        ImageMemoryBarrier::insert(commandBuffer, m_AccumulationImage->handle(), subresourceRange, 0,
            VK_ACCESS_SHADER_WRITE_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL);

        ImageMemoryBarrier::insert(commandBuffer, m_OutputImage->handle(), subresourceRange, 0,
            VK_ACCESS_SHADER_WRITE_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL);

	    // Bind ray tracing pipeline.
        vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_RAY_TRACING_KHR, m_RayTracingPipeline->handle());
        vkCmdBindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_RAY_TRACING_KHR, m_RayTracingPipeline->getPipelineLayout().handle(), 0, 1, descriptorSets, 0, nullptr);

        // Describe the shader binding table.
        VkStridedDeviceAddressRegionKHR raygenShaderBindingTable = {};
        raygenShaderBindingTable.deviceAddress = m_ShaderBindingTable->getRayGenDeviceAddress();
        raygenShaderBindingTable.stride = m_ShaderBindingTable->getRayGenEntrySize();
        raygenShaderBindingTable.size = m_ShaderBindingTable->getRayGenSize();

        VkStridedDeviceAddressRegionKHR missShaderBindingTable = {};
        missShaderBindingTable.deviceAddress = m_ShaderBindingTable->getMissDeviceAddress();
        missShaderBindingTable.stride = m_ShaderBindingTable->getMissEntrySize();
        missShaderBindingTable.size = m_ShaderBindingTable->getMissSize();

        VkStridedDeviceAddressRegionKHR hitShaderBindingTable = {};
        hitShaderBindingTable.deviceAddress = m_ShaderBindingTable->getHitGroupDeviceAddress();
        hitShaderBindingTable.stride = m_ShaderBindingTable->getHitGroupEntrySize();
        hitShaderBindingTable.size = m_ShaderBindingTable->getHitGroupSize();

        VkStridedDeviceAddressRegionKHR callableShaderBindingTable = {};

        // Execute ray tracing shaders.
        m_DeviceProcedures->vkCmdTraceRaysKHR(commandBuffer,
            &raygenShaderBindingTable, &missShaderBindingTable, &hitShaderBindingTable, &callableShaderBindingTable,
            extent.width, extent.height, 1);

        // Acquire output image and swap-chain image for copying.
        ImageMemoryBarrier::insert(commandBuffer, m_OutputImage->handle(), subresourceRange, 
            VK_ACCESS_SHADER_WRITE_BIT, VK_ACCESS_TRANSFER_READ_BIT, VK_IMAGE_LAYOUT_GENERAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);

        ImageMemoryBarrier::insert(commandBuffer, getSwapChain().getSwapChainImage(imageIndex), subresourceRange, 0,
            VK_ACCESS_TRANSFER_WRITE_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
        
        // Copy output image into swap-chain image.
        VkImageCopy copyRegion;
        copyRegion.srcSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1 };
        copyRegion.srcOffset = { 0, 0, 0 };
        copyRegion.dstSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1 };
        copyRegion.dstOffset = { 0, 0, 0 };
        copyRegion.extent = { extent.width, extent.height, 1 };

        vkCmdCopyImage(commandBuffer,
            m_OutputImage->handle(), VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
            getSwapChain().getSwapChainImages()[imageIndex], VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
            1, &copyRegion);

        ImageMemoryBarrier::insert(commandBuffer, getSwapChain().getSwapChainImage(imageIndex), subresourceRange, VK_ACCESS_TRANSFER_WRITE_BIT,
            0, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_PRESENT_SRC_KHR);
    }

    void RayTracingRenderer::createAccelerationStructures()
    {
        const auto timer = std::chrono::high_resolution_clock::now();

        SingleTimeCommands::submit(getCommandPool(), [this](VkCommandBuffer commandBuffer)
        {
            createBottomLevelStructures(commandBuffer);
            createTopLevelStructures(commandBuffer);
        });

        m_TopScratchBuffer.reset();
        m_TopScratchBufferMemory.reset();
        m_BottomScratchBuffer.reset();
        m_BottomScratchBufferMemory.reset();

        const auto elapsed = std::chrono::duration<float, std::chrono::seconds::period>(std::chrono::high_resolution_clock::now() - timer).count();
        std::cout << "- built acceleration structures in " << elapsed << "s" << std::endl;
    }

    void RayTracingRenderer::deleteAccelerationStructures()
    {
        m_Tlas.clear();
	    m_InstanceBuffer.reset();
        m_InstanceBufferMemory.reset();
        m_TopScratchBuffer.reset();
        m_TopScratchBufferMemory.reset();
        m_TopBuffer.reset();
        m_TopBufferMemory.reset();

        m_Blas.clear();
        m_BottomScratchBuffer.reset();
        m_BottomScratchBufferMemory.reset();
        m_BottomBuffer.reset();
        m_BottomBufferMemory.reset();
    }

    void RayTracingRenderer::createBottomLevelStructures(VkCommandBuffer commandBuffer)
    {
        const auto& scene = getScene();
	    const auto& debugUtils = getDevice().getDebugUtils();
	
        // Bottom level acceleration structure
        // Triangles via vertex buffers. Procedurals via AABBs.
        uint32_t vertexOffset = 0;
        uint32_t indexOffset = 0;
        uint32_t aabbOffset = 0;

        for (const auto& model : scene.getModels())
        {
            const auto vertexCount = static_cast<uint32_t>(model.getNumberOfVertices());
            const auto indexCount = static_cast<uint32_t>(model.getNumberOfIndices());
            BottomLevelGeometry geometries;
            
            model.getProcedural()
                ? geometries.addGeometryAabb(scene, aabbOffset, 1, true)
                : geometries.addGeometryTriangles(scene, vertexOffset, vertexCount, indexOffset, indexCount, true);

            m_Blas.emplace_back(*m_DeviceProcedures, *m_RayTracingProperties, geometries);

            vertexOffset += vertexCount * sizeof(Vertex);
            indexOffset += indexCount * sizeof(uint32_t);
            aabbOffset += sizeof(VkAabbPositionsKHR);
        }

        // Allocate the structures memory.
        const auto total = getTotalRequirements(m_Blas);

        m_BottomBuffer = std::make_unique<Buffer>(getDevice(), total.accelerationStructureSize, VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_STORAGE_BIT_KHR | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT);
        m_BottomBufferMemory = std::make_unique<DeviceMemory>(m_BottomBuffer->allocateMemory(VK_MEMORY_ALLOCATE_DEVICE_ADDRESS_BIT, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT));
        m_BottomScratchBuffer = std::make_unique<Buffer>(getDevice(), total.buildScratchSize, VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_STORAGE_BIT_KHR | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT | VK_BUFFER_USAGE_STORAGE_BUFFER_BIT);
        m_BottomScratchBufferMemory = std::make_unique<DeviceMemory>(m_BottomScratchBuffer->allocateMemory(VK_MEMORY_ALLOCATE_DEVICE_ADDRESS_BIT, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT));

        debugUtils.setObjectName(m_BottomBuffer->handle(), "BLAS Buffer");
        debugUtils.setObjectName(m_BottomBufferMemory->handle(), "BLAS Memory");
        debugUtils.setObjectName(m_BottomScratchBuffer->handle(), "BLAS Scratch Buffer");
        debugUtils.setObjectName(m_BottomScratchBufferMemory->handle(), "BLAS Scratch Memory");

        // Generate the structures.
        VkDeviceSize resultOffset = 0;
        VkDeviceSize scratchOffset = 0;

        for (size_t i = 0; i != m_Blas.size(); ++i)
        {
            m_Blas[i].generate(commandBuffer, *m_BottomScratchBuffer, scratchOffset, *m_BottomBuffer, resultOffset);
            
            resultOffset += m_Blas[i].getBuildSizes().accelerationStructureSize;
            scratchOffset += m_Blas[i].getBuildSizes().buildScratchSize;

            debugUtils.setObjectName(m_Blas[i].handle(), ("BLAS #" + std::to_string(i)).c_str());
        }
    }

    void RayTracingRenderer::createTopLevelStructures(VkCommandBuffer commandBuffer)
    {
        const auto& scene = getScene();
	    const auto& debugUtils = getDevice().getDebugUtils();
	
        // Top level acceleration structure
        std::vector<VkAccelerationStructureInstanceKHR> instances;

        // Hit group 0: triangles
        // Hit group 1: procedurals
        uint32_t instanceId = 0;

        for (const auto& model : scene.getModels())
        {
            instances.push_back(TopLevelAccelerationStructure::createInstance(
                m_Blas[instanceId], glm::mat4(1), instanceId, model.getProcedural() ? 1 : 0));
            instanceId++;
        }

        // Create and copy instances buffer (do it in a separate one-time synchronous command buffer).
        BufferUtils::createDeviceBuffer(getCommandPool(), "TLAS Instances", VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT, instances, m_InstanceBuffer, m_InstanceBufferMemory);

        // Memory barrier for the bottom level acceleration structure builds.
        AccelerationStructure::MemoryBarrier(commandBuffer);
        
        m_Tlas.emplace_back(*m_DeviceProcedures, *m_RayTracingProperties, m_InstanceBuffer->getDeviceAddress(), static_cast<uint32_t>(instances.size()));

        // Allocate the structure memory.
        const auto total = getTotalRequirements(m_Tlas);

        m_TopBuffer = std::make_unique<Buffer>(getDevice(), total.accelerationStructureSize, VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_STORAGE_BIT_KHR);
        m_TopBufferMemory = std::make_unique<DeviceMemory>(m_TopBuffer->allocateMemory(VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT));
        m_TopScratchBuffer = std::make_unique<Buffer>(getDevice(), total.buildScratchSize, VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_STORAGE_BIT_KHR | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT | VK_BUFFER_USAGE_STORAGE_BUFFER_BIT);
        m_TopScratchBufferMemory = std::make_unique<DeviceMemory>(m_TopScratchBuffer->allocateMemory(VK_MEMORY_ALLOCATE_DEVICE_ADDRESS_BIT, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT));

        
        debugUtils.setObjectName(m_TopBuffer->handle(), "TLAS Buffer");
        debugUtils.setObjectName(m_TopBufferMemory->handle(), "TLAS Memory");
        debugUtils.setObjectName(m_TopScratchBuffer->handle(), "TLAS Scratch Buffer");
        debugUtils.setObjectName(m_TopScratchBufferMemory->handle(), "TLAS Scratch Memory");
        debugUtils.setObjectName(m_InstanceBuffer->handle(), "TLAS Instances Buffer");
        debugUtils.setObjectName(m_InstanceBufferMemory->handle(), "TLAS Instances Memory");

        // Generate the structures.
        m_Tlas[0].generate(commandBuffer, *m_TopScratchBuffer, 0, *m_TopBuffer, 0);

        debugUtils.setObjectName(m_Tlas[0].handle(), "TLAS");
    }

    void RayTracingRenderer::createOutputImage()
    {
        const auto extent = getSwapChain().getSwapChainExtent();
        const auto format = getSwapChain().getSwapChainFormat();
        const auto tiling = VK_IMAGE_TILING_OPTIMAL;

        m_AccumulationImage = std::make_unique<Image>(getDevice(), extent, VK_FORMAT_R32G32B32A32_SFLOAT, VK_IMAGE_TILING_OPTIMAL, VK_IMAGE_USAGE_STORAGE_BIT);
        m_AccumulationImageMemory = std::make_unique<DeviceMemory>(m_AccumulationImage->allocateMemory(VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT));
        m_AccumulationImageView = std::make_unique<ImageView>(getDevice(), m_AccumulationImage->handle(), VK_FORMAT_R32G32B32A32_SFLOAT, VK_IMAGE_ASPECT_COLOR_BIT);

        m_OutputImage = std::make_unique<Image>(getDevice(), extent, format, tiling, VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT);
        m_OutputImageMemory = std::make_unique<DeviceMemory>(m_OutputImage->allocateMemory(VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT));
        m_OutputImageView = std::make_unique<ImageView>(getDevice(), m_OutputImage->handle(), format, VK_IMAGE_ASPECT_COLOR_BIT);

        const auto& debugUtils = getDevice().getDebugUtils();
        
        debugUtils.setObjectName(m_AccumulationImage->handle(), "Accumulation Image");
        debugUtils.setObjectName(m_AccumulationImageMemory->handle(), "Accumulation Image Memory");
        debugUtils.setObjectName(m_AccumulationImageView->handle(), "Accumulation ImageView");
        
        debugUtils.setObjectName(m_OutputImage->handle(), "Output Image");
        debugUtils.setObjectName(m_OutputImageMemory->handle(), "Output Image Memory");
        debugUtils.setObjectName(m_OutputImageView->handle(), "Output ImageView");
    }
}
