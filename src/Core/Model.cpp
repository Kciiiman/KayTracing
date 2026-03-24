#include "Model.hpp"
#include "Sphere.hpp"
#include "CornellBox.hpp"

#include "Utilities/tiny_obj_loader.hpp"
#define GLM_ENABLE_EXPERIMENTAL
#include "glm/gtx/hash.hpp"
#include "glm/gtc/matrix_inverse.hpp"
#include "glm/gtc/type_ptr.hpp"
#include "glm/gtx/matrix_decompose.hpp"

#define TINYGLTF_IMPLEMENTATION
#define TINYGLTF_NO_STB_IMAGE
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "tiny_gltf.h"

#include <stdexcept>
#include <chrono>
#include <filesystem>
#include <iostream>
#include <unordered_map>
#include <vector>
#include <string>

namespace std {
	template<> struct hash<Vertex>
	{
		size_t operator()(Vertex const& vertex) const noexcept
		{
			return
				Combine(hash<glm::vec3>()(vertex.Position),
					Combine(hash<glm::vec3>()(vertex.Normal),
						Combine(hash<glm::vec2>()(vertex.TexCoord),
							hash<int>()(vertex.MaterialIndex))));
		}

	private:

		static size_t Combine(size_t hash0, size_t hash1)
		{
			return hash0 ^ (hash1 + 0x9e3779b9 + (hash0 << 6) + (hash0 >> 2));
		}
	};
}

namespace {

	template <size_t N>
	std::vector<float> readVecNFromGLTF(
		const tinygltf::Model& gltf,
		const tinygltf::Primitive& prim,
		const char* attributeName)
	{
		static_assert(N >= 1 && N <= 4, "N must be 1..4");

		// 1. find accessor
		auto it = prim.attributes.find(attributeName);
		assert(it != prim.attributes.end());

		const tinygltf::Accessor& acc =
			gltf.accessors[it->second];

		// 2. verify accessor
		assert(acc.componentType == TINYGLTF_COMPONENT_TYPE_FLOAT);
		assert(acc.bufferView >= 0);

		// check type matches N
		if constexpr (N == 1) assert(acc.type == TINYGLTF_TYPE_SCALAR);
		if constexpr (N == 2) assert(acc.type == TINYGLTF_TYPE_VEC2);
		if constexpr (N == 3) assert(acc.type == TINYGLTF_TYPE_VEC3);
		if constexpr (N == 4) assert(acc.type == TINYGLTF_TYPE_VEC4);

		const tinygltf::BufferView& view =
			gltf.bufferViews[acc.bufferView];
		const tinygltf::Buffer& buf =
			gltf.buffers[view.buffer];

		// 3. compute stride
		size_t stride = view.byteStride;
		if (stride == 0) {
			stride = N * sizeof(float);
		}

		const unsigned char* base =
			buf.data.data() + view.byteOffset + acc.byteOffset;

		// 4. copy data
		std::vector<float> result;
		result.resize(acc.count * N);

		for (size_t i = 0; i < acc.count; ++i) {
			float tmp[N];
			std::memcpy(
				tmp,
				base + i * stride,
				sizeof(float) * N
			);

			for (size_t c = 0; c < N; ++c) {
				result[i * N + c] = tmp[c];
			}
		}

		return result;
	}
}


Model Model::loadModel(const std::string &filename)
{
    std::cout << "- loading '" << filename << "'... " << std::flush;

	if (filename.ends_with(".obj"))
		return loadObj(filename);
	else if (filename.ends_with(".gltf"))
		return loadGltf(filename);
	else
		throw std::runtime_error("Unsupported model format: " + filename);
}

Model Model::createCornellBox(const float scale)
{
	std::vector<Vertex> vertices;
	std::vector<uint32_t> indices;
	std::vector<Material> materials;

	CornellBox::create(scale, vertices, indices, materials);

	return Model(
		std::move(vertices),
		std::move(indices),
		std::move(materials),
		nullptr
	);
}

Model Model::createBox(const glm::vec3 &p0, const glm::vec3 &p1, const Material &material)
{
    	std::vector<Vertex> vertices = 
	{
		Vertex{glm::vec3(p0.x, p0.y, p0.z), glm::vec3(-1, 0, 0), glm::vec2(0), 0},
		Vertex{glm::vec3(p0.x, p0.y, p1.z), glm::vec3(-1, 0, 0), glm::vec2(0), 0},
		Vertex{glm::vec3(p0.x, p1.y, p1.z), glm::vec3(-1, 0, 0), glm::vec2(0), 0},
		Vertex{glm::vec3(p0.x, p1.y, p0.z), glm::vec3(-1, 0, 0), glm::vec2(0), 0},

		Vertex{glm::vec3(p1.x, p0.y, p1.z), glm::vec3(1, 0, 0), glm::vec2(0), 0},
		Vertex{glm::vec3(p1.x, p0.y, p0.z), glm::vec3(1, 0, 0), glm::vec2(0), 0},
		Vertex{glm::vec3(p1.x, p1.y, p0.z), glm::vec3(1, 0, 0), glm::vec2(0), 0},
		Vertex{glm::vec3(p1.x, p1.y, p1.z), glm::vec3(1, 0, 0), glm::vec2(0), 0},

		Vertex{glm::vec3(p1.x, p0.y, p0.z), glm::vec3(0, 0, -1), glm::vec2(0), 0},
		Vertex{glm::vec3(p0.x, p0.y, p0.z), glm::vec3(0, 0, -1), glm::vec2(0), 0},
		Vertex{glm::vec3(p0.x, p1.y, p0.z), glm::vec3(0, 0, -1), glm::vec2(0), 0},
		Vertex{glm::vec3(p1.x, p1.y, p0.z), glm::vec3(0, 0, -1), glm::vec2(0), 0},

		Vertex{glm::vec3(p0.x, p0.y, p1.z), glm::vec3(0, 0, 1), glm::vec2(0), 0},
		Vertex{glm::vec3(p1.x, p0.y, p1.z), glm::vec3(0, 0, 1), glm::vec2(0), 0},
		Vertex{glm::vec3(p1.x, p1.y, p1.z), glm::vec3(0, 0, 1), glm::vec2(0), 0},
		Vertex{glm::vec3(p0.x, p1.y, p1.z), glm::vec3(0, 0, 1), glm::vec2(0), 0},

		Vertex{glm::vec3(p0.x, p0.y, p0.z), glm::vec3(0, -1, 0), glm::vec2(0), 0},
		Vertex{glm::vec3(p1.x, p0.y, p0.z), glm::vec3(0, -1, 0), glm::vec2(0), 0},
		Vertex{glm::vec3(p1.x, p0.y, p1.z), glm::vec3(0, -1, 0), glm::vec2(0), 0},
		Vertex{glm::vec3(p0.x, p0.y, p1.z), glm::vec3(0, -1, 0), glm::vec2(0), 0},

		Vertex{glm::vec3(p1.x, p1.y, p0.z), glm::vec3(0, 1, 0), glm::vec2(0), 0},
		Vertex{glm::vec3(p0.x, p1.y, p0.z), glm::vec3(0, 1, 0), glm::vec2(0), 0},
		Vertex{glm::vec3(p0.x, p1.y, p1.z), glm::vec3(0, 1, 0), glm::vec2(0), 0},
		Vertex{glm::vec3(p1.x, p1.y, p1.z), glm::vec3(0, 1, 0), glm::vec2(0), 0},
	};

	std::vector<uint32_t> indices =
	{
		0, 1, 2, 0, 2, 3,
		4, 5, 6, 4, 6, 7,
		8, 9, 10, 8, 10, 11,
		12, 13, 14, 12, 14, 15,
		16, 17, 18, 16, 18, 19,
		20, 21, 22, 20, 22, 23
	};

	return Model(
		std::move(vertices),
		std::move(indices),
		std::vector<Material>{material},
		nullptr);
}

Model Model::createSphere(const glm::vec3 &center, float radius, const Material &material, bool isProcedural)
{
	const int slices = 32;
	const int stacks = 16;
	
	std::vector<Vertex> vertices;
	std::vector<uint32_t> indices;

	const float pi = 3.14159265358979f;
	
	for (int j = 0; j <= stacks; ++j) 
	{
		const float j0 = pi * j / stacks;

		// Vertex
		const float v = radius * -std::sin(j0);
		const float z = radius * std::cos(j0);
		
		// Normals		
		const float n0 = -std::sin(j0);
		const float n1 = std::cos(j0);

		for (int i = 0; i <= slices; ++i) 
		{
			const float i0 = 2 * pi * i / slices;

			const glm::vec3 position(
				center.x + v * std::sin(i0),
				center.y + z,
				center.z + v * std::cos(i0));
			
			const glm::vec3 normal(
				n0 * std::sin(i0),
				n1,
				n0 * std::cos(i0));

			const glm::vec2 texCoord(
				static_cast<float>(i) / slices,
				static_cast<float>(j) / stacks);

			vertices.push_back(Vertex{ position, normal, texCoord, 0 });
		}
	}

	for (int j = 0; j < stacks; ++j)
	{
		for (int i = 0; i < slices; ++i)
		{
			const auto j0 = (j + 0) * (slices + 1);
			const auto j1 = (j + 1) * (slices + 1);
			const auto i0 = i + 0;
			const auto i1 = i + 1;
			
			indices.push_back(j0 + i0);
			indices.push_back(j1 + i0);
			indices.push_back(j1 + i1);
			
			indices.push_back(j0 + i0);
			indices.push_back(j1 + i1);
			indices.push_back(j0 + i1);
		}
	}

	return Model(
		std::move(vertices),
		std::move(indices),
		std::vector<Material>{material},
		isProcedural ? new Sphere(center, radius) : nullptr);
}

void Model::setMaterial(const Material &material)
{
	if (m_Materials.size() != 1)
	{
		throw std::runtime_error("cannot change material on a multi-material model");
	}

	m_Materials[0] = material;
}

void Model::transform(const glm::mat4& transform)
{
	const auto transformIT = glm::inverseTranspose(transform);

	for (auto& vertex : m_Vertices)
	{
		vertex.Position = transform * glm::vec4(vertex.Position, 1);
		vertex.Normal = transformIT * glm::vec4(vertex.Normal, 0);
	}
}

Model::Model(std::vector<Vertex>&& vertices, std::vector<uint32_t>&& indices, std::vector<Material>&& materials, Procedural* procedural)
 :  m_Vertices(std::move(vertices)), 
	m_Indices(std::move(indices)),
	m_Materials(std::move(materials)),
	m_Procedural(procedural)
{

}

Model Model::loadObj(const std::string& filename)
{
	const auto timer = std::chrono::high_resolution_clock::now();
	const std::string materialPath = std::filesystem::path(filename).parent_path().string();

	tinyobj::ObjReader objReader;

	if (!objReader.ParseFromFile(filename))
	{
		throw std::runtime_error("failed to load model '" + filename + "':\n" + objReader.Error());
	}

	if (!objReader.Warning().empty())
	{
		std::cout << "\nWARNING: " << objReader.Warning() << std::flush;
	}

	/* ---------------- Materials ---------------- */
	std::vector<Material> materials;

	for (const auto& material : objReader.GetMaterials())
	{
		Material m{};

		m.Diffuse = glm::vec4(material.diffuse[0], material.diffuse[1], material.diffuse[2], 1.0);
		m.DiffuseTextureId = -1;
		m.Roughness = 1.0f;
		m.Metallic = 0.0f;
		m.Transmission = 0.0f;
		m.RefractionIndex = 1.5f;
		m.MaterialModel = Material::Enum::Lambertian;

		materials.emplace_back(m);
	}

	if (materials.empty())
		materials.push_back(Material::Lambertian(glm::vec3(0.7f)));

	/* ---------------- Geometry ---------------- */
	const auto& objAttrib = objReader.GetAttrib();

	std::vector<Vertex> vertices;
	std::vector<uint32_t> indices;
	std::unordered_map<Vertex, uint32_t> uniqueVertices(objAttrib.vertices.size());
	size_t faceId = 0;

	for (const auto& shape : objReader.GetShapes())
	{
		const auto& mesh = shape.mesh;

		for (const auto& index : mesh.indices)
		{
			Vertex vertex = {};

			vertex.Position =
			{
				objAttrib.vertices[3 * index.vertex_index + 0],
				objAttrib.vertices[3 * index.vertex_index + 1],
				objAttrib.vertices[3 * index.vertex_index + 2],
			};

			if (!objAttrib.normals.empty())
			{
				vertex.Normal =
				{
					objAttrib.normals[3 * index.normal_index + 0],
					objAttrib.normals[3 * index.normal_index + 1],
					objAttrib.normals[3 * index.normal_index + 2]
				};
			}

			if (!objAttrib.texcoords.empty())
			{
				vertex.TexCoord =
				{
					objAttrib.texcoords[2 * index.texcoord_index + 0],
					1 - objAttrib.texcoords[2 * index.texcoord_index + 1]
				};
			}

			vertex.MaterialIndex = std::max(0, mesh.material_ids[faceId++ / 3]);

			if (uniqueVertices.count(vertex) == 0)
			{
				uniqueVertices[vertex] = static_cast<uint32_t>(vertices.size());
				vertices.push_back(vertex);
			}

			indices.push_back(uniqueVertices[vertex]);
		}
	}

	if (objAttrib.normals.empty())
	{
		std::vector<glm::vec3> normals(vertices.size());

		for (size_t i = 0; i < indices.size(); i += 3)
		{
			const auto normal = normalize(cross(
				glm::vec3(vertices[indices[i + 1]].Position) - glm::vec3(vertices[indices[i]].Position),
				glm::vec3(vertices[indices[i + 2]].Position) - glm::vec3(vertices[indices[i]].Position)));

			vertices[indices[i + 0]].Normal += normal;
			vertices[indices[i + 1]].Normal += normal;
			vertices[indices[i + 2]].Normal += normal;
		}

		for (auto& vertex : vertices)
		{
			vertex.Normal = normalize(vertex.Normal);
		}
	}

	const auto elapsed = std::chrono::duration<float, std::chrono::seconds::period>(std::chrono::high_resolution_clock::now() - timer).count();

	std::cout << "(" << objAttrib.vertices.size() << " vertices, " << uniqueVertices.size() << " unique vertices, " << materials.size() << " materials) ";
	std::cout << elapsed << "s" << std::endl;

	return Model(std::move(vertices), std::move(indices), std::move(materials), nullptr);
}

Model Model::loadGltf(const std::string& filename)
{
	tinygltf::TinyGLTF loader;

	tinygltf::Model gltf;
	std::string err;
	std::string warn;

	bool ret = loader.LoadASCIIFromFile(&gltf, &err, &warn, filename);

	if (!warn.empty())  std::cout << "Warn: " << warn << std::endl;
	if (!err.empty())   throw std::runtime_error(err);
	if (!ret)           throw std::runtime_error("Failed to load glTF");

	std::vector<Vertex> vertices;
	std::vector<uint32_t> indices;
	std::vector<Material> materials;

	/* ---------------- Materials ---------------- */
	for (const auto& gm : gltf.materials)
	{
		Material m{};

		if (gm.pbrMetallicRoughness.baseColorFactor.size() == 4)
		{
			const auto& c = gm.pbrMetallicRoughness.baseColorFactor;
			m.Diffuse = glm::vec4(
				static_cast<float>(c[0]),
				static_cast<float>(c[1]),
				static_cast<float>(c[2]),
				static_cast<float>(c[3]));
		}
		else
		{
			m.Diffuse = glm::vec4(0.7f, 0.7f, 0.7f, 1.0f);
		}
		m.DiffuseTextureId = -1;
		m.Roughness = static_cast<float>(gm.pbrMetallicRoughness.roughnessFactor);
		m.Metallic = static_cast<float>(gm.pbrMetallicRoughness.metallicFactor);
		m.Transmission = 0.0f;
		m.RefractionIndex = 1.5f;
		m.MaterialModel = Material::Enum::Lambertian;

		// Optional glTF extensions.
		auto itTransmission = gm.extensions.find("KHR_materials_transmission");
		if (itTransmission != gm.extensions.end() && itTransmission->second.IsObject())
		{
			const auto& ext = itTransmission->second;
			if (ext.Has("transmissionFactor"))
			{
				m.Transmission = static_cast<float>(ext.Get("transmissionFactor").GetNumberAsDouble());
				m.MaterialModel = Material::Enum::Dielectric;
			}
		}

		auto itIor = gm.extensions.find("KHR_materials_ior");
		if (itIor != gm.extensions.end() && itIor->second.IsObject())
		{
			const auto& ext = itIor->second;
			if (ext.Has("ior"))
			{
				m.RefractionIndex = static_cast<float>(ext.Get("ior").GetNumberAsDouble());
			}
		}

		materials.emplace_back(m);
	}

	if (materials.empty())
		materials.push_back(Material::Lambertian(glm::vec3(0.7f)));

	/* ---------------- Scene traversal ---------------- */
	int sceneIndex = gltf.defaultScene >= 0 ? gltf.defaultScene : 0;
	const auto& scene = gltf.scenes[sceneIndex];

	std::function<void(int, glm::mat4)> visitNode;
	visitNode = [&](int nodeIndex, glm::mat4 parentTransform)
	{
		const auto& node = gltf.nodes[nodeIndex];

		glm::mat4 local = glm::mat4(1.0f);

		if (!node.matrix.empty())
		{
			local = glm::make_mat4(node.matrix.data());
		}
		else
		{
			if (!node.translation.empty())
				local = glm::translate(local, glm::vec3(
					node.translation[0], node.translation[1], node.translation[2]));

			if (!node.rotation.empty())
			{
				glm::quat q(
					node.rotation[3],
					node.rotation[0],
					node.rotation[1],
					node.rotation[2]);
				local *= glm::mat4_cast(q);
			}

			if (!node.scale.empty())
				local = glm::scale(local, glm::vec3(
					node.scale[0], node.scale[1], node.scale[2]));
		}

		glm::mat4 transform = parentTransform * local;

		if (node.mesh >= 0)
		{
			const auto& mesh = gltf.meshes[node.mesh];

			for (const auto& prim : mesh.primitives)
			{
				size_t vertexOffset = vertices.size();

				auto positions = readVecNFromGLTF<3>(gltf, prim, "POSITION");

				std::vector<float> normals;
				if (prim.attributes.count("NORMAL"))
					normals = readVecNFromGLTF<3>(gltf, prim, "NORMAL");

				std::vector<float> texcoords;
				if (prim.attributes.count("TEXCOORD_0"))
					texcoords = readVecNFromGLTF<2>(gltf, prim, "TEXCOORD_0");

				size_t vertexCount = positions.size() / 3;

				for (size_t i = 0; i < vertexCount; i++)
				{
					Vertex v{};

					glm::vec3 p(
						positions[i * 3 + 0],
						positions[i * 3 + 1],
						positions[i * 3 + 2]);

					v.Position = glm::vec3(transform * glm::vec4(p, 1.0f));

					if (!normals.empty())
					{
						glm::vec3 n(
							normals[i * 3 + 0],
							normals[i * 3 + 1],
							normals[i * 3 + 2]);

						v.Normal = glm::normalize(glm::mat3(transform) * n);
					}

					if (!texcoords.empty())
					{
						v.TexCoord = glm::vec2(
							texcoords[i * 2 + 0],
							texcoords[i * 2 + 1]);
					}

					v.MaterialIndex = prim.material >= 0 ? prim.material : 0;
					vertices.push_back(v);
				}

				if (prim.indices >= 0)
				{
					const auto& idxAcc = gltf.accessors[prim.indices];
					const auto& idxView = gltf.bufferViews[idxAcc.bufferView];
					const auto& idxBuf = gltf.buffers[idxView.buffer];

					const unsigned char* data =	idxBuf.data.data() + idxView.byteOffset + idxAcc.byteOffset;

					for (size_t i = 0; i < idxAcc.count; ++i)
					{
						uint32_t idx = 0;

						if (idxAcc.componentType == TINYGLTF_COMPONENT_TYPE_UNSIGNED_SHORT)
							idx = reinterpret_cast<const uint16_t*>(data)[i];
						else if (idxAcc.componentType == TINYGLTF_COMPONENT_TYPE_UNSIGNED_INT)
							idx = reinterpret_cast<const uint32_t*>(data)[i];
						else
							assert(false && "Unsupported index type");

						indices.push_back(static_cast<uint32_t>(vertexOffset + idx));
					}
				}
			}
		}

		for (int child : node.children)
			visitNode(child, transform);
	};

	for (int node : scene.nodes)
		visitNode(node, glm::mat4(1.0f));

	return Model(
		std::move(vertices),
		std::move(indices),
		std::move(materials),
		nullptr
	);
}
