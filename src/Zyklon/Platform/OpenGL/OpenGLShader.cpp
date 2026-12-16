#include <zyklon_pch.h>
#include <Zyklon/Core/Core.h>

#include <Zyklon/Renderer/Renderer.h>
#include <Zyklon/Renderer/Shader.h>

#include <glad/glad.h>

#include <glm/gtc/type_ptr.hpp>

#include "OpenGLErrorManager.h"
#include "OpenGLShader.h"

namespace Zyklon {
const std::string &OpenGLShader::getName() const { return m_name; }

void OpenGLShader::setUniform1i(const std::string &name, const int value)
{
	GLCall(glUseProgram(m_renderer_id));
	GLint location = glGetUniformLocation(m_renderer_id, name.c_str());
	if (location != -1)
		GLCall(glUniform1i(location, value));
}

void OpenGLShader::setUniform1f(const std::string &name, const float value)
{
	GLCall(glUseProgram(m_renderer_id));
	GLint location = glGetUniformLocation(m_renderer_id, name.c_str());
	if (location != -1)
		GLCall(glUniform1f(location, value));
}

void OpenGLShader::setUniform2f(const std::string &name, const float v0,
								const float v1)
{
	GLCall(glUseProgram(m_renderer_id));
	GLint location = glGetUniformLocation(m_renderer_id, name.c_str());
	if (location != -1)
		GLCall(glUniform2f(location, v0, v1));
}

void OpenGLShader::setUniform3fv(const std::string &name,
								 const glm::vec3 &buffer)
{
	GLCall(glUseProgram(m_renderer_id));
	GLint location = glGetUniformLocation(m_renderer_id, name.c_str());
	if (location != -1)
		GLCall(glUniform3f(location, buffer.x, buffer.y, buffer.z));
}

void OpenGLShader::setUniform4fv(const std::string &name,
								 const glm::vec4 &buffer)
{
	GLCall(glUseProgram(m_renderer_id));
	GLint location = glGetUniformLocation(m_renderer_id, name.c_str());
	if (location != -1)
		GLCall(glUniform4f(location, buffer.x, buffer.y, buffer.z, buffer.w));
}

void OpenGLShader::setUniformMatrix3fv(const std::string &name,
									   const glm::mat3 &buffer)
{
	GLCall(glUseProgram(m_renderer_id));
	GLint location = glGetUniformLocation(m_renderer_id, name.c_str());
	if (location != -1)
		GLCall(
			glUniformMatrix3fv(location, 1, GL_FALSE, glm::value_ptr(buffer)));
}

void OpenGLShader::setUniformMatrix4fv(const std::string &name,
									   const glm::mat4 &buffer)
{
	GLCall(glUseProgram(m_renderer_id));
	GLint location = glGetUniformLocation(m_renderer_id, name.c_str());
	if (location != -1)
		GLCall(
			glUniformMatrix4fv(location, 1, GL_FALSE, glm::value_ptr(buffer)));
}

OpenGLShader::OpenGLShader(const std::filesystem::path &p_filepath)
	: m_name(p_filepath.stem().string())
{
	ZYKLON_CORE_INFO("Loading shader: {0}", p_filepath.c_str());
	m_shader_source = parseShader(p_filepath);

	// an empty stage compiles and links without any error, which would give
	// us a program without attributes or uniforms -> broken (corrupted)
	// rendering instead of a clear error message
	if (m_shader_source.vertexSource.empty() ||
		m_shader_source.fragmentSource.empty()) {
		ZYKLON_CORE_ERROR("Shader '{0}' has no {1} source, aborting load!",
						  p_filepath.string(),
						  m_shader_source.vertexSource.empty() ? "vertex"
															   : "fragment");
		m_is_valid = false;
		return;
	}

	// create an empty vertex shader handle
	unsigned int vertexShader = glCreateShader(GL_VERTEX_SHADER);

	// Send the vertex shader source code to GL
	// Note that std::string's .c_str is NULL character terminated.
	const char *source = m_shader_source.vertexSource.c_str();
	GLCall(glShaderSource(vertexShader, 1, &source, 0));

	// Compile the vertex shader
	GLCall(glCompileShader(vertexShader));

	int isCompiled = 0;
	GLCall(glGetShaderiv(vertexShader, GL_COMPILE_STATUS, &isCompiled));
	if (isCompiled == GL_FALSE) {
		int maxLength = 0;
		GLCall(glGetShaderiv(vertexShader, GL_INFO_LOG_LENGTH, &maxLength));

		// The maxLength includes the NULL character
		std::vector<char> infoLog(maxLength);
		GLCall(glGetShaderInfoLog(vertexShader, maxLength, &maxLength,
								  &infoLog[0]));

		// We don't need the shader anymore.
		GLCall(glDeleteShader(vertexShader));

		ZYKLON_CORE_ERROR("{0}", infoLog.data());
		ZYKLON_CORE_ASSERT(false, "Vertex Shader Compilation Error")

		m_is_valid = false;
		return;
	}

	// create an empty fragment shader handle
	unsigned int fragmentShader = glCreateShader(GL_FRAGMENT_SHADER);

	// Send the fragment shader source code to GL
	// Note that std::string's .c_str is NULL character terminated.
	source = m_shader_source.fragmentSource.c_str();
	GLCall(glShaderSource(fragmentShader, 1, &source, 0));

	// Compile the fragment shader
	GLCall(glCompileShader(fragmentShader));

	GLCall(glGetShaderiv(fragmentShader, GL_COMPILE_STATUS, &isCompiled));
	if (isCompiled == GL_FALSE) {
		int maxLength = 0;
		GLCall(glGetShaderiv(fragmentShader, GL_INFO_LOG_LENGTH, &maxLength));

		// The maxLength includes the NULL character
		std::vector<char> infoLog(maxLength);
		GLCall(glGetShaderInfoLog(fragmentShader, maxLength, &maxLength,
								  &infoLog[0]));

		// We don't need the shader anymore.
		GLCall(glDeleteShader(fragmentShader));
		// Either of them. Don't leak shaders.
		GLCall(glDeleteShader(vertexShader));

		ZYKLON_CORE_ERROR("{0}", infoLog.data());
		ZYKLON_CORE_ASSERT(false, "Fragment Shader Compilation Error")

		m_is_valid = false;
		return;
	}

	// Vertex and fragment shaders are successfully compiled.
	// Now time to link them together into a program.
	// get a program object.
	m_renderer_id = glCreateProgram();

	// Attach our shaders to our program
	GLCall(glAttachShader(m_renderer_id, vertexShader));
	GLCall(glAttachShader(m_renderer_id, fragmentShader));

	// Link our program
	GLCall(glLinkProgram(m_renderer_id));

	// Note the different functions here: glGetProgram* instead of glGetShader*.
	int isLinked = 0;
	GLCall(glGetProgramiv(m_renderer_id, GL_LINK_STATUS, (int *)&isLinked));
	if (isLinked == GL_FALSE) {
		int maxLength = 0;
		GLCall(glGetProgramiv(m_renderer_id, GL_INFO_LOG_LENGTH, &maxLength));

		// The maxLength includes the NULL character
		std::vector<char> infoLog(maxLength);
		GLCall(glGetProgramInfoLog(m_renderer_id, maxLength, &maxLength,
								   &infoLog[0]));

		// We don't need the program anymore.
		GLCall(glDeleteProgram(m_renderer_id));
		m_renderer_id = 0;
		// Don't leak shaders either.
		GLCall(glDeleteShader(vertexShader));
		GLCall(glDeleteShader(fragmentShader));

		ZYKLON_CORE_ERROR("{0}", infoLog.data());
		ZYKLON_CORE_ASSERT(false, "Shader Compilation Error")

		m_is_valid = false;
		return;
	}

	// Always detach shaders after a successful link.
	GLCall(glDetachShader(m_renderer_id, vertexShader));
	GLCall(glDetachShader(m_renderer_id, fragmentShader));
}

OpenGLShader::~OpenGLShader()
{
	if (m_renderer_id)
		GLCall(glDeleteProgram(m_renderer_id));
}

void OpenGLShader::bind() { GLCall(glUseProgram(m_renderer_id)); }

void OpenGLShader::unbind() { GLCall(glUseProgram(0)); }

} // namespace Zyklon
