// DemoRecorder.cpp
// Spontz Demogroup

#include "main.h"
#include "core/recording/DemoRecorder.h"
#include "core/drivers/EditorApiServer.h"
#include "core/streaming/FramebufferStreamer.h"

#include <algorithm>
#include <cmath>
#include <thread>

namespace Phoenix {

	namespace {

		constexpr auto kPublishInterval = std::chrono::milliseconds(250);
		constexpr int32_t kMultisamples = 4;	// Same as the window when multisampling is enabled
		constexpr double kEpsilon = 1.0e-3;

		constexpr const char* kShowVertexShader = R"(#version 460 core
void main()
{
	vec2 position = vec2((gl_VertexID << 1) & 2, gl_VertexID & 2);	// One triangle covering the screen
	gl_Position = vec4(position * 2.0 - 1.0, 0.0, 1.0);
}
)";

		constexpr const char* kShowFragmentShader = R"(#version 460 core
layout(binding = 0) uniform sampler2D image;
out vec4 color;

void main()
{
	color = vec4(texelFetch(image, ivec2(gl_FragCoord.xy), 0).rgb, 1.0);
}
)";

		GLuint buildShowProgram()
		{
			const GLuint program = glCreateProgram();
			for (const auto& [type, source] : { std::pair<GLenum, const char*>{ GL_VERTEX_SHADER, kShowVertexShader },
												std::pair<GLenum, const char*>{ GL_FRAGMENT_SHADER, kShowFragmentShader } }) {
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
			glDeleteProgram(program);
			return 0;
		}

		// Sections whose picture depends on their previous frames: they are simulated from their start
		bool isStateful(SectionType type)
		{
			switch (type) {
			case SectionType::DrawEmitterScene:
			case SectionType::DrawEmitterSpline:
			case SectionType::EfxAccum:
			case SectionType::Compute3D:
			case SectionType::SetExpression:
				return true;
			default:
				return false;
			}
		}

		// Integer division rounding down, also for negative frames (pre-roll)
		int64_t floorDivide(int64_t value, int64_t divisor)
		{
			const int64_t quotient = value / divisor;
			return value % divisor < 0 ? quotient - 1 : quotient;
		}

		bool isValidFileName(std::string_view name, std::string_view extension)
		{
			if (name.empty() || name.size() > 200 || name.size() <= extension.size())
				return false;
			for (const char c : name) {
				if (static_cast<unsigned char>(c) < 32 || std::string_view("<>:\"/\\|?*").find(c) != std::string_view::npos)
					return false;
			}
			if (name.back() == ' ' || name.back() == '.')
				return false;

			const auto toLower = [](std::string_view text) {
				std::string lower(text);
				std::transform(lower.begin(), lower.end(), lower.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
				return lower;
			};
			if (toLower(name.substr(name.size() - extension.size())) != extension)
				return false;

			// Windows device names cannot be used, whatever the extension
			const std::string stem = toLower(name.substr(0, name.find('.')));
			if (stem.empty() || stem == "con" || stem == "prn" || stem == "aux" || stem == "nul")
				return false;
			if (stem.size() == 4 && (stem.starts_with("com") || stem.starts_with("lpt")) && std::isdigit(static_cast<unsigned char>(stem[3])))
				return false;
			return true;
		}

		std::string utf8(const std::filesystem::path& path)
		{
			const std::u8string value = path.generic_u8string();
			return { reinterpret_cast<const char*>(value.data()), value.size() };
		}

		std::string formatSize(double bytes)
		{
			if (bytes >= 1.0e9)
				return std::format("{:.1f} GB", bytes / 1.0e9);
			if (bytes >= 1.0e6)
				return std::format("{:.0f} MB", std::ceil(bytes / 1.0e6));
			return std::format("{:.0f} KB", std::ceil(bytes / 1.0e3));
		}
	}

	DemoRecorder::DemoRecorder(DemoKernel& demo)
		:
		m_demo(demo)
	{
	}

	DemoRecorder::~DemoRecorder()
	{
		shutdown();
	}

	void DemoRecorder::start(const RecordingRequest& request)
	{
		if (isActive()) {
			// Answer this request without touching the status of the active recording
			EditorApiServer::getInstance().publishRecordingEvent(statusJson(request.requestId, State::Failed, "Phoenix is already recording a video.", "recording-busy"));
			return;
		}

		m_request = request;
		m_path.clear();
		m_width = m_height = 0;
		m_totalFrames = m_preRollFrames = m_nextFrame = 0;
		m_cancelWhileFinalizing = false;
		m_failedVideos.clear();

		std::string code;
		std::string message;
		if (!validate(request, code, message) || !prepare(code, message)) {
			destroyTargets();
			m_writer.reset();
			Logger::error("Recording: {}", message);
			m_state = State::Failed;
			publish(true, message, code);
			return;
		}

		m_state = State::Preparing;
		std::string description = std::format("Recording {}x{} at {} fps to {}", m_width, m_height, m_fps, utf8(m_path));
		if (m_format == VideoFormat::Avi)
			description += std::format(" (about {})", formatSize(static_cast<double>(m_totalFrames) * m_width * m_height * 3));
		Logger::info(LogLevel::high, "{}", description);
		publish(true, description);

		if (!m_demo.m_sound)
			EditorApiServer::getInstance().publishRecordingWarning("sound-disabled", "Sound is disabled in the demo settings: the video has a silent audio track.");
	}

	bool DemoRecorder::validate(const RecordingRequest& request, std::string& code, std::string& message)
	{
		if (!request.complete) {
			code = "invalid-request";
			message = "The recording request needs requestId, startTime, endTime, fps, format and fileName.";
			return false;
		}
		if (request.fps != std::floor(request.fps) || request.fps < 1 || request.fps > 120) {
			code = "invalid-fps";
			message = "The frame rate must be a whole number from 1 to 120.";
			return false;
		}
		m_fps = static_cast<int32_t>(request.fps);

		if (request.format == "avi")
			m_format = VideoFormat::Avi;
		else if (request.format == "mp4")
			m_format = VideoFormat::Mp4;
		else {
			code = "invalid-format";
			message = "The format must be mp4 or avi.";
			return false;
		}

		const double demoEnd = EditorApiServer::getInstance().getDemoEndTime();
		if (!std::isfinite(request.startTime) || !std::isfinite(request.endTime) || request.startTime < 0.0 ||
			request.endTime <= request.startTime || (demoEnd > 0.0 && request.endTime > demoEnd + kEpsilon)) {
			code = "invalid-range";
			message = std::format("The range must satisfy 0 <= start < end <= {:.3f} (demo end).", demoEnd);
			return false;
		}
		m_totalFrames = std::llround((request.endTime - request.startTime) * m_fps);
		if (m_totalFrames < 1) {
			code = "invalid-range";
			message = "The range is shorter than one frame.";
			return false;
		}

		if (!isValidFileName(request.fileName, m_format == VideoFormat::Avi ? ".avi" : ".mp4")) {
			code = "invalid-file-name";
			message = std::format("'{}' is not a valid {} file name (no folders or reserved characters).", request.fileName, request.format);
			return false;
		}
		return true;
	}

	bool DemoRecorder::prepare(std::string& code, std::string& message)
	{
		std::error_code error;
		const std::filesystem::path folder = std::filesystem::absolute(std::filesystem::path(m_demo.m_dataFolder) / "output", error).lexically_normal();
		if (!error)
			std::filesystem::create_directories(folder, error);
		if (error) {
			code = "output-folder";
			// System messages use the ANSI code page; the editor needs UTF-8
			message = std::format("Could not create the output folder {}: {}", utf8(folder), utf8(std::filesystem::path(error.message())));
			return false;
		}

		m_path = folder / std::filesystem::path(std::u8string(reinterpret_cast<const char8_t*>(m_request.fileName.data()), m_request.fileName.size()));
		if (std::filesystem::exists(m_path, error)) {
			code = "file-exists";
			message = std::format("The file already exists: {}", utf8(m_path));
			return false;
		}

		m_viewport = m_demo.m_Window->GetFramebufferViewport();
		// Nearest size the codecs accept: rows of 24 bit AVI frames are 4 byte aligned and H.264 4:2:0
		// needs even heights. The viewport can be one pixel short of the exact size (e.g. 1919x1080)
		m_width = static_cast<int32_t>((m_viewport.width + 2) & ~3u);
		m_height = static_cast<int32_t>((m_viewport.height + 1) & ~1u);
		if (m_width < 16 || m_height < 16) {
			code = "render";
			message = "The render size is too small to record.";
			return false;
		}

		const double duration = static_cast<double>(m_totalFrames) / m_fps;
		const double required = m_format == VideoFormat::Avi
			? static_cast<double>(m_totalFrames) * m_width * m_height * 3 + duration * m_demo.m_soundManager.getSampleRate() * 4 + 64.0e6
			: duration * m_width * m_height * m_fps / 10.0 + 100.0e6;	// Generous H.264 estimate
		const std::filesystem::space_info space = std::filesystem::space(folder, error);
		if (!error && static_cast<double>(space.available) < required) {
			code = "disk-space";
			message = std::format("Not enough disk space: the video needs about {} and {} are free.", formatSize(required), formatSize(static_cast<double>(space.available)));
			return false;
		}

		if (!createTargets(message)) {
			code = "render";
			return false;
		}

		m_writer = std::make_unique<VideoWriter>();
		if (!m_writer->open(m_path, m_format, m_width, m_height, m_fps, static_cast<int32_t>(m_demo.m_soundManager.getSampleRate()), message)) {
			code = "encoder";
			return false;
		}
		m_pixels.resize(static_cast<size_t>(m_width) * m_height * 3);

		// Simulate from the start of the stateful sections that are running when the recording
		// starts, and at least two frames, so motion blur has a previous frame
		double preRollStart = m_request.startTime - 2.0 / m_fps;
		for (const Section* section : m_demo.m_sectionManager.sections()) {
			if (section->enabled && section->loaded && isStateful(section->type) &&
				section->startTime <= m_request.startTime && section->endTime >= m_request.startTime)
				preRollStart = std::min(preRollStart, static_cast<double>(section->startTime));
		}
		preRollStart = std::max(preRollStart, 0.0);
		m_preRollFrames = static_cast<int64_t>(std::floor((m_request.startTime - preRollStart) * m_fps + kEpsilon));
		m_nextFrame = -m_preRollFrames;

		// Take over the engine
		m_savedTime = m_demo.m_demoRunTime;
		m_savedPaused = (m_demo.m_status & DemoStatus::PAUSE) != 0;
		m_savedAxis = m_demo.m_debugEnableAxis;
		m_savedFloor = m_demo.m_debugEnableFloor;
		m_savedVSync = m_demo.m_Window->IsVSync();
		GLFWwindow* window = static_cast<GLFWwindow*>(m_demo.m_Window->GetNativeWindow());
		m_savedResizable = glfwGetWindowAttrib(window, GLFW_RESIZABLE);
		glfwSetWindowAttrib(window, GLFW_RESIZABLE, GLFW_FALSE);
		glfwSwapInterval(0);	// Record as fast as possible
		m_demo.m_debugEnableAxis = false;
		m_demo.m_debugEnableFloor = false;
		m_demo.m_soundManager.beginOfflineRender();
		m_demo.m_videoManager.setOfflineDecoding(true);
		for (Section* section : m_demo.m_sectionManager.sections())
			section->inited = false;	// Every section starts again, as after a seek
		EditorApiServer::getInstance().setRecordingActive(true, m_request.requestId);
		m_engineChanged = true;
		return true;
	}

	bool DemoRecorder::createTargets(std::string& message)
	{
		const GLsizei width = static_cast<GLsizei>(m_demo.m_Window->GetWidth());
		const GLsizei height = static_cast<GLsizei>(m_demo.m_Window->GetHeight());
		const bool multisample = m_demo.m_Window->GetWindowProperties().Multisampling;

		while (glGetError() != GL_NO_ERROR) {}	// Only report errors of the calls below

		glCreateTextures(GL_TEXTURE_2D, 1, &m_resolveTexture);
		glTextureStorage2D(m_resolveTexture, 1, GL_RGBA8, width, height);
		glCreateRenderbuffers(1, &m_depthBuffer);
		glCreateFramebuffers(1, &m_framebuffer);
		if (multisample) {
			glCreateRenderbuffers(1, &m_colorBuffer);
			glNamedRenderbufferStorageMultisample(m_colorBuffer, kMultisamples, GL_RGBA8, width, height);
			glNamedRenderbufferStorageMultisample(m_depthBuffer, kMultisamples, GL_DEPTH24_STENCIL8, width, height);
			glNamedFramebufferRenderbuffer(m_framebuffer, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER, m_colorBuffer);
			glCreateFramebuffers(1, &m_resolveFramebuffer);
			glNamedFramebufferTexture(m_resolveFramebuffer, GL_COLOR_ATTACHMENT0, m_resolveTexture, 0);
		}
		else {
			glNamedRenderbufferStorage(m_depthBuffer, GL_DEPTH24_STENCIL8, width, height);
			glNamedFramebufferTexture(m_framebuffer, GL_COLOR_ATTACHMENT0, m_resolveTexture, 0);
		}
		glNamedFramebufferRenderbuffer(m_framebuffer, GL_DEPTH_STENCIL_ATTACHMENT, GL_RENDERBUFFER, m_depthBuffer);

		glCreateTextures(GL_TEXTURE_2D, 1, &m_outputTexture);
		glTextureStorage2D(m_outputTexture, 1, GL_RGBA8, m_width, m_height);
		glCreateFramebuffers(1, &m_outputFramebuffer);
		glNamedFramebufferTexture(m_outputFramebuffer, GL_COLOR_ATTACHMENT0, m_outputTexture, 0);

		const GLuint resolve = m_resolveFramebuffer ? m_resolveFramebuffer : m_framebuffer;
		if (glCheckNamedFramebufferStatus(m_framebuffer, GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE ||
			glCheckNamedFramebufferStatus(resolve, GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE ||
			glCheckNamedFramebufferStatus(m_outputFramebuffer, GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE || glGetError() != GL_NO_ERROR) {
			message = "Could not create the framebuffer of the recording (not enough video memory?).";
			return false;
		}

		m_showProgram = buildShowProgram();
		glCreateVertexArrays(1, &m_showVertexArray);
		return true;
	}

	void DemoRecorder::destroyTargets()
	{
		glDeleteFramebuffers(1, &m_framebuffer);
		glDeleteFramebuffers(1, &m_resolveFramebuffer);
		glDeleteFramebuffers(1, &m_outputFramebuffer);
		glDeleteRenderbuffers(1, &m_colorBuffer);
		glDeleteRenderbuffers(1, &m_depthBuffer);
		glDeleteTextures(1, &m_resolveTexture);
		glDeleteTextures(1, &m_outputTexture);
		glDeleteProgram(m_showProgram);
		glDeleteVertexArrays(1, &m_showVertexArray);
		m_framebuffer = m_resolveFramebuffer = m_colorBuffer = m_depthBuffer = m_resolveTexture = 0;
		m_outputFramebuffer = m_outputTexture = 0;
		m_showProgram = m_showVertexArray = 0;
	}

	void DemoRecorder::update()
	{
		if (m_state == State::Finalizing)
			pollFinalizing();
		else if (m_state == State::Preparing || m_state == State::Recording)
			renderFrame();
	}

	void DemoRecorder::renderFrame()
	{
		const int64_t frame = m_nextFrame;
		const float frameTime = 1.0f / static_cast<float>(m_fps);

		// Fixed time step: sections see a demo playing at exactly "fps"
		m_demo.m_demoRunTime = static_cast<float>(m_request.startTime + static_cast<double>(frame) / m_fps);
		m_demo.m_frameTime = frameTime;
		m_demo.m_realFrameTime = frameTime;
		m_demo.m_fps = static_cast<float>(m_fps);
		m_demo.m_uiFrameCount++;
		m_demo.m_status = DemoStatus::PLAY;
		m_demo.m_specialEvent = DemoSpecialEvent::NORMAL;
		m_demo.m_beatPhase = std::fmod(m_demo.m_demoRunTime * m_demo.m_demoBpm / 60.0f, 1.0f);
		m_demo.m_cameraManager.m_sceneView = {};
		if (m_demo.m_sound)
			m_demo.m_soundManager.performFFT(frameTime);	// "beat" from the audio of the previous frames

		m_demo.m_fboManager.setDefaultFramebuffer(m_framebuffer, GL_COLOR_ATTACHMENT0);
		m_demo.ProcessAndExecuteSectionsLayer();

		// Resolve the multisampling, then scale the viewport to the video size
		glDisable(GL_SCISSOR_TEST);
		if (m_resolveFramebuffer) {
			glBlitNamedFramebuffer(m_framebuffer, m_resolveFramebuffer, 0, 0, m_demo.m_Window->GetWidth(), m_demo.m_Window->GetHeight(),
				0, 0, m_demo.m_Window->GetWidth(), m_demo.m_Window->GetHeight(), GL_COLOR_BUFFER_BIT, GL_NEAREST);
		}
		glBlitNamedFramebuffer(m_resolveFramebuffer ? m_resolveFramebuffer : m_framebuffer, m_outputFramebuffer,
			m_viewport.x, m_viewport.y, m_viewport.x + static_cast<GLint>(m_viewport.width), m_viewport.y + static_cast<GLint>(m_viewport.height),
			0, 0, m_width, m_height, GL_COLOR_BUFFER_BIT, GL_NEAREST);

		for (const std::string& video : m_demo.m_videoManager.takeDecodeErrors()) {
			if (m_failedVideos.insert(video).second)
				EditorApiServer::getInstance().publishRecordingWarning("video-decode",
					std::format("Could not decode part of the video {}", utf8(std::filesystem::path(video))));
		}

		// The sounds advance exactly one frame, so audio and video stay in step
		const uint32_t sampleRate = m_demo.m_soundManager.getSampleRate();
		const uint32_t samples = static_cast<uint32_t>(floorDivide((frame + 1) * sampleRate, m_fps) - floorDivide(frame * sampleRate, m_fps));
		m_audio.resize(static_cast<size_t>(samples) * m_demo.m_soundManager.getChannels());
		m_demo.m_soundManager.renderOffline(m_audio.data(), samples);

		if (frame >= 0) {
			while (glGetError() != GL_NO_ERROR) {}
			glPixelStorei(GL_PACK_ALIGNMENT, 1);
			glBindFramebuffer(GL_READ_FRAMEBUFFER, m_outputFramebuffer);
			glReadBuffer(GL_COLOR_ATTACHMENT0);
			glReadPixels(0, 0, m_width, m_height, GL_BGR, GL_UNSIGNED_BYTE, m_pixels.data());
			glBindFramebuffer(GL_READ_FRAMEBUFFER, 0);
			if (glGetError() != GL_NO_ERROR) {
				fail("render", "Could not read the rendered frame.");
				return;
			}

			std::string error;
			if (!m_writer->writeVideo(m_pixels.data(), error) || !m_writer->writeAudio(m_audio.data(), samples, error)) {
				fail("write", error);
				return;
			}
		}

		showFrame();
		++m_nextFrame;
		if (m_nextFrame == m_totalFrames) {
			startFinalizing();
			return;
		}

		if (m_nextFrame > 0 && m_state == State::Preparing) {
			m_state = State::Recording;
			publish(true, "Recording frames.");
		}
		else if (m_state == State::Preparing)
			publish(false, std::format("Preparing: simulating the sections before the start ({:.0f} %)",
				100.0 * (m_preRollFrames + m_nextFrame) / std::max<int64_t>(m_preRollFrames, 1)));
		else
			publish(false);
	}

	void DemoRecorder::showFrame()
	{
		// Window: the recorded frames, without any debug panel
		glBindFramebuffer(GL_FRAMEBUFFER, 0);
		glDrawBuffer(GL_BACK);
		if (m_showProgram) {
			glViewport(0, 0, m_demo.m_Window->GetWidth(), m_demo.m_Window->GetHeight());
			glDisable(GL_BLEND);
			glDisable(GL_DEPTH_TEST);
			glDisable(GL_CULL_FACE);
			glDisable(GL_SCISSOR_TEST);
			glUseProgram(m_showProgram);
			glBindTextureUnit(0, m_resolveTexture);
			glBindVertexArray(m_showVertexArray);
			glDrawArrays(GL_TRIANGLES, 0, 3);
			glBindVertexArray(0);
			glUseProgram(0);
		}

		// The preview of the editor keeps receiving the image (without sound)
		if (m_demo.m_framebufferStreamer) {
			const Viewport viewport{ 0, 0, static_cast<unsigned int>(m_width), static_cast<unsigned int>(m_height) };
			m_demo.m_framebufferStreamer->submitFrameFromFramebuffer(m_outputFramebuffer, GL_COLOR_ATTACHMENT0, viewport, glfwGetTime());
		}
	}

	void DemoRecorder::startFinalizing()
	{
		m_state = State::Finalizing;
		publish(true, "Writing the end of the file.");
		// On a thread, so the editor keeps receiving messages while a large file is completed
		m_finishing = std::async(std::launch::async, [writer = m_writer.get()]() {
			FinishResult result;
			result.ok = writer->finish(result.error);
			return result;
		});
	}

	void DemoRecorder::pollFinalizing()
	{
		if (m_finishing.wait_for(std::chrono::milliseconds(10)) != std::future_status::ready) {
			publish(false);
			return;
		}

		const FinishResult result = m_finishing.get();
		if (m_cancelWhileFinalizing) {
			if (result.ok) {
				std::error_code error;
				std::filesystem::remove(m_path, error);
			}
			finishCancel(m_cancelReason);
			return;
		}
		if (!result.ok) {
			fail("write", result.error);
			return;
		}

		std::error_code error;
		const auto size = std::filesystem::file_size(m_path, error);
		const std::string message = std::format("Video saved to {} ({} frames, {})", utf8(m_path), m_totalFrames, formatSize(error ? 0.0 : static_cast<double>(size)));
		m_writer.reset();
		restoreEngine();
		m_state = State::Completed;
		Logger::info(LogLevel::high, "{}", message);
		publish(true, message);
	}

	void DemoRecorder::cancel(std::string_view requestId, std::string_view reason)
	{
		if (!isActive() || (!requestId.empty() && requestId != m_request.requestId))
			return;

		if (m_state == State::Finalizing) {
			m_cancelWhileFinalizing = true;
			m_cancelReason = reason;
			return;
		}
		finishCancel(reason);
	}

	void DemoRecorder::finishCancel(std::string_view reason)
	{
		m_writer.reset();	// Deletes the partial file
		restoreEngine();
		m_state = State::Cancelled;
		Logger::info(LogLevel::high, "Recording cancelled: {}", reason);
		publish(true, std::format("Recording cancelled ({}). No file was kept.", reason));
	}

	void DemoRecorder::fail(std::string_view code, std::string_view message)
	{
		const std::string text(message);
		m_writer.reset();	// Deletes the partial file
		restoreEngine();
		m_state = State::Failed;
		Logger::error("Recording failed: {}", text);
		publish(true, text, code);
	}

	void DemoRecorder::shutdown()
	{
		if (!isActive())
			return;
		if (m_state == State::Finalizing) {
			m_cancelWhileFinalizing = true;
			m_cancelReason = "Phoenix closed";
			m_finishing.wait();
			pollFinalizing();
			return;
		}
		finishCancel("Phoenix closed");
	}

	void DemoRecorder::restoreEngine()
	{
		destroyTargets();
		m_pixels.clear();
		m_pixels.shrink_to_fit();
		if (!m_engineChanged)
			return;
		m_engineChanged = false;

		m_demo.m_fboManager.setDefaultFramebuffer(0, GL_BACK);
		glBindFramebuffer(GL_FRAMEBUFFER, 0);
		glDrawBuffer(GL_BACK);
		m_demo.m_videoManager.setOfflineDecoding(false);
		m_demo.m_soundManager.endOfflineRender();

		glfwSwapInterval(m_savedVSync ? 1 : 0);
		glfwSetWindowAttrib(static_cast<GLFWwindow*>(m_demo.m_Window->GetNativeWindow()), GLFW_RESIZABLE, m_savedResizable);
		m_demo.m_debugEnableAxis = m_savedAxis;
		m_demo.m_debugEnableFloor = m_savedFloor;

		// Back to the previous time, as after a seek
		m_demo.m_demoRunTime = m_savedTime;
		m_demo.m_status = m_savedPaused ? DemoStatus::PAUSE : DemoStatus::PLAY;
		m_demo.m_specialEvent |= DemoSpecialEvent::SEEKTIME;
		m_demo.m_frameTime = 0;
		m_demo.m_realFrameTime = 0;
		m_demo.m_fps = 0;
		m_demo.m_accumFrameCount = 0;
		m_demo.m_accumFrameTime = 0;
		m_demo.initTimer();
		for (Section* section : m_demo.m_sectionManager.sections())
			section->inited = false;

		EditorApiServer::getInstance().setRecordingActive(false, {});
	}

	void DemoRecorder::publish(bool force, std::string_view message, std::string_view code)
	{
		const auto now = std::chrono::steady_clock::now();
		if (!force && now - m_lastPublish < kPublishInterval)
			return;
		m_lastPublish = now;
		EditorApiServer::getInstance().publishRecordingStatus(statusJson(m_request.requestId, m_state, message, code));
	}

	std::string DemoRecorder::statusJson(std::string_view requestId, State state, std::string_view message, std::string_view code) const
	{
		static constexpr const char* kStates[] = { "idle", "preparing", "recording", "finalizing", "completed", "cancelled", "failed" };

		const bool own = requestId == m_request.requestId;
		const int64_t frames = own ? std::clamp<int64_t>(m_nextFrame, 0, m_totalFrames) : 0;
		const double progress = own && m_totalFrames > 0 ? static_cast<double>(frames) / m_totalFrames : 0.0;
		return std::format(
			"{{\"type\":\"recording.status\",\"requestId\":\"{}\",\"state\":\"{}\",\"progress\":{:.5f},\"frame\":{},\"totalFrames\":{},"
			"\"time\":{:.3f},\"fps\":{},\"format\":\"{}\",\"width\":{},\"height\":{},\"fileName\":\"{}\",\"path\":\"{}\","
			"\"code\":\"{}\",\"message\":\"{}\"}}",
			EditorApiServer::escapeJson(requestId),
			kStates[static_cast<size_t>(state)],
			progress,
			frames,
			own ? m_totalFrames : 0,
			own ? m_request.startTime + static_cast<double>(frames) / std::max(m_fps, 1) : 0.0,
			own ? m_fps : 0,
			own ? EditorApiServer::escapeJson(m_request.format) : std::string{},
			own ? m_width : 0,
			own ? m_height : 0,
			own ? EditorApiServer::escapeJson(m_request.fileName) : std::string{},
			own ? EditorApiServer::escapeJson(utf8(m_path)) : std::string{},
			EditorApiServer::escapeJson(code),
			EditorApiServer::escapeJson(message)
		);
	}

}
