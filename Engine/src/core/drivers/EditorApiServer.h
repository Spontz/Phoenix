// EditorApiServer.h
// Spontz Demogroup

#pragma once

#include <atomic>
#include <array>
#include <chrono>
#include <functional>
#include <memory>
#include <mutex>
#include <queue>
#include <string>
#include <thread>
#include <unordered_set>
#include <vector>

namespace uWS {
	struct Loop;
	template <bool SSL>
	struct TemplatedApp;
	using App = TemplatedApp<false>;
}

namespace Phoenix {

	struct RecordingRequest;
	class EditorApiServer final {
	public:
		static EditorApiServer& getInstance();
		static void release();

		void init();
		void update();
		void shutdown();
		void applyRemoteInputToImGui();
		bool isRemoteKeyPressed(int32_t key) const;

		// Video recording (main thread, except where noted)
		void setRecordingActive(bool active, std::string_view requestId);
		void publishRecordingStatus(std::string_view status);	// Also sent to clients that connect later
		void publishRecordingEvent(std::string_view event);
		void publishRecordingWarning(std::string_view code, std::string_view message);	// Any thread
		float getDemoEndTime() const;	// End of the demo, ignoring a runtime loop override

	private:
		enum class CommandType {
			Play,
			Pause,
			Toggle,
			Seek,
			SetLoop,
			ClearLoop,
			MouseMove,
			MouseDown,
			MouseUp,
			MouseWheel,
			KeyDown,
			KeyUp,
			EnableWebRtc,
			DisableWebRtc,
			StartRecording,
			CancelRecording
		};

		struct Command {
			CommandType type;
			float time;
			float endTime;
			float x;
			float y;
			float deltaX;
			float deltaY;
			int32_t button;
			int32_t clientId;
			int32_t key;
			int32_t scancode;
			int32_t mods;
			bool repeat;
			std::shared_ptr<const RecordingRequest> recording;	// StartRecording and CancelRecording
		};
		using RemoteInputEvent = Command;
		using WebRtcSignalSender = std::function<void(std::string_view type, std::string_view payload, std::string_view sdpMid)>;

		EditorApiServer();
		~EditorApiServer();

		EditorApiServer(const EditorApiServer&) = delete;
		EditorApiServer& operator=(const EditorApiServer&) = delete;

		void runServer();
		void enqueueMessage(std::string_view message);
		void enqueueError(std::string_view code, std::string_view message);
		void publishEvent(std::string_view payload);
		std::string handleWebRtcMessage(std::string_view message, int32_t clientId, const WebRtcSignalSender& signalSender);
		void clearRemoteKeys();
		void setRemoteKeyPressed(int32_t key, bool pressed);
		void processGraphicsConfigRequests();
		void processDemoSettingsRequests();
		void processCommands();
		void processSectionReplaceRequests();
		void processAssetImpactRequests();
		void publishRuntimeState();
		void enqueueRecordingMessage(std::string_view type, std::string_view message);
		bool isRecordingActive() const { return m_recordingActive; }
		std::string getRecordingStatus() const;
		std::string buildRuntimeStateMessage() const;
		std::string buildErrorMessage(std::string_view code, std::string_view message) const;
		std::string buildWebRtcOfferMessage(int32_t sessionId, std::string_view sdp) const;
		std::string buildWebRtcAnswerMessage(std::string_view sdp) const;
		std::string buildWebRtcCandidateMessage(std::string_view candidate, std::string_view sdpMid) const;
		std::string buildWebRtcStateMessage(std::string_view state) const;

	public:
		static bool extractMessageType(std::string_view message, std::string& type);
		static bool extractString(std::string_view message, std::string_view key, std::string& value);
		static bool extractNumber(std::string_view message, std::string_view key, float& value);
		static bool extractInteger(std::string_view message, std::string_view key, int32_t& value);
		static std::string escapeJson(std::string_view value);

	private:
		static constexpr size_t kRemoteKeyCount = 512;
		std::atomic_bool m_initialized;
		std::atomic_bool m_running;
		std::atomic_bool m_listening;
		std::thread m_thread;
		uWS::Loop* m_loop;
		uWS::App* m_app;
		void* m_listenSocket;
		std::mutex m_commandMutex;
		std::queue<Command> m_commands;
		std::unordered_set<int32_t> m_webRtcPreviewClients;
		bool m_remoteMouseActive;
		float m_remoteMouseX;
		float m_remoteMouseY;
		float m_remoteMouseWheelX;
		float m_remoteMouseWheelY;
		std::array<bool, 5> m_remoteMouseButtons;
		std::array<int32_t, 5> m_remoteMouseReleaseFrames;
		std::vector<RemoteInputEvent> m_remoteInputEvents;
		std::vector<RemoteInputEvent> m_nextFrameRemoteInputEvents;
		mutable std::mutex m_remoteKeyMutex;
		std::array<bool, kRemoteKeyCount> m_remoteKeys;
		std::chrono::steady_clock::time_point m_lastRuntimePublish;
		int32_t m_port;
		bool m_runtimeLoopOverrideActive = false;
		bool m_runtimeLoopPreviousEnabled = false;
		float m_runtimeLoopPreviousStartTime = 0.0f;
		float m_runtimeLoopPreviousEndTime = 0.0f;
		std::atomic_bool m_recordingActive = false;
		mutable std::mutex m_recordingMutex;
		std::string m_recordingRequestId;	// Guarded by m_recordingMutex
		std::string m_recordingStatus;		// Last status, guarded by m_recordingMutex
	};
}
