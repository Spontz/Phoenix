// Material.cpp
// Spontz Demogroup

#include "main.h"
#include "core/renderer/Texture.h"
#include "core/renderer/Material.h"

namespace Phoenix {

	// Defaults for the values a file does not declare, the same as the Shader Editor
	Material::Material()
		:
		colDiffuse(glm::vec3(1)),
		colSpecular(glm::vec3(0)),
		colAmbient(glm::vec3(0)),
		strenghtSpecular(0),
		m_pMaterial(nullptr),
		m_pScene(nullptr)
	{
	}

	bool Material::isTransparent() const
	{
		// Same alpha as the model shaders: min(materialOpacity, 1 - transmissionFactor)
		return std::min(opacity, 1.0f - transmissionFactor) < 0.999f;
	}

	bool Material::isSlotName(std::string_view name)
	{
		static constexpr std::string_view slotTypes[] = {
			"texture_diffuse", "texture_specular", "texture_ambient", "texture_height", "texture_normal",
			"texture_emissive", "texture_roughness", "texture_shininess", "texture_ambientoclussion",
			"texture_metalness", "texture_unknown", "texture_none"
		};

		const auto digits = name.find_last_not_of("0123456789") + 1;
		if (digits == name.size() || name[digits] == '0')
			return false;

		return std::find(std::begin(slotTypes), std::end(slotTypes), name.substr(0, digits)) != std::end(slotTypes);
	}

	void Material::Load(
		const aiMaterial* pMaterial,
		const aiScene* pScene,
		std::string_view modelDirectory,
		std::string_view modelFilename
	)
	{
		m_pMaterial = pMaterial;
		m_pScene = pScene;
		m_ModelDirectory = modelDirectory;
		m_ModelFilename = modelFilename;

		// we assume a convention for sampler names in the shaders. Each diffuse texture should be named
		// as 'texture_diffuseN' where N is a sequential number ranging from 1 to MAX_SAMPLER_NUMBER. 
		// Same applies to other texture as the following list summarizes:
		// diffuse: texture_diffuseN
		// specular: texture_specularN
		// normal: texture_normalN
		// Diffuse maps

		Logger::ScopedIndent _;

		// Diffuse maps. PBR materials of some formats (FBX) only declare them as base color
		auto diffuseMaps = loadTextures(aiTextureType_DIFFUSE, "texture_diffuse");
		if (diffuseMaps.empty())
			diffuseMaps = loadTextures(aiTextureType_BASE_COLOR, "texture_diffuse");
		textures.insert(textures.end(), diffuseMaps.begin(), diffuseMaps.end());
		Logger::info(LogLevel::low, "The mesh has {} diffuseMaps", diffuseMaps.size());
		// Specular maps
		const auto specularMaps = loadTextures(aiTextureType_SPECULAR, "texture_specular");
		textures.insert(textures.end(), specularMaps.begin(), specularMaps.end());
		Logger::info(LogLevel::low, "The mesh has {} specularMaps", specularMaps.size());
		// Ambient maps
		const auto ambientMaps = loadTextures(aiTextureType_AMBIENT, "texture_ambient");
		textures.insert(textures.end(), ambientMaps.begin(), ambientMaps.end());
		Logger::info(LogLevel::low, "The mesh has {} ambientMaps", ambientMaps.size());
		// Height maps
		const auto heightMaps = loadTextures(aiTextureType_HEIGHT, "texture_height");
		textures.insert(textures.end(), heightMaps.begin(), heightMaps.end());
		Logger::info(LogLevel::low, "The mesh has {} heightMaps", heightMaps.size());
		// Normal maps
		const auto normalMaps = loadTextures(aiTextureType_NORMALS, "texture_normal");
		textures.insert(textures.end(), normalMaps.begin(), normalMaps.end());
		Logger::info(LogLevel::low, "The mesh has {} normalMaps", normalMaps.size());
		// Emissive maps
		const auto emissiveMaps = loadTextures(aiTextureType_EMISSIVE, "texture_emissive");
		textures.insert(textures.end(), emissiveMaps.begin(), emissiveMaps.end());
		Logger::info(LogLevel::low, "The mesh has {} emissiveMaps", emissiveMaps.size());
		// Roughness maps
		auto roughnessMaps = loadTextures(aiTextureType_DIFFUSE_ROUGHNESS, "texture_roughness");
		auto metalnessMaps = loadTextures(aiTextureType_METALNESS, "texture_metalness");
		// glTF packs both in one image, which some importers only report with its own type
		if (roughnessMaps.empty() && metalnessMaps.empty()) {
			metalnessMaps = loadTextures(aiTextureType_GLTF_METALLIC_ROUGHNESS, "texture_metalness");
			roughnessMaps = metalnessMaps;
			for (auto& map : roughnessMaps)
				map.shaderName.replace(0, std::string_view("texture_metalness").size(), "texture_roughness");
		}
		textures.insert(textures.end(), roughnessMaps.begin(), roughnessMaps.end());
		Logger::info(LogLevel::low, "The mesh has {} roughnessMaps", roughnessMaps.size());
		// Shininess maps
		const auto shininessMaps = loadTextures(aiTextureType_SHININESS, "texture_shininess");
		textures.insert(textures.end(), shininessMaps.begin(), shininessMaps.end());
		Logger::info(LogLevel::low, "The mesh has {} shininessMaps", shininessMaps.size());
		// Ambient Occlusion maps
		const auto ambientOclussionMaps = loadTextures(aiTextureType_AMBIENT_OCCLUSION, "texture_ambientoclussion");
		textures.insert(textures.end(), ambientOclussionMaps.begin(), ambientOclussionMaps.end());
		Logger::info(LogLevel::low, "The mesh has {} ambientoclussionMaps", ambientOclussionMaps.size());
		// Metallness maps
		textures.insert(textures.end(), metalnessMaps.begin(), metalnessMaps.end());
		Logger::info(LogLevel::low, "The mesh has {} metalnessMaps", metalnessMaps.size());
		// Unknown
		const auto unknownMaps = loadTextures(aiTextureType_UNKNOWN, "texture_unknown");
		textures.insert(textures.end(), unknownMaps.begin(), unknownMaps.end());
		Logger::info(LogLevel::low, "The mesh has {} unknownMaps", unknownMaps.size());
		// None
		const auto noneMaps = loadTextures(aiTextureType_NONE, "texture_none");
		textures.insert(textures.end(), noneMaps.begin(), noneMaps.end());
		Logger::info(LogLevel::low, "The mesh has {} noneMaps", noneMaps.size());

		// Assimp no longer reports the packed glTF metallic-roughness texture as "unknown", which is
		// the name existing shaders sample
		if (unknownMaps.empty() && !metalnessMaps.empty()) {
			textureStack packed = metalnessMaps.front();
			packed.shaderName = "texture_unknown1";
			textures.emplace_back(packed);
		}

		// Colors. Each one starts with its own default: a file may declare only some of them
		aiColor3D diffuse(colDiffuse.r, colDiffuse.g, colDiffuse.b);
		pMaterial->Get(AI_MATKEY_COLOR_DIFFUSE, diffuse);
		colDiffuse = glm::vec3(diffuse.r, diffuse.g, diffuse.b);

		aiColor3D ambient(0.0f, 0.0f, 0.0f);
		pMaterial->Get(AI_MATKEY_COLOR_AMBIENT, ambient);
		colAmbient = glm::vec3(ambient.r, ambient.g, ambient.b);

		// Specular: Specular color = COLOR_SPECULAR * SHININESS_STRENGTH
		pMaterial->Get(AI_MATKEY_SHININESS_STRENGTH, strenghtSpecular);
		aiColor3D specular(0.0f, 0.0f, 0.0f);
		pMaterial->Get(AI_MATKEY_COLOR_SPECULAR, specular);
		colSpecular = glm::vec3(specular.r, specular.g, specular.b);

		// glTF PBR values
		aiColor3D emissive(0.0f, 0.0f, 0.0f);
		pMaterial->Get(AI_MATKEY_COLOR_EMISSIVE, emissive);
		colEmissive = glm::vec3(emissive.r, emissive.g, emissive.b);
		const bool hasMetallicFactor = pMaterial->Get(AI_MATKEY_METALLIC_FACTOR, metallicFactor) == AI_SUCCESS;
		const bool hasRoughnessFactor = pMaterial->Get(AI_MATKEY_ROUGHNESS_FACTOR, roughnessFactor) == AI_SUCCESS;
		hasPbrFactors = hasMetallicFactor || hasRoughnessFactor;
		pMaterial->Get(AI_MATKEY_TRANSMISSION_FACTOR, transmissionFactor);
		pMaterial->Get(AI_MATKEY_OPACITY, opacity);
		// Some exporters write 0 by mistake (e.g. the Sponza OBJ): a fully invisible material is useless
		if (opacity <= 0.0f)
			opacity = 1.0f;
	}

	// checks all material textures of a given type and loads the textures if they're not loaded yet.
	// the required info is returned as a Texture struct.
	std::vector<textureStack> Material::loadTextures(const aiTextureType type, const std::string_view typeName)
	{
		std::vector<textureStack> ret;
		const auto textureCount = m_pMaterial->GetTextureCount(type);

		for (unsigned int i = 0; i < textureCount; ++i) {
			aiString filepath;
			ai_real blendFactor;
			aiTextureOp operation;
			m_pMaterial->GetTexture(type, i, &filepath, NULL, NULL, &blendFactor, &operation);
			const auto storageType = getTextureStorageType(type);

			// Load the texture depending on the storage type
			switch (storageType)
			{
			case TextureStorageType::Disk:
			{
				// Prevent a bug in assimp: In some cases, the texture by default is named "$texture_dummy.bmp"
				if (0 == strcmp(filepath.C_Str(), "$texture_dummy.bmp")) {
					// In that case, we change this to "<model_name.jpg>"
					filepath = m_ModelFilename.substr(0, m_ModelFilename.find_last_of('.')) + ".jpg";
				}
				const auto fullpath = m_ModelDirectory + "/" + filepath.C_Str();
				Texture::Properties texProps;
				texProps.m_flip = false;
				texProps.m_type = typeName;
				textureStack tex;
				tex.tex = DEMO->m_textureManager.addTexture(fullpath, texProps);
				tex.blendOperation = operation;
				tex.strength = blendFactor;
				if (tex.tex) {
					tex.shaderName = std::string(typeName) + std::to_string(i + 1);
					ret.emplace_back(tex);
				}
				break;
			}
			case TextureStorageType::EmbeddedCompressed:
			case TextureStorageType::EmbeddedNonCompressed:
			{
				aiTexture const* pTexture = m_pScene->GetEmbeddedTexture(filepath.C_Str());
				Texture::Properties texProps;
				texProps.m_flip = false;
				texProps.m_type = typeName;

				textureStack tex;
				if (storageType == TextureStorageType::EmbeddedCompressed)
					tex.tex = DEMO->m_textureManager.addTextureFromMem(reinterpret_cast<unsigned char*>(pTexture->pcData), pTexture->mWidth, texProps);
				else
					tex.tex = DEMO->m_textureManager.addTextureFromMem(reinterpret_cast<unsigned char*>(pTexture->pcData), pTexture->mWidth * pTexture->mHeight, texProps);
				tex.blendOperation = operation;
				tex.strength = blendFactor;
				if (tex.tex) {
					tex.shaderName = std::string(typeName) + std::to_string(i + 1);
					ret.emplace_back(tex);
				}
				break;
			}
			case TextureStorageType::IndexCompressed:
			case TextureStorageType::IndexNonCompressed:
			{
				std::string s_filepath = filepath.C_Str();
				s_filepath.erase(std::remove(s_filepath.begin(), s_filepath.end(), '*'), s_filepath.end()); // We need to remove the '*' character in order to get the index number

				int index = std::stoi(s_filepath.c_str());
				if (index < 0 || index >= (int)m_pScene->mNumTextures) {
					Logger::error("Error loading indexed texture, the specified texture number [{}] is not available", index);
				}
				else {
					aiTexture const* pTexture = m_pScene->mTextures[index];
					Texture::Properties texProps;
					texProps.m_flip = false;
					texProps.m_type = typeName;

					textureStack tex;
					if (storageType == TextureStorageType::IndexCompressed)
						tex.tex = DEMO->m_textureManager.addTextureFromMem(reinterpret_cast<unsigned char*>(pTexture->pcData), pTexture->mWidth, texProps);
					else
						tex.tex = DEMO->m_textureManager.addTextureFromMem(reinterpret_cast<unsigned char*>(pTexture->pcData), pTexture->mWidth * pTexture->mHeight, texProps);
					tex.blendOperation = operation;
					tex.strength = blendFactor;
					if (tex.tex) {
						tex.shaderName = std::string(typeName) + std::to_string(i + 1);
						ret.emplace_back(tex);
					}
				}
				break;
			}

			default:
				Logger::info(LogLevel::low, "Texture format not supported... skip!");
			}

		}
		return ret;
	}

	TextureStorageType Material::getTextureStorageType(aiTextureType textureType) const
	{
		if (!m_pMaterial->GetTextureCount(textureType))
			return TextureStorageType::None;

		aiString path;
		m_pMaterial->GetTexture(textureType, 0, &path);
		std::string texturePath = path.C_Str();

		if (texturePath[0] == '*')
		{
			if (m_pScene->mTextures[0]->mHeight == 0)
				return TextureStorageType::IndexCompressed;
			else
				return TextureStorageType::IndexNonCompressed;
		}
		else if (auto pTexture = m_pScene->GetEmbeddedTexture(texturePath.c_str()))
		{
			if (pTexture->mHeight == 0)
				return TextureStorageType::EmbeddedCompressed;
			else
				return TextureStorageType::EmbeddedNonCompressed;
		}
		else if (texturePath.find('.') != std::string::npos)
			return TextureStorageType::Disk;

		return TextureStorageType::None;
	}
}
