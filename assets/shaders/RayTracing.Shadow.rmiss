#version 460
#extension GL_GOOGLE_include_directive : require
#extension GL_EXT_ray_tracing : require

#include "RayPayload.glsl"

layout(location = 1) rayPayloadInEXT ShadowPayload Shadow;

void main()
{
	// Miss -> not occluded
	Shadow.Hit = 0u;
}
