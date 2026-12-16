#include <doctest/doctest.h>

#include <Zyklon/Components/Component.h>
#include <Zyklon/Core/GameObject.h>
#include <Zyklon/Core/Scene.h>
#include <Zyklon/Core/SceneManager.h>
#include <Zyklon/Renderer/Camera/OrthographicCamera.h>
#include <Zyklon/Renderer/Camera/PerspectiveCamera.h>
#include <Zyklon/Renderer/Shader.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include <filesystem>
#include <fstream>
#include <string>

using Zyklon::Component;
using Zyklon::createRef;
using Zyklon::OrthographicCamera;
using Zyklon::PerspectiveCamera;
using Zyklon::Scene;
using Zyklon::SceneManager;
using Zyklon::Shader;
using Zyklon::ShaderProgramSource;

namespace {

struct TickComponent : public Component {
	int ticks = 0;
	float accumulated_dt = 0.0f;

	void onUpdate(float dt) override
	{
		++ticks;
		accumulated_dt += dt;
	}
};

struct TempFile {
	std::filesystem::path path;

	explicit TempFile(const std::string &filename, const std::string &contents)
		: path(std::filesystem::temp_directory_path() / filename)
	{
		std::ofstream out(path);
		out << contents;
	}

	~TempFile()
	{
		std::error_code ec;
		std::filesystem::remove(path, ec);
	}
};

void checkVec3Near(const glm::vec3 &actual, const glm::vec3 &expected,
				   float eps = 1e-4f)
{
	CHECK(actual.x == doctest::Approx(expected.x).epsilon(eps));
	CHECK(actual.y == doctest::Approx(expected.y).epsilon(eps));
	CHECK(actual.z == doctest::Approx(expected.z).epsilon(eps));
}

void checkMat4Near(const glm::mat4 &actual, const glm::mat4 &expected,
				   float eps = 1e-4f)
{
	for (glm::length_t c = 0; c < 4; ++c) {
		for (glm::length_t r = 0; r < 4; ++r) {
			CHECK(actual[c][r] == doctest::Approx(expected[c][r]).epsilon(eps));
		}
	}
}

} // namespace

TEST_CASE("PerspectiveCamera projection, lookAt basis, and VP updates")
{
	const float fovy = glm::radians(60.0f);
	const float aspect = 16.0f / 9.0f;
	PerspectiveCamera camera(fovy, aspect, 0.1f, 100.0f);

	checkMat4Near(camera.getProjectionMatrix(),
				  glm::perspective(fovy, aspect, 0.1f, 100.0f));

	const glm::vec3 eye(0.0f, 3.0f, 4.0f);
	const glm::vec3 target(0.0f, 0.0f, 0.0f);
	camera.lookAt(eye, target, {0.0f, 1.0f, 0.0f});

	// Basis vectors are unit-length and mutually orthogonal.
	const glm::vec3 front = camera.getFront();
	const glm::vec3 up = camera.getUp();
	const glm::vec3 right = camera.getRight();
	CHECK(glm::length(front) == doctest::Approx(1.0f));
	CHECK(glm::length(up) == doctest::Approx(1.0f));
	CHECK(glm::length(right) == doctest::Approx(1.0f));
	CHECK(glm::dot(front, up) == doctest::Approx(0.0f).epsilon(1e-5));
	CHECK(glm::dot(front, right) == doctest::Approx(0.0f).epsilon(1e-5));
	CHECK(glm::dot(right, up) == doctest::Approx(0.0f).epsilon(1e-5));

	// Eye maps to view origin; target maps to (0, 0, -distance) in view space.
	const glm::mat4 &view = camera.getViewMatrix();
	checkVec3Near(glm::vec3(view * glm::vec4(eye, 1.0f)), {0.0f, 0.0f, 0.0f});
	checkVec3Near(glm::vec3(view * glm::vec4(target, 1.0f)),
				  {0.0f, 0.0f, -5.0f});
	checkMat4Near(camera.getViewProjectionMatrix(),
				  camera.getProjectionMatrix() * view);

	// Updating position and perspective recalculates VP consistently.
	camera.setPosition({0.0f, 0.0f, 10.0f});
	camera.update();
	camera.recalculatePerspectiveMatrix(glm::radians(45.0f), 1.0f, 0.5f, 50.0f);
	checkMat4Near(camera.getProjectionMatrix(),
				  glm::perspective(glm::radians(45.0f), 1.0f, 0.5f, 50.0f));
	checkMat4Near(camera.getViewProjectionMatrix(),
				  camera.getProjectionMatrix() * camera.getViewMatrix());
}

TEST_CASE("OrthographicCamera inverse transform and Shader::parseShader")
{
	SUBCASE("OrthographicCamera view matrix is inverse of translation and Z-rotation")
	{
		OrthographicCamera ortho(-2.0f, 2.0f, -1.0f, 1.0f);
		ortho.setPosition({2.0f, -3.0f, 0.0f});
		ortho.setRotation(glm::radians(90.0f));
		ortho.update();

		// Camera world position maps to view origin.
		const glm::vec4 origin_in_view =
			ortho.getViewMatrix() * glm::vec4(2.0f, -3.0f, 0.0f, 1.0f);
		checkVec3Near(glm::vec3(origin_in_view), {0.0f, 0.0f, 0.0f});

		// Point 1 unit along camera's rotated +X (world +Y) maps to view +X.
		const glm::vec4 rotated_x =
			ortho.getViewMatrix() * glm::vec4(2.0f, -2.0f, 0.0f, 1.0f);
		checkVec3Near(glm::vec3(rotated_x), {1.0f, 0.0f, 0.0f});

		checkMat4Near(ortho.getViewProjectionMatrix(),
					  ortho.getProjectionMatrix() * ortho.getViewMatrix());
	}

	SUBCASE("Shader::parseShader splits stages and ignores preamble without GL")
	{
		TempFile shader_file(
			"zyklon_unit_test_parse.shader",
			"// preamble comment ignored\n"
			"\n"
			"#shader vertex\n"
			"#version 330 core\n"
			"layout(location = 0) in vec3 aPos;\n"
			"#shader fragment\n"
			"#version 330 core\n"
			"out vec4 FragColor;\n");

		ShaderProgramSource parsed =
			Shader::parseShader(shader_file.path.string());
		CHECK(parsed.vertexSource ==
			  "#version 330 core\nlayout(location = 0) in vec3 aPos;\n");
		CHECK(parsed.fragmentSource ==
			  "#version 330 core\nout vec4 FragColor;\n");

		ShaderProgramSource missing =
			Shader::parseShader("nonexistent_unit_test_shader.shader");
		CHECK(missing.vertexSource.empty());
		CHECK(missing.fragmentSource.empty());
	}
}

TEST_CASE("Scene and SceneManager headless lifecycle and case-insensitive lookup")
{
	auto scene = createRef<Scene>("MainLevel");
	auto active_obj = scene->createGameObject("Active");
	auto paused_obj = scene->createGameObject("Paused");

	auto active_tick = active_obj->addComponent<TickComponent>();
	auto paused_tick = paused_obj->addComponent<TickComponent>();
	paused_tick->setActive(false);

	scene->update(0.25f);
	scene->update(0.5f);
	CHECK(active_tick->ticks == 2);
	CHECK(active_tick->accumulated_dt == doctest::Approx(0.75f));
	CHECK(paused_tick->ticks == 0);

	// SceneManager lookup is case-insensitive and clears current scene on removal.
	SceneManager manager;
	manager.addScene(scene);
	CHECK(manager.getScene("MAINLEVEL") == scene);
	CHECK(manager.getSceneByUUID(scene->getUUID()) == scene);

	manager.loadScene("mainlevel");
	CHECK(manager.getCurrentScene() == scene);
	CHECK(manager.getCurrentSceneName() == "MainLevel");

	scene->destroyGameObject(paused_obj);
	CHECK(scene->getGameObject(paused_obj->getUUID()) == nullptr);
	CHECK(scene->getGameObject(active_obj->getUUID()) == active_obj);

	manager.removeScene("mAiNlEvEl");
	CHECK(manager.getCurrentScene() == nullptr);
	CHECK(manager.getScene("mainlevel") == nullptr);
}
