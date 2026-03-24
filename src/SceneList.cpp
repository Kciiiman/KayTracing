#include "SceneList.hpp"
#include "Core/Material.hpp"
#include "Core/Model.hpp"
#include "Core/Texture.hpp"

#include "glm/gtc/matrix_transform.hpp"

#include <functional>
#include <random>

namespace
{
	void addRayTracingInOneWeekendCommonScene(std::vector<Model>& models, const bool& isProc, std::function<float ()>& random)
	{
		// Common models from the final scene from Ray Tracing In One Weekend book. Only the three central spheres are missing.
		// Calls to random() are always explicit and non-inlined to avoid C++ undefined evaluation order of function arguments,
		// this guarantees consistent and reproducible behaviour across different platforms and compilers.

		models.push_back(Model::createSphere(glm::vec3(0, -1000, 0), 1000, Material::Lambertian(glm::vec3(0.5f, 0.5f, 0.5f)), isProc));

		for (int i = -11; i < 11; ++i)
		{
			for (int j = -11; j < 11; ++j)
			{
				const float chooseMat = random();
				const float center_y = static_cast<float>(j) + 0.9f * random();
				const float center_x = static_cast<float>(i) + 0.9f * random();
				const glm::vec3 center(center_x, 0.2f, center_y);

				if (glm::length(center - glm::vec3(4, 0.2f, 0)) > 0.9f)
				{
					if (chooseMat < 0.8f) // Diffuse
					{
						const float b = random() * random();
						const float g = random() * random();
						const float r = random() * random();

						models.push_back(Model::createSphere(center, 0.2f, Material::Lambertian(glm::vec3(r, g, b)), isProc));
					}
					else if (chooseMat < 0.95f) // Metal
					{
						const float roughness = 0.5f * random();
						const float b = 0.5f * (1 + random());
						const float g = 0.5f * (1 + random());
						const float r = 0.5f * (1 + random());

						models.push_back(Model::createSphere(center, 0.2f, Material::Specular(glm::vec3(r, g, b), roughness), isProc));
					}
					else // Glass
					{
						models.push_back(Model::createSphere(center, 0.2f, Material::Dielectric(1.5f), isProc));
					}
				}
			}
		}
	}

}

const std::vector<std::pair<std::string, std::function<SceneAssets (SceneList::CameraInitialState&)>>> SceneList::AllScenes =
{
	{"Cube And Spheres", CubeAndSpheres},
	{"Ray Tracing In One Weekend", RayTracingInOneWeekend},
	{"Planets In One Weekend", PlanetsInOneWeekend},
	{"Lucy In One Weekend", LucyInOneWeekend},
	{"Cornell Box", CornellBox},
	{"Cornell Box & Lucy", CornellBoxLucy},
	{"Test Scene", TestScene}
};

SceneAssets SceneList::CubeAndSpheres(CameraInitialState& camera)
{
	// Basic test scene.
	
	camera.ModelView = glm::translate(glm::mat4(1), glm::vec3(0, 0, -2));
	camera.FieldOfView = 90;
	camera.Aperture = 0.05f;
	camera.FocusDistance = 2.0f;
	camera.ControlSpeed = 2.0f;
	camera.GammaCorrection = false;
	camera.HasSky = true;

	std::vector<Model> models;
	std::vector<Texture> textures;

	models.push_back(Model::loadModel("../assets/models/cube_multi.obj"));
	models.push_back(Model::createSphere(glm::vec3(1, 0, 0), 0.5, Material::Specular(glm::vec3(0.7f, 0.5f, 0.8f), 0.2f), true));
	models.push_back(Model::createSphere(glm::vec3(-1, 0, 0), 0.5, Material::Dielectric(1.5f), true));
	models.push_back(Model::createSphere(glm::vec3(0, 1, 0), 0.5, Material::Lambertian(glm::vec3(1.0f), 0), true));

	textures.push_back(Texture::loadTexture("../assets/textures/land_ocean_ice_cloud_2048.png", Vulkan::SamplerConfig()));

	return std::forward_as_tuple(std::move(models), std::move(textures));
}

SceneAssets SceneList::RayTracingInOneWeekend(CameraInitialState& camera)
{
	// Final scene from Ray Tracing In One Weekend book.
	
	camera.ModelView = glm::lookAt(glm::vec3(13, 2, 3), glm::vec3(0, 0, 0), glm::vec3(0, 1, 0));
	camera.FieldOfView = 20;
	camera.Aperture = 0.1f;
	camera.FocusDistance = 10.0f;
	camera.ControlSpeed = 5.0f;
	camera.GammaCorrection = true;
	camera.HasSky = true;

	const bool isProc = true;

	std::mt19937 engine(42);
	std::function<float ()> random = std::bind(std::uniform_real_distribution<float>(), engine);

	std::vector<Model> models;

	addRayTracingInOneWeekendCommonScene(models, isProc, random);

	models.push_back(Model::createSphere(glm::vec3(0, 1, 0), 1.0f, Material::Dielectric(1.5f), isProc));
	models.push_back(Model::createSphere(glm::vec3(-4, 1, 0), 1.0f, Material::Lambertian(glm::vec3(0.4f, 0.2f, 0.1f)), isProc));
	models.push_back(Model::createSphere(glm::vec3(4, 1, 0), 1.0f, Material::Specular(glm::vec3(0.7f, 0.6f, 0.5f), 0.0f), isProc));

	return std::forward_as_tuple(std::move(models), std::vector<Texture>());
}

SceneAssets SceneList::PlanetsInOneWeekend(CameraInitialState& camera)
{
	// Same as RayTracingInOneWeekend but using textures.
	
	camera.ModelView = glm::lookAt(glm::vec3(13, 2, 3), glm::vec3(0, 0, 0), glm::vec3(0, 1, 0));
	camera.FieldOfView = 20;
	camera.Aperture = 0.1f;
	camera.FocusDistance = 10.0f;
	camera.ControlSpeed = 5.0f;
	camera.GammaCorrection = true;
	camera.HasSky = true;

	const bool isProc = true;

	std::mt19937 engine(42);
	std::function<float()> random = std::bind(std::uniform_real_distribution<float>(), engine);

	std::vector<Model> models;
	std::vector<Texture> textures;

	addRayTracingInOneWeekendCommonScene(models, isProc, random);

	models.push_back(Model::createSphere(glm::vec3(0, 1, 0), 1.0f, Material::Specular(glm::vec3(1.0f), 0.1f, 2), isProc));
	models.push_back(Model::createSphere(glm::vec3(-4, 1, 0), 1.0f, Material::Lambertian(glm::vec3(1.0f), 0), isProc));
	models.push_back(Model::createSphere(glm::vec3(4, 1, 0), 1.0f, Material::Specular(glm::vec3(1.0f), 0.0f, 1), isProc));

	textures.push_back(Texture::loadTexture("../assets/textures/2k_mars.jpg", Vulkan::SamplerConfig()));
	textures.push_back(Texture::loadTexture("../assets/textures/2k_moon.jpg", Vulkan::SamplerConfig()));
	textures.push_back(Texture::loadTexture("../assets/textures/land_ocean_ice_cloud_2048.png", Vulkan::SamplerConfig()));

	return std::forward_as_tuple(std::move(models), std::move(textures));
}

SceneAssets SceneList::LucyInOneWeekend(CameraInitialState& camera)
{
	// Same as RayTracingInOneWeekend but using the Lucy 3D model.
	
	camera.ModelView = glm::lookAt(glm::vec3(13, 2, 3), glm::vec3(0, 1.0, 0), glm::vec3(0, 1, 0));
	camera.FieldOfView = 20;
	camera.Aperture = 0.05f;
	camera.FocusDistance = 10.0f;
	camera.ControlSpeed = 5.0f;
	camera.GammaCorrection = true;
	camera.HasSky = true;

	const bool isProc = true;

	std::mt19937 engine(42);
	std::function<float()> random = std::bind(std::uniform_real_distribution<float>(), engine);

	std::vector<Model> models;
	
	addRayTracingInOneWeekendCommonScene(models, isProc, random);

	auto lucy0 = Model::loadModel("../assets/models/lucy.obj");
	auto lucy1 = lucy0;
	auto lucy2 = lucy0;

	const auto i = glm::mat4(1);
	const float scaleFactor = 0.0035f;

	lucy0.transform(
		glm::rotate(
			glm::scale(
				glm::translate(i, glm::vec3(0, -0.08f, 0)), 
				glm::vec3(scaleFactor)),
			glm::radians(90.0f), glm::vec3(0, 1, 0)));

	lucy1.transform(
		glm::rotate(
			glm::scale(
				glm::translate(i, glm::vec3(-4, -0.08f, 0)),
				glm::vec3(scaleFactor)),
			glm::radians(90.0f), glm::vec3(0, 1, 0)));

	lucy2.transform(
		glm::rotate(
			glm::scale(
				glm::translate(i, glm::vec3(4, -0.08f, 0)),
				glm::vec3(scaleFactor)),
			glm::radians(90.0f), glm::vec3(0, 1, 0)));

	lucy0.setMaterial(Material::Dielectric(1.5f));
	lucy1.setMaterial(Material::Lambertian(glm::vec3(0.4f, 0.2f, 0.1f)));
	lucy2.setMaterial(Material::Specular(glm::vec3(0.7f, 0.6f, 0.5f), 0.05f));

	models.push_back(std::move(lucy0));
	models.push_back(std::move(lucy1));
	models.push_back(std::move(lucy2));

	return std::forward_as_tuple(std::move(models), std::vector<Texture>());
}

SceneAssets SceneList::CornellBox(CameraInitialState& camera)
{
	camera.ModelView = glm::lookAt(glm::vec3(278, 278, 800), glm::vec3(278, 278, 0), glm::vec3(0, 1, 0));
	camera.FieldOfView = 40;
	camera.Aperture = 0.0f;
	camera.FocusDistance = 10.0f;
	camera.ControlSpeed = 500.0f;
	camera.GammaCorrection = true;
	camera.HasSky = false;

	const auto i = glm::mat4(1);
	const auto white = Material::Lambertian(glm::vec3(0.73f, 0.73f, 0.73f));

	auto box0 = Model::createBox(glm::vec3(0, 0, -165), glm::vec3(165, 165, 0), white);
	auto box1 = Model::createBox(glm::vec3(0, 0, -165), glm::vec3(165, 330, 0), white);

	box0.transform(glm::rotate(glm::translate(i, glm::vec3(555 - 130 - 165, 0, -65)), glm::radians(-18.0f), glm::vec3(0, 1, 0)));
	box1.transform(glm::rotate(glm::translate(i, glm::vec3(555 - 265 - 165, 0, -295)), glm::radians(15.0f), glm::vec3(0, 1, 0)));

	std::vector<Model> models;
	models.push_back(Model::createCornellBox(555));
	models.push_back(box0);
	models.push_back(box1);

	return std::make_tuple(std::move(models), std::vector<Texture>());
}

SceneAssets SceneList::CornellBoxLucy(CameraInitialState& camera)
{
	camera.ModelView = glm::lookAt(glm::vec3(278, 278, 800), glm::vec3(278, 278, 0), glm::vec3(0, 1, 0));
	camera.FieldOfView = 40;
	camera.Aperture = 0.0f;
	camera.FocusDistance = 10.0f;
	camera.ControlSpeed = 500.0f;
	camera.GammaCorrection = true;
	camera.HasSky = false;

	const auto i = glm::mat4(1);
	const auto sphere = Model::createSphere(glm::vec3(555 - 130, 165.0f, -165.0f / 2 - 65), 80.0f, Material::Dielectric(1.5f), true);
	auto lucy0 = Model::loadModel("../assets/models/lucy.obj");

	lucy0.transform(
		glm::rotate(
			glm::scale(
				translate(i, glm::vec3(555 - 300 - 165/2, -9, -295 - 165/2)),
				glm::vec3(0.6f)),
			glm::radians(75.0f), glm::vec3(0, 1, 0)));

	std::vector<Model> models;
	models.push_back(Model::createCornellBox(555));
	models.push_back(sphere);
	models.push_back(lucy0);

	return std::forward_as_tuple(std::move(models), std::vector<Texture>());
}

SceneAssets SceneList::TestScene(CameraInitialState& camera)
{
	// Final scene from Ray Tracing In One Weekend book.
	
	camera.ModelView = glm::lookAt(glm::vec3(13, 2, 3), glm::vec3(0, 0, 0), glm::vec3(0, 1, 0));
	camera.FieldOfView = 20;
	camera.Aperture = 0.0f;
	camera.FocusDistance = 10.0f;
	camera.ControlSpeed = 5.0f;
	camera.GammaCorrection = true;
	camera.HasSky = false;

	const bool isProc = true;

	std::mt19937 engine(42);
	std::function<float ()> random = std::bind(std::uniform_real_distribution<float>(), engine);

	std::vector<Model> models;

	models.push_back(Model::createSphere(glm::vec3(0, -1000, 0), 1000, Material::Lambertian(glm::vec3(0.5f, 0.5f, 0.5f)), isProc));

	// Add an emissive area light so the Direct Light (NEE) debug view has something to sample.
	// Note: use a non-procedural model (triangles) so it is included in the light triangle list.
	models.push_back(Model::createBox(
		glm::vec3(-2.5f, 6.0f, 1.0f),
		glm::vec3(2.5f, 6.2f, 6.0f),
		Material::DiffuseLight(glm::vec3(15.0f))));

    // 1. Albedo / base color variation
    models.push_back(Model::createSphere(glm::vec3(-6, 1, 0), 1.0f,
        Material::PBR(glm::vec3(1.0f, 0.0f, 0.0f), 0.5f, 0.0f, 0.0f), isProc)); // red diffuse
    models.push_back(Model::createSphere(glm::vec3(-4, 1, 0), 1.0f,
        Material::PBR(glm::vec3(0.0f, 1.0f, 0.0f), 0.5f, 0.0f, 0.0f), isProc)); // green diffuse
    models.push_back(Model::createSphere(glm::vec3(-2, 1, 0), 1.0f,
        Material::PBR(glm::vec3(0.0f, 0.0f, 1.0f), 0.5f, 0.0f, 0.0f), isProc)); // blue diffuse

    // 2. Roughness variation
    for (int i = 0; i <= 5; i++)
    {
        float roughness = i * 0.2f;
        models.push_back(Model::createSphere(glm::vec3(-6 + i*2, 1, 4), 1.0f,
            Material::PBR(glm::vec3(0.8f, 0.7f, 0.6f), roughness, 1.0f, 0.0f), isProc)); // metallic varying roughness
    }

    // 3. Transmission / IOR variation (dielectric)
    models.push_back(Model::createSphere(glm::vec3(-6, 1, 8), 1.0f,
        Material::PBR(glm::vec3(1.0f), 0.0f, 0.0f, 1.0f, 1.3f), isProc)); // glass, eta=1.3
    models.push_back(Model::createSphere(glm::vec3(-4, 1, 8), 1.0f,
        Material::PBR(glm::vec3(1.0f), 0.0f, 0.0f, 1.0f, 1.5f), isProc)); // glass, eta=1.5
    models.push_back(Model::createSphere(glm::vec3(-2, 1, 8), 1.0f,
        Material::PBR(glm::vec3(1.0f), 0.0f, 0.0f, 1.0f, 1.8f), isProc)); // glass, eta=1.8

    // 4. Mixed metallic + transmission
    models.push_back(Model::createSphere(glm::vec3(0, 1, 12), 1.0f,
        Material::PBR(glm::vec3(0.9f, 0.6f, 0.2f), 0.1f, 1.0f, 0.5f), isProc)); // partially metallic & transmissive
    models.push_back(Model::createSphere(glm::vec3(2, 1, 12), 1.0f,
        Material::PBR(glm::vec3(0.2f, 0.6f, 0.9f), 0.5f, 0.5f, 0.5f), isProc)); // equal metal & transmission
    models.push_back(Model::createSphere(glm::vec3(4, 1, 12), 1.0f,
        Material::PBR(glm::vec3(0.6f, 0.9f, 0.3f), 0.8f, 0.0f, 1.0f), isProc)); // mostly transmissive

	return std::forward_as_tuple(std::move(models), std::vector<Texture>());
}
