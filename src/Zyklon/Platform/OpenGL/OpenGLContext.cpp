#include <zyklon_pch.h>

#include <Zyklon/zyklon_exports.h>
#include <Zyklon/Core/Core.h>

#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include "OpenGLContext.h"

namespace Zyklon {

OpenGLContext::OpenGLContext(GLFWwindow *p_glfw_window)
	: m_window_handler(p_glfw_window)
{
	ZYKLON_CORE_ASSERT(m_window_handler, "m_window_handler is null");
}

static const char *glString(GLenum p_name)
{
	const GLubyte *gl_str = glGetString(p_name);
	return gl_str ? reinterpret_cast<const char *>(gl_str) : "Unknown";
}

void OpenGLContext::init()
{
	glfwMakeContextCurrent(m_window_handler);
	int status = gladLoadGLLoader((GLADloadproc)glfwGetProcAddress);
	ZYKLON_CORE_ASSERT(status, "failed to initialize glad");

	ZYKLON_CORE_WARN("OPENGL INFO:");
	ZYKLON_CORE_WARN("  VENDOR: {0}", glString(GL_VENDOR));
	ZYKLON_CORE_WARN("  RENDERER: {0}", glString(GL_RENDERER));
	ZYKLON_CORE_WARN("  VERSION: {0}", glString(GL_VERSION));

	glEnable(GL_DEPTH_TEST);
}

void OpenGLContext::swapBuffers() { glfwSwapBuffers(m_window_handler); }

} // namespace Zyklon