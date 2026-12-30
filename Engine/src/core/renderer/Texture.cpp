// Texture.cpp
// Spontz Demogroup

#include <stb_image.h>
#include <main.h>
#include "core/renderer/Texture.h"

namespace {

	const char* getInternalFormatName(GLenum internalFormat)
	{
		switch (internalFormat) {
		case GL_R8:		return "GL_R8";
		case GL_RG8:	return "GL_RG8";
		case GL_RGB8:	return "GL_RGB8";
		case GL_RGBA8:	return "GL_RGBA8";
		case GL_R16:	return "GL_R16";
		case GL_RG16:	return "GL_RG16";
		case GL_RGB16:	return "GL_RGB16";
		case GL_RGBA16:	return "GL_RGBA16";
		default:		return "unknown";
		}
	}
}

namespace Phoenix {

	Texture::Texture()
		:
		m_filePath(""),
		m_width(-1),
		m_height(-1),
		m_components(-1),
		m_bitDepth(8),
		m_depth(-1),
		m_type(TextureType::INVALID),
		m_mem(0),
		m_textureID(0),
		m_mipmapLevels(0),
		m_textureData(nullptr)		
	{
		// Set default texture properties
		m_properties.m_flip = true;
		m_properties.m_type = "texture_diffuse";
		m_properties.m_useLinearFilter = true;
	}

	Texture::~Texture()
	{
		clear();
	}

	// TEXTURE2D / From disk
	bool Texture::load(std::string_view const& path)
	{
		// If we already have loaded this texture, we unload it first
		clear();

		stbi_set_flip_vertically_on_load(m_properties.m_flip); // required for loading textures properly

		m_filePath = path;
		m_type = TextureType::SAMPLER2D;
		m_depth = 1;

		if (m_filePath.empty())
			return false;

		bool is_loaded = true;

		unsigned char* data = stbi_load((m_filePath).c_str(), &m_width, &m_height, &m_components, 0);

		if (data) {
			upload2DtoGPU(data);
		}
		else {
			Logger::error("Failed loading texture from file: {}", m_filePath);
			is_loaded = false;
		}

		stbi_set_flip_vertically_on_load(false); // Set always to "false"
		stbi_image_free(data);

		return is_loaded;
	}

	// TEXTURE2D / From memory
	bool Texture::loadFromMem(const unsigned char* data, int len)
	{
		// If we already have loaded this texture, we unload it first
		clear();

		stbi_set_flip_vertically_on_load(m_properties.m_flip); // required for loading textures properly

		m_filePath = "Embedded texture";
		m_type = TextureType::SAMPLER2D;
		m_depth = 1;

		bool is_loaded = true;

		unsigned char* data_stbi = stbi_load_from_memory(data, len, &m_width, &m_height, &m_components, 0);

		if (data_stbi) {
			upload2DtoGPU(data_stbi);
		}
		else {
			Logger::error("Failed loading embedded texture");
			is_loaded = false;
		}

		stbi_set_flip_vertically_on_load(false); // Set always to "false"
		stbi_image_free(data_stbi);

		return is_loaded;
	}

	// TEXTURE3D / From disk
	bool Texture::load(std::vector<std::string> path)
	{
		// If we already have loaded this texture, we unload it first
		clear();

		stbi_set_flip_vertically_on_load(m_properties.m_flip); // required for loading textures properly
		m_filePath = path[0];
		m_filesPath = path;
		m_type = TextureType::SAMPLER3D;
		m_depth = static_cast<int>(m_filesPath.size());

		if (m_filesPath.empty())
			return false;

		bool is_loaded = true;

		// Use the first texture to get Width, Height, components and bit depth
		int Width, Height, components, bitDepth;
		// Allocate memory for all the textures and loads it
		unsigned char* allData = NULL;
		// Value range of the volume, in the [0,1] range that a shader observes
		float minValue = 1.0f;
		float maxValue = 0.0f;

		if (getImageProperties(m_filesPath[0].c_str(), &Width, &Height, &components, &bitDepth)) {
			m_width = Width;
			m_height = Height;
			m_components = components;
			m_bitDepth = bitDepth;

			const size_t samplesPerSlice = static_cast<size_t>(m_width) * m_height * m_components;
			const size_t bytesPerComponent = (m_bitDepth == 16) ? 2 : 1;
			const size_t bytesPerSlice = samplesPerSlice * bytesPerComponent;
			const float maxSampleValue = (m_bitDepth == 16) ? 65535.0f : 255.0f;

			// Allocate memory for all the textures and loads it
			allData = new unsigned char[bytesPerSlice * m_depth]();

			// Load all files into memory
			for (unsigned int i = 0; i < m_filesPath.size(); ++i) {
				// Check if the file is equal in properties as the first one, before decoding it
				int fileBitDepth;
				if (!getImageProperties(m_filesPath[i].c_str(), &Width, &Height, &components, &fileBitDepth)) {
					Logger::error("Failed loading texture from file: {}", m_filesPath[i]);
					delete[] allData;
					allData = NULL;
					is_loaded = false;
					break;
				}
				if (Width != m_width || Height != m_height || components != m_components || fileBitDepth != m_bitDepth) {
					Logger::error("Failed loading 3D texture, format (width, height, components or bit depth) are not equal. Error found in file: {}", m_filesPath[i]);
					is_loaded = false;
					delete[] allData;
					allData = NULL;
					break;
				}

				// A 16 bit source is decoded as 16 bit, so its precision is not truncated
				unsigned char* data = (m_bitDepth == 16)
					? reinterpret_cast<unsigned char*>(stbi_load_16(m_filesPath[i].c_str(), &Width, &Height, &components, 0))
					: stbi_load(m_filesPath[i].c_str(), &Width, &Height, &components, 0);

				if (data) {
					// Copy the image data to the allData array
					memcpy(allData + (bytesPerSlice * i), data, bytesPerSlice);

					// Track the value range while the slice is in memory
					if (m_bitDepth == 16) {
						const stbi_us* samples = reinterpret_cast<const stbi_us*>(data);
						for (size_t s = 0; s < samplesPerSlice; ++s) {
							const float value = static_cast<float>(samples[s]) / maxSampleValue;
							minValue = std::min(minValue, value);
							maxValue = std::max(maxValue, value);
						}
					}
					else {
						for (size_t s = 0; s < samplesPerSlice; ++s) {
							const float value = static_cast<float>(data[s]) / maxSampleValue;
							minValue = std::min(minValue, value);
							maxValue = std::max(maxValue, value);
						}
					}

					stbi_image_free(data);
				}
				else {
					Logger::error("Failed loading texture from file: {}", m_filesPath[i]);
					delete[] allData;
					allData = NULL;
					is_loaded = false;
					break;
				}
			}
		}
		else {
			Logger::error("Failed loading texture from file: {}", m_filesPath[0]);
			is_loaded = false;
		}

		if (is_loaded) {
			upload3DtoGPU(allData, m_bitDepth);
			Logger::info(LogLevel::med, "3D Texture {}: {} slices, {} bits per component, format {}, values in [{:.4f}, {:.4f}]",
				m_filePath, m_depth, m_bitDepth, getInternalFormatName(m_internalFormat), minValue, maxValue);
		}

		stbi_set_flip_vertically_on_load(false); // Set always to "false"
		if (allData)
			delete[] allData;

		return is_loaded;
	}


	bool Texture::keepData()
	{
		if (m_filePath.empty())
			return false;

		freeData();
		m_textureData = stbi_load((m_filePath).c_str(), &m_width, &m_height, &m_components, 0);
		if (m_textureData)
			return true;
		else
			return false;
	}

	void Texture::freeData()
	{
		if (m_textureData)
			stbi_image_free(m_textureData);
		m_textureData = nullptr;
	}

	void Texture::bind(GLuint TexUnit) const
	{
		glBindTextureUnit(TexUnit, m_textureID);
	}

	glm::vec4 Texture::getColor(int x, int y)
	{
		if (!m_textureData || x < 0 || x >= m_width || y < 0 || y >= m_height)
			return glm::vec4(0);
		else
		{
			// Hack: stb_image stores data flipped
			int coord_x = x;// width - x;
			int coord_y = (m_height-1) - y;
			unsigned bytePerPixel = m_components;
			unsigned char* pixelOffset = m_textureData + (coord_x + m_width * coord_y) * bytePerPixel;
			unsigned char r = pixelOffset[0];
			unsigned char g = pixelOffset[1];
			unsigned char b = pixelOffset[2];
			unsigned char a = m_components >= 4 ? pixelOffset[3] : 0xff;
			glm::vec4 color = glm::vec4(static_cast<float>(r) / 255.0f,
				static_cast<float>(g) / 255.0f,
				static_cast<float>(b) / 255.0f,
				static_cast<float>(a) / 255.0f);
			return color;
		}
	}

	bool Texture::create3D(int width, int height, int depth, GLenum internalFormat, bool useLinearFilter)
	{
		clear();

		if (width <= 0 || height <= 0 || depth <= 0) {
			Logger::error("Invalid runtime 3D texture dimensions: {}x{}x{}", width, height,	depth);
			return false;
		}

		if (internalFormat == GL_NONE) {
			Logger::error("Invalid runtime 3D texture format");
			return false;
		}

		m_width = width;
		m_height = height;
		m_depth = depth;
		m_type = TextureType::SAMPLER3D;
		m_components = 1;
		m_mipmapLevels = 1;
		m_internalFormat = internalFormat;

		switch (internalFormat) {
		case GL_R16F:
		case GL_R32F:
			m_components = 1;
			break;

		case GL_RGBA16F:
		case GL_RGBA32F:
			m_components = 4;
			break;

		default:
			Logger::error("Unsupported runtime 3D texture internal format: {}", static_cast<unsigned int>(internalFormat));
			clear();
			return false;
		}

		glCreateTextures(GL_TEXTURE_3D, 1, &m_textureID);
		glTextureStorage3D(m_textureID, 1, internalFormat, width, height, depth);
		const GLenum filter = useLinearFilter ? GL_LINEAR : GL_NEAREST;
		glTextureParameteri(m_textureID, GL_TEXTURE_MIN_FILTER, filter);
		glTextureParameteri(m_textureID, GL_TEXTURE_MAG_FILTER, filter);
		glTextureParameteri(m_textureID, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
		glTextureParameteri(m_textureID, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
		glTextureParameteri(m_textureID, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);

		int bytesPerComponent = 1;

		switch (internalFormat) {
		case GL_R16F:
		case GL_RGBA16F:
			bytesPerComponent = 2;
			break;

		case GL_R32F:
		case GL_RGBA32F:
			bytesPerComponent = 4;
			break;
		}

		m_mem =	static_cast<float>(width * height * depth * m_components * bytesPerComponent) / 1048576.0f;

		return true;
	}

	void Texture::bindImage(GLuint imageUnit, GLenum access) const
	{
		if (m_textureID == 0 || m_type != TextureType::SAMPLER3D) {
			Logger::error("Trying to bind an invalid texture as image3D");
			return;
		}

		glBindImageTexture(imageUnit, m_textureID, 0, GL_TRUE, 0, access, m_internalFormat);
	}

	void Texture::clear()
	{
		if (m_textureID != 0) {
			glDeleteTextures(1, &m_textureID);
		
			m_filePath = "";
			m_filesPath.clear();
			m_width = -1;
			m_height = -1;
			m_components = -1;
			m_bitDepth = 8;
			m_depth = -1;
			m_type = TextureType::INVALID;
			m_mem = 0;
			m_mipmapLevels = 0;
		}
		freeData();
	}

	void Texture::upload2DtoGPU(const unsigned char* data)
	{
		GLenum internalFormat = 0;
		GLenum dataFormat = 0;

		switch (m_components) {
		case 1:
			internalFormat = GL_R8;
			dataFormat = GL_RED;
			break;
		case 2:
			internalFormat = GL_RG8;
			dataFormat = GL_RG;
			break;
		case 3:
			internalFormat = GL_RGB8;
			dataFormat = GL_RGB;
			break;
		case 4:
			internalFormat = GL_RGBA8;
			dataFormat = GL_RGBA;
			break;
		}
		m_internalFormat = internalFormat;

		glCreateTextures(GL_TEXTURE_2D, 1, &m_textureID);
		glBindTexture(GL_TEXTURE_2D, m_textureID);
		glPixelStorei(GL_UNPACK_ALIGNMENT, 1);


		m_mipmapLevels = (GLsizei)floor(log2(std::max(m_width, m_height)));
		if (m_mipmapLevels == 0)
			m_mipmapLevels = 1;
		glTextureStorage2D(m_textureID, m_mipmapLevels, internalFormat, m_width, m_height);

		if (m_properties.m_useLinearFilter) {
			glTextureParameteri(m_textureID, GL_TEXTURE_MIN_FILTER, m_mipmapLevels == 1 ? GL_LINEAR : GL_LINEAR_MIPMAP_LINEAR);
			glTextureParameteri(m_textureID, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
			// Keeps textures seen at grazing angles (floors, long walls) sharp
			if (m_mipmapLevels > 1) {
				float maxAnisotropy = 1.0f;
				glGetFloatv(GL_MAX_TEXTURE_MAX_ANISOTROPY, &maxAnisotropy);
				glTextureParameterf(m_textureID, GL_TEXTURE_MAX_ANISOTROPY, std::min(maxAnisotropy, 8.0f));
			}
		}
		else {
			glTextureParameteri(m_textureID, GL_TEXTURE_MIN_FILTER, m_mipmapLevels == 1 ? GL_NEAREST : GL_LINEAR_MIPMAP_NEAREST);
			glTextureParameteri(m_textureID, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
		}
		

		glTextureParameteri(m_textureID, GL_TEXTURE_WRAP_S, GL_REPEAT);
		glTextureParameteri(m_textureID, GL_TEXTURE_WRAP_T, GL_REPEAT);

		glTextureSubImage2D(m_textureID, 0, 0, 0, m_width, m_height, dataFormat, GL_UNSIGNED_BYTE, data);
		if (m_mipmapLevels > 1)
			glGenerateTextureMipmap(m_textureID);

		if (m_mipmapLevels == 1)
			m_mem = (float)(m_width * m_height * m_components) / 1048576.0f;		// Calculate the texture mem (in mb)
		else
			m_mem = (float)(m_width * m_height * m_components * 1.33f) / 1048576.0f;		// Calculate the texture mem (in mb) for mipmaps

		// Unbind and restore pixel alignment
		glBindTexture(GL_TEXTURE_2D, 0);
		glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
	}

	void Texture::upload3DtoGPU(const unsigned char* data, int bitDepth)
	{
		GLenum internalFormat = 0;
		GLenum dataFormat = 0;
		const bool is16bit = (bitDepth == 16);

		switch (m_components) {
		case 1:
			internalFormat = is16bit ? GL_R16 : GL_R8;
			dataFormat = GL_RED;
			break;
		case 2:
			internalFormat = is16bit ? GL_RG16 : GL_RG8;
			dataFormat = GL_RG;
			break;
		case 3:
			internalFormat = is16bit ? GL_RGB16 : GL_RGB8;
			dataFormat = GL_RGB;
			break;
		case 4:
			internalFormat = is16bit ? GL_RGBA16 : GL_RGBA8;
			dataFormat = GL_RGBA;
			break;
		}
		m_internalFormat = internalFormat;

		glCreateTextures(GL_TEXTURE_3D, 1, &m_textureID);
		glBindTexture(GL_TEXTURE_3D, m_textureID);
		glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

		// A volume is sampled at coordinates unrelated to screen space derivatives, so a mipmap chain would be selected arbitrarily
		m_mipmapLevels = 1;
		glTextureStorage3D(m_textureID, m_mipmapLevels, internalFormat, m_width, m_height, m_depth);

		const GLenum filter = m_properties.m_useLinearFilter ? GL_LINEAR : GL_NEAREST;
		glTextureParameteri(m_textureID, GL_TEXTURE_MIN_FILTER, filter);
		glTextureParameteri(m_textureID, GL_TEXTURE_MAG_FILTER, filter);

		glTextureParameteri(m_textureID, GL_TEXTURE_WRAP_S, GL_REPEAT);
		glTextureParameteri(m_textureID, GL_TEXTURE_WRAP_T, GL_REPEAT);
		glTextureParameteri(m_textureID, GL_TEXTURE_WRAP_R, GL_REPEAT);

		glTextureSubImage3D(m_textureID, 0, 0, 0, 0, m_width, m_height, m_depth, dataFormat, is16bit ? GL_UNSIGNED_SHORT : GL_UNSIGNED_BYTE, data);

		// Widened before multiplying: a large volume overflows a 32 bit product
		const size_t bytesPerComponent = is16bit ? 2 : 1;
		const size_t textureBytes = static_cast<size_t>(m_width) * m_height * m_depth * m_components * bytesPerComponent;
		m_mem = static_cast<float>(textureBytes) / 1048576.0f;		// Calculate the texture mem (in mb)

		// Unbind and restore pixel alignment
		glBindTexture(GL_TEXTURE_3D, 0);
		glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
	}

	bool Texture::getImageProperties(char const* path, int* width, int* height, int* channels, int* bitDepth)
	{
		// Only the file header is read, the image is not decoded
		if (!stbi_info(path, width, height, channels))
			return false;

		*bitDepth = stbi_is_16_bit(path) ? 16 : 8;
		return true;
	}
}
