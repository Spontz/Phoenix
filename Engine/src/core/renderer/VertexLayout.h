// VertexLayout.h
// Spontz Demogroup

#pragma once

#include "main.h"
#include "core/renderer/Buffer.h"

#include <glm/glm.hpp>

namespace Phoenix {

	// Standard vertex layout, shared with the Phoenix Shader Editor. Every model and built-in
	// primitive (fullscreen quad, cube, skybox, grid) uses it, so shaders declare:
	//
	//   layout(location = 0) in vec3 aPos;
	//   layout(location = 1) in vec3 aNormal;
	//   layout(location = 2) in vec2 aTexCoords;
	//   layout(location = 3) in vec3 aTangent;
	//   layout(location = 4) in vec3 aBiTangent;
	//   layout(location = 5) in uvec4 aBoneID;
	//   layout(location = 6) in vec4 aBoneWeight;
	//   layout(location = 7) in mat4 aInstanceMatrix;	// Instanced draws only (locations 7 to 10)
	//
	// A shader only needs to declare the attributes it reads.

	constexpr uint32_t NUM_BONES_PER_VERTEX = 4; // Number of Bones per Vertex
	constexpr uint32_t INSTANCE_MATRIX_LOCATION = 7;

	struct VertexBoneData
	{
		GLuint IDs[NUM_BONES_PER_VERTEX];
		GLfloat Weights[NUM_BONES_PER_VERTEX];

		VertexBoneData() { Reset(); }

		void Reset()
		{
			for (unsigned int i = 0; i < NUM_BONES_PER_VERTEX; ++i)
			{
				IDs[i] = 0;
				Weights[i] = 0;
			}
		}

		void AddBoneData(unsigned int BoneID, float Weight);
	};

	// Vertices without bones keep all the weights at zero, which shaders treat as "not skinned"
	struct Vertex {
		glm::vec3		Position = { 0.0f, 0.0f, 0.0f };
		glm::vec3		Normal = { 0.0f, 0.0f, 0.0f };
		glm::vec2		TexCoords = { 0.0f, 0.0f };
		glm::vec3		Tangent = { 0.0f, 0.0f, 0.0f };
		glm::vec3		Bitangent = { 0.0f, 0.0f, 0.0f };
		VertexBoneData	Bone;
	};

	// Matches the members of Vertex, in order
	inline BufferLayout standardVertexLayout()
	{
		static_assert(sizeof(Vertex) == 22 * sizeof(float), "Vertex must be tightly packed");
		return {
			{ ShaderDataType::Float3,	"aPos"},
			{ ShaderDataType::Float3,	"aNormal"},
			{ ShaderDataType::Float2,	"aTexCoords"},
			{ ShaderDataType::Float3,	"aTangent"},
			{ ShaderDataType::Float3,	"aBiTangent"},
			{ ShaderDataType::UInt4,	"aBoneID"},
			{ ShaderDataType::Float4,	"aBoneWeight"}
		};
	}

	// Particle attributes, fed from the simulation buffer. Locations are shared by all particle systems.
	inline void setParticleAttribute(uint32_t location, GLint components, GLenum type, size_t offset, uint32_t binding)
	{
		glEnableVertexAttribArray(location);
		if (type == GL_INT)
			glVertexAttribIFormat(location, components, type, static_cast<GLuint>(offset));
		else
			glVertexAttribFormat(location, components, type, GL_FALSE, static_cast<GLuint>(offset));
		glVertexAttribBinding(location, binding);
	}

	// Particle buffers hold simulation state rather than mesh vertices, so they have their own
	// layout. The four particle systems share these locations: the position a particle is drawn
	// from is always at 0 and its color at 1.
	namespace ParticleAttribute {
		constexpr uint32_t Position = 0;
		constexpr uint32_t Color = 1;
		constexpr uint32_t Velocity = 2;
		constexpr uint32_t InitPosition = 3;
		constexpr uint32_t InitColor = 4;
		constexpr uint32_t InitVelocity = 5;
		constexpr uint32_t Randomness = 6;
		constexpr uint32_t Rotation = 7;
		constexpr uint32_t Age = 8;
		constexpr uint32_t Life = 9;
		constexpr uint32_t StartTime = 10;
		constexpr uint32_t Type = 11;
		constexpr uint32_t ID = 12;
	}

}
