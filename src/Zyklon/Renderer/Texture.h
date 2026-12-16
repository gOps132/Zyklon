#ifndef __TEXTURE_H__
#define __TEXTURE_H__

#include <stb_image.h>
#include <Zyklon/Core/Core.h>

namespace Zyklon {
enum class ImageFormat { None = 0, R8, RGB8, RGBA8, RGBA32F, RG8 };

struct TextureSpecification {
	uint32_t width = 1;
	uint32_t height = 1;
	ImageFormat format = ImageFormat::RGBA8; // default?
	bool generate_mips = true;
};

class Texture {
public:
	virtual ~Texture() = default;
	virtual const TextureSpecification &getSpecification() const = 0;

	virtual uint32_t getWidth() const = 0;
	virtual uint32_t getHeight() const = 0;
	virtual uint32_t getRendererID() const = 0;

	virtual const std::string &getPath() const = 0;

	virtual void setData(void *p_data, uint32_t p_size) = 0;

	virtual void bind(uint32_t slot = 0) const = 0;

	virtual void unbind(uint32_t slot) const = 0;

	virtual bool isLoaded() const = 0;

	virtual bool operator==(const Texture &p_other) const = 0;
};

class Texture2D : public Texture {
public:
	static Ref<Texture2D> create(const TextureSpecification &p_specification);
	static Ref<Texture2D> create(const std::filesystem::path &p_filepath);
};

} // namespace Zyklon

#endif // __TEXTURE_H__
