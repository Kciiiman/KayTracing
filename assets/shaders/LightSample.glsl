struct LightTriangle
{
	vec4 P0;
	vec4 P1;
	vec4 P2;
	vec4 N_Area;    // xyz = normal, w = area
	vec4 Emission;  // rgb = emission, a unused
};

struct LightInfo
{
	uint Count;
	float TotalArea;
	vec2 Pad;
};

layout(binding = 10) readonly buffer LightTriangleArray { LightTriangle LightTriangles[]; };
layout(binding = 11) readonly buffer LightCdfArray { float LightCdf[]; };
layout(binding = 12) readonly buffer LightInfoArray { LightInfo Light; };

// Depends on Random.glsl and Material.glsl being included by the caller (RayTracing.rgen).
#include "BsdfSample.glsl"

vec3 EvaluateEnvironmentRadiance(const vec3 dir)
{
	if (!Camera.HasSky)
	{
		return vec3(0.0);
	}
	const float t = 0.5 * (normalize(dir).y + 1.0);
	return mix(vec3(1.0), vec3(0.5, 0.7, 1.0), t);
}

float PdfEnvironmentCosineHemisphere(const vec3 n, const vec3 wi)
{
	const float cosTheta = max(dot(n, wi), 0.0);
	return cosTheta / M_PI;
}

vec3 SampleEnvironmentCosineHemisphere(const vec3 n, inout uint seed, out float pdfW)
{
	const vec3 localDir = RandomInHemiSphere_Cosine(seed);
	vec3 wi = toWorld(localDir, n);
	wi = (length(wi) < 1e-8) ? n : normalize(wi);
	pdfW = PdfEnvironmentCosineHemisphere(n, wi);
	return wi;
}

float PowerHeuristic(float a, float b)
{
	float a2 = a * a;
	return a2 / (a2 + b * b);
}

uint SampleLightIndex(inout uint seed)
{
	const float r = RandomFloat(seed) * Light.TotalArea;
	for (uint i = 0; i < Light.Count; ++i)
	{
		if (r <= LightCdf[i])
		{
			return i;
		}
	}
	return (Light.Count > 0u) ? (Light.Count - 1u) : 0u;
}

vec3 SamplePointOnTriangle(const LightTriangle tri, inout uint seed, out float pdfA)
{
	const float u = RandomFloat(seed);
	const float v = RandomFloat(seed);
	const float su = sqrt(u);
	const float b0 = 1.0 - su;
	const float b1 = v * su;
	const float b2 = 1.0 - b0 - b1;

	pdfA = 1.0 / max(Light.TotalArea, 1e-8);
	return tri.P0.xyz * b0 + tri.P1.xyz * b1 + tri.P2.xyz * b2;
}

bool IsOccluded(const vec3 origin, const vec3 dir, const float tMax)
{
	Shadow.Hit = 1u;
	traceRayEXT(
		Scene,
		gl_RayFlagsOpaqueEXT | gl_RayFlagsTerminateOnFirstHitEXT | gl_RayFlagsSkipClosestHitShaderEXT,
		0xff,
		0 /*sbtRecordOffset*/, 0 /*sbtRecordStride*/, 1 /*missIndex*/,
		origin, 0.001, dir, tMax, 1 /*payload*/);
	return Shadow.Hit != 0u;
}

vec3 EstimateDirect(const vec3 x, const vec3 n, const vec3 wo, const Material m, inout uint seed)
{
	vec3 Ld = vec3(0.0);

	// --- Area light NEE (triangle lights) ---
	if (Light.Count > 0u && Light.TotalArea > 0.0)
	{
		const uint lightIdx = SampleLightIndex(seed);
		const LightTriangle tri = LightTriangles[lightIdx];
		const vec3 lightNormal = normalize(tri.N_Area.xyz);
		const vec3 Le = tri.Emission.xyz;

		float pdfA;
		const vec3 pLight = SamplePointOnTriangle(tri, seed, pdfA);

		vec3 wi = pLight - x;
		const float dist2 = dot(wi, wi);
		const float dist = sqrt(dist2);
		wi /= max(dist, 1e-8);

		const float cosSurface = max(dot(n, wi), 0.0);
		const float cosLight = abs(dot(lightNormal, -wi));
		if (cosSurface > 0.0 && cosLight > 0.0)
		{
			const vec3 shadowOrigin = x + n * 0.001;
			if (!IsOccluded(shadowOrigin, wi, dist - 0.002))
			{
				const float pdfW = pdfA * dist2 / max(cosLight, 1e-8);
				const vec3 f = EvaluateBSDF(m, wi, wo, n);
				const float pdfBSDF = PdfBSDF(m, wi, wo, n);
				const float misWeight = Camera.EnableMis ? PowerHeuristic(pdfW, pdfBSDF) : 1.0;
				Ld += Le * f * cosSurface * misWeight / max(pdfW, 1e-8);
			}
		}
	}

	// --- Environment NEE (analytic sky) ---
	if (Camera.HasSky)
	{
		float pdfEnv;
		const vec3 wi = SampleEnvironmentCosineHemisphere(n, seed, pdfEnv);
		if (pdfEnv > 0.0)
		{
			const vec3 shadowOrigin = x + n * 0.001;
			// Large tMax: treat as "to infinity".
			if (!IsOccluded(shadowOrigin, wi, 10000.0))
			{
				const vec3 LeEnv = EvaluateEnvironmentRadiance(wi);
				const float cosSurface = max(dot(n, wi), 0.0);
				const vec3 f = EvaluateBSDF(m, wi, wo, n);
				const float pdfBSDF = PdfBSDF(m, wi, wo, n);
				const float misWeight = Camera.EnableMis ? PowerHeuristic(pdfEnv, pdfBSDF) : 1.0;
				Ld += LeEnv * f * cosSurface * misWeight / max(pdfEnv, 1e-8);
			}
		}
	}

	return Ld;
}
