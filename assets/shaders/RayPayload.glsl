
struct ShadowPayload
{
	uint Hit;
	uint _Pad0;
	uint _Pad1;
	uint _Pad2;
};

struct RayPayload
{
	vec4 Albedo;
	vec4 NormalAndMat;       // xyz = shading normal, w = material model as float
	vec4 ScatterDirection;   // xyz = scatter direction, w unused
	vec4 BsdfF;              // rgb = BSDF value for sampled direction, a = isDelta(0/1)
	vec4 BsdfParams;         // x = roughness, y = ior, z = metallic, w = transmission
	float Distance;
	float pdf;
	uint Exit;
	uint RandomSeed;
};
