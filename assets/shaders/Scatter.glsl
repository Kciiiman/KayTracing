#extension GL_EXT_nonuniform_qualifier : require

#include "Random.glsl"
#include "RayPayload.glsl"
#include "BsdfSample.glsl"

void Scatter(inout RayPayload ray, const Material m, const vec3 direction, const vec3 normal, const vec2 texCoord, const float t)
{
	const vec3 normDirection = normalize(direction);
	const vec4 texColor = m.DiffuseTextureId >= 0 ? texture(TextureSamplers[nonuniformEXT(m.DiffuseTextureId)], texCoord) : vec4(1);

	ray.Distance = t;
	ray.Albedo = texColor * m.Diffuse;
	ray.BsdfParams = vec4(m.Roughness, m.RefractionIndex, m.Metallic, m.Transmission);
	ray.BsdfF = vec4(0.0);

	if (m.MaterialModel == MaterialDiffuseLight)
	{
		ray.ScatterDirection = vec4(1, 0, 0, 0);
		ray.pdf = 1.0;
		ray.Exit = 1u;
		return;
	}

	Material shaded = m;
	shaded.Diffuse = ray.Albedo;
	const vec3 wo = normalize(-normDirection);
	const BsdfSample bs = SampleBSDF(shaded, wo, normalize(normal), ray.RandomSeed);

	ray.ScatterDirection = vec4(normalize(bs.wi), 0.0);
	ray.pdf = bs.pdf;
	ray.BsdfF = vec4(bs.f, bs.isDelta ? 1.0 : 0.0);

	const bool validScatter = (bs.pdf > 0.0) && (length(bs.wi) > 0.0);
	const bool sameHemisphere = dot(normalize(normal), ray.ScatterDirection.xyz) > 0.0;
	ray.Exit = (validScatter && (bs.isDelta || sameHemisphere)) ? 0u : 1u;
}