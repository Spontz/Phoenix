// Resource.h
// Spontz Demogroup

#pragma once

#include "core/renderer/Texture.h"
#include "core/renderer/Cubemap.h"
#include "core/renderer/Fbo.h"
#include "core/renderer/Shader.h"
#include "core/renderer/VertexArray.h"

namespace Phoenix {

	// Placement of a quad that shows an image, video or FBO: covering the viewport or in the 3D scene
	struct QuadPlacement final {
		bool		fullscreen = true;			// Cover the viewport, ignoring the transform
		bool		fitToContent = false;		// Keep the aspect ratio of the content instead of stretching it
		bool		flipY = false;				// For content stored top to bottom, like video frames
		float		contentAspectRatio = 1.0f;
		glm::vec3	translation = { 0, 0, 0 };
		glm::vec3	rotation = { 0, 0, 0 };		// Euler angles in degrees
		glm::vec3	scale = { 1, 1, 1 };
	};

	class Resource final {
	public:
		Resource();
		~Resource();

	public:
		void loadAllResources();
		void unloadAllResources();

		// Sets the "projection", "view" and "model" uniforms that place the quad
		void setQuadPlacement(const SP_Shader& spShader, const QuadPlacement& placement);

		void drawQuadFS(); // Draws a quad in fullscreen
		void drawQuadFS(SP_Texture spTex, float alpha); // Draws a quad in fullscreen with alpha
		// Draws a quad in fullscreen (the fbo number from the fbo manager should be specified)
		void drawQuadFboFS(Fbo* pFbo, GLuint attachment = 0);
		// Draws a quad in fullscreen (the fbo number from the efx fbo manager should be specified)
		void drawQuadEfxFboFS(int32_t efxFboNum, GLuint attachment = 0);
		void drawObjQuadTex(SP_Texture spTex, glm::mat4 const* pWorld);
		void drawObjQuadTex(
			SP_Texture spTex,
			glm::mat4 const* pProj,
			glm::mat4 const* pView,
			glm::mat4 const* pWorld
		);
		void drawSkybox(SP_Cubemap spCubemap); // Draws a skybox for a given cubemap texture
		void drawCube(); // Draws a cube
		void loadAxisLine();
		void drawAxis(bool drawAxisX, bool drawAxisY, bool drawAxisZ);
		void drawLine(glm::vec3 const& color, glm::mat4 const* MVP);
		void drawFloor();
		void drawGrid(glm::vec3 const& color, glm::mat4 const* pWVP);
		void loadFloor();

	private:
		void loadObjQuadFullscreen();
		void loadObjSkybox();
		void loadObjCube();
		void loadShaders();
		void loadTexSpontz();
		void loadLights();

	public:
		float m_floorSize;
		int32_t m_floorSlices;

		DemoKernel& m_demo;

		SP_Texture m_spTVImage; // Default texture (tv)

		// Shaders
		SP_Shader m_spShdrQuadTex; // Textured quad
		SP_Shader m_spShdrQuadDepth; // Depth texture quad
		SP_Shader m_spShdrQuadTexAlpha; // Textured quad with alpha
		SP_Shader m_spShdrQuadTexModel; // Textured quad with model matrix
		SP_Shader m_spShdrQuadTexPVM; // Textured quad with projection, view and model matrixes
		SP_Shader m_spShdrQuadTexVFlipModel; // Quad with model matrix, vertically fliped texture
		SP_Shader m_spShdrSkybox; // Skybox
		SP_Shader m_spShdrObjColor; // Object with a color
		SP_Shader m_spShdrGrid; // Grid

		// Vertex Array Objects
		SP_VertexArray m_spSkybox;
		SP_VertexArray m_spQuadFullScreen;
		SP_VertexArray m_spCube;
		SP_VertexArray m_spGrid;
		SP_VertexArray m_spAxisLine;
	};
}
