// Mesh.cpp
// Spontz Demogroup

#include "main.h"
#include "core/renderer/Texture.h"
#include "core/renderer/Shader.h"
#include "core/renderer/Mesh.h"
#include "core/renderer/VertexArray.h"


#include <string>
#include <fstream>
#include <sstream>
#include <iostream>
#include <utility>
#include <vector>

namespace Phoenix {

	void VertexBoneData::AddBoneData(unsigned int BoneID, float Weight)
	{
		for (unsigned int i = 0; i < NUM_BONES_PER_VERTEX; ++i) {
			if (Weights[i] == 0.0)
			{
				IDs[i] = BoneID;
				Weights[i] = Weight;
				return;
			}
		}

		// should never get here - more bones than we have space for
		//assert(0);
	}

	Mesh::Mesh(
		std::string nodeName
		, const aiMesh* pMesh,
		std::vector<Vertex> vertices,
		std::vector<unsigned int> indices,
		const Material& material,
		const glm::mat4& nodeGlobalTransform
	)
		:
		m_matModel(glm::mat4(1.0f)),
		m_matPrevModel(glm::mat4(1.0f)),
		m_matNodeGlobal(nodeGlobalTransform),
		m_matNodeAnimated(nodeGlobalTransform),
		m_nodeName(std::move(nodeName)),
		m_pMesh(pMesh),
		m_vertices(std::move(vertices)),
		m_indices(std::move(indices)),
		m_material(material),
		m_numVertices(static_cast<uint32_t>(m_vertices.size())),
		m_numFaces(static_cast<uint32_t>(m_indices.size()))
	{
		// now that we have all the required data, set the vertex buffers and its attribute pointers.
		setupMesh();
		computeBounds({});
	}

	bool Mesh::isSkinned() const
	{
		return m_pMesh && m_pMesh->mNumBones > 0;
	}

	void Mesh::computeBounds(const std::vector<glm::mat4>& bones)
	{
		if (m_vertices.empty())
			return;

		glm::vec3 boundsMin(std::numeric_limits<float>::max());
		glm::vec3 boundsMax(std::numeric_limits<float>::lowest());

		for (const auto& vertex : m_vertices) {
			glm::vec4 position(vertex.Position, 1.0f);
			if (!bones.empty()) {
				glm::mat4 skin(0.0f);
				float totalWeight = 0.0f;
				for (uint32_t i = 0; i < NUM_BONES_PER_VERTEX; ++i) {
					if (vertex.Bone.Weights[i] > 0.0f && vertex.Bone.IDs[i] < bones.size()) {
						skin += bones[vertex.Bone.IDs[i]] * vertex.Bone.Weights[i];
						totalWeight += vertex.Bone.Weights[i];
					}
				}
				if (totalWeight > 0.0f)
					position = skin * position;
			}
			boundsMin = glm::min(boundsMin, glm::vec3(position));
			boundsMax = glm::max(boundsMax, glm::vec3(position));
		}

		m_boundsMin = boundsMin;
		m_boundsMax = boundsMax;
	}



	void Mesh::loadUniqueVerticesPos()
	{
		if (!m_uniqueVertices.empty())
			m_uniqueVertices.clear();

		const glm::mat3 normalMatrix = glm::transpose(glm::inverse(glm::mat3(m_matNodeGlobal)));

		// Loads the unique vertices list
		bool vertexFound = false;
		for (auto& vertex : m_vertices) {
			const glm::vec3 transformedPosition = glm::vec3(m_matNodeGlobal * glm::vec4(vertex.Position, 1.0f));
			const glm::vec3 transformedNormal = glm::normalize(normalMatrix * vertex.Normal);
			vertexFound = false;
			for (auto& uniqueVertex : m_uniqueVertices) {
				if (transformedPosition == uniqueVertex.Position) {
					vertexFound = true;
				}
			}
			if (vertexFound == false) {
				//UniqueVertex newUniqueVertex;
				UniqueVertex newUniqueVertex;
				newUniqueVertex.Position = transformedPosition;
				newUniqueVertex.Normal = transformedNormal;
				newUniqueVertex.PositionPolar = glm::polar(transformedPosition);
				m_uniqueVertices.emplace_back(newUniqueVertex);
			}
		}

	}

	Material* Mesh::getMaterial()
	{
		return &m_material;
	}

	const std::vector<Vertex>& Mesh::getVertices() const
	{
		return m_vertices;
	}

	const std::vector<unsigned int>& Mesh::getIndices() const
	{
		return m_indices;
	}

	// initializes all the buffer objects/arrays
	void Mesh::setupMesh()
	{
		// Allocate Vertex Array
		m_VertexArray = std::make_shared<VertexArray>();

		// Create & Load the Vertex Buffer
		auto spVB = std::make_shared<VertexBuffer>(&m_vertices[0], static_cast<uint32_t>(m_vertices.size() * sizeof(Vertex)));
		spVB->SetLayout({
			{ ShaderDataType::Float3,	"aPos"},
			{ ShaderDataType::Float3,	"aNormal"},
			{ ShaderDataType::Float2,	"aTexCoords"},
			{ ShaderDataType::Float3,	"aTangent"},
			{ ShaderDataType::Float3,	"aBiTangent"},
			{ ShaderDataType::UInt4,	"aBoneID"},
			{ ShaderDataType::Float4,	"aBoneWeight"}
			});

		m_VertexArray->AddVertexBuffer(spVB);

		// Create & Load the Index Buffer
		auto pIB = std::make_shared<IndexBuffer>(&m_indices[0], static_cast<uint32_t>(m_indices.size()));
		m_VertexArray->SetIndexBuffer(pIB);

		m_VertexArray->unbind();
	}

	void Mesh::setMaterialShaderVars(SP_Shader shader, uint32_t startTexUnit)
	{
		// Send material properties
		shader->setValue("Mat_Ka", m_material.colAmbient);
		shader->setValue("Mat_Ks", m_material.colSpecular);
		shader->setValue("Mat_KsStrenght", m_material.strenghtSpecular);
		shader->setValue("Mat_Kd", m_material.colDiffuse);
		shader->setValue("metallicFactor", m_material.metallicFactor);
		shader->setValue("roughnessFactor", m_material.roughnessFactor);
		shader->setValue("transmissionFactor", m_material.transmissionFactor);
		shader->setValue("materialOpacity", m_material.opacity);
		shader->setValue("emissiveFactor", m_material.colEmissive);

		// Send textures
		GLint texUnit = startTexUnit;
		for (const auto& texture : m_material.textures) {
			if (!texture.tex)	// Avoid illegal access
				continue;
			shader->setValue(texture.shaderName, texUnit);	// TODO: Check that texUnit is not greater than max TexUnits supported (normally, 32)
			texture.tex->bind(texUnit);
			++texUnit;
		}

		// Uniforms keep their value between draws, so the maps this material lacks must not keep
		// pointing to a texture of the previous mesh
		const GLint emptyUnit = texUnit;
		glActiveTexture(GL_TEXTURE0 + emptyUnit);
		glBindTexture(GL_TEXTURE_2D, 0);
		glActiveTexture(GL_TEXTURE0);
		for (const auto& name : shader->getSampler2DNames()) {
			if (!Material::isSlotName(name) || hasTexture(name))
				continue;
			const auto userUnit = shader->getUserSamplerUnit(name);
			shader->setValue(name, userUnit ? *userUnit : emptyUnit);
		}

		// A map is available if the material has it, or the script has assigned one
		const auto isAvailable = [this, &shader](const std::string& name) {
			return hasTexture(name) || shader->getUserSamplerUnit(name).has_value();
		};
		const bool hasPbrTextures = isAvailable("texture_metalness1") || isAvailable("texture_roughness1");
		shader->setValue("hasDiffuseTexture", static_cast<GLint>(isAvailable("texture_diffuse1")));
		shader->setValue("hasNormalMap", static_cast<GLint>(isAvailable("texture_normal1")));
		shader->setValue("hasEmissiveTexture", static_cast<GLint>(isAvailable("texture_emissive1")));
		shader->setValue("hasSpecularMap", static_cast<GLint>(isAvailable("texture_specular1")));
		shader->setValue("hasHeightMap", static_cast<GLint>(isAvailable("texture_height1")));
		shader->setValue("hasPbrTextures", static_cast<GLint>(hasPbrTextures));
		shader->setValue("hasPbrWorkflow", static_cast<GLint>(hasPbrTextures || m_material.hasPbrFactors));
	}

	bool Mesh::hasTexture(std::string_view shaderName) const
	{
		return std::any_of(m_material.textures.begin(), m_material.textures.end(), [shaderName](const textureStack& texture) {
			return texture.tex && texture.shaderName == shaderName;
		});
	}

	// render the mesh
	void Mesh::Draw(SP_Shader shader, uint32_t startTexUnit)
	{
		// Setup materials for drawing
		setMaterialShaderVars(shader, startTexUnit);

		// draw mesh
		m_VertexArray->bind();
		glDrawElements(GL_TRIANGLES, (int)m_indices.size(), GL_UNSIGNED_INT, NULL);
		m_VertexArray->unbind();
	}

}
