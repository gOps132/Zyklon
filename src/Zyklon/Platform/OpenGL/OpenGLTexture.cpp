#include <zyklon_pch.h>

#include "OpenGLTexture.h"

#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>

namespace Zyklon {
namespace Utils {

static GLenum image_format_to_gl_format(ImageFormat p_format)
{
	switch (p_format) {
	case ImageFormat::R8:
		return GL_RED;
	case ImageFormat::RG8:
		return GL_RG;
	case ImageFormat::RGB8:
		return GL_RGB;
	case ImageFormat::RGBA8:
		return GL_RGBA;
	case ImageFormat::RGBA32F:
		return GL_RGBA;
	default:
		return GL_NONE;
	}
}

static GLenum image_format_to_internal_format(ImageFormat p_format)
{
	switch (p_format) {
	case ImageFormat::R8:
		return GL_R8;
	case ImageFormat::RG8:
		return GL_RG8;
	case ImageFormat::RGB8:
		return GL_RGB8;
	case ImageFormat::RGBA8:
		return GL_RGBA8;
	case ImageFormat::RGBA32F:
		return GL_RGBA32F;
	default:
		return GL_NONE;
	}
}
} // namespace Utils

OpenGLTexture2D::OpenGLTexture2D(const TextureSpecification &p_specification)
	: m_specification(p_specification), m_width(m_specification.width),
	  m_height(m_specification.height)
{
	initialize(nullptr);
}

void OpenGLTexture2D::initialize(const void *data)
{
	m_internal_format =
		Utils::image_format_to_internal_format(m_specification.format);
	m_data_format = Utils::image_format_to_gl_format(m_specification.format);
	if (!m_internal_format || !m_data_format || !m_width || !m_height)
		return;

	glGenTextures(1, &m_renderer_id);
	if (!m_renderer_id)
		return;
	glBindTexture(GL_TEXTURE_2D, m_renderer_id);
	GLint alignment;
	glGetIntegerv(GL_UNPACK_ALIGNMENT, &alignment);
	glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
	const GLenum type = m_internal_format == GL_RGBA32F ? GL_FLOAT : GL_UNSIGNED_BYTE;
	glTexImage2D(GL_TEXTURE_2D, 0, m_internal_format, m_width, m_height, 0,
				 m_data_format, type, data);
	glPixelStorei(GL_UNPACK_ALIGNMENT, alignment);

	const bool mips = m_specification.generate_mips;
	if (mips)
		glGenerateMipmap(GL_TEXTURE_2D);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER,
					mips ? GL_LINEAR_MIPMAP_LINEAR : GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
	m_isloaded = true;
}

OpenGLTexture2D::OpenGLTexture2D(const std::filesystem::path &p_filepath)
	: m_specification{0, 0, ImageFormat::None}, m_path(p_filepath.string())
{
	int width, height, channels;
	stbi_set_flip_vertically_on_load(1);
	std::unique_ptr<stbi_uc, decltype(&stbi_image_free)> data(
		stbi_load(m_path.c_str(), &width, &height, &channels, 0),
		stbi_image_free);
	if (!data || channels < 1 || channels > 4)
		return;

	constexpr ImageFormat formats[] = {ImageFormat::R8, ImageFormat::RG8,
									   ImageFormat::RGB8, ImageFormat::RGBA8};
	m_specification.width = m_width = width;
	m_specification.height = m_height = height;
	m_specification.format = formats[channels - 1];
	initialize(data.get());
}

OpenGLTexture2D::~OpenGLTexture2D()
{
	if (m_renderer_id)
		glDeleteTextures(1, &m_renderer_id);
}

void OpenGLTexture2D::setData(void *p_data, uint32_t p_size)
{
	if (!m_isloaded || !p_data)
		return;

	uint32_t bpp;
	switch (m_internal_format) {
	case GL_R8: bpp = 1; break;
	case GL_RG8: bpp = 2; break;
	case GL_RGB8: bpp = 3; break;
	case GL_RGBA8: bpp = 4; break;
	case GL_RGBA32F: bpp = 4 * sizeof(float); break;
	default: return;
	}
	if (p_size != uint64_t(m_width) * m_height * bpp) {
		ZYKLON_CORE_ASSERT(false, "Data must be entire texture!");
		return;
	}

	glBindTexture(GL_TEXTURE_2D, m_renderer_id);
	GLint alignment;
	glGetIntegerv(GL_UNPACK_ALIGNMENT, &alignment);
	glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
	const GLenum type = m_internal_format == GL_RGBA32F ? GL_FLOAT : GL_UNSIGNED_BYTE;
	glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, m_width, m_height, m_data_format,
					type, p_data);
	glPixelStorei(GL_UNPACK_ALIGNMENT, alignment);
	if (m_specification.generate_mips)
		glGenerateMipmap(GL_TEXTURE_2D);
}

void OpenGLTexture2D::bind(uint32_t slot) const
{
	glActiveTexture(GL_TEXTURE0 + slot);
	glBindTexture(GL_TEXTURE_2D, m_renderer_id);
}

void OpenGLTexture2D::unbind(uint32_t slot) const
{
	glActiveTexture(GL_TEXTURE0 + slot);
	glBindTexture(GL_TEXTURE_2D, 0);
}

} // namespace Zyklon
