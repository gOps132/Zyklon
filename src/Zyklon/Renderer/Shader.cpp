#include <zyklon_pch.h>

#include "Shader.h"

#include "Renderer.h"
#include <Zyklon/Platform/OpenGL/OpenGLShader.h>

namespace Zyklon {

Shader *Shader::create(const std::filesystem::path &p_filepath)
{
	switch (Renderer::getAPI()) {
	case RendererAPI::API::None:
		ZYKLON_CORE_ASSERT(false, "No Shader is supported!");
		return nullptr;
	case RendererAPI::API::OpenGL: {
		OpenGLShader *shader = new OpenGLShader(p_filepath);
		if (!shader->isValid()) {
			// never hand out a half initialized shader, callers would render
			// with a broken program
			ZYKLON_CORE_ERROR("Shader '{0}' failed to load!",
							  p_filepath.string());
			delete shader;
			return nullptr;
		}
		return shader;
	}
	}
	ZYKLON_CORE_ASSERT(false, "Unknown Shader!");
	return nullptr;
}

ShaderProgramSource Shader::parseShader(const std::string &p_filepath)
{
	enum class ShaderType { NONE = -1, VERTEX = 0, FRAGMENT = 1 };

	ShaderProgramSource source;

	std::ifstream stream(p_filepath); // opens the file
	if (!stream.is_open()) {
		ZYKLON_CORE_ERROR("Shader file '{0}' could not be opened!", p_filepath);
		return source;
	}

	std::string line;
	std::stringstream ss[2];
	ShaderType type = ShaderType::NONE;
	bool has_vertex = false;
	bool has_fragment = false;

	while (std::getline(stream, line)) {
		if (line.find("#shader") != std::string::npos) {
			if (line.find("vertex") != std::string::npos) {
				type = ShaderType::VERTEX;
				has_vertex = true;
			}
			else if (line.find("fragment") != std::string::npos) {
				type = ShaderType::FRAGMENT;
				has_fragment = true;
			}
			else {
				ZYKLON_CORE_WARN("Unknown shader stage in '{0}': {1}",
								 p_filepath, line);
				type = ShaderType::NONE;
			}
		}
		else if (type != ShaderType::NONE) {
			// only append once a stage marker has been found, otherwise this
			// writes out of bounds (ss[-1]) and corrupts the shader source
			ss[(int)type] << line << '\n';
		}
		// anything before the first "#shader" marker (comments, blank lines,
		// ...) is not part of a stage and is skipped
	}

	if (!has_vertex || !has_fragment) {
		ZYKLON_CORE_ERROR("Shader file '{0}' is missing a '{1}' stage!",
						  p_filepath, has_vertex ? "fragment" : "vertex");
	}

	source.vertexSource = ss[0].str();
	source.fragmentSource = ss[1].str();
	return source;
}

} // namespace Zyklon
