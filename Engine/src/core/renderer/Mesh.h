// Mesh.h
// Spontz Demogroup


#pragma once

#include "main.h"
#include <glm/glm.hpp>
#include "core/Demokernel.h"
#include "core/renderer/Material.h"
#include "core/renderer/Texture.h"
#include "core/renderer/Shader.h"
#include "core/renderer/VertexArray.h"
#include "core/renderer/VertexLayout.h"

#include <string>
#include <vector>

namespace Phoenix {

	struct BoneInfo
	{
		int32_t		id = -1;
		glm::mat4	BoneOffset = glm::mat4(0.0f);
		glm::mat4	FinalTransformation = glm::mat4(0.0f);
	};

	struct UniqueVertex {
		glm::vec3		Position = { 0.0f, 0.0f, 0.0f };
		glm::vec3		PositionPolar = { 0.0f, 0.0f, 0.0f }; // Polar coordinates of the vertex
		glm::vec3		Normal = { 0.0f, 0.0f, 0.0f };
	};

	class Mesh;
	using SP_Mesh = std::shared_ptr<Mesh>;
	using WP_Mesh = std::weak_ptr<Mesh>;

	class Mesh final {
		friend class ModelInstance;	// We allod ModelInstance class to access private memebers

	public:

		Mesh(
			std::string nodeName,
			const aiMesh* pMesh,
			std::vector<Vertex> vertices,
			std::vector<unsigned int> indices,
			const Material& material,
			const glm::mat4& nodeGlobalTransform
		);

	public:
		// render the mesh
		void Draw(SP_Shader shader, uint32_t startTexUnit = 0);

		// Loads the unique vertices positions
		void loadUniqueVerticesPos();

		// Get Material
		Material* getMaterial();

		bool isSkinned() const;

		bool isTransparent() const { return m_material.isTransparent(); }

		// Computes the bounds of the vertices, deformed by the given bones (none: as authored)
		void computeBounds(const std::vector<glm::mat4>& bones);

		// Read-only geometry access for CPU-side surface sampling.
		const std::vector<Vertex>& getVertices() const;
		const std::vector<unsigned int>& getIndices() const;

	private:
		// initializes all the buffer objects/arrays
		void setupMesh();

		// Setup materials for drawing
		void setMaterialShaderVars(SP_Shader shader, uint32_t startTexUnit = 0);
		bool hasTexture(std::string_view shaderName) const;

	private:
		const aiMesh*				m_pMesh;		// ASSIMP mesh object
		std::vector<unsigned int>	m_indices;		// Indices
		std::vector<Vertex>			m_vertices;		// Vertices
		Material					m_material;		// Material
		SP_VertexArray				m_VertexArray;	// Vertex Array Object

	public:
		std::vector<UniqueVertex>	m_uniqueVertices;	// Unique vertices
		glm::mat4					m_matModel;				// Model Matrix for positioning the mesh
		glm::mat4					m_matPrevModel;			// Previous model Matrix for positioning the mesh (useful for effects like motion blur)
		glm::mat4					m_matNodeGlobal;		// Global transform coming from Assimp node hierarchy
		glm::mat4					m_matNodeAnimated;		// Node transform of the current pose, computed by the Model precalculation phase (independent of the section base model matrix)
		std::string					m_nodeName;
		uint32_t					m_numVertices;
		uint32_t					m_numFaces;
		glm::vec3					m_boundsMin = glm::vec3(0.0f);	// Axis aligned bounds, in the space the mesh transform applies to
		glm::vec3					m_boundsMax = glm::vec3(0.0f);
	};

	// Render state for translucent meshes while the object lives: alpha blending on the first color
	// buffer (unless the section already set its own blend) and no depth writes
	class TransparentPass final {
	public:
		TransparentPass();
		~TransparentPass();
		TransparentPass(const TransparentPass&) = delete;
		TransparentPass& operator=(const TransparentPass&) = delete;

	private:
		bool		m_enableBlend;
		GLboolean	m_depthMask = GL_TRUE;
	};

	// Calls "draw(meshIndex)" for the opaque meshes and then for the translucent ones, so these
	// blend with what is behind them
	template <typename Draw>
	void drawOpaqueFirst(const std::vector<SP_Mesh>& meshes, Draw&& draw)
	{
		std::vector<size_t> transparent;
		for (size_t i = 0; i < meshes.size(); ++i) {
			if (meshes[i]->isTransparent())
				transparent.push_back(i);
			else
				draw(i);
		}
		if (transparent.empty())
			return;

		const TransparentPass pass;
		for (const size_t i : transparent)
			draw(i);
	}
}
