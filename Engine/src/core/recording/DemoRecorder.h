// DemoRecorder.h
// Spontz Demogroup

#pragma once

#include "core/recording/VideoWriter.h"
#include "core/renderer/Viewport.h"

#include <chrono>
#include <future>
#include <memory>
#include <set>
#include <string>
#include <string_view>
#include <vector>

namespace Phoenix {

	class DemoKernel;

	// Recording request of the editor (see the recording contract of the editor API)
	struct RecordingRequest {
		std::string requestId;
		bool complete = false;	// False when a field is missing or has the wrong type
		double startTime = 0.0;
		double endTime = 0.0;
		double fps = 0.0;
		std::string format;		// "mp4" or "avi"
		std::string fileName;	// UTF-8, without folders
	};

	// Records a range of the demo to a video file in "data/output". The demo is rendered frame by
	// frame with a fixed time step, so the result does not depend on the speed of the machine, and
	// the sounds are mixed together with each frame. Runs on the main thread, one frame per call to
	// update(), so the editor can cancel at any time.
	class DemoRecorder final {
	public:
		explicit DemoRecorder(DemoKernel& demo);
		~DemoRecorder();

		void start(const RecordingRequest& request);
		void cancel(std::string_view requestId, std::string_view reason);	// An empty id cancels any recording
		void update();		// Renders one frame; call once per main loop iteration while active
		void shutdown();	// Cancels and restores the engine, before closing it
		bool isActive() const { return m_state == State::Preparing || m_state == State::Recording || m_state == State::Finalizing; }

	private:
		enum class State { Idle, Preparing, Recording, Finalizing, Completed, Cancelled, Failed };

		struct FinishResult {
			bool ok = false;
			std::string error;
		};

		bool validate(const RecordingRequest& request, std::string& code, std::string& message);
		bool prepare(std::string& code, std::string& message);
		bool createTargets(std::string& message);
		void destroyTargets();
		void renderFrame();
		void showFrame();
		void startFinalizing();
		void pollFinalizing();
		void restoreEngine();
		void fail(std::string_view code, std::string_view message);
		void finishCancel(std::string_view reason);
		void publish(bool force, std::string_view message = {}, std::string_view code = {});
		std::string statusJson(std::string_view requestId, State state, std::string_view message, std::string_view code) const;

	private:
		DemoKernel& m_demo;
		State m_state = State::Idle;

		RecordingRequest m_request;
		VideoFormat m_format = VideoFormat::Mp4;
		int32_t m_fps = 0;
		std::filesystem::path m_path;

		Viewport m_viewport{ 0, 0, 0, 0 };	// Recorded area of the window
		int32_t m_width = 0;
		int32_t m_height = 0;

		int64_t m_totalFrames = 0;
		int64_t m_preRollFrames = 0;		// Simulated before the start, not recorded
		int64_t m_nextFrame = 0;			// Negative during the pre-roll

		std::unique_ptr<VideoWriter> m_writer;
		std::future<FinishResult> m_finishing;
		bool m_cancelWhileFinalizing = false;
		std::string m_cancelReason;

		std::vector<uint8_t> m_pixels;
		std::vector<float> m_audio;
		std::set<std::string> m_failedVideos;	// Warned once

		// Offscreen targets: the sections render into m_framebuffer (resolved into
		// m_resolveFramebuffer when multisampled) and m_outputFramebuffer has the video size
		GLuint m_framebuffer = 0;
		GLuint m_colorBuffer = 0;
		GLuint m_depthBuffer = 0;
		GLuint m_resolveFramebuffer = 0;
		GLuint m_resolveTexture = 0;
		GLuint m_outputFramebuffer = 0;
		GLuint m_outputTexture = 0;
		GLuint m_showProgram = 0;	// Shows the recorded frames in the window
		GLuint m_showVertexArray = 0;

		// Engine state to restore
		float m_savedTime = 0.0f;
		bool m_savedPaused = false;
		bool m_savedVSync = false;
		bool m_savedAxis = false;
		bool m_savedFloor = false;
		int m_savedResizable = 0;
		bool m_engineChanged = false;

		std::chrono::steady_clock::time_point m_lastPublish;
	};

}
