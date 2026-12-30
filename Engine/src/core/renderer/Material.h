// Material.h
// Spontz Demogroup

#pragma once

#include "main.h"
#include "core/Demokernel.h"
#include "core/renderer/Texture.h"

namespace Phoenix {

	struct textureStack final
	{
		SP_Texture	tex;				// Texture
		std::string	shaderName;			// Name that receives the texture in the shader
		uint32_t	blendOperation=0;	// Blend operation with the base color
		float		strength=0.;		// Strength factor
	};

	enum class TextureStorageType
	{
		None = 0,
		Disk,
		IndexCompressed,
		IndexNonCompressed,
		EmbeddedCompressed,
		EmbeddedNonCompressed
	};

	// Specs: http://assimp.sourceforge.net/lib_html/materials.html
	class Material final {
	public:
		Material();

	public:
		void Load(
			const aiMaterial* pMaterial,
			const aiScene* pScene,
			std::string_view modelDirectory,
			std::string_view modelFilename
		);

		// Whether the name is a sampler the engine assigns from materials: "texture_<type>N", with N >= 1.
		// Other names are left alone, existing shaders rely on them sampling the texture unit 0.
		static bool isSlotName(std::string_view name);

		// Translucent materials are drawn blended, after the opaque ones
		bool isTransparent() const;

	private:
		std::vector<textureStack> loadTextures(aiTextureType type, std::string_view typeName);
		TextureStorageType getTextureStorageType(aiTextureType textureType) const;

	public:
		std::string					name;
		std::vector<textureStack>	textures;
		glm::vec3					colDiffuse;
		glm::vec3					colSpecular;
		glm::vec3					colAmbient;
		float						strenghtSpecular;
		// glTF PBR values
		glm::vec3					colEmissive = glm::vec3(0.0f);
		float						metallicFactor = 1.0f;
		float						roughnessFactor = 1.0f;
		float						transmissionFactor = 0.0f;
		float						opacity = 1.0f;
		bool						hasPbrFactors = false;	// The file declares a metallic or roughness factor

	private:
		const aiMaterial*			m_pMaterial;
		const aiScene*				m_pScene;
		std::string					m_ModelDirectory;	// Path of the model file
		std::string					m_ModelFilename;	// Name of the model file
	};
}
