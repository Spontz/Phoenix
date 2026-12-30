// DepthPreview.h
// Spontz Demogroup

#pragma once

#include "main.h"
#include <map>

namespace Phoenix {

	// Turns depth textures into images that the debug overlay can show.
	//
	// Depth values are not linear (with a perspective camera most of them are very close to 1), so
	// by default the range actually written in the buffer is found on the GPU and shown from dark
	// (near) to light (far), on a logarithmic distance scale. Untouched pixels are shown in blue.
	//
	// The OpenGL state is left as it was found, so it can be used while the overlay is being built.
	class DepthPreview final {
	public:
		DepthPreview() = default;
		~DepthPreview();
		DepthPreview(const DepthPreview&) = delete;
		DepthPreview& operator=(const DepthPreview&) = delete;

		// Draws "depthTexture" into an image of at most width x height and returns it (0 on error).
		// With "raw" the stored values are shown as they are, from black (0) to white (1).
		// Each depth texture keeps its own image, valid until the next call for the same texture.
		GLuint render(GLuint depthTexture, int width, int height, bool raw);

		// Lowest and highest depth written in the last render() of the texture; x > y if nothing was
		// written. It waits for the GPU, so call it only on demand (e.g. for a tooltip).
		glm::vec2 readRange(GLuint depthTexture) const;

		void release();

	private:
		struct Target final {
			GLuint	image = 0;
			GLuint	framebuffer = 0;
			GLuint	rangeBuffer = 0;	// Two floats as uint bits: lowest and highest depth
			int		width = 0;
			int		height = 0;
		};

		bool createPrograms();
		Target& getTarget(GLuint depthTexture, int width, int height);
		static void destroy(Target& target);

		std::map<GLuint, Target>	m_targets;				// Depth texture -> preview
		GLuint						m_rangeProgram = 0;
		GLuint						m_drawProgram = 0;
		GLuint						m_vertexArray = 0;		// Empty, the triangle comes from gl_VertexID
		bool						m_failed = false;		// The shaders did not compile: do not retry
	};
}
