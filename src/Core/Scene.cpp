#include "Scene.hpp"
#include "Model.hpp"
#include "Sphere.hpp"
#include "Vertex.hpp"

#include "Vulkan/BufferUtils.hpp"
#include "Vulkan/ImageView.hpp"
#include "TextureImage.hpp"

#include "glm/glm.hpp"

namespace
{
	struct alignas(16) LightTriangleGpu
	{
		glm::vec4 P0;
		glm::vec4 P1;
		glm::vec4 P2;
		glm::vec4 N_Area;    // xyz = normal, w = area
		glm::vec4 Emission;  // rgb = emission, a unused
	};

	struct alignas(16) LightInfoGpu
	{
		uint32_t Count;
		float TotalArea;
		glm::vec2 Pad;
	};
}

Scene::Scene(const Vulkan::CommandPool &commandPool, std::vector<Model> &&models, std::vector<Texture> &&textures)
    : m_Models(std::move(models)), m_Textures(std::move(textures))
{
    std::vector<Vertex> vertices;
	std::vector<uint32_t> indices;
    std::vector<Material> materials;
	std::vector<glm::vec4> procedurals;
	std::vector<VkAabbPositionsKHR> aabbs;
	std::vector<glm::uvec2> offsets;
	std::vector<LightTriangleGpu> lightTriangles;
	std::vector<float> lightCdf;
	float totalLightArea = 0.0f;


    for (const auto& model : m_Models)
	{
		// Remember the index, vertex offsets.
		const auto indexOffset = static_cast<uint32_t>(indices.size());
		const auto vertexOffset = static_cast<uint32_t>(vertices.size());
		const auto materialOffset = static_cast<uint32_t>(materials.size());

		offsets.emplace_back(indexOffset, vertexOffset);

		// Copy model data one after the other.
		vertices.insert(vertices.end(), model.getVertices().begin(), model.getVertices().end());
		indices.insert(indices.end(), model.getIndices().begin(), model.getIndices().end());
		materials.insert(materials.end(), model.getMaterials().begin(), model.getMaterials().end());

		// Adjust the material id.
		for (size_t i = vertexOffset; i != vertices.size(); ++i)
		{
			vertices[i].MaterialIndex += materialOffset;
		}

		// Build emissive triangle list for importance sampling.
		// Indices are local to the model, hence the vertexOffset is applied here.
		const auto& modelIndices = model.getIndices();
		for (size_t t = 0; t + 2 < modelIndices.size(); t += 3)
		{
			const uint32_t i0 = modelIndices[t + 0];
			const uint32_t i1 = modelIndices[t + 1];
			const uint32_t i2 = modelIndices[t + 2];

			const Vertex& v0 = vertices[vertexOffset + i0];
			const Vertex& v1 = vertices[vertexOffset + i1];
			const Vertex& v2 = vertices[vertexOffset + i2];

			const Material& mat = materials[static_cast<size_t>(v0.MaterialIndex)];
			if (mat.MaterialModel != Material::Enum::DiffuseLight)
			{
				continue;
			}

			const glm::vec3 p0 = v0.Position;
			const glm::vec3 p1 = v1.Position;
			const glm::vec3 p2 = v2.Position;
			const glm::vec3 e1 = p1 - p0;
			const glm::vec3 e2 = p2 - p0;
			const glm::vec3 n = glm::cross(e1, e2);
			const float nLen = glm::length(n);
			if (nLen <= 1e-8f)
			{
				continue;
			}
			const glm::vec3 normal = n / nLen;
			const float area = 0.5f * nLen;
			if (area <= 1e-8f)
			{
				continue;
			}

			totalLightArea += area;
			lightCdf.push_back(totalLightArea);
			lightTriangles.push_back(LightTriangleGpu{
				glm::vec4(p0, 1.0f),
				glm::vec4(p1, 1.0f),
				glm::vec4(p2, 1.0f),
				glm::vec4(normal, area),
				glm::vec4(mat.Diffuse.x, mat.Diffuse.y, mat.Diffuse.z, 0.0f),
			});
		}

		// Add optional procedurals.
		const auto* const sphere = dynamic_cast<const Sphere*>(model.getProcedural());
		if (sphere != nullptr)
		{
			const auto aabb = sphere->BoundingBox();
			aabbs.push_back({aabb.first.x, aabb.first.y, aabb.first.z, aabb.second.x, aabb.second.y, aabb.second.z});
			procedurals.emplace_back(sphere->getCenter(), sphere->getRadius());
		}
		else
		{
			aabbs.emplace_back();
			procedurals.emplace_back();
		}
	}

    constexpr auto flags = VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT;

	Vulkan::BufferUtils::createDeviceBuffer(commandPool, "Vertices", VK_BUFFER_USAGE_VERTEX_BUFFER_BIT | VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR | flags, vertices, m_VertexBuffer, m_VertexBufferMemory);
	Vulkan::BufferUtils::createDeviceBuffer(commandPool, "Indices", VK_BUFFER_USAGE_INDEX_BUFFER_BIT | VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR | flags, indices, m_IndexBuffer, m_IndexBufferMemory);
	Vulkan::BufferUtils::createDeviceBuffer(commandPool, "Materials", flags, materials, m_MaterialBuffer, m_MaterialBufferMemory);
	Vulkan::BufferUtils::createDeviceBuffer(commandPool, "Offsets", flags, offsets, m_OffsetBuffer, m_OffsetBufferMemory);

	Vulkan::BufferUtils::createDeviceBuffer(commandPool, "AABBs", VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR | flags, aabbs, m_AabbBuffer, m_AabbBufferMemory);
	Vulkan::BufferUtils::createDeviceBuffer(commandPool, "Procedurals", flags, procedurals, m_ProceduralBuffer, m_ProceduralBufferMemory);

	// Light triangle buffers.
	const uint32_t lightCount = static_cast<uint32_t>(lightTriangles.size());
	if (lightTriangles.empty()) {
		lightTriangles.push_back(LightTriangleGpu{});
	}
	if (lightCdf.empty()) {
		lightCdf.push_back(0.0f);
	}
	Vulkan::BufferUtils::createDeviceBuffer(commandPool, "LightTriangles", flags, lightTriangles, m_LightTrianglesBuffer, m_LightTrianglesBufferMemory);
	Vulkan::BufferUtils::createDeviceBuffer(commandPool, "LightCdf", flags, lightCdf, m_LightCdfBuffer, m_LightCdfBufferMemory);
	const std::vector<LightInfoGpu> lightInfo = { LightInfoGpu{ lightCount, totalLightArea, glm::vec2(0.0f) } };
	Vulkan::BufferUtils::createDeviceBuffer(commandPool, "LightInfo", flags, lightInfo, m_LightInfoBuffer, m_LightInfoBufferMemory);

    // Upload all textures
    m_TextureImages.reserve(m_Textures.size());
	m_TextureImageViewHandles.resize(m_Textures.size());
	m_TextureSamplerHandles.resize(m_Textures.size());

	for (size_t i = 0; i != m_Textures.size(); ++i)
	{
	   m_TextureImages.emplace_back(new TextureImage(commandPool, m_Textures[i]));
	   m_TextureImageViewHandles[i] = m_TextureImages[i]->getImageView().handle();
	   m_TextureSamplerHandles[i] = m_TextureImages[i]->getSampler().handle();
	}

}

Scene::~Scene()
{
    m_TextureSamplerHandles.clear();
	m_TextureImageViewHandles.clear();
	m_TextureImages.clear();
	m_LightInfoBuffer.reset();
	m_LightInfoBufferMemory.reset();
	m_LightCdfBuffer.reset();
	m_LightCdfBufferMemory.reset();
	m_LightTrianglesBuffer.reset();
	m_LightTrianglesBufferMemory.reset();
	m_ProceduralBuffer.reset();
	m_ProceduralBufferMemory.reset(); // release memory after bound buffer has been destroyed
	m_AabbBuffer.reset();
	m_AabbBufferMemory.reset(); // release memory after bound buffer has been destroyed
	m_OffsetBuffer.reset();
	m_OffsetBufferMemory.reset(); // release memory after bound buffer has been destroyed
	m_MaterialBuffer.reset();
	m_MaterialBufferMemory.reset(); // release memory after bound buffer has been destroyed
	m_IndexBuffer.reset();
	m_IndexBufferMemory.reset(); // release memory after bound buffer has been destroyed
	m_VertexBuffer.reset();
	m_VertexBufferMemory.reset(); // release memory after bound buffer has been destroyed
}
