#pragma once

#include "Texture.hpp"
#include "Vertex.hpp"
#include "Material.hpp"
#include "Procedural.hpp"

#include "glm/glm.hpp"

#include <vector>
#include <string>

class Model {
public:
    static Model loadModel(const std::string& filename);
    static Model createCornellBox(const float scale);
    static Model createBox(const glm::vec3& p0, const glm::vec3& p1, const Material& material);
    static Model createSphere(const glm::vec3& center, float radius, const Material& material, bool isProcedural);

    Model() = default;
    ~Model() = default;

    Model(const Model&) = default;
    Model& operator=(const Model&) = default;
    Model(Model&& other) noexcept = default;
    Model& operator=(Model&& other) noexcept = default;

    const std::vector<Vertex>& getVertices() const { return m_Vertices; }
    const std::vector<uint32_t>& getIndices() const { return m_Indices; }
    const std::vector<Material>& getMaterials() const { return m_Materials; }
    const Procedural* getProcedural() const { return m_Procedural.get(); }

    void setMaterial(const Material& material);
    void transform(const glm::mat4& transform);

    uint32_t getNumberOfVertices() const { return static_cast<uint32_t>(m_Vertices.size()); }
    uint32_t getNumberOfIndices() const { return static_cast<uint32_t>(m_Indices.size()); }
    uint32_t getNumberOfMaterials() const { return static_cast<uint32_t>(m_Materials.size()); }

private:
    Model(std::vector<Vertex>&& vertices, std::vector<uint32_t>&& indices, std::vector<Material>&& materials, Procedural* procedural);

    static Model loadObj(const std::string& filename);
    static Model loadGltf(const std::string& filename);

private:
    std::vector<Vertex> m_Vertices;
    std::vector<uint32_t> m_Indices;
    std::vector<Material> m_Materials;
    std::shared_ptr<Procedural> m_Procedural;
};