// DepthPreview.cpp
// Spontz Demogroup

#include "main.h"
#include "core/renderer/DepthPreview.h"

#include <algorithm>
#include <initializer_list>

namespace Phoenix {

	namespace {

		// The shaders are built in, so the viewer works with any data folder
		constexpr const char* kRangeShader = R"(#version 460 core
layout(local_size_x = 8, local_size_y = 8) in;
layout(binding = 0) uniform sampler2D depthMap;
layout(std430, binding = 0) buffer Range { uint minBits; uint maxBits; };
uniform ivec2 samples;	// Grid of texels to read

void main()
{
	if (any(greaterThanEqual(ivec2(gl_GlobalInvocationID.xy), samples)))
		return;
	vec2 uv = (vec2(gl_GlobalInvocationID.xy) + 0.5) / vec2(samples);
	float depth = texelFetch(depthMap, ivec2(uv * vec2(textureSize(depthMap, 0))), 0).r;
	if (depth >= 1.0)
		return;	// Cleared, nothing written here
	// The bits of non negative floats sort like the floats themselves
	atomicMin(minBits, floatBitsToUint(depth));
	atomicMax(maxBits, floatBitsToUint(depth));
}
)";

		constexpr const char* kVertexShader = R"(#version 460 core
out vec2 uv;

void main()
{
	uv = vec2((gl_VertexID << 1) & 2, gl_VertexID & 2);	// One triangle covering the screen
	gl_Position = vec4(uv * 2.0 - 1.0, 0.0, 1.0);
}
)";

		constexpr const char* kFragmentShader = R"(#version 460 core
in vec2 uv;
out vec4 color;
layout(binding = 0) uniform sampler2D depthMap;
layout(std430, binding = 0) readonly buffer Range { uint minBits; uint maxBits; };
uniform bool raw;

// Logarithm of the distance to the camera (plus a constant) in perspective projections
float logDistance(float depth)
{
	return -log(max(1.0 - depth, 1e-7));
}

void main()
{
	float depth = texture(depthMap, uv).r;
	if (raw) {
		color = vec4(vec3(depth), 1.0);
		return;
	}
	if (depth >= 1.0) {
		color = vec4(0.0, 0.0, 0.35, 1.0);
		return;
	}
	float nearest = logDistance(uintBitsToFloat(minBits));
	float farthest = logDistance(uintBitsToFloat(maxBits));
	float value = farthest > nearest ? clamp((logDistance(depth) - nearest) / (farthest - nearest), 0.0, 1.0) : 0.0;
	color = vec4(vec3(mix(0.08, 1.0, value)), 1.0);
}
)";

		constexpr int kMaxRangeSamples = 512;	// Per axis, enough to find the range

		GLuint buildProgram(std::initializer_list<std::pair<GLenum, const char*>> stages)
		{
			const GLuint program = glCreateProgram();
			for (const auto& [type, source] : stages) {
				const GLuint shader = glCreateShader(type);
				glShaderSource(shader, 1, &source, nullptr);
				glCompileShader(shader);
				glAttachShader(program, shader);
				glDeleteShader(shader);	// Freed with the program
			}
			glLinkProgram(program);

			GLint linked = GL_FALSE;
			glGetProgramiv(program, GL_LINK_STATUS, &linked);
			if (linked)
				return program;

			char log[1024] = {};
			glGetProgramInfoLog(program, sizeof(log), nullptr, log);
			Logger::error("Depth preview: shader error: {}", log);
			glDeleteProgram(program);
			return 0;
		}

		// Saves the state changed by the preview and restores it when destroyed
		class StateBackup final {
		public:
			StateBackup()
			{
				glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &m_framebuffer);
				glGetIntegerv(GL_CURRENT_PROGRAM, &m_program);
				glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &m_vertexArray);
				glGetIntegerv(GL_VIEWPORT, m_viewport);
				glGetIntegerv(GL_ACTIVE_TEXTURE, &m_activeTexture);
				glActiveTexture(GL_TEXTURE0);
				glGetIntegerv(GL_TEXTURE_BINDING_2D, &m_texture);
				glGetIntegerv(GL_SHADER_STORAGE_BUFFER_BINDING, &m_storageBuffer);
				glGetIntegeri_v(GL_SHADER_STORAGE_BUFFER_BINDING, 0, &m_storageBuffer0);
				m_depthTest = glIsEnabled(GL_DEPTH_TEST);
				m_blend = glIsEnabled(GL_BLEND);
				m_cullFace = glIsEnabled(GL_CULL_FACE);
				m_scissor = glIsEnabled(GL_SCISSOR_TEST);
			}

			~StateBackup()
			{
				glBindFramebuffer(GL_DRAW_FRAMEBUFFER, m_framebuffer);
				glUseProgram(m_program);
				glBindVertexArray(m_vertexArray);
				glViewport(m_viewport[0], m_viewport[1], m_viewport[2], m_viewport[3]);
				glBindTextureUnit(0, m_texture);
				glActiveTexture(m_activeTexture);
				glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 0, m_storageBuffer0);
				glBindBuffer(GL_SHADER_STORAGE_BUFFER, m_storageBuffer);
				restore(GL_DEPTH_TEST, m_depthTest);
				restore(GL_BLEND, m_blend);
				restore(GL_CULL_FACE, m_cullFace);
				restore(GL_SCISSOR_TEST, m_scissor);
			}

		private:
			static void restore(GLenum capability, GLboolean enabled)
			{
				if (enabled)
					glEnable(capability);
				else
					glDisable(capability);
			}

			GLint		m_framebuffer = 0, m_program = 0, m_vertexArray = 0, m_activeTexture = 0;
			GLint		m_texture = 0, m_storageBuffer = 0, m_storageBuffer0 = 0;
			GLint		m_viewport[4] = {};
			GLboolean	m_depthTest = GL_FALSE, m_blend = GL_FALSE, m_cullFace = GL_FALSE, m_scissor = GL_FALSE;
		};
	}

	DepthPreview::~DepthPreview()
	{
		release();
	}

	GLuint DepthPreview::render(GLuint depthTexture, int width, int height, bool raw)
	{
		if (depthTexture == 0 || !createPrograms())
			return 0;

		GLint sourceWidth = 0, sourceHeight = 0;
		glGetTextureLevelParameteriv(depthTexture, 0, GL_TEXTURE_WIDTH, &sourceWidth);
		glGetTextureLevelParameteriv(depthTexture, 0, GL_TEXTURE_HEIGHT, &sourceHeight);
		if (sourceWidth <= 0 || sourceHeight <= 0)
			return 0;

		const StateBackup backup;
		const Target& target = getTarget(depthTexture, std::clamp(width, 1, sourceWidth), std::clamp(height, 1, sourceHeight));

		glBindTextureUnit(0, depthTexture);
		glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 0, target.rangeBuffer);

		// 1. Find the range of depth values written
		if (!raw) {
			const GLuint emptyRange[2] = { 0xFFFFFFFF, 0 };
			glNamedBufferSubData(target.rangeBuffer, 0, sizeof(emptyRange), emptyRange);

			const GLint samplesX = std::min(sourceWidth, kMaxRangeSamples);
			const GLint samplesY = std::min(sourceHeight, kMaxRangeSamples);
			glUseProgram(m_rangeProgram);
			glUniform2i(glGetUniformLocation(m_rangeProgram, "samples"), samplesX, samplesY);
			glDispatchCompute((samplesX + 7) / 8, (samplesY + 7) / 8, 1);
			glMemoryBarrier(GL_SHADER_STORAGE_BARRIER_BIT | GL_BUFFER_UPDATE_BARRIER_BIT);
		}

		// 2. Draw the image
		glBindFramebuffer(GL_DRAW_FRAMEBUFFER, target.framebuffer);
		glViewport(0, 0, target.width, target.height);
		glDisable(GL_DEPTH_TEST);
		glDisable(GL_BLEND);
		glDisable(GL_CULL_FACE);
		glDisable(GL_SCISSOR_TEST);
		glUseProgram(m_drawProgram);
		glUniform1i(glGetUniformLocation(m_drawProgram, "raw"), raw);
		glBindVertexArray(m_vertexArray);
		glDrawArrays(GL_TRIANGLES, 0, 3);

		return target.image;
	}

	glm::vec2 DepthPreview::readRange(GLuint depthTexture) const
	{
		glm::vec2 range(1.0f, 0.0f);
		const auto it = m_targets.find(depthTexture);
		if (it == m_targets.end())
			return range;

		GLuint bits[2] = {};
		glGetNamedBufferSubData(it->second.rangeBuffer, 0, sizeof(bits), bits);
		if (bits[0] <= bits[1])
			range = { glm::uintBitsToFloat(bits[0]), glm::uintBitsToFloat(bits[1]) };
		return range;
	}

	void DepthPreview::release()
	{
		for (auto& [texture, target] : m_targets)
			destroy(target);
		m_targets.clear();

		if (m_rangeProgram) {
			glDeleteProgram(m_rangeProgram);
			glDeleteProgram(m_drawProgram);
			glDeleteVertexArrays(1, &m_vertexArray);
			m_rangeProgram = m_drawProgram = m_vertexArray = 0;
		}
	}

	bool DepthPreview::createPrograms()
	{
		if (m_rangeProgram)
			return true;
		if (m_failed)
			return false;

		m_rangeProgram = buildProgram({ { GL_COMPUTE_SHADER, kRangeShader } });
		m_drawProgram = buildProgram({ { GL_VERTEX_SHADER, kVertexShader }, { GL_FRAGMENT_SHADER, kFragmentShader } });
		if (!m_rangeProgram || !m_drawProgram) {
			glDeleteProgram(m_rangeProgram);
			glDeleteProgram(m_drawProgram);
			m_rangeProgram = m_drawProgram = 0;
			m_failed = true;
			return false;
		}
		glCreateVertexArrays(1, &m_vertexArray);
		return true;
	}

	DepthPreview::Target& DepthPreview::getTarget(GLuint depthTexture, int width, int height)
	{
		Target& target = m_targets[depthTexture];
		if (target.image && target.width == width && target.height == height)
			return target;

		destroy(target);
		target.width = width;
		target.height = height;
		glCreateTextures(GL_TEXTURE_2D, 1, &target.image);
		glTextureStorage2D(target.image, 1, GL_RGBA8, width, height);
		glTextureParameteri(target.image, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
		glTextureParameteri(target.image, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
		glCreateFramebuffers(1, &target.framebuffer);
		glNamedFramebufferTexture(target.framebuffer, GL_COLOR_ATTACHMENT0, target.image, 0);
		glCreateBuffers(1, &target.rangeBuffer);
		const GLuint emptyRange[2] = { 0xFFFFFFFF, 0 };
		glNamedBufferStorage(target.rangeBuffer, sizeof(emptyRange), emptyRange, GL_DYNAMIC_STORAGE_BIT);
		return target;
	}

	void DepthPreview::destroy(Target& target)
	{
		// Zero names are ignored
		glDeleteFramebuffers(1, &target.framebuffer);
		glDeleteTextures(1, &target.image);
		glDeleteBuffers(1, &target.rangeBuffer);
		target = {};
	}
}
