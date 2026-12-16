#ifndef __OPENGLTEXTURE_H__
#define __OPENGLTEXTURE_H__

#include <Zyklon/Core/Core.h>

#include <Zyklon/Renderer/Texture.h>

#include <glad/glad.h>

namespace Zyklon {
class OpenGLTexture2D : public Texture2D {
public:
	OpenGLTexture2D(const TextureSpecification &p_specification);
	OpenGLTexture2D(const std::filesystem::path &p_filepath);
	virtual ~OpenGLTexture2D();

	virtual const TextureSpecification &getSpecification() const override
	{
		return m_specification;
	}
	virtual uint32_t getWidth() const override { return m_width; }
	virtual uint32_t getHeight() const override { return m_height; }
	virtual uint32_t getRendererID() const override { return m_renderer_id; }

	virtual const std::string &getPath() const override { return m_path; }

	void setData(void *p_data, uint32_t p_size) override;

	virtual void bind(uint32_t slot = 0) const override;

	virtual void unbind(uint32_t slot) const override;

	virtual bool isLoaded() const override { return m_isloaded; }

	bool operator==(const Texture &p_other) const override
	{
		return m_renderer_id == p_other.getRendererID();
	}

private:
	void initialize(const void *data);
	TextureSpecification m_specification;

	std::string m_path;
	bool m_isloaded = false;
	uint32_t m_width = 0, m_height = 0;
	uint32_t m_renderer_id = 0;
	GLenum m_internal_format = GL_NONE, m_data_format = GL_NONE;
};
} // namespace Zyklon

#endif // __OPENGLTEXTURE_H__
