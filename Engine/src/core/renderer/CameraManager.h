// CameraManager.h
// Spontz Demogroup

#pragma once

#include "core/renderer/Camera.h"
#include "core/renderer/CameraTypes.h"

namespace Phoenix {

	// Camera and bounds of the models drawn in the current frame, for post-processing shaders
	struct SceneView final {
		bool		valid = false;
		glm::mat4	projection = glm::mat4(1.0f);
		glm::mat4	view = glm::mat4(1.0f);
		glm::vec3	boundsMin = glm::vec3(0.0f);
		glm::vec3	boundsMax = glm::vec3(0.0f);

		// Adds a mesh: its local bounds are placed with "model". The last camera wins.
		void add(const glm::mat4& projection, const glm::mat4& view, const glm::mat4& model, const glm::vec3& localMin, const glm::vec3& localMax);
	};
	
	class CameraManager {
		friend class MathDriver;
	public:

		SceneView	m_sceneView;

		CameraManager();
		~CameraManager();

		void init();
		void setInternalCameraAsActive();			// Sets Internal Camera as Active Camera
		void setActiveCamera(Camera* newCamera);	// Set the "newCamera" as Active camera
		// Called before a camera is destroyed: the active one must never dangle
		void releaseCamera(const Camera* camera) { if (m_pActiveCamera == camera) m_pActiveCamera = m_pInternalCamera; }
		void resetInternalCamera();
		void increaseInternalCameraSpeed(float value);
		void decreaseInternalCameraSpeed(float value);
		bool captureActiveCameraPosition(const std::string ID);
		void processKeyInternalCamera(CameraMovement direction, float deltaTime);
		void processMouseMovementInternalCamera(float xOffset, float yOffset);
		void processMouseScrollInternalCamera(float yOffset);

		Camera* getActiveCamera() { return m_pActiveCamera; };					// Get the Active Camera details
		Camera* getInternalCamera() { return m_pInternalCamera; };				// Get the Internal Camera details
		const glm::mat4 getActiveProjection() { return m_pActiveCamera->getProjection(); }
		const glm::mat4 getActiveView() { return m_pActiveCamera->getView(); }

		bool	m_bCapturePosition;		// Fag: Capture camera position

	private:
		Camera* m_pActiveCamera;		// Current Active Camera
		Camera* m_pActiveCameraExprTk;	// Current Active Camera, used in the Math driver
		Camera* m_pInternalCamera;		// Internal engine Camera, used when no camera is defined

	};
}