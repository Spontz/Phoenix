#include "main.h"
#include "core/drivers/mathdriver.h"
#include "core/renderer/ShaderVars.h"


// TODO: Pintar una FBO pudiendo elegir el shader y posicionandola en la pantalla como hacemos con el drawImage

namespace Phoenix {

	class sDrawFbo2 final : public Section {
	public:
		sDrawFbo2();
		~sDrawFbo2();

	public:
		bool		load();
		void		init();
		void		warmExec();
		void		exec();
		void		loadDebugStatic();
		std::string debug();

	private:
		// Fbo to draw
		Fbo* m_pFbo = nullptr;
		uint32_t		m_uFboNum = 0;
		uint32_t		m_uFboAttachment = 0;
		int32_t			m_iFboTexUnitID = 0;

		bool		m_bFullscreen = true;		// Draw Fbo at fullscreen?
		bool		m_bFitToContent = false;	// Fit to content: true:respect fbo aspect ratio, false:stretch to viewport/quad
		bool		m_bFilter = true;			// Use Bilinear filter?
		GLuint		m_uSampler = 0;				// Applies the filter while the FBO is drawn

		glm::vec3	m_vTranslation = { 0, 0, 0 };
		glm::vec3	m_vRotation = { 0, 0, 0 };
		glm::vec3	m_vScale = { 1, 1, 1 };

		float		m_fTexAspectRatio = 1.0f;
		SP_Shader	m_pShader;
		MathDriver* m_pExprPosition = nullptr;	// An equation containing the calculations to position the object
		ShaderVars* m_pVars = nullptr;			// For storing any other shader variables
	};

	// ******************************************************************

	Section* instance_drawFbo2()
	{
		return new sDrawFbo2();
	}

	sDrawFbo2::sDrawFbo2()
	{
		type = SectionType::DrawFbo2;
	}

	sDrawFbo2::~sDrawFbo2()
	{
		if (m_pExprPosition)
			delete m_pExprPosition;
		if (m_pVars)
			delete m_pVars;
		glDeleteSamplers(1, &m_uSampler);	// Ignored if it was never created
	}

	bool sDrawFbo2::load()
	{
		if ((param.size() != 7) || (shaderBlock.size() != 1)) {
			Logger::error(
				"DrawFbo2 [{}]: 7 param (Fbo Number, Fbo Attachment, Clear screen buffer, clear depth buffer, fullscreen, "
				"fit to content & filter), 1 shader and 1 expression needed",
				identifier
			);
			return false;
		}

		render_disableDepthTest = true;

		// Load Fbo number
		m_uFboNum = static_cast<uint32_t>(param[0]);
		m_uFboAttachment = static_cast<uint32_t>(param[1]);


		render_clearColor = static_cast<bool>(param[2]);
		render_clearDepth = static_cast<bool>(param[3]);
		m_bFullscreen = static_cast<bool>(param[4]);
		m_bFitToContent = static_cast<bool>(param[5]);
		m_bFilter = static_cast<bool>(param[6]);

		// Check for the right parameter values
		if (m_uFboNum >= FBO_BUFFERS) {
			Logger::error("DrawFbo2 [{}]: Invalid fbo number: {}", identifier, m_uFboNum);
			return false;
		}

		m_pFbo = m_demo.m_fboManager.fbo[m_uFboNum];

		m_fTexAspectRatio = static_cast<float>(m_pFbo->width) / static_cast<float>(m_pFbo->height);

		// "fFilter" sets the filtering of this section, the FBO keeps the one of fbo_N_useFilter.
		// A sampler replaces all the sampling state of the texture, so the clamping is set too.
		if (m_uSampler == 0)	// load() runs again when the FBOs are resized
			glCreateSamplers(1, &m_uSampler);
		const GLint filter = m_bFilter ? GL_LINEAR : GL_NEAREST;
		glSamplerParameteri(m_uSampler, GL_TEXTURE_MIN_FILTER, filter);
		glSamplerParameteri(m_uSampler, GL_TEXTURE_MAG_FILTER, filter);
		glSamplerParameteri(m_uSampler, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
		glSamplerParameteri(m_uSampler, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

		// Load the Shader
		m_pShader = m_demo.m_shaderManager.addShader(m_demo.m_dataFolder + shaderBlock[0]->filename);
		if (!m_pShader)
			return false;

		// Load the formmula containing the Image position and scale
		m_pExprPosition = new MathDriver(this);
		m_pExprPosition->expression = expressionRun;

		m_pExprPosition->SymbolTable.add_variable("tx", m_vTranslation.x);
		m_pExprPosition->SymbolTable.add_variable("ty", m_vTranslation.y);
		m_pExprPosition->SymbolTable.add_variable("tz", m_vTranslation.z);
		m_pExprPosition->SymbolTable.add_variable("rx", m_vRotation.x);
		m_pExprPosition->SymbolTable.add_variable("ry", m_vRotation.y);
		m_pExprPosition->SymbolTable.add_variable("rz", m_vRotation.z);
		m_pExprPosition->SymbolTable.add_variable("sx", m_vScale.x);
		m_pExprPosition->SymbolTable.add_variable("sy", m_vScale.y);
		m_pExprPosition->SymbolTable.add_variable("sz", m_vScale.z);
		// Add constants
		m_pExprPosition->SymbolTable.add_constant("fboWidth", static_cast<float>(m_pFbo->width));
		m_pExprPosition->SymbolTable.add_constant("fboHeight", static_cast<float>(m_pFbo->height));

		m_pExprPosition->Expression.register_symbol_table(m_pExprPosition->SymbolTable);
		if (!m_pExprPosition->compileFormula())
			Logger::error("Draw Fbo 2 [{}]: Error while compiling the expression, default values used", identifier);

		m_pExprPosition->executeFormula();

		// Create shader variables
		m_pShader->use();
		m_pVars = new ShaderVars(this, m_pShader);

		// Read the shader variables
		for (auto& uni : shaderBlock[0]->uniform) {
			m_pVars->ReadString(uni);
		}

		// Validate and set shader variables
		m_pVars->validateAndSetValues();

		// Set FBO Texture unit ID, which will be the last of all the sampler2D that we have in all the shader variables
		m_iFboTexUnitID = static_cast<int32_t>(m_pVars->textureUnitCount());
		
		return !DEMO_checkGLError();
	}

	void sDrawFbo2::init()
	{
	}

	void sDrawFbo2::warmExec()
	{
		exec();
	}

	void sDrawFbo2::exec()
	{
		// We add this to prevent an error if the screen is resized during execution time
		if (m_pFbo != m_demo.m_fboManager.fbo[m_uFboNum]) {
			this->load(); // Reload the section, and recalculate the particles position, color, etc... based on the new FBO created after FBO resize
			this->loadDebugStatic();
		}

		// Start set render states and evaluating blending
		setRenderStatesStart();
		EvalBlendingStart();

		// Evaluate the expression if we are not in fullscreen
		if (!m_bFullscreen)
			m_pExprPosition->executeFormula();

		{
			m_pShader->use();
			m_demo.m_pRes->setQuadPlacement(m_pShader, {
				.fullscreen = m_bFullscreen,
				.fitToContent = m_bFitToContent,
				.contentAspectRatio = m_fTexAspectRatio,
				.translation = m_vTranslation,
				.rotation = m_vRotation,
				.scale = m_vScale
			});
			m_pShader->setValue("screenTexture", m_iFboTexUnitID);
			m_pFbo->bind_tex(m_iFboTexUnitID, m_uFboAttachment);
			glBindSampler(m_iFboTexUnitID, m_uSampler);

			// Set other shader variables values
			m_pVars->setValues();
			
			m_demo.m_pRes->drawQuadFS(); // Draw a quad with the video
			glBindSampler(m_iFboTexUnitID, 0);	// The sampler stays on the unit otherwise
		}
		// End evaluating blending and set render states back
		EvalBlendingEnd();
		setRenderStatesEnd();
	}

	void sDrawFbo2::loadDebugStatic()
	{
		std::stringstream ss;
		ss << "Shader: " << m_pShader->getURI() << std::endl;
		ss << "Expression is: " << (m_pExprPosition->isValid() ? "Valid" : "Faulty or Empty") << std::endl;
		ss << "Fbo num: " << m_uFboNum << std::endl;
		ss << "Fbo attachment: " << m_uFboAttachment << std::endl;
		ss << "Width: " << m_pFbo->width << std::endl;
		ss << "Height: " << m_pFbo->height << std::endl;
		ss << "Fullscreen: " << (m_bFullscreen ? "Yes":"No") << std::endl;
		ss << "Fit To Content: " << (m_bFitToContent ? "Yes":"No") << std::endl;
		ss << "Bilinear filter: " << (m_bFilter ? "Yes":"No") << std::endl;
		debugStatic = ss.str();
	}

	std::string sDrawFbo2::debug()
	{
		std::stringstream ss;
		ss << debugStatic;
		ss << "Pos: " << std::format("({:.2f},{:.2f},{:.2f})", m_vTranslation.x, m_vTranslation.y, m_vTranslation.z) << std::endl;
		ss << "Rot: " << std::format("({:.2f},{:.2f},{:.2f})", m_vRotation.x, m_vRotation.y, m_vRotation.z) << std::endl;
		ss << "Scale: " << std::format("({:.2f},{:.2f},{:.2f})", m_vScale.x, m_vScale.y, m_vScale.z) << std::endl;
		return ss.str();
	}
}