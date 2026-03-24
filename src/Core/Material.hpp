#pragma once

#include "glm/glm.hpp"


struct alignas(16) Material {

    enum class Enum : uint32_t
    {
        Lambertian = 0,
        Metallic = 1,
        Dielectric = 2,
        Isotropic = 3,
        DiffuseLight = 4
    };

	// Base material
	glm::vec4 Diffuse;

    int32_t DiffuseTextureId;    

    // PBR-style controls for composable BSDF. MR
    float Roughness;
    float Metallic;
    float Transmission;

    // Index of refraction (IOR).
    float RefractionIndex;

    // Which legacy preset are we dealing with (kept for UI / special cases like emissive).
    Enum MaterialModel;

    glm::uvec2 _Pad = glm::uvec2(0u);


    static Material Lambertian(const glm::vec3& diffuse, const int32_t textureId = -1)
    {
		return Material{ glm::vec4(diffuse, 1), textureId, 1.0f, 0.0f, 0.0f, 1.5f, Enum::Lambertian };
    }

    static Material Specular(const glm::vec3& diffuse, const float roughness, const int32_t textureId = -1)
    {
		return Material{ glm::vec4(diffuse, 1), textureId, roughness, 1.0f, 0.0f, 1.5f, Enum::Metallic };
    }

    static Material Dielectric(const float refractionIndex, const int32_t textureId = -1)
    {
		return Material{ glm::vec4(1.0f, 1.0f, 1.0f, 1), textureId,  0.0f,  0.0f, 1.0f, refractionIndex, Enum::Dielectric };
    }

    static Material Isotropic(const glm::vec3& diffuse, const int32_t textureId = -1)
    {
		return Material{ glm::vec4(diffuse, 1), textureId, 1.0f,  0.0f, 0.0f, 1.5f, Enum::Isotropic };
    }

    static Material DiffuseLight(const glm::vec3& diffuse, const int32_t textureId = -1)
    {
        return Material{ glm::vec4(diffuse, 1), textureId, 1.0f, 0.0f, 0.0f, 1.5f, Enum::DiffuseLight };
    }    

    // General-purpose composable PBR material (Lambert + GGX + dielectric transmission).
    static Material PBR(
        const glm::vec3& baseColor,
        const float roughness,
        const float metallic,
        const float transmission,
        const float ior = 1.5f,
        const int32_t textureId = -1)
    {
        Material m{};
        m.Diffuse = glm::vec4(baseColor, 1.0f);
        m.DiffuseTextureId = textureId;
        m.Roughness = glm::clamp(roughness, 0.0f, 1.0f);
        m.Metallic = glm::clamp(metallic, 0.0f, 1.0f);
        m.Transmission = glm::clamp(transmission, 0.0f, 1.0f);
        m.RefractionIndex = ior;
        m.MaterialModel = Enum::Lambertian;
        m._Pad = glm::uvec2(0u);
        return m;
    }

};