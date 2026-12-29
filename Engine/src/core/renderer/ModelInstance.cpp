// ModelInstance.cpp
// Spontz Demogroup

#include "main.h"
#include "core/renderer/Texture.h"
#include "core/renderer/Shader.h"
#include "core/renderer/Mesh.h"
#include "core/renderer/Model.h"
#include "core/renderer/ModelInstance.h"
#include "core/renderer/VertexArray.h"

#include <string>
#include <fstream>
#include <sstream>
#include <iostream>
#include <map>
#include <vector>

namespace Phoenix {

	ModelInstance::ModelInstance(SP_Model spModel, uint32_t amount)
		:
		m_pModel(spModel),
		m_amount(amount),
		m_pModelMatrix(nullptr),
		m_pPrevModelMatrix(nullptr),
		m_vBufferMM_ID(0)
	{
		if (amount == 0)
			return;
		m_pModelMatrix = std::make_unique<glm::mat4[]>(m_amount);
		m_pPrevModelMatrix = std::make_unique<glm::mat4[]>(m_amount);
		for (uint32_t i = 0; i < m_amount; i++) {
			m_pModelMatrix[i] = glm::mat4(1.0f);
			m_pPrevModelMatrix[i] = glm::mat4(1.0f);
		}

		// Check if each of the meshes of the Model has already the Vertex buffer, in case is already there, skip the new VB creation
		for (auto const& spMesh : m_pModel->meshes) {
			// Search if the Vertex Buffer is already present
			int32_t vbID = spMesh->m_VertexArray->getVertexBufferIDByName("aInstanceMatrix"); 
			
			// If is not present, we create the new VB and add it
			if (vbID == -1) {
				auto spVB = std::make_shared<VertexBuffer>(m_amount * sizeof(glm::mat4));
				spVB->SetLayout({ {ShaderDataType::Mat4, "aInstanceMatrix"} });

				spMesh->m_VertexArray->AddVertexBuffer(spVB);
				m_vBufferMM_ID = spMesh->m_VertexArray->getVertexBufferIDByName("aInstanceMatrix");
			}
			else {
				m_vBufferMM_ID = vbID; // If we already know the buffer ID
			}

			// Prevent index to get out of bounds
			if (m_vBufferMM_ID > (spMesh->m_VertexArray->getVertexBufferSize() - 1)) {
				Logger::error("ModelInstance constructor error, detected m_vBufferMM_ID greater than VertexBuffer size, instance model will not display correctly!");
				m_vBufferMM_ID = 0;
			}
		}

		// Fill the stats
		m_stats.numTotalFaces = amount * m_pModel->m_statNumFaces;
		m_stats.numTotalVertices = amount * m_pModel->m_statNumVertices;

	}

	ModelInstance::~ModelInstance()
	{
		m_amount = 0;
	}

	void ModelInstance::PreCalc(float currentTime)
	{
		// Resolve the animated state of the model, which is shared by every instance.
		// The per-instance matrix buffer stays owned by updateMatrices(), which sections already
		// call after the expression that positions the instances - uploading it here as well
		// would push the same buffer to the GPU twice per frame.
		m_pModel->PreCalc(currentTime);
	}

	void ModelInstance::drawInstanced(SP_Shader shader, uint32_t startTexUnit)
	{
		// Send the Bones info to the Shader (gBones uniform), computed during PreCalc
		m_pModel->uploadBoneTransforms(shader);

		const bool gpuSkinned = shader->getUniformLocation("gBones") != -1;
		if (m_matricesDirty || m_uploadedPoseVersion != m_pModel->getPoseVersion() || m_uploadedGpuSkinned != gpuSkinned)
			uploadMatrices(gpuSkinned);

		for (const auto& spMesh : m_pModel->meshes) {
			const glm::mat4 meshTransform = m_pModel->getMeshTransform(*spMesh, gpuSkinned);
			for (uint32_t i = 0; i < m_amount; ++i) {
				DEMO->m_cameraManager.m_sceneView.add(m_pModel->m_matProjection, m_pModel->m_matView,
					m_pModelMatrix[i] * meshTransform, spMesh->m_boundsMin, spMesh->m_boundsMax);
			}

			spMesh->setMaterialShaderVars(shader, startTexUnit);

			// draw mesh
			spMesh->m_VertexArray->bind();
			glDrawElementsInstanced(
				GL_TRIANGLES,
				static_cast<GLsizei>(spMesh->m_indices.size()),
				GL_UNSIGNED_INT,
				0,
				static_cast<GLsizei>(m_amount)
			);

			spMesh->m_VertexArray->unbind();
		}
	}

	void ModelInstance::copyMatrices(int instance)
	{
		m_pPrevModelMatrix[instance] = m_pModelMatrix[instance];
	}

	void ModelInstance::updateMatrices()
	{
		// The upload needs to know if the shader applies the bones, so it happens in drawInstanced()
		m_matricesDirty = true;
	}

	void ModelInstance::uploadMatrices(bool gpuSkinned)
	{
		std::vector<glm::mat4> finalInstanceMatrices(m_amount);
		for (const auto& spMesh : m_pModel->meshes)
		{
			const glm::mat4 meshTransform = m_pModel->getMeshTransform(*spMesh, gpuSkinned);
			for (uint32_t i = 0; i < m_amount; ++i)
				finalInstanceMatrices[i] = m_pModelMatrix[i] * meshTransform;

			// Update matrices buffers to GPU
			const auto& VBs = spMesh->m_VertexArray->getVertexBuffers();
			VBs[m_vBufferMM_ID]->SetData(finalInstanceMatrices.data(), m_amount * sizeof(glm::mat4));
			VBs[m_vBufferMM_ID]->Unbind();
		}

		m_matricesDirty = false;
		m_uploadedPoseVersion = m_pModel->getPoseVersion();
		m_uploadedGpuSkinned = gpuSkinned;
	}

}
