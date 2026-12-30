// Section.h
// Spontz Demogroup

#pragma once 

#include "core/renderer/Spline.h"

namespace Phoenix {

	enum class SectionType {
		NOT_FOUND,	// No section found

		Global,		// Global section: This is special and not used in the demo script
		Loading,

		CameraFPS,
		CameraTarget,
		LightSec,
		ObjectShader,
		ObjectAnimShader,
		DrawImage,
		DrawSkybox,
		DrawVideo,
		DrawVolume,
		DrawVolumeImage,
		DrawQuad,
		DrawFbo,
		DrawFbo2,
		DrawScene,
		DrawSceneMatrix,
		DrawSceneMatrixFolder,
		DrawSceneMatrixInstanced,
		DrawSceneMatrixInstancedFolder,
		DrawParticles,
		DrawParticlesFbo,
		DrawParticlesImage,
		DrawParticlesScene,
		DrawEmitterScene,
		DrawEmitterSceneEx,
		DrawEmitterSpline,
		DrawParticleMorphing,
		SetExpression,
		Sound,
		FboBind,
		FboUnbind,
		Compute3D,
		EfxAccum,
		EfxBloom,
		EfxBlur,
		EfxFader,
		EfxMotionBlur,
		Test
	};

	SectionType getSectionType(std::string_view key);

	std::ostream& operator<<(std::ostream&, SectionType);
	std::string str(SectionType);

	// Shader Block Information
	struct ShaderBlock {
		std::string					filename = "";
		std::vector<std::string>    uniform;		// string of uniform parameters
	};

	class Section {
		friend class DemoKernel;
		friend class SectionManager;
		friend class SectionLayer;
		
	public:
		Section();
		virtual ~Section();

	public:
		virtual std::string debug(); // get a debug string. TODO: const function

	private:
		virtual bool load();			// load section data
		virtual void init();			// set up local variables before execution
		virtual void warmExec();		// warm execution (pre-executeFormula) (for shader pre-catching) - This only impacts sections that uses shaders
		virtual void exec();			// executeFormula section (normally, render)
		virtual void loadDebugStatic(); // load the debug static string

	public:
		// Blending management
		void EvalBlendingStart();
		void EvalBlendingEnd();

		// Set Render states
		void setRenderStatesStart();
		void setRenderStatesEnd();

	public:
		SectionType                 type;			// section type id
		std::string					type_str;		// section type in string format
		std::string                 identifier;		// Unique section identifier, the "id" of its script
		std::string                 DataSource;		// origin of this section (for error messages)
		float                       startTime;		// section start time
		float                       endTime;		// section end time
		float                       duration;		// total section seconds
		int32_t                     layer;			// layer where sections run (priority)
		bool	                    enabled;		// 1: Section enabled; 0: Section disabled
		int32_t                     inited;			// 1: Section inited; 0: Section needs to be inited
		int32_t                     loaded;			// 1: Section loaded; 0: Section not loaded
		bool						warmed;			// Section has been warmed?
		float                       runTime;		// seconds elapsed since section start
		int32_t                     hasBlend;		// has blending function parameters?
		int32_t                     blendEquation;	// Blend Equation
		int32_t                     sfactor;		// default source blending factor
		int32_t                     dfactor;		// default dest blending factor
		std::vector<float>          param;			// float parameters
		std::vector<std::string>    strings;		// string parameters
		std::vector<Spline*>        spline;			// Splines
		std::string                 debugStatic;	// Debug Static string
		
		std::vector<ShaderBlock*>	shaderBlock;	// Shader Block Information (shader path and uniforms)
		std::string					expressionRun;	// Expression to be executed when the section is Running (exec), containing all variables information (position, rotation, scale, etc.)

		// Render states
		bool                        render_drawWireframe;	// Draw in wireframe (disabled by default)
		bool                        render_clearDepth;		// Clear depth buffer bit (disabled by default)
		bool                        render_clearColor;		// Clear color bit (disabled by default)
		bool                        render_disableDepthTest;// Disable depth test (enabled by default)
		bool                        render_disableDepthMask;// Disable depth mask writing (enabled by default)

	protected:
		// True when the section time does not follow on from "lastRunTime", its value in the
		// previous frame: the demo looped or was sought
		bool timeJumped(float lastRunTime) const;

		DemoKernel& m_demo;
	};
}