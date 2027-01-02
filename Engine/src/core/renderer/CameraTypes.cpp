// CameraTypes.cpp
// Spontz Demogroup

#include "main.h"
#include "core/renderer/Camera.h"
#include "core/renderer/CameraTypes.h"

namespace Phoenix {

	/////////
	// Projection Free Camera: Like an "FPS" camera: The target is not locked, the target is changed with the Euler Angles
	CameraProjectionFPS::CameraProjectionFPS(glm::vec3 const& position)
	{
		Type = CameraType::PROJ_FPS;
		TypeStr = "Projection FPS";

		m_Position = position;
	}

	const glm::mat4 CameraProjectionFPS::getProjection()
	{
		return glm::perspective(glm::radians(m_Fov), DEMO->m_Window->GetFramebufferViewport().GetAspectRatio(), m_FrustumNear, m_FrustumFar);
	}

	const glm::mat4 CameraProjectionFPS::getView()
	{
		updateCameraVectors(); // Calculate the Front position considering the Euler angles
		return glm::lookAt(m_Position, m_Position + m_Front, m_Up);
	}

	void CameraProjectionFPS::processKeyboard(CameraMovement direction, float deltaTime)
	{
		const float velocity = m_MovementSpeed * deltaTime;
		const float velocity_roll = m_RollSpeed * deltaTime;


		switch (direction) {
		case CameraMovement::FORWARD:
			m_Position += m_Front * velocity;
			break;
		case CameraMovement::BACKWARD:
			m_Position -= m_Front * velocity;
			break;
		case CameraMovement::LEFT:
			m_Position -= m_Right * velocity;
			break;
		case CameraMovement::RIGHT:
			m_Position += m_Right * velocity;
			break;
		case CameraMovement::ROLL_LEFT:
			m_Roll += velocity_roll;
			break;
		case CameraMovement::ROLL_RIGHT:
			m_Roll -= velocity_roll;
			break;
		case CameraMovement::UP:
			m_Position += m_Up * velocity;
			break;
		case CameraMovement::DOWN:
			m_Position -= m_Up * velocity;
			break;
		}
		//updateCameraVectors();
	}

	void CameraProjectionFPS::processMouseMovement(float xoffset, float yoffset, bool constrainPitch)
	{
		xoffset *= m_MouseSensitivity;
		yoffset *= m_MouseSensitivity;

		m_Yaw += xoffset;
		m_Pitch += yoffset;

		// Make sure that when pitch is out of bounds, screen doesn't get flipped
		if (constrainPitch)
		{
			if (m_Pitch > 89.0f)
				m_Pitch = 89.0f;
			if (m_Pitch < -89.0f)
				m_Pitch = -89.0f;
		}

		// Update Front, Right and Up Vectors using the updated Euler angles
		//updateCameraVectors();
	}

	void CameraProjectionFPS::processMouseScroll(float yoffset)
	{
		m_Fov -= yoffset;
		if (m_Fov < 1.0f)
			m_Fov = 1.0f;
		if (m_Fov > 179.0f)
			m_Fov = 179.0f;
	}

	void CameraProjectionFPS::multiplyMovementSpeed(float speed)
	{
		m_MovementSpeed *= speed;
	}

	void CameraProjectionFPS::divideMovementSpeed(float speed)
	{
		m_MovementSpeed /= speed;
	}

	bool CameraProjectionFPS::capturePos(const std::string ID)
	{
		const std::string fileName = ID + "-" + "camera_fps.cam";
		const std::string s = "\t"; // Separator
		std::string dataRow;

		// Check if file exists, if not, adds the header
		if (!Utils::checkFileExists(fileName)) {
			Utils::appendIntoASCIIFile(fileName, ";cPosX\tcPosY\tcPosZ\tcUpX\tcUpY\tcUpZ\tcYaw\tcPitch\tcRoll\tcFov\tcNear\tcFar\n");
		}
		
		// Adds the row data
		dataRow = std::to_string(m_Position.x) + s + std::to_string(m_Position.y) + s + std::to_string(m_Position.z) + s + \
			std::to_string(m_Up.x) + s + std::to_string(m_Up.y) + s + std::to_string(m_Up.z) + s + \
			std::to_string(m_Yaw) + s + std::to_string(m_Pitch) + s + std::to_string(m_Roll) + s + \
			std::to_string(m_Fov) + s + std::to_string(m_FrustumNear) + s + std::to_string(m_FrustumFar) + "\n";

		return Utils::appendIntoASCIIFile(fileName, dataRow);
	}

	void CameraProjectionFPS::reset()
	{
		m_Position = DEFAULT_CAM_POSITION;
		m_Target = DEFAULT_CAM_TARGET;
		m_Up = DEFAULT_CAM_UP;
		m_WorldUp = DEFAULT_CAM_WORLD_UP;
		m_Right = DEFAULT_CAM_RIGHT;

		// Euler angles
		m_Yaw = DEFAULT_CAM_YAW;
		m_Pitch = DEFAULT_CAM_PITCH;
		m_Roll = DEFAULT_CAM_ROLL;
		m_Fov = DEFAULT_CAM_FOV;

		// Camera behaviour
		m_MovementSpeed = DEFAULT_CAM_MOVEMENT_SPEED;
		m_RollSpeed = DEFAULT_CAM_ROLL_SPEED;
		m_MouseSensitivity = DEFAULT_CAM_SENSITIVITY;

		// Frustum
		m_FrustumNear = DEFAULT_CAM_NEAR;
		m_FrustumFar = DEFAULT_CAM_FAR;
	}

	void CameraProjectionFPS::setRollMatrix(glm::mat3& m, glm::vec3 const& f)
	{
		float rcos = glm::cos(glm::radians(m_Roll));
		float rsin = glm::sin(glm::radians(m_Roll));

		m[0][0] = rcos + (1 - rcos) * f.x * f.x;
		m[0][1] = (1 - rcos) * f.x * f.y + rsin * f.z;
		m[0][2] = (1 - rcos) * f.z * f.x - rsin * f.y;

		m[1][0] = (1 - rcos) * f.x * f.y - rsin * f.z;
		m[1][1] = rcos + (1 - rcos) * f.y * f.y;
		m[1][2] = (1 - rcos) * f.z * f.y + rsin * f.x;

		m[2][0] = (1 - rcos) * f.x * f.z + rsin * f.y;
		m[2][1] = (1 - rcos) * f.y * f.z - rsin * f.x;
		m[2][2] = rcos + (1 - rcos) * f.z * f.z;
	}

	void CameraProjectionFPS::updateCameraVectors()
	{

		// Calculate the new Front vector
		glm::vec3 front;
		front.x = glm::cos(glm::radians(m_Yaw)) * glm::cos(glm::radians(m_Pitch));
		front.y = glm::sin(glm::radians(m_Pitch));
		front.z = glm::sin(glm::radians(m_Yaw)) * glm::cos(glm::radians(m_Pitch));
		m_Front = glm::normalize(front);

		//	control the rotate view
		glm::mat3 rollMatrix;
		setRollMatrix(rollMatrix, front);
		// Also re-calculate the Right and Up vector
		const glm::vec3 right = glm::cross(m_Front, rollMatrix * m_WorldUp);
		// There is no Right vector when looking exactly along the up direction: keep the previous one
		if (glm::dot(right, right) > 0.0f)
			m_Right = glm::normalize(right);  // Normalize the vectors, because their length gets closer to 0 the more you look up or down which results in slower movement.
		m_Up = glm::normalize(glm::cross(m_Right, m_Front));
	}

	void CameraProjectionFPS::setUpVector(glm::vec3 const& up)
	{
		// A null vector does not define a direction
		m_WorldUp = glm::length(up) > 0.0f ? glm::normalize(up) : DEFAULT_CAM_WORLD_UP;
	}


	/////////
	// Projection Target Camera: Similar to ProjectionFree camera, but target can be specified manually
	CameraProjectionTarget::CameraProjectionTarget(glm::vec3 const& position, glm::vec3 const& target)
	{
		Type = CameraType::PROJ_TARGET;
		TypeStr = "Projection target";

		m_Position = position;
		m_Target = target;
		m_Yaw = DEFAULT_CAM_YAW;
	}

	const glm::mat4 CameraProjectionTarget::getProjection()
	{
		return glm::perspective(glm::radians(m_Fov), DEMO->m_Window->GetFramebufferViewport().GetAspectRatio(), m_FrustumNear, m_FrustumFar);
	}

	const glm::mat4 CameraProjectionTarget::getView()
	{
		m_Front = glm::normalize(m_Target - m_Position);
		const auto m1 = glm::lookAt({ 0,0,0 }, m_Front, m_Up); // Up should be always normalized
		const auto mRot = glm::orientate4(glm::vec3(glm::radians(m_Pitch), glm::radians(m_Roll), glm::radians(m_Yaw)));
		const auto mTrans = glm::translate(-m_Position);
		// The extra angles rotate around the camera axes (after looking at the target), so roll
		// is a roll whatever direction the camera looks at
		return (mRot * m1 * mTrans);
	}

	void CameraProjectionTarget::processKeyboard(CameraMovement direction, float deltaTime)
	{
		const float velocity = m_MovementSpeed * deltaTime;
		const float velocity_roll = m_RollSpeed * deltaTime;


		switch (direction) {
		case CameraMovement::FORWARD:
			m_Position += glm::vec3(0,0,1) * velocity;
			break;
		case CameraMovement::BACKWARD:
			m_Position -= glm::vec3(0,0,1) * velocity;
			break;
		case CameraMovement::LEFT:
			m_Position -= glm::vec3(1, 0, 0) * velocity;
			break;
		case CameraMovement::RIGHT:
			m_Position += glm::vec3(1, 0, 0) * velocity;
			break;
		case CameraMovement::ROLL_LEFT:
			m_Roll += velocity_roll;
			break;
		case CameraMovement::ROLL_RIGHT:
			m_Roll -= velocity_roll;
			break;
		}
	}

	void CameraProjectionTarget::processMouseMovement(float xoffset, float yoffset, bool constrainPitch)
	{
		xoffset *= m_MouseSensitivity;
		yoffset *= m_MouseSensitivity;

		m_Yaw += xoffset;
		m_Pitch += yoffset;

		// Make sure that when pitch is out of bounds, screen doesn't get flipped
		if (constrainPitch)
		{
			if (m_Pitch > 89.0f)
				m_Pitch = 89.0f;
			if (m_Pitch < -89.0f)
				m_Pitch = -89.0f;
		}
	}

	void CameraProjectionTarget::processMouseScroll(float yoffset)
	{
		m_Fov -= yoffset;
		if (m_Fov < 1.0f)
			m_Fov = 1.0f;
		if (m_Fov > 179.0f)
			m_Fov = 179.0f;
	}

	void CameraProjectionTarget::multiplyMovementSpeed(float speed)
	{
		m_MovementSpeed *= speed;
	}

	void CameraProjectionTarget::divideMovementSpeed(float speed)
	{
		m_MovementSpeed /= speed;
	}

	bool CameraProjectionTarget::capturePos(const std::string ID)
	{
		const std::string fileName = ID + "-" + "camera_target.cam";
		const std::string s = "\t"; // Separator
		std::string dataRow;

		// Check if file exists, if not, adds the header
		if (!Utils::checkFileExists(fileName)) {
			Utils::appendIntoASCIIFile(fileName, ";cPosX\tcPosY\tcPosZ\tcTargetX\tcTargetY\tcTargetZ\tcYaw\tcPitch\tcRoll\tcFov\tcNear\tcFar\n");
		}

		// Adds the row data
		dataRow = std::to_string(m_Position.x) + s + std::to_string(m_Position.y) + s + std::to_string(m_Position.z) + s + \
			std::to_string(m_Target.x) + s + std::to_string(m_Target.y) + s + std::to_string(m_Target.z) + s + \
			std::to_string(m_Yaw) + s + std::to_string(m_Pitch) + s + std::to_string(m_Roll) + s + \
			std::to_string(m_Fov) + s + std::to_string(m_FrustumNear) + s + std::to_string(m_FrustumFar) + "\n";

		return Utils::appendIntoASCIIFile(fileName, dataRow);
	}

	void CameraProjectionTarget::reset()
	{
		m_Position = DEFAULT_CAM_POSITION;
		m_Target = DEFAULT_CAM_TARGET;
		m_Up = DEFAULT_CAM_UP;
		m_Right = DEFAULT_CAM_RIGHT;

		// Euler angles
		m_Yaw = DEFAULT_CAM_YAW;
		m_Pitch = DEFAULT_CAM_PITCH;
		m_Roll = DEFAULT_CAM_ROLL;
		m_Fov = DEFAULT_CAM_FOV;

		// Camera behaviour
		m_MovementSpeed = DEFAULT_CAM_MOVEMENT_SPEED;
		m_RollSpeed = DEFAULT_CAM_ROLL_SPEED;
		m_MouseSensitivity = DEFAULT_CAM_SENSITIVITY;

		// Frustum
		m_FrustumNear = DEFAULT_CAM_NEAR;
		m_FrustumFar = DEFAULT_CAM_FAR;
	}


	/////////
	// Orthogonal Camera
	CameraOrthogonal::CameraOrthogonal()
	{
		Type = CameraType::ORTHOGONAL;
		TypeStr = "Orthogonal";
	}

	const glm::mat4 CameraOrthogonal::getProjection()
	{
		return glm::ortho(-1, 1, 1, -1, -1, 2);
	}
	const glm::mat4 CameraOrthogonal::getView()
	{
		return glm::lookAt(glm::vec3(0, 0, 1), glm::vec3(0, 0, 0), glm::vec3(0, 1, 0));
	}

	/////////
	// Raw Matrix Camera
	CameraRawMatrix::CameraRawMatrix(glm::mat4 const& matrix)
	{
		Type = CameraType::RAW_MATRIX;
		TypeStr = "Raw Matrix";
		setViewMatrix(matrix);
	}

	const glm::mat4 CameraRawMatrix::getProjection()
	{
		return glm::perspective(
			glm::radians(m_Fov),
			DEMO->m_Window->GetFramebufferViewport().GetAspectRatio(),
			m_FrustumNear,
			m_FrustumFar
		);
	}

	const glm::mat4 CameraRawMatrix::getView()
	{
		return m_Matrix;
	}

	void CameraRawMatrix::setViewMatrix(glm::mat4 const& matrix)
	{
		m_Matrix = matrix;
		decomposeViewMatrix();
	}

	void CameraRawMatrix::decomposeViewMatrix()
	{
		// The view matrix maps world space into camera space, so its inverse is the camera
		// world matrix: its translation is the camera position and its basis columns are the
		// camera axes. OpenGL cameras look down their local -Z.
		const glm::mat4 world = glm::inverse(m_Matrix);

		m_Position = glm::vec3(world[3]);

		const glm::vec3 right = glm::vec3(world[0]);
		const glm::vec3 up = glm::vec3(world[1]);
		const glm::vec3 backward = glm::vec3(world[2]);

		// Normalize the basis: a camera has no meaningful scale, and the columns of an
		// exported node matrix are not guaranteed to be unit length
		const float lenRight = glm::length(right);
		const float lenUp = glm::length(up);
		const float lenBackward = glm::length(backward);
		if (lenRight <= glm::epsilon<float>() || lenUp <= glm::epsilon<float>() || lenBackward <= glm::epsilon<float>())
			return; // Degenerate basis: keep the previous state rather than emitting NaNs

		m_Right = right / lenRight;
		m_Up = up / lenUp;
		m_Front = -(backward / lenBackward);

		// Recover the Euler angles using the same convention as CameraProjectionFPS:
		//   front.x = cos(yaw) * cos(pitch), front.y = sin(pitch), front.z = sin(yaw) * cos(pitch)
		const float sinPitch = glm::clamp(m_Front.y, -1.0f, 1.0f);
		m_Pitch = glm::degrees(glm::asin(sinPitch));

		const float cosPitch = glm::sqrt(glm::max(0.0f, 1.0f - sinPitch * sinPitch));
		if (cosPitch > glm::epsilon<float>()) {
			m_Yaw = glm::degrees(glm::atan(m_Front.z, m_Front.x));

			// Roll is the rotation of the camera around its own front axis, measured against
			// the roll-free basis that the world up vector would produce
			const glm::vec3 rollFreeRight = glm::normalize(glm::cross(m_Front, DEFAULT_CAM_WORLD_UP));
			const glm::vec3 rollFreeUp = glm::normalize(glm::cross(rollFreeRight, m_Front));
			m_Roll = glm::degrees(glm::atan(glm::dot(m_Up, rollFreeRight), glm::dot(m_Up, rollFreeUp)));
		}
		else {
			// Looking straight up or down: yaw and roll describe the same rotation, so the
			// split is arbitrary. Attribute it all to yaw and keep roll at zero, which keeps
			// the recovered angles stable instead of flipping between frames.
			m_Yaw = glm::degrees(glm::atan(-m_Up.z * sinPitch, -m_Up.x * sinPitch));
			m_Roll = 0.0f;
		}
	}

}
