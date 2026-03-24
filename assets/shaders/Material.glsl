const uint MaterialLambertian = 0;
const uint MaterialMetallic = 1;
const uint MaterialDielectric = 2;
const uint MaterialIsotropic = 3;
const uint MaterialDiffuseLight = 4;

struct Material
{
	vec4 Diffuse;
	int DiffuseTextureId;
	float Roughness;
	float Metallic;
	float Transmission;
	float RefractionIndex;
	uint MaterialModel;
	uvec2 _Pad;
};
