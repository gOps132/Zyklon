#include <Zyklon/Core/GameObject.h>
#include <Zyklon/Core/LayerStack.h>
#include <Zyklon/Core/SceneManager.h>
#include <Zyklon/Platform/OpenGL/OpenGLErrorManager.h>
#include <Zyklon/Platform/OpenGL/OpenGLTexture.h>
#include <Zyklon/Platform/OpenGL/OpenGLShader.h>
#include <Zyklon/Renderer/ShaderLibrary.h>
#include <Zyklon/Renderer/Camera/OrthographicCamera.h>

using namespace Zyklon;

// Keep checks active when Release defines NDEBUG.
#define CHECK(expr) do { if (!(expr)) { std::cerr << #expr << '\n'; return 1; } } while (false)

struct Object : GameObject {
	bool dirty() const { return m_is_world_transformation_dirty; }
};

struct Overlay : Layer {
	int detached = 0;
	void onDetach() override { ++detached; }
};

static int checkTextures()
{
	// Record uploads through GLAD without opening a window.
	static GLint alignment = 8, filter = 0, internal = 0;
	static GLenum external = 0, type = 0;
	static int mips = 0, updates = 0;
	glad_glGenTextures = [](GLsizei, GLuint *id) { *id = 1; };
	glad_glDeleteTextures = [](GLsizei, const GLuint *) {};
	glad_glBindTexture = [](GLenum, GLuint) {};
	glad_glGetIntegerv = [](GLenum, GLint *result) { *result = alignment; };
	glad_glPixelStorei = [](GLenum, GLint value) { alignment = value; };
	glad_glGenerateMipmap = [](GLenum) { ++mips; };
	glad_glTexParameteri = [](GLenum, GLenum param, GLint value) {
		if (param == GL_TEXTURE_MIN_FILTER)
			filter = value;
	};
	glad_glTexImage2D = [](GLenum, GLint, GLint format, GLsizei, GLsizei,
						   GLint, GLenum, GLenum, const void *) {
		internal = alignment == 1 ? format : 0;
	};
	glad_glTexSubImage2D = [](GLenum, GLint, GLint, GLint, GLsizei, GLsizei,
							  GLenum format, GLenum dataType, const void *) {
		external = format;
		type = dataType;
		if (alignment == 1)
			++updates;
	};
	struct Case {
		ImageFormat format;
		GLint storage;
		GLenum channels, dataType;
		uint32_t bytes;
	};
	constexpr Case cases[] = {
		{ImageFormat::R8, GL_R8, GL_RED, GL_UNSIGNED_BYTE, 1},
		{ImageFormat::RG8, GL_RG8, GL_RG, GL_UNSIGNED_BYTE, 2},
		{ImageFormat::RGB8, GL_RGB8, GL_RGB, GL_UNSIGNED_BYTE, 3},
		{ImageFormat::RGBA8, GL_RGBA8, GL_RGBA, GL_UNSIGNED_BYTE, 4},
		{ImageFormat::RGBA32F, GL_RGBA32F, GL_RGBA, GL_FLOAT, 16},
	};
	for (auto c : cases) {
		for (bool enabled : {false, true}) {
			mips = updates = 0;
			OpenGLTexture2D texture(TextureSpecification{3, 2, c.format, enabled});
			CHECK(texture.isLoaded() && internal == c.storage && alignment == 8);
			CHECK(filter == (enabled ? GL_LINEAR_MIPMAP_LINEAR : GL_LINEAR));
			CHECK(mips == (enabled ? 1 : 0));
			float pixels[24]{};
			texture.setData(pixels, 6 * c.bytes);
			CHECK(updates == 1 && alignment == 8);
			CHECK(external == c.channels && type == c.dataType);
			CHECK(mips == (enabled ? 2 : 0));
		}
	}
	return 0;
}

int main()
{
	Log::init("Regression");
	Component component;
	component.setActive(false);
	CHECK(!component.isActive());
	component.setActive(true);
	CHECK(component.isActive());

	auto parent = std::make_shared<Object>();
	auto child = std::make_shared<Object>();
	child->setParent(parent);
	child->setLocalPosition({2, 0, 0});
	CHECK(child->getWorldTransformationMatrix()[3][0] == 2);
	CHECK(!child->dirty() && !parent->dirty());
	parent->setLocalPosition({5, 0, 0});
	CHECK(child->dirty());
	CHECK(child->getWorldTransformationMatrix()[3][0] == 7);
	CHECK(!child->dirty());

	SceneManager scenes;
	auto scene = std::make_shared<Scene>("TestMap");
	scenes.addScene(scene);
	CHECK(scenes.getScene("TESTMAP") == scene);
	scenes.loadScene("testmap");
	CHECK(scenes.getCurrentScene() == scene);
	CHECK(scenes.getCurrentSceneName() == "TestMap");
	scenes.saveScene("SaveSlot");
	CHECK(scenes.getScene("saveslot") == scene);
	scenes.removeScene("TeStMaP");
	CHECK(!scenes.getCurrentScene());
	CHECK(!scenes.getScene("testmap"));

	Overlay overlay;
	LayerStack layers;
	layers.pop_overlay(&overlay);
	layers.pushOverlay(&overlay);
	layers.pop_overlay(&overlay);
	layers.pop_overlay(&overlay);
	CHECK(overlay.detached == 1);

	OrthographicCamera ortho(-2, 2, -1, 1);
	Camera &camera = ortho;
	camera.recalculatePerspectiveMatrix(1, 1, 0.1f, 100);
	CHECK(camera.getProjectionMatrix() == glm::ortho(-2.f, 2.f, -1.f, 1.f, -1.f, 1.f));

	// No context: failures must return before calling any GL entry point.
	OpenGLTexture2D missing(std::filesystem::path("missing-regression-image.png"));
	CHECK(!missing.isLoaded() && missing.getRendererID() == 0);
	CHECK(missing.getWidth() == 0 && missing.getHeight() == 0);
	OpenGLTexture2D invalid(TextureSpecification{1, 1, ImageFormat::None});
	CHECK(!invalid.isLoaded());
	CHECK(checkTextures() == 0);

	// Missing source stops before compilation, but still exercises naming.
	auto shader = std::make_shared<OpenGLShader>("missing/test.lit.shader");
	CHECK(!shader->isValid() && shader->getName() == "test.lit");
	auto &library = ShaderLibrary::getInstance();
	library.add(shader);
	CHECK(library.get("test.lit") == shader && !library.exists(""));

	static int queries = 0;
	glad_glGetError = []() -> GLenum { ++queries; return GL_NO_ERROR; };
	int calls = 0;
	if (false)
		GLCall(++calls);
	CHECK(calls == 0 && queries == 0);
	GLCall(++calls);
	CHECK(calls == 1);
#ifdef zyklon_ENABLE_ASSERTS
	CHECK(queries == 2);
#else
	CHECK(queries == 0);
#endif
	glad_glGetError = []() -> GLenum { return GL_INVALID_ENUM; };
	CHECK(!GLLogCall("test", __FILE__, __LINE__));
	return 0;
}
