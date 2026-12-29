// ShaderVars.h
// Spontz Demogroup

#pragma once

#include "main.h"
#include "core/drivers/mathdriver.h"

#include <unordered_map>

namespace Phoenix {

	struct varBase {
		std::string					name;
		GLint						loc = -1; // TODO: We can delete this, it is cached in Shader class
		std::shared_ptr<MathDriver> eva;
	};

	template <typename value_type> struct varBasic final : public varBase {
		value_type value;
	};

	using varFloat = varBasic<float>;
	using varVec2 = varBasic<glm::vec2>;
	using varVec3 = varBasic<glm::vec3>;
	using varVec4 = varBasic<glm::vec4>;
	using varMat3 = varBasic<glm::mat3>;
	using varMat4 = varBasic<glm::mat4>;

	// Int evaluation
	struct varInt final : public varBase {
		GLint value = 0;
		float expressionValue = 0.0f;
	};

	// Unsigned int evaluation
	struct varUint final : public varBase {
		GLuint value = 0;
		float expressionValue = 0.0f;
	};

	// Sampler2D (TEXTURE) evaluation
	struct varSampler2D final : public varBase {
		SP_Texture	texture;		// Texture
		int32_t		fboNum;			// Fbo number
		int32_t		fboAttachment;	// Fbo attachment
		int32_t		texUnitID;		// Texture unit ID
		bool		isFBO;			// is the Sampler2D an FBO?
		bool		isDepth = false;	// Sample the depth of the FBO
		bool		useMipmaps = false;	// Sample a mipmapped copy of the FBO attachment
	};

	// SamplerCube (CUBEMAP) evaluation
	struct varSamplerCube final : public varBase {
		SP_Cubemap	cubemap;		// Cubemap
		int32_t		cubemapUnitID;	// Texture unit ID
	};

	class ShaderVars final {
	private:
		enum class VarType {
			FLOAT,
			INT,
			UINT,
			VEC2,
			VEC3,
			VEC4,
			MAT3,
			MAT4,
			SAMPLER2D,
			SAMPLERCUBE,
			UNKNOWN
		};

		mutable std::unordered_map<std::string, VarType> m_VarTypeMap = {
			{"float", VarType::FLOAT},
			{"int", VarType::INT},
			{"uint", VarType::UINT},
			{"vec2", VarType::VEC2},
			{"vec3", VarType::VEC3},
			{"vec4", VarType::VEC4},
			{"mat3", VarType::MAT3},
			{"mat4", VarType::MAT4},
			{"sampler2D", VarType::SAMPLER2D},
			{"samplerCube", VarType::SAMPLERCUBE}
		};

	public:
		std::vector<std::shared_ptr<varFloat>>			vfloat;
		std::vector<std::shared_ptr<varInt>>			vint;
		std::vector<std::shared_ptr<varUint>>			vuint;
		std::vector<std::shared_ptr<varVec2>>			vec2;
		std::vector<std::shared_ptr<varVec3>>			vec3;
		std::vector<std::shared_ptr<varVec4>>			vec4;
		std::vector<std::shared_ptr<varMat3>>			mat3;
		std::vector<std::shared_ptr<varMat4>>			mat4;
		std::vector<std::shared_ptr<varSampler2D>>		sampler2D;
		std::vector<std::shared_ptr<varSamplerCube>>	samplerCube;

		// constructor generates the shader on the fly
		ShaderVars(Section* pSection, SP_Shader const& spShader);
		bool ReadString(std::string_view stringVar); // Reads a string that contains vars and add it
		void setValues();
		// Texture units used by the samplers of the script, which are the first ones
		size_t textureUnitCount() const { return sampler2D.size() + samplerCube.size(); }

		// Validates if all variables exist in the shader, and thows an error if does not exist
		void validateValues();

		// Validates if all variables exist in the shader, and thows an error if does not exist, set the values as well
		void validateAndSetValues();


	private:
		SP_Shader my_shader;	// Shader where the vars are poiting
		Section* my_section;	// Section where the vars are needed (required for formula variables, like time, etc.)

		// Uniforms that the engine fills by itself. The script values, set afterwards, take precedence.
		void setEngineUniforms();

		size_t splitString(const std::string& txt, std::vector<std::string>& strs, char ch);
		bool loadTextureProperty(Texture::Properties& texProperty, const std::string& property);
		bool loadFboProperty(varSampler2D& options, int32_t& colorAttachments, const std::string& property);
		VarType getVarType(std::string_view varTypeStr) const;
		
	};
}