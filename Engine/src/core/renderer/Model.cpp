// Model.cpp
// Spontz Demogroup

#include "main.h"
#include "core/renderer/Texture.h"
#include "core/renderer/Shader.h"
#include "core/renderer/Mesh.h"
#include "core/renderer/Model.h"

#include <string>
#include <fstream>
#include <sstream>
#include <iostream>
#include <map>
#include <utility>
#include <vector>

namespace Phoenix {

	// For converting between ASSIMP and glm
	static inline glm::vec3 vec3_cast(const aiVector3D& v) { return glm::vec3(v.x, v.y, v.z); }
	static inline glm::vec2 vec2_cast(const aiVector3D& v) { return glm::vec2(v.x, v.y); }
	static inline glm::quat quat_cast(const aiQuaternion& q) { return glm::quat(q.w, q.x, q.y, q.z); }
	static inline glm::mat4 mat4_cast(const aiMatrix4x4& m) { return glm::transpose(glm::make_mat4(&m.a1)); }
	static inline glm::mat4 mat4_cast(const aiMatrix3x3& m) { return glm::transpose(glm::make_mat3(&m.a1)); }

	// View matrix of a camera defined relative to a node with the given world transform
	static glm::mat4 cameraViewMatrix(const glm::mat4& world, const glm::vec3& position, const glm::vec3& lookAt, const glm::vec3& up)
	{
		const glm::vec3 worldPosition = glm::vec3(world * glm::vec4(position, 1.0f));
		glm::vec3 worldForward = glm::mat3(world) * lookAt;
		glm::vec3 worldUp = glm::mat3(world) * up;

		worldForward = glm::length(worldForward) > 0.0f ? glm::normalize(worldForward) : glm::vec3(0.0f, 0.0f, -1.0f);
		worldUp = glm::length(worldUp) > 0.0f ? glm::normalize(worldUp) : glm::vec3(0.0f, 1.0f, 0.0f);
		if (std::abs(glm::dot(worldForward, worldUp)) > 0.9999f)
			worldUp = std::abs(worldForward.y) > 0.9f ? glm::vec3(0.0f, 0.0f, 1.0f) : glm::vec3(0.0f, 1.0f, 0.0f);

		return glm::lookAt(worldPosition, worldPosition + worldForward, worldUp);
	}

	Model::Model()
		:
		m_matProjection(glm::mat4(1)),
		m_matView(glm::mat4(1)),
		m_matBaseModel(glm::mat4(1)),
		m_matMVP(glm::mat4(1)),
		m_matPrevProjection(glm::mat4(1)),
		m_matPrevView(glm::mat4(1)),
		m_matPrevMVP(glm::mat4(1)),
		m_statNumAnimations(0),
		m_numBones(0),
		m_statNumCameras(0),
		m_statNumMeshes(0),
		m_statNumVertices(0),
		m_statNumFaces(0),
		m_statNumBones(0),
		m_pScene(nullptr),
		playAnimation(false),		// By default, animations are disabled
		useCamera(false),			// By default, we don't use the model camera
		m_currentAnimation(0),
		m_currentCamera(0),
		m_animDuration(0),
		m_bLoadedUniqueVertices(false)
	{
	}

	Model::~Model()
	{
		for (auto* pCamera : m_camera)
			delete pCamera;
		m_camera.clear();
		meshes.clear();
		directory = "";
		filename = "";
		filepath = "";
	}

	void Model::PreCalc(float currentTime)
	{
		// Resolve the animated state of the model: node hierarchy walk, bone transformations,
		// per-mesh animated transforms and the view matrix of every camera in the model file.
		// No GPU work is issued here, and no previous-frame matrix is advanced.
		if (playAnimation && isAnimationPlayable()) {
			const aiAnimation* pAnimation = m_pScene->mAnimations[m_currentAnimation];
			const float ticksPerSecond = static_cast<float>(pAnimation->mTicksPerSecond != 0 ? pAnimation->mTicksPerSecond : 25.0);
			float animationTime = static_cast<float>(fmod(currentTime * ticksPerSecond, m_animDuration));
			// fmod keeps the sign of the dividend, and the time comes from a script expression
			// that is not guaranteed to be positive, so wrap it back into [0, m_animDuration)
			if (animationTime < 0.0f)
				animationTime += static_cast<float>(m_animDuration);

			updatePose(pAnimation, animationTime);
			m_poseIsAnimated = true;
		}
		else if (m_poseIsAnimated) {
			updatePose(nullptr, 0.0f);
			m_poseIsAnimated = false;
		}

		// Capture the selected model camera so sections can feed it to their expressions
		resolveModelCamera();
	}

	bool Model::isAnimationPlayable()
	{
		if (!m_pScene || !m_pScene->HasAnimations())
			return false;

		// Without a valid duration the fmod of the animation time is a division by zero and yields NaN
		if (m_animDuration <= 0.0) {
			// Called once per frame, so report each offending animation only once
			if (m_lastInvalidAnimDuration != m_currentAnimation) {
				m_lastInvalidAnimDuration = m_currentAnimation;
				Logger::error("The animation number [{}] of the file [{}] has no valid duration, bone transformations will not be computed", m_currentAnimation, filename);
			}
			return false;
		}
		return true;
	}

	void Model::updatePose(const aiAnimation* pAnimation, float animationTime)
	{
		ReadNodeHeirarchy(pAnimation, animationTime, m_pScene->mRootNode, glm::mat4(1.0f));

		for (auto const& bone : m_boneInfoMap)
			m_boneTransforms[bone.second.id] = bone.second.FinalTransformation;

		++m_poseVersion;
	}

	glm::mat4 Model::getMeshTransform(const Mesh& mesh, bool gpuSkinned) const
	{
		return (gpuSkinned && mesh.isSkinned()) ? glm::mat4(1.0f) : mesh.m_matNodeAnimated;
	}

	void Model::resolveModelCamera()
	{
		m_modelCamera = ModelCameraState();

		if (!useCamera || m_currentCamera >= m_camera.size())
			return;

		Camera* pCamera = m_camera[m_currentCamera];
		if (!pCamera)
			return;

		m_modelCamera.valid = true;
		m_modelCamera.view = pCamera->getView();
		m_modelCamera.position = pCamera->getPosition();
		m_modelCamera.front = pCamera->getFront();
		m_modelCamera.up = pCamera->getUpVector();
		m_modelCamera.yaw = pCamera->getYaw();
		m_modelCamera.pitch = pCamera->getPitch();
		m_modelCamera.roll = pCamera->getRoll();
		m_modelCamera.fov = pCamera->getFov();
	}

	Camera* Model::getSelectedCamera() const
	{
		if (!useCamera || m_currentCamera >= m_camera.size())
			return nullptr;
		return m_camera[m_currentCamera];
	}

	void Model::uploadBoneTransforms(SP_Shader shader)
	{
		// Uploaded even when not animating: the uniform keeps the values of the last model drawn with this shader
		if (!m_boneTransforms.empty())
			shader->setValue("gBones", m_boneTransforms[0], (GLsizei)m_boneTransforms.size());
	}

	void Model::Draw(SP_Shader shader, uint32_t startTexUnit)
	{
		// If we use camera, override the matrix view with the camera resolved by PreCalc
		if (m_modelCamera.valid)
			m_matView = m_modelCamera.view;

		// Send the Bones info to the Shader (gBones uniform), computed during PreCalc
		uploadBoneTransforms(shader);

		// Send the matrices
		shader->setValue("projection", m_matProjection);// TODO: Not to be stored here: What happens if we are drawing multiple instances of the same object?
		shader->setValue("view", m_matView);

		// Find Shader and do the matrix stuff
		shader->setValue("prev_projection", m_matPrevProjection);// TODO: Not to be stored here: What happens if we are drawing multiple instances of the same object?
		shader->setValue("prev_view", m_matPrevView);

		const bool gpuSkinned = shader->getUniformLocation("gBones") != -1;

		// Then, send the model matrice of each mesh and draw them
		drawOpaqueFirst(meshes, [&](size_t meshIndex) {
			const auto& mesh = meshes[meshIndex];
			// Compose the final model matrix from the base transform given by the section and the
			// node transform resolved for this frame. Keeping these separate lets a single PreCalc
			// serve every draw of this model, even when the base transform changes per instance.
			mesh->m_matModel = m_matBaseModel * getMeshTransform(*mesh, gpuSkinned);

			// Send model matrix
			shader->setValue("model", mesh->m_matModel);
			m_matMVP = m_matProjection * m_matView * mesh->m_matModel;
			shader->setValue("MVP", m_matMVP);

			// Send previous model matrix
			shader->setValue("prev_model", mesh->m_matPrevModel);
			m_matPrevMVP = m_matPrevProjection * m_matPrevView * mesh->m_matPrevModel;
			shader->setValue("prev_MVP", m_matPrevMVP);
			mesh->m_matPrevModel = mesh->m_matModel;

			// Draw
			DEMO->m_cameraManager.m_sceneView.add(m_matProjection, m_matView, mesh->m_matModel, mesh->m_boundsMin, mesh->m_boundsMax);
			mesh->Draw(shader, startTexUnit);
		});

		m_matPrevProjection = m_matProjection;
		m_matPrevView = m_matView;
	}

	void Model::setAnimation(unsigned int a)
	{
		if (a < m_statNumAnimations) {
			m_currentAnimation = a;
			m_animDuration = m_pScene->mAnimations[m_currentAnimation]->mDuration; // Load anim duration
		}
		// Sections call this once per frame, so report each invalid value only once
		else if (m_lastInvalidAnimation != a) {
			m_lastInvalidAnimation = a;
			Logger::error("The animation number [{}] is not available in the file [{}]", a, filename);
		}
	}

	float Model::getAnimationDuration() const
	{
		if (!m_pScene || m_currentAnimation >= m_pScene->mNumAnimations || m_animDuration <= 0.0)
			return 0.0f;

		const double ticksPerSecond = m_pScene->mAnimations[m_currentAnimation]->mTicksPerSecond;
		return static_cast<float>(m_animDuration / (ticksPerSecond != 0.0 ? ticksPerSecond : 25.0));
	}

	void Model::setCamera(unsigned int c)
	{
		if (c < m_statNumCameras) {
			useCamera = true;
			m_currentCamera = c;
		}
		else {
			useCamera = false;
			m_currentCamera = 0;
			// Sections call this once per frame, so report each invalid value only once
			if (m_lastInvalidCamera != c) {
				m_lastInvalidCamera = c;
				Logger::error("The camera number [{}] is not available in the file [{}]", c, filename);
			}
		}
	}

	void Model::loadUniqueVertices()
	{
		if (!m_bLoadedUniqueVertices) {
			for (auto& mesh : meshes) {
				mesh->loadUniqueVerticesPos();
			}
			m_bLoadedUniqueVertices = true;
		}
	}

	// Returns false if model has not been properly loaded
	bool Model::Load(std::string_view path)
	{
		filepath = path;

		// Load file
		unsigned int importerFlags =
			aiProcess_CalcTangentSpace |			// Calc tangents and bitangents
			aiProcess_Triangulate |					// Force all faces to be triangles
			aiProcess_GenSmoothNormals |			// Generate Smooth normals
			aiProcess_FlipUVs |						// Flip UV's coordinates
			aiProcess_LimitBoneWeights |			// limit bone weights to 4 per vertex
			aiProcess_JoinIdenticalVertices |		// JoinIdenticalVertices does not work? https://github.com/assimp/assimp/issues/2006| --> This reduces the geometry a lot!
			aiProcess_GenUVCoords |					// convert spherical, cylindrical, box and planar mapping to proper UVs
			aiProcess_TransformUVCoords |			// preprocess UV transformations (scaling, translation ...)
			aiProcess_OptimizeMeshes |				// join small meshes, if possible
			aiProcess_OptimizeGraph |				// Optimize hierarchy
			aiProcess_SplitByBoneCount |			// split meshes with too many bones. Necessary for our (limited) hardware skinning shader
			aiProcess_FindInstances |				// search for instanced meshes and remove them by references to one master
			aiProcess_ValidateDataStructure |		// perform a full validation of the loader's output
			aiProcess_ImproveCacheLocality |		// improve the cache locality of the output vertices
			aiProcess_RemoveRedundantMaterials |	// remove redundant materials
			aiProcess_FindDegenerates |				// remove degenerated polygons from the import
			//aiProcess_FindInvalidData |			// detect invalid model data, such as invalid normal vectors --> Sometimes this give errors on models with animations
			0;

		m_pScene = m_Importer.ReadFile(filepath, importerFlags);

		// check for errors
		if (!m_pScene || m_pScene->mFlags & AI_SCENE_FLAGS_INCOMPLETE || !m_pScene->mRootNode) // if is Not Zero
		{
			Logger::error("Error loading file [{}]: {}", filepath, m_Importer.GetErrorString());
			return false;
		}
		// retrieve the directory path of the filepath and the filename (without the data folder, because each loader adds the data folder)
		directory = filepath.substr(0, filepath.find_last_of('/'));
		filename = filepath.substr(filepath.find_last_of('/') + 1, filepath.length());
		Logger::info(LogLevel::low, "Loading Model: {}", filename);

		m_materials.clear();
		m_materials.resize(m_pScene->mNumMaterials);
		for (unsigned int i = 0; i < m_pScene->mNumMaterials; ++i)
			m_materials[i].Load(m_pScene->mMaterials[i], m_pScene, directory, filename);

		// process ASSIMP's root node recursively
		processNode(m_pScene->mRootNode, m_pScene, glm::mat4(1.0f));

		// Get the cameras
		processCameras(m_pScene);

		// COmpute the stats of the Model
		getStats();

		// Place cameras and bones in the rest pose
		updatePose(nullptr, 0.0f);
		computeSkinnedBounds();

		return true;
	}

	// Processes scene cameras
	void Model::processCameras(const aiScene* scene)
	{
		m_statNumCameras = m_pScene->mNumCameras;
		for (unsigned int i = 0; i < m_pScene->mNumCameras; i++)
		{
			aiCamera* aiCam = m_pScene->mCameras[i];

			// Position, direction and up are relative to the node named like the camera
			CameraSource source;
			source.node = scene->mRootNode->FindNode(aiCam->mName);
			source.position = vec3_cast(aiCam->mPosition);
			source.lookAt = vec3_cast(aiCam->mLookAt);	// Direction the camera looks at
			source.up = vec3_cast(aiCam->mUp);

			// Build the view matrix ourselves instead of using aiCamera::GetCameraMatrix: Assimp
			// stores the look direction as the +Z axis, while OpenGL looks down -Z.
			Camera* cam = new CameraRawMatrix(cameraViewMatrix(glm::mat4(1.0f), source.position, source.lookAt, source.up));
			cam->TypeStr = aiCam->mName.C_Str();

			// Assimp importers report the full horizontal field of view, while the engine stores
			// the full vertical one (in degrees), as expected by glm::perspective
			if (aiCam->mHorizontalFOV > 0.0f) {
				const float aspect = aiCam->mAspect > 0.0f ? aiCam->mAspect : 1.0f;
				cam->setFov(glm::degrees(2.0f * glm::atan(glm::tan(aiCam->mHorizontalFOV * 0.5f) / aspect)));
			}
			if (aiCam->mClipPlaneNear > 0.0f && aiCam->mClipPlaneFar > aiCam->mClipPlaneNear)
				cam->setFrustum(aiCam->mClipPlaneNear, aiCam->mClipPlaneFar);

			m_camera.emplace_back(cam);
			m_cameraSources.emplace_back(source);
		}
	}


	void Model::getStats()
	{
		// Count total number of meshes and their vertices
		m_statNumMeshes = static_cast<unsigned int>(meshes.size());
		m_statNumVertices = 0;
		m_statNumFaces = 0;
		for (uint32_t i = 0; i < m_statNumMeshes; i++) {
			m_statNumVertices += meshes[i]->m_numVertices;
			m_statNumFaces += meshes[i]->m_numFaces;
		}
			

		// Count total number of animations
		m_statNumAnimations = m_pScene->mNumAnimations;

		m_statNumCameras = m_pScene->mNumCameras;

		m_statNumBones = m_numBones;
	}

	// Processes a node in a recursive fashion. Processes each individual mesh located at the node and repeats this process on its children nodes (if any)
	void Model::processNode(aiNode* node, const aiScene* scene, const glm::mat4& parentTransform)
	{
		const glm::mat4 nodeLocalTransform = mat4_cast(node->mTransformation);
		const glm::mat4 nodeGlobalTransform = parentTransform * nodeLocalTransform;

		// process each mesh located at the current node
		for (unsigned int i = 0; i < node->mNumMeshes; i++)
		{
			// the node object only contains indices to index the actual objects in the scene. 
			// the scene contains all the data, node is just to keep stuff organized (like relations between nodes).
			aiMesh* mesh = scene->mMeshes[node->mMeshes[i]];
			Logger::info(LogLevel::low, "Reading node name: {}", node->mName.data);
			meshes.emplace_back(processMesh(node->mName.data, mesh, nodeGlobalTransform));
			m_meshNodes.emplace_back(node);
		}
		// after we've processed all of the meshes (if any) we then recursively process each of the children nodes
		for (unsigned int i = 0; i < node->mNumChildren; i++)
		{
			processNode(node->mChildren[i], scene, nodeGlobalTransform);
		}
	}


	SP_Mesh Model::processMesh(std::string nodeName, aiMesh* mesh, const glm::mat4& nodeGlobalTransform)
	{
		// data to fill
		std::vector<Vertex> vertices;
		std::vector<unsigned int> indices;

		Logger::info(LogLevel::low, "Loading mesh: {}", mesh->mName.C_Str());

		if (mesh->HasNormals() == false)
			Logger::error("The loaded mesh has no Normal info.");

		if (mesh->HasTangentsAndBitangents() == false)
			Logger::info(LogLevel::med, "Warning, the loaded mesh has no Tangents and BiTangents! Normal will be copied there.");

		vertices.reserve(mesh->mNumVertices);			// Allocate memory so we avoid resizing the vector each time
		// Walk through each of the mesh's vertices
		for (unsigned int i = 0; i < mesh->mNumVertices; i++)
		{
			Vertex vertex;
			glm::vec3 vector; // we declare a placeholder vector since assimp uses its own vector class that doesn't directly convert to glm's vec3 class so we transfer the data to this placeholder glm::vec3 first.
			// positions
			vector.x = mesh->mVertices[i].x;
			vector.y = mesh->mVertices[i].y;
			vector.z = mesh->mVertices[i].z;
			vertex.Position = vector;
			// normals
			if (mesh->HasNormals()) {
				vector.x = mesh->mNormals[i].x;
				vector.y = mesh->mNormals[i].y;
				vector.z = mesh->mNormals[i].z;
				vertex.Normal = vector;
			}
			else
				vertex.Normal = glm::vec3(0, 0, 0);

			// texture coordinates
			if (mesh->mTextureCoords[0]) // does the mesh contain texture coordinates?
			{
				glm::vec2 vec;
				// a vertex can contain up to 8 different texture coordinates. We thus make the assumption that we won't 
				// use models where a vertex can have multiple texture coordinates so we always take the first set (0).
				vec.x = mesh->mTextureCoords[0][i].x;
				vec.y = mesh->mTextureCoords[0][i].y;
				vertex.TexCoords = vec;
			}
			else
				vertex.TexCoords = glm::vec2(0, 0);
			if (mesh->HasTangentsAndBitangents()) {
				// tangent
				vector.x = mesh->mTangents[i].x;
				vector.y = mesh->mTangents[i].y;
				vector.z = mesh->mTangents[i].z;
				vertex.Tangent = vector;
				// bitangent
				vector.x = mesh->mBitangents[i].x;
				vector.y = mesh->mBitangents[i].y;
				vector.z = mesh->mBitangents[i].z;
				vertex.Bitangent = vector;
			}
			else {
				vertex.Tangent = glm::vec3(0, 0, 0);
				vertex.Bitangent = glm::vec3(0, 0, 0);
			}

			vertices.emplace_back(vertex);
		}

		// now wak through each of the mesh's faces (a face is a mesh its triangle) and retrieve the corresponding vertex indices.
		uint32_t numTotalIndices = 0;
		for (uint32_t i = 0; i < mesh->mNumFaces; i++) {
			numTotalIndices += mesh->mFaces[i].mNumIndices;
		}

		// Allocate memory so we avoid resizing the vector each time
		indices.reserve(numTotalIndices);
				
		for (unsigned int i = 0; i < mesh->mNumFaces; i++) {
			aiFace face = mesh->mFaces[i];

			// retrieve all indices of the face and store them in the indices vector
			for (unsigned int j = 0; j < face.mNumIndices; j++)
				indices.emplace_back(face.mIndices[j]);
		}

		// Process Bones of this mesh and loads it into the "BoneInfo" and "BoneMapping" lists
		// BoneInfo and BoneMapping are like an indexed database of bones (TODO: Put all the Bones stuff in a Class)
		for (unsigned int boneIndex = 0; boneIndex < mesh->mNumBones; ++boneIndex)
		{
			int boneID = -1;
			std::string boneName(mesh->mBones[boneIndex]->mName.C_Str());

			if (m_boneInfoMap.find(boneName) == m_boneInfoMap.end())
			{
				// Allocate an index for the new bone
				BoneInfo bi;
				bi.id = m_numBones;
				bi.BoneOffset = mat4_cast(mesh->mBones[boneIndex]->mOffsetMatrix);
				// Store the bone mapping: Bone Name + Bone Position in array
				m_boneInfoMap[boneName] = bi;
				boneID = m_numBones;
				m_numBones++;

				// Allocate space for the bone transformation matrix
				m_boneTransforms.emplace_back(glm::mat4(1.0f));
			}
			else
			{
				boneID = m_boneInfoMap[boneName].id;
			}

			auto weights = mesh->mBones[boneIndex]->mWeights;
			auto numWeights = mesh->mBones[boneIndex]->mNumWeights;
			
			for (uint32_t weightIndex = 0; weightIndex < numWeights; ++weightIndex)
			{
				unsigned int VertexID = weights[weightIndex].mVertexId;
				float Weight = weights[weightIndex].mWeight;
				vertices[VertexID].Bone.AddBoneData(boneID, Weight);
			}
		}

		// return a mesh object created from the extracted mesh data
		return std::make_shared<Mesh>(
			nodeName,
			mesh,
			std::move(vertices),
			std::move(indices),
			m_materials[mesh->mMaterialIndex],
			nodeGlobalTransform
			);
	}

	void Model::ReadNodeHeirarchy(const aiAnimation* pAnimation, float AnimationTime, const aiNode* pNode, const glm::mat4& ParentTransform)
	{
		std::string NodeName(pNode->mName.data);

		glm::mat4 NodeTransformation = mat4_cast(pNode->mTransformation);

		const aiNodeAnim* pNodeAnim = pAnimation ? FindNodeAnim(pAnimation, NodeName) : nullptr;

		if (pNodeAnim) {
			// Interpolate scaling and generate scaling transformation matrix
			aiVector3D Scaling;
			CalcInterpolatedScaling(Scaling, AnimationTime, pNodeAnim);
			glm::vec3 scale = glm::vec3(Scaling.x, Scaling.y, Scaling.z);
			glm::mat4 ScalingM = glm::scale(glm::mat4(1.0f), scale);

			// Interpolate rotation and generate rotation transformation matrix
			aiQuaternion RotationQ;
			CalcInterpolatedRotation(RotationQ, AnimationTime, pNodeAnim);
			glm::quat rotation = quat_cast(RotationQ);
			glm::mat4 RotationM = glm::toMat4(rotation);

			// Interpolate translation and generate translation transformation matrix
			aiVector3D Translation;
			CalcInterpolatedPosition(Translation, AnimationTime, pNodeAnim);
			glm::vec3 translation = glm::vec3(Translation.x, Translation.y, Translation.z);
			glm::mat4 TranslationM = glm::translate(glm::mat4(1.0f), translation);
			/*
			// Show debug info
			Logger::info(LogLevel::low, "Node Anim: %s, second: %.3f", pNodeAnim->mNodeName.data, AnimationTime);
			Logger::info(LogLevel::low, "S: %.3f, %.3f, %.3f", scale.x, scale.y, scale.z);
			Logger::info(LogLevel::low, "R: %.3f, %.3f, %.3f, %.3f", RotationQ.x, RotationQ.y, RotationQ.z, RotationQ.w);
			Logger::info(LogLevel::low, "T: %.3f, %.3f, %.3f", translation.x, translation.y, translation.z);
			*/
			// Combine the above transformations
			NodeTransformation = TranslationM * RotationM * ScalingM;
		}

		// Combine with node Transformation with Parent Transformation
		glm::mat4 GlobalTransformation = ParentTransform * NodeTransformation;


		// Store the node transform of the corresponding meshes.
		// This is an assignment, not an accumulation: the result must stay independent of
		// m_matBaseModel so a single precalculation can serve every draw of this model.
		// Nodes are matched by address because several nodes may share a name.
		for (size_t i = 0; i < m_meshNodes.size(); i++) {
			if (m_meshNodes[i] == pNode)
				meshes[i]->m_matNodeAnimated = GlobalTransformation;
		}

		for (size_t i = 0; i < m_cameraSources.size(); i++) {
			const CameraSource& source = m_cameraSources[i];
			if (source.node == pNode)
				m_camera[i]->setViewMatrix(cameraViewMatrix(GlobalTransformation, source.position, source.lookAt, source.up));
		}

		// Bones go from mesh space to model space, so skinned meshes need no node transform
		const auto bone = m_boneInfoMap.find(NodeName);
		if (bone != m_boneInfoMap.end())
			bone->second.FinalTransformation = GlobalTransformation * bone->second.BoneOffset;

		for (unsigned int i = 0; i < pNode->mNumChildren; i++) {
			ReadNodeHeirarchy(pAnimation, AnimationTime, pNode->mChildren[i], GlobalTransformation);
		}
	}

	void Model::computeSkinnedBounds()
	{
		for (auto& mesh : meshes) {
			if (mesh->isSkinned())
				mesh->computeBounds(m_boneTransforms);
		}
	}

	// Bone position formulas
	unsigned int Model::FindPosition(float AnimationTime, const aiNodeAnim* pNodeAnim)
	{
		assert(pNodeAnim->mNumPositionKeys >= 2);

		for (unsigned int i = 0; i < pNodeAnim->mNumPositionKeys - 1; i++)
		{
			if (AnimationTime < (float)pNodeAnim->mPositionKeys[i + 1].mTime) {
				return i;
			}
		}
		// The time is past the last key of this channel: hold the last valid segment.
		// Callers only reach this point when mNumPositionKeys >= 2
		return pNodeAnim->mNumPositionKeys - 2;
	}

	unsigned int Model::FindRotation(float AnimationTime, const aiNodeAnim* pNodeAnim)
	{
		assert(pNodeAnim->mNumRotationKeys >= 2);

		for (unsigned int i = 0; i < pNodeAnim->mNumRotationKeys - 1; i++) {
			if (AnimationTime < (float)pNodeAnim->mRotationKeys[i + 1].mTime) {
				return i;
			}
		}
		// The time is past the last key of this channel: hold the last valid segment.
		// Callers only reach this point when mNumRotationKeys >= 2
		return pNodeAnim->mNumRotationKeys - 2;
	}

	unsigned int Model::FindScaling(float AnimationTime, const aiNodeAnim* pNodeAnim)
	{
		assert(pNodeAnim->mNumScalingKeys >= 2);

		for (unsigned int i = 0; i < pNodeAnim->mNumScalingKeys - 1; i++) {
			if (AnimationTime < (float)pNodeAnim->mScalingKeys[i + 1].mTime) {
				return i;
			}
		}
		// The time is past the last key of this channel: hold the last valid segment.
		// Callers only reach this point when mNumScalingKeys >= 2
		return pNodeAnim->mNumScalingKeys - 2;
	}

	void Model::CalcInterpolatedPosition(aiVector3D& Out, float AnimationTime, const aiNodeAnim* pNodeAnim)
	{
		if (pNodeAnim->mNumPositionKeys == 0) {
			Out = aiVector3D(0.0f, 0.0f, 0.0f);
			return;
		}

		if (pNodeAnim->mNumPositionKeys == 1) {
			Out = pNodeAnim->mPositionKeys[0].mValue;
			return;
		}

		unsigned int PositionIndex = FindPosition(AnimationTime, pNodeAnim);
		unsigned int NextPositionIndex = (PositionIndex + 1);
		assert(NextPositionIndex < pNodeAnim->mNumPositionKeys);
		float DeltaTime = (float)(pNodeAnim->mPositionKeys[NextPositionIndex].mTime - pNodeAnim->mPositionKeys[PositionIndex].mTime);
		// A channel can start after the animation start or end before its end, so hold the
		// boundary key instead of extrapolating. Keys sharing a timestamp give DeltaTime 0
		float Factor = 0.0f;
		if (DeltaTime > 0.0f)
			Factor = glm::clamp((AnimationTime - (float)pNodeAnim->mPositionKeys[PositionIndex].mTime) / DeltaTime, 0.0f, 1.0f);
		const aiVector3D& Start = pNodeAnim->mPositionKeys[PositionIndex].mValue;
		const aiVector3D& End = pNodeAnim->mPositionKeys[NextPositionIndex].mValue;
		aiVector3D Delta = End - Start;
		Out = Start + Factor * Delta;
	}

	void Model::CalcInterpolatedRotation(aiQuaternion& Out, float AnimationTime, const aiNodeAnim* pNodeAnim)
	{
		if (pNodeAnim->mNumRotationKeys == 0) {
			Out = aiQuaternion(1.0f, 0.0f, 0.0f, 0.0f);
			return;
		}

		// we need at least two values to interpolate...
		if (pNodeAnim->mNumRotationKeys == 1) {
			Out = pNodeAnim->mRotationKeys[0].mValue;
			return;
		}

		unsigned int RotationIndex = FindRotation(AnimationTime, pNodeAnim);
		unsigned int NextRotationIndex = (RotationIndex + 1);
		assert(NextRotationIndex < pNodeAnim->mNumRotationKeys);
		float DeltaTime = (float)(pNodeAnim->mRotationKeys[NextRotationIndex].mTime - pNodeAnim->mRotationKeys[RotationIndex].mTime);
		// A channel can start after the animation start or end before its end, so hold the
		// boundary key instead of extrapolating. Keys sharing a timestamp give DeltaTime 0
		float Factor = 0.0f;
		if (DeltaTime > 0.0f)
			Factor = glm::clamp((AnimationTime - (float)pNodeAnim->mRotationKeys[RotationIndex].mTime) / DeltaTime, 0.0f, 1.0f);
		const aiQuaternion& StartRotationQ = pNodeAnim->mRotationKeys[RotationIndex].mValue;
		const aiQuaternion& EndRotationQ = pNodeAnim->mRotationKeys[NextRotationIndex].mValue;
		aiQuaternion::Interpolate(Out, StartRotationQ, EndRotationQ, Factor);
		Out = Out.Normalize();
		/*Logger::info(LogLevel::low, "rot: factor: %.3f", Factor);
		Logger::info(LogLevel::low, "rot: Start: %.3f, %.3f, %.3f, %.3f", StartRotationQ.x, StartRotationQ.y, StartRotationQ.z, StartRotationQ.w);
		Logger::info(LogLevel::low, "rot: End:   %.3f, %.3f, %.3f, %.3f", EndRotationQ.x, EndRotationQ.y, EndRotationQ.z, EndRotationQ.w);
		Logger::info(LogLevel::low, "rot: Out:   %.3f, %.3f, %.3f, %.3f", Out.x, Out.y, Out.z, Out.w);
		*/
	}

	void Model::CalcInterpolatedScaling(aiVector3D& Out, float AnimationTime, const aiNodeAnim* pNodeAnim)
	{
		if (pNodeAnim->mNumScalingKeys == 0) {
			Out = aiVector3D(1.0f, 1.0f, 1.0f);
			return;
		}

		if (pNodeAnim->mNumScalingKeys == 1) {
			Out = pNodeAnim->mScalingKeys[0].mValue;
			return;
		}

		unsigned int ScalingIndex = FindScaling(AnimationTime, pNodeAnim);
		unsigned int NextScalingIndex = (ScalingIndex + 1);
		assert(NextScalingIndex < pNodeAnim->mNumScalingKeys);
		float DeltaTime = (float)(pNodeAnim->mScalingKeys[NextScalingIndex].mTime - pNodeAnim->mScalingKeys[ScalingIndex].mTime);
		// A channel can start after the animation start or end before its end, so hold the
		// boundary key instead of extrapolating. Keys sharing a timestamp give DeltaTime 0
		float Factor = 0.0f;
		if (DeltaTime > 0.0f)
			Factor = glm::clamp((AnimationTime - (float)pNodeAnim->mScalingKeys[ScalingIndex].mTime) / DeltaTime, 0.0f, 1.0f);
		const aiVector3D& Start = pNodeAnim->mScalingKeys[ScalingIndex].mValue;
		const aiVector3D& End = pNodeAnim->mScalingKeys[NextScalingIndex].mValue;
		aiVector3D Delta = End - Start;
		Out = Start + Factor * Delta;
	}

	const aiNodeAnim* Model::FindNodeAnim(const aiAnimation* pAnimation, const std::string NodeName)
	{
		for (unsigned int i = 0; i < pAnimation->mNumChannels; i++) {
			const aiNodeAnim* pNodeAnim = pAnimation->mChannels[i];

			if (std::string(pNodeAnim->mNodeName.data) == NodeName) {
				return pNodeAnim;
			}
		}

		return NULL;
	}
}