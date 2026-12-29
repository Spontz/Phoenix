// Shader.h
// Spontz Demogroup

#pragma once
#include "main.h"

#include <optional>
#include <unordered_set>
#include <unordered_map>

namespace Phoenix{

	class Shader;
	using SP_Shader = std::shared_ptr<Shader>;
	using WP_Shader = std::weak_ptr<Shader>;

	using ShaderSources = std::unordered_map<GLenum, std::string>;

	enum class ShaderProgramType
	{
		Traditional,
		Compute
	};

	class Shader final {

	public:
		~Shader();

	public:
		bool load(std::string_view path, std::vector<std::string> const& feedbackVaryings);
		void use(); // activate the shader

		bool isCompute() const;
		glm::uvec3 getComputeWorkGroupSize() const;
		void dispatch(GLuint groupsX, GLuint groupsY, GLuint groupsZ);


		// Get uniform location
		GLint getUniformLocation(std::string_view name) const;

		// set uniform scalar
		void setValue(std::string_view name, GLint value) const;
		void setValue(std::string_view name, GLuint value) const;
		void setValue(std::string_view name, GLfloat value) const;

		// set uniform vector from components
		void setValue(std::string_view name, GLfloat x, GLfloat y) const;
		void setValue(std::string_view name, GLfloat x, GLfloat y, GLfloat z) const;
		void setValue(std::string_view name, GLfloat x, GLfloat y, GLfloat z, GLfloat w) const;

		// set uniform vector from glm vector
		void setValue(std::string_view name, const glm::vec2& value) const;
		void setValue(std::string_view name, const glm::vec3& value) const;
		void setValue(std::string_view name, const glm::vec4& value) const;

		// set uniform matrix from glm matrix
		void setValue(std::string_view name, const glm::mat2& mat) const;
		void setValue(std::string_view name, const glm::mat3& mat) const;
		void setValue(std::string_view name, const glm::mat4& mat) const;
		void setValue(std::string_view name, const glm::mat4& mat, GLsizei count) const;

		std::string_view getURI() const;
		uint32_t getId() const;

		// Type of an active uniform (GL_NONE if the program does not use it)
		GLenum getUniformType(std::string_view name) const;
		const std::vector<std::string>& getSampler2DNames() const;

		// Texture units of the samplers assigned by the section script
		void setUserSamplers(std::unordered_map<std::string, int32_t> samplers);
		std::optional<int32_t> getUserSamplerUnit(const std::string& name) const;

	private:
		static bool preprocessShaderSource(
			std::string_view shaderSource,
			ShaderSources& shaderSources,
			std::string& error
		);

		// Builds a new program. The current one is only replaced if it succeeds.
		bool compile(
			const ShaderSources& shaderSources,
			std::vector<std::string> const& feedbackVaryings
		);

		void readActiveUniforms();

	private:
		uint32_t m_id = 0;
		std::string m_URI;
		std::string m_source;	// Source of the current program
		std::vector<std::string> m_feedbackVaryings;
		ShaderProgramType m_programType = ShaderProgramType::Traditional;
		mutable std::unordered_map<std::string, GLint> m_UniformLocationCache;
		std::unordered_map<std::string, GLenum> m_uniformTypes;
		std::vector<std::string> m_sampler2DNames;
		std::unordered_map<std::string, int32_t> m_userSamplers;
	};

}
