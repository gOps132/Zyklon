#ifndef __ERRORMANAGER_H__
#define __ERRORMANAGER_H__

#include <zyklon_pch.h>
#include <Zyklon/Core/Core.h>

#ifdef zyklon_ENABLE_ASSERTS
#define GLCall(x)                                                              \
	do {                                                                       \
		GLClearError();                                                        \
		x;                                                                     \
		ZYKLON_CORE_ASSERT(GLLogCall(#x, __FILE__, __LINE__), "GLCALL FAILED!"); \
	} while (false)
#else
#define GLCall(x) x
#endif

void GLClearError();

bool GLLogCall(const char *p_function, const char *p_file, int p_line);

#endif // __ERRORMANAGER_H__
