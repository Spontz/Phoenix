#include "main.h"
#include "core/drivers/mathdriver.h"
#include "core/renderer/ShaderVars.h"

namespace Phoenix {

	class sCameraTarget final : public Section {

	// Defines the camera mode
	enum class CameraMode : int {
		FREE = 0,
		ONLY_SPLINE = 1,
		ONLY_FORMULA = 2,
		SPLINE_AND_FORMULA = 3
	};

	public:
		sCameraTarget();
		~sCameraTarget();

	public:
		bool		load();
		void		init();
		void		exec();
		void		loadDebugStatic();
		std::string debug();

	private:
		Camera*		m_pCam = nullptr;
		CameraMode	m_iCameraMode = CameraMode::FREE;

		glm::vec3	m_vCamPos = CameraProjectionTarget::DEFAULT_CAM_POSITION;
		glm::vec3	m_vCamTarget = CameraProjectionTarget::DEFAULT_CAM_TARGET;

		float		m_fCamYaw = CameraProjectionTarget::DEFAULT_CAM_YAW;
		float		m_fCamPitch = CameraProjectionTarget::DEFAULT_CAM_PITCH;
		float		m_fCamRoll = CameraProjectionTarget::DEFAULT_CAM_ROLL;
		float		m_fCamFov = CameraProjectionTarget::DEFAULT_CAM_FOV;
		float		m_fCamFrustumNear = CameraProjectionTarget::DEFAULT_CAM_NEAR;
		float		m_fCamFrustumFar = CameraProjectionTarget::DEFAULT_CAM_FAR;

		// Final cam position variables
		glm::vec3	m_vCamFinalPos = CameraProjectionTarget::DEFAULT_CAM_POSITION;
		glm::vec3	m_vCamFinalTarget = CameraProjectionTarget::DEFAULT_CAM_TARGET;

		float		m_fCamFinalYaw = CameraProjectionTarget::DEFAULT_CAM_YAW;
		float		m_fCamFinalPitch = CameraProjectionTarget::DEFAULT_CAM_PITCH;
		float		m_fCamFinalRoll = CameraProjectionTarget::DEFAULT_CAM_ROLL;
		float		m_fCamFinalFov = CameraProjectionTarget::DEFAULT_CAM_FOV;
		float		m_fCamFinalFrustumNear = CameraProjectionTarget::DEFAULT_CAM_NEAR;
		float		m_fCamFinalFrustumFar = CameraProjectionTarget::DEFAULT_CAM_FAR;

		MathDriver* m_pExprCamera = nullptr;	// An equation containing the calculations of the camera
	};

	// ******************************************************************

	Section* instance_cameraTarget()
	{
		return new sCameraTarget();
	}

	sCameraTarget::sCameraTarget()
	{
		type = SectionType::CameraTarget;
	}

	sCameraTarget::~sCameraTarget()
	{
		if (m_pExprCamera)
			delete m_pExprCamera;
		if (m_pCam) {
			m_demo.m_cameraManager.releaseCamera(m_pCam);
			delete m_pCam;
		}
	}

	bool sCameraTarget::load()
	{
		// script validation
		if ((param.size() != 1)) {
			Logger::error("Camera Target [{}]: 1 param needed (the camera mode has not been defined)", identifier);
			return false;
		}

		// Load parameter: Camera mode
		m_iCameraMode = static_cast<CameraMode>(param[0]);

		// Do validations
		switch (m_iCameraMode)
		{
		case CameraMode::FREE:
			break;
		case CameraMode::ONLY_SPLINE:
			if (spline.size() == 0) {
				Logger::error("Camera Target [{}]: Spline mode: a spline file is needed (camera file)", identifier);
				return false;
			}
			break;
		case CameraMode::ONLY_FORMULA:
			if (expressionRun == "") {
				Logger::error("Camera Target [{}]: Formula mode: expression block is empty", identifier);
				return false;
			}
			break;
		case CameraMode::SPLINE_AND_FORMULA:
			if ((spline.size() == 0) || (expressionRun == "")) {
				Logger::error("Camera Target [{}]: Spline and Formula mode: spline and expression block are needed", identifier);
				return false;
			}
			break;
		default:
			Logger::error("Camera Target [{}]: Camera mode not supported", identifier);
			return false;
			break;
		}

		// Load the camera splines (if any), only if we are going to use the spline formula
		if ((m_iCameraMode == CameraMode::ONLY_SPLINE) || (m_iCameraMode == CameraMode::SPLINE_AND_FORMULA)) {
			for (int i = 0; i < spline.size(); i++) {
				if (spline[i]->load() == false) {
					Logger::error("Camera Target [{}]: Spline not loaded", identifier);
					return false;
				}
			}
		}
		
		// Load the camera modifiers (based in formulas)
		m_pExprCamera = new MathDriver(this);

		m_pExprCamera->expression = expressionRun;

		// Camera (spline) variables
		m_pExprCamera->SymbolTable.add_variable("cPosX", m_vCamPos.x);
		m_pExprCamera->SymbolTable.add_variable("cPosY", m_vCamPos.y);
		m_pExprCamera->SymbolTable.add_variable("cPosZ", m_vCamPos.z);

		m_pExprCamera->SymbolTable.add_variable("cTargetX", m_vCamTarget.x);
		m_pExprCamera->SymbolTable.add_variable("cTargetY", m_vCamTarget.y);
		m_pExprCamera->SymbolTable.add_variable("cTargetZ", m_vCamTarget.z);

		m_pExprCamera->SymbolTable.add_variable("cYaw", m_fCamYaw);
		m_pExprCamera->SymbolTable.add_variable("cPitch", m_fCamPitch);
		m_pExprCamera->SymbolTable.add_variable("cRoll", m_fCamRoll);
		m_pExprCamera->SymbolTable.add_variable("cFov", m_fCamFov);

		m_pExprCamera->SymbolTable.add_variable("cNear", m_fCamFrustumNear);
		m_pExprCamera->SymbolTable.add_variable("cFar", m_fCamFrustumFar);

		// Final camera position variables
		m_pExprCamera->SymbolTable.add_variable("PosX", m_vCamFinalPos.x);
		m_pExprCamera->SymbolTable.add_variable("PosY", m_vCamFinalPos.y);
		m_pExprCamera->SymbolTable.add_variable("PosZ", m_vCamFinalPos.z);

		m_pExprCamera->SymbolTable.add_variable("TargetX", m_vCamFinalTarget.x);
		m_pExprCamera->SymbolTable.add_variable("TargetY", m_vCamFinalTarget.y);
		m_pExprCamera->SymbolTable.add_variable("TargetZ", m_vCamFinalTarget.z);

		m_pExprCamera->SymbolTable.add_variable("Yaw", m_fCamFinalYaw);
		m_pExprCamera->SymbolTable.add_variable("Pitch", m_fCamFinalPitch);
		m_pExprCamera->SymbolTable.add_variable("Roll", m_fCamFinalRoll);
		m_pExprCamera->SymbolTable.add_variable("Fov", m_fCamFinalFov);

		m_pExprCamera->SymbolTable.add_variable("Near", m_fCamFinalFrustumNear);
		m_pExprCamera->SymbolTable.add_variable("Far", m_fCamFinalFrustumFar);

		// Spline mode has no expression block: compiling an empty one is an error
		if (!expressionRun.empty() && !m_pExprCamera->compileFormula())
			Logger::error("Camera Target [{}]: Error while compiling the expression, default values used", identifier);
		m_pExprCamera->executeFormula();

		// Create the Camera class
		m_pCam = new CameraProjectionTarget(CameraProjectionTarget::DEFAULT_CAM_POSITION, CameraProjectionTarget::DEFAULT_CAM_TARGET);

		return !DEMO_checkGLError();
	}

	void sCameraTarget::init()
	{
	}

	void sCameraTarget::exec()
	{
		ChanVec	new_pos;

		switch (m_iCameraMode)
		{
		case CameraMode::FREE:				// FREE camera: Do nothing
			m_demo.m_cameraManager.setInternalCameraAsActive();
			return;
			break;
		case CameraMode::ONLY_SPLINE:		// Only spline: Do not use formulas
			// Calculate the motion step of the first spline and set it to "new_pos"
			spline[0]->MotionCalcStep(new_pos, runTime, false);

			m_vCamFinalPos = glm::vec3(new_pos[0], new_pos[1], new_pos[2]);
			m_vCamFinalTarget = glm::vec3(new_pos[3], new_pos[4], new_pos[5]);
			m_fCamFinalYaw = new_pos[6];
			m_fCamFinalPitch = new_pos[7];
			m_fCamFinalRoll = new_pos[8];
			m_fCamFinalFov = new_pos[9];
			m_fCamFinalFrustumNear = new_pos[10];
			m_fCamFinalFrustumFar = new_pos[11];
			break;
		case CameraMode::ONLY_FORMULA:		// Only Formulas: Do not use spline file
			// Evaluate formulas
			m_pExprCamera->executeFormula();
			break;
		case CameraMode::SPLINE_AND_FORMULA:// Spline and formula: Combine both
			// Calculate the motion step of the first spline and set it to "new_pos"
			spline[0]->MotionCalcStep(new_pos, runTime, false);

			m_vCamPos = glm::vec3(new_pos[0], new_pos[1], new_pos[2]);
			m_vCamTarget = glm::vec3(new_pos[3], new_pos[4], new_pos[5]);
			m_fCamYaw = new_pos[6];
			m_fCamPitch = new_pos[7];
			m_fCamRoll = new_pos[8];
			m_fCamFov = new_pos[9];
			m_fCamFrustumNear = new_pos[10];
			m_fCamFrustumFar = new_pos[11];
			// Evaluate formulas
			m_pExprCamera->executeFormula();
			break;
		}

		m_pCam->setPosition(m_vCamFinalPos);
		m_pCam->setTarget(m_vCamFinalTarget);
		m_pCam->setAngles(m_fCamFinalYaw, m_fCamFinalPitch, m_fCamFinalRoll);
		m_pCam->setFov(m_fCamFinalFov);
		m_pCam->setFrustum(m_fCamFinalFrustumNear, m_fCamFinalFrustumFar);

		m_demo.m_cameraManager.setActiveCamera(m_pCam);

		// Capture camera position if needed
		if (m_demo.m_cameraManager.m_bCapturePosition) {
			m_demo.m_cameraManager.captureActiveCameraPosition(identifier);
		}
	}

	void sCameraTarget::loadDebugStatic()
	{
		std::string sCameraMode;
		switch (m_iCameraMode)
		{
		case CameraMode::FREE:
			sCameraMode = "Free (Using internal camera)";
			break;
		case CameraMode::ONLY_SPLINE:
			sCameraMode = "Only Spline";
			break;
		case CameraMode::ONLY_FORMULA:
			sCameraMode = "Only Formulas";
			break;
		case CameraMode::SPLINE_AND_FORMULA:
			sCameraMode = "Spline and Formulas";
			break;
		default:
			sCameraMode = "Mode not supported";
			break;
		}

		std::stringstream ss;
		ss << "Type: " << m_pCam->TypeStr << std::endl;
		ss << "Camera Mode: " << sCameraMode << std::endl;
		ss << "Expression is: " << (m_pExprCamera->isValid() ? "Valid" : "Faulty or Empty") << std::endl;
		debugStatic = ss.str();
	}

	std::string sCameraTarget::debug()
	{
		return debugStatic;
	}
}