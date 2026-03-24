#include "RayTracingPipeline.hpp"
#include "DeviceProcedures.hpp"
#include "TopLevelAccelerationStructure.hpp"

#include "Vulkan/Buffer.hpp"
#include "Vulkan/Device.hpp"
#include "Vulkan/DescriptorSetManager.hpp"
#include "Vulkan/DescriptorSets.hpp"
#include "Vulkan/ImageView.hpp"
#include "Vulkan/PipelineLayout.hpp"
#include "Vulkan/ShaderModule.hpp"
#include "Vulkan/SwapChain.hpp"

#include "Core/Scene.hpp"
#include "Core/UniformBuffer.hpp"

namespace Vulkan::RT {
    
    RayTracingPipeline::RayTracingPipeline(const DeviceProcedures &deviceProcedures, const SwapChain &swapChain, const TopLevelAccelerationStructure &accelerationStructure, const ImageView &accumulationImageView, const ImageView &outputImageView, const std::vector<UniformBuffer> &uniformBuffers, const Scene &scene)
        : m_SwapChain(swapChain)
    {
        // Create descriptor pool/sets.
        const auto& device = swapChain.getDevice();
        const std::vector<DescriptorBinding> descriptorBindings =
        {
            // Top level acceleration structure.
            {0, 1, VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, VK_SHADER_STAGE_RAYGEN_BIT_KHR},

            // Image accumulation & output
            {1, 1, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, VK_SHADER_STAGE_RAYGEN_BIT_KHR},
            {2, 1, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, VK_SHADER_STAGE_RAYGEN_BIT_KHR},

            // Camera information & co
            {3, 1, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, VK_SHADER_STAGE_RAYGEN_BIT_KHR | VK_SHADER_STAGE_MISS_BIT_KHR},

            // Vertex buffer, Index buffer, Material buffer, Offset buffer
            {4, 1, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR},
            {5, 1, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR},
            {6, 1, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR},
            {7, 1, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR},

            // Textures and image samplers
            {8, static_cast<uint32_t>(scene.getTextureSamplers().size()), VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR},

            // The Procedural buffer.
            {9, 1, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR | VK_SHADER_STAGE_INTERSECTION_BIT_KHR},

            // Light sampling buffers.
            {10, 1, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_RAYGEN_BIT_KHR | VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR},
            {11, 1, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_RAYGEN_BIT_KHR | VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR},
            {12, 1, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_SHADER_STAGE_RAYGEN_BIT_KHR | VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR}
        };
        
        m_DescriptorSetManager = std::make_unique<Vulkan::DescriptorSetManager>(swapChain.getDevice(), descriptorBindings, uniformBuffers.size());
        auto& descriptorSets = m_DescriptorSetManager->getDescriptorSets();

        for (uint32_t i = 0; i != swapChain.getSwapChainImages().size(); ++i)
	    {
            // Top level acceleration structure.
            const auto accelerationStructureHandle = accelerationStructure.handle();
            VkWriteDescriptorSetAccelerationStructureKHR structureInfo = {};
            structureInfo.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET_ACCELERATION_STRUCTURE_KHR;
            structureInfo.pNext = nullptr;
            structureInfo.accelerationStructureCount = 1;
            structureInfo.pAccelerationStructures = &accelerationStructureHandle;

            // Accumulation image
            VkDescriptorImageInfo accumulationImageInfo = {};
            accumulationImageInfo.imageView = accumulationImageView.handle();
            accumulationImageInfo.imageLayout = VK_IMAGE_LAYOUT_GENERAL;

            // Output image
            VkDescriptorImageInfo outputImageInfo = {};
            outputImageInfo.imageView = outputImageView.handle();
            outputImageInfo.imageLayout = VK_IMAGE_LAYOUT_GENERAL;

            // Uniform buffer
            VkDescriptorBufferInfo uniformBufferInfo = {};
            uniformBufferInfo.buffer = uniformBuffers[i].getBuffer().handle();
            uniformBufferInfo.range = VK_WHOLE_SIZE;

            // Vertex buffer
            VkDescriptorBufferInfo vertexBufferInfo = {};
            vertexBufferInfo.buffer = scene.getVertexBuffer().handle();
            vertexBufferInfo.range = VK_WHOLE_SIZE;

            // Index buffer
            VkDescriptorBufferInfo indexBufferInfo = {};
            indexBufferInfo.buffer = scene.getIndexBuffer().handle();
            indexBufferInfo.range = VK_WHOLE_SIZE;

            // Material buffer
            VkDescriptorBufferInfo materialBufferInfo = {};
            materialBufferInfo.buffer = scene.getMaterialBuffer().handle();
            materialBufferInfo.range = VK_WHOLE_SIZE;

            // Offsets buffer
            VkDescriptorBufferInfo offsetsBufferInfo = {};
            offsetsBufferInfo.buffer = scene.getOffsetsBuffer().handle();
            offsetsBufferInfo.range = VK_WHOLE_SIZE;

            // Light sampling buffers
            VkDescriptorBufferInfo lightTrianglesBufferInfo = {};
            lightTrianglesBufferInfo.buffer = scene.getLightTrianglesBuffer().handle();
            lightTrianglesBufferInfo.range = VK_WHOLE_SIZE;

            VkDescriptorBufferInfo lightCdfBufferInfo = {};
            lightCdfBufferInfo.buffer = scene.getLightCdfBuffer().handle();
            lightCdfBufferInfo.range = VK_WHOLE_SIZE;

            VkDescriptorBufferInfo lightInfoBufferInfo = {};
            lightInfoBufferInfo.buffer = scene.getLightInfoBuffer().handle();
            lightInfoBufferInfo.range = VK_WHOLE_SIZE;

            // Image and texture samplers.
		    std::vector<VkDescriptorImageInfo> imageInfos(scene.getTextureSamplers().size());
            for (size_t t = 0; t != imageInfos.size(); ++t)
            {
                auto& imageInfo = imageInfos[t];
                imageInfo.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
                imageInfo.imageView = scene.getTextureImageViews()[t];
                imageInfo.sampler = scene.getTextureSamplers()[t];
            }

            std::vector<VkWriteDescriptorSet> descriptorWrites =
            {
                descriptorSets.bind(i, 0, structureInfo),
                descriptorSets.bind(i, 1, accumulationImageInfo),
                descriptorSets.bind(i, 2, outputImageInfo),
                descriptorSets.bind(i, 3, uniformBufferInfo),
                descriptorSets.bind(i, 4, vertexBufferInfo),
                descriptorSets.bind(i, 5, indexBufferInfo),
                descriptorSets.bind(i, 6, materialBufferInfo),
                descriptorSets.bind(i, 7, offsetsBufferInfo),
                descriptorSets.bind(i, 8, *imageInfos.data(), static_cast<uint32_t>(imageInfos.size())),
				descriptorSets.bind(i, 10, lightTrianglesBufferInfo),
				descriptorSets.bind(i, 11, lightCdfBufferInfo),
				descriptorSets.bind(i, 12, lightInfoBufferInfo)
            };

            // Procedural buffer (optional)
            VkDescriptorBufferInfo proceduralBufferInfo = {};
            
            if (scene.hasProcedurals())
            {
                proceduralBufferInfo.buffer = scene.getProceduralBuffer().handle();
                proceduralBufferInfo.range = VK_WHOLE_SIZE;

                descriptorWrites.push_back(descriptorSets.bind(i, 9, proceduralBufferInfo));
            }

            descriptorSets.updateDescriptors(descriptorWrites);
        }
            
        m_PipelineLayout = std::make_unique<PipelineLayout>(swapChain.getDevice(), m_DescriptorSetManager->getDescriptorSetLayout());
        
        // Load shaders.
        const ShaderModule rayGenShader(device, "../assets/shaders/RayTracing.rgen.spv");
        const ShaderModule missShader(device, "../assets/shaders/RayTracing.rmiss.spv");
        const ShaderModule shadowMissShader(device, "../assets/shaders/RayTracing.Shadow.rmiss.spv");
        const ShaderModule closestHitShader(device, "../assets/shaders/RayTracing.rchit.spv");
        const ShaderModule anyHitShader(device, "../assets/shaders/RayTracing.Shadow.rahit.spv");
        const ShaderModule proceduralClosestHitShader(device, "../assets/shaders/RayTracing.Procedural.rchit.spv");
        const ShaderModule proceduralIntersectionShader(device, "../assets/shaders/RayTracing.Procedural.rint.spv");

        std::vector<VkPipelineShaderStageCreateInfo> shaderStages =
        {
            rayGenShader.createShaderStage(VK_SHADER_STAGE_RAYGEN_BIT_KHR),
            missShader.createShaderStage(VK_SHADER_STAGE_MISS_BIT_KHR),
            shadowMissShader.createShaderStage(VK_SHADER_STAGE_MISS_BIT_KHR),
            closestHitShader.createShaderStage(VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR),
            anyHitShader.createShaderStage(VK_SHADER_STAGE_ANY_HIT_BIT_KHR),
            proceduralClosestHitShader.createShaderStage(VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR),
            proceduralIntersectionShader.createShaderStage(VK_SHADER_STAGE_INTERSECTION_BIT_KHR)
        };

        // Shader groups
        VkRayTracingShaderGroupCreateInfoKHR rayGenGroupInfo = {};
        rayGenGroupInfo.sType = VK_STRUCTURE_TYPE_RAY_TRACING_SHADER_GROUP_CREATE_INFO_KHR;
        rayGenGroupInfo.pNext = nullptr;
        rayGenGroupInfo.type = VK_RAY_TRACING_SHADER_GROUP_TYPE_GENERAL_KHR;
        rayGenGroupInfo.generalShader = 0;
        rayGenGroupInfo.closestHitShader = VK_SHADER_UNUSED_KHR;
        rayGenGroupInfo.anyHitShader = VK_SHADER_UNUSED_KHR;
        rayGenGroupInfo.intersectionShader = VK_SHADER_UNUSED_KHR;
        m_RayGenIndex = 0;

        VkRayTracingShaderGroupCreateInfoKHR missGroupInfo = {};
        missGroupInfo.sType = VK_STRUCTURE_TYPE_RAY_TRACING_SHADER_GROUP_CREATE_INFO_KHR;
        missGroupInfo.pNext = nullptr;
        missGroupInfo.type = VK_RAY_TRACING_SHADER_GROUP_TYPE_GENERAL_KHR;
        missGroupInfo.generalShader = 1;
        missGroupInfo.closestHitShader = VK_SHADER_UNUSED_KHR;
        missGroupInfo.anyHitShader = VK_SHADER_UNUSED_KHR;
        missGroupInfo.intersectionShader = VK_SHADER_UNUSED_KHR;
        m_MissIndex = 1;

        VkRayTracingShaderGroupCreateInfoKHR shadowMissGroupInfo = {};
        shadowMissGroupInfo.sType = VK_STRUCTURE_TYPE_RAY_TRACING_SHADER_GROUP_CREATE_INFO_KHR;
        shadowMissGroupInfo.pNext = nullptr;
        shadowMissGroupInfo.type = VK_RAY_TRACING_SHADER_GROUP_TYPE_GENERAL_KHR;
        shadowMissGroupInfo.generalShader = 2;
        shadowMissGroupInfo.closestHitShader = VK_SHADER_UNUSED_KHR;
        shadowMissGroupInfo.anyHitShader = VK_SHADER_UNUSED_KHR;
        shadowMissGroupInfo.intersectionShader = VK_SHADER_UNUSED_KHR;
        m_ShadowMissIndex = 2;

        VkRayTracingShaderGroupCreateInfoKHR triangleHitGroupInfo = {};
        triangleHitGroupInfo.sType = VK_STRUCTURE_TYPE_RAY_TRACING_SHADER_GROUP_CREATE_INFO_KHR;
        triangleHitGroupInfo.pNext = nullptr;
        triangleHitGroupInfo.type = VK_RAY_TRACING_SHADER_GROUP_TYPE_TRIANGLES_HIT_GROUP_KHR;
        triangleHitGroupInfo.generalShader = VK_SHADER_UNUSED_KHR;
        triangleHitGroupInfo.closestHitShader = 3;
        triangleHitGroupInfo.anyHitShader = 4;
        triangleHitGroupInfo.intersectionShader = VK_SHADER_UNUSED_KHR;
        m_TriangleHitGroupIndex = 3;

        VkRayTracingShaderGroupCreateInfoKHR proceduralHitGroupInfo = {};
        proceduralHitGroupInfo.sType = VK_STRUCTURE_TYPE_RAY_TRACING_SHADER_GROUP_CREATE_INFO_KHR;
        proceduralHitGroupInfo.pNext = nullptr;
        proceduralHitGroupInfo.type = VK_RAY_TRACING_SHADER_GROUP_TYPE_PROCEDURAL_HIT_GROUP_KHR;
        proceduralHitGroupInfo.generalShader = VK_SHADER_UNUSED_KHR;
        proceduralHitGroupInfo.closestHitShader = 5;
        proceduralHitGroupInfo.anyHitShader = 4;
        proceduralHitGroupInfo.intersectionShader = 6;
        m_ProceduralHitGroupIndex = 4;

        std::vector<VkRayTracingShaderGroupCreateInfoKHR> groups =
        {
            rayGenGroupInfo, 
            missGroupInfo, 
            shadowMissGroupInfo,
            triangleHitGroupInfo, 
            proceduralHitGroupInfo,
        };

        // Create graphic pipeline
        VkRayTracingPipelineCreateInfoKHR pipelineInfo = {};
        pipelineInfo.sType = VK_STRUCTURE_TYPE_RAY_TRACING_PIPELINE_CREATE_INFO_KHR;
        pipelineInfo.pNext = nullptr;
        pipelineInfo.flags = 0;
        pipelineInfo.stageCount = static_cast<uint32_t>(shaderStages.size());
        pipelineInfo.pStages = shaderStages.data();
        pipelineInfo.groupCount = static_cast<uint32_t>(groups.size());
        pipelineInfo.pGroups = groups.data();
        pipelineInfo.maxPipelineRayRecursionDepth = 1;
        pipelineInfo.layout = m_PipelineLayout->handle();
        pipelineInfo.basePipelineHandle = nullptr;
        pipelineInfo.basePipelineIndex = 0;

        Check(deviceProcedures.vkCreateRayTracingPipelinesKHR(device.handle(), nullptr, nullptr, 1, &pipelineInfo, nullptr, &m_RayTracingPipeline), 
            "create ray tracing pipeline");

    }

    RayTracingPipeline::~RayTracingPipeline()
    {
        if (m_RayTracingPipeline != nullptr)
        {
            vkDestroyPipeline(m_SwapChain.getDevice().handle(), m_RayTracingPipeline, nullptr);
            m_RayTracingPipeline = nullptr;
        }

        m_PipelineLayout.reset();
        m_DescriptorSetManager.reset();
    }

    VkDescriptorSet RayTracingPipeline::getDescriptorSet(size_t index) const
    {
        return m_DescriptorSetManager->getDescriptorSets().handle(index);
    }
}