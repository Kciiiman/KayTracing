#pragma once
#include "glm/glm.hpp"
#include <functional>
#include <string>
#include <tuple>
#include <vector>

#include "Core/Model.hpp"
#include "Core/Texture.hpp"

typedef std::tuple<std::vector<Model>, std::vector<Texture>> SceneAssets;

class SceneList 
{
public:

	struct CameraInitialState
	{
		glm::mat4 ModelView;
		float FieldOfView;
		float Aperture;
		float FocusDistance;
		float ControlSpeed;
		bool GammaCorrection;
		bool HasSky;
	};

	static SceneAssets CubeAndSpheres(CameraInitialState& camera);
	static SceneAssets RayTracingInOneWeekend(CameraInitialState& camera);
	static SceneAssets PlanetsInOneWeekend(CameraInitialState& camera);
	static SceneAssets LucyInOneWeekend(CameraInitialState& camera);
	static SceneAssets CornellBox(CameraInitialState& camera);
	static SceneAssets CornellBoxLucy(CameraInitialState& camera);
	static SceneAssets TestScene(CameraInitialState& camera);

	static const std::vector<std::pair<std::string, std::function<SceneAssets (CameraInitialState&)>>> AllScenes;
};
