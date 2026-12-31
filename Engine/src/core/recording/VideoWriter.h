// VideoWriter.h
// Spontz Demogroup

#pragma once

#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

struct AVFormatContext;
struct AVCodecContext;
struct AVStream;
struct AVFrame;
struct AVPacket;
struct SwsContext;

namespace Phoenix {

	enum class VideoFormat {
		Avi,	// Uncompressed BGR24 video and 16 bit PCM audio
		Mp4		// H.264 (CRF 16, BT.709) and AAC audio
	};

	// Writes a video file with FFmpeg. The data goes to "<path>.part", which takes the final name
	// in finish(). Any other way out (abort or destruction) deletes it.
	class VideoWriter final {
	public:
		VideoWriter() = default;
		~VideoWriter();

		VideoWriter(const VideoWriter&) = delete;
		VideoWriter& operator=(const VideoWriter&) = delete;

		bool open(const std::filesystem::path& path, VideoFormat format, int32_t width, int32_t height, int32_t fps, int32_t sampleRate, std::string& error);
		// BGR24 pixels with rows from bottom to top, as glReadPixels returns them
		bool writeVideo(const uint8_t* pixels, std::string& error);
		// Interleaved stereo samples in [-1, 1]
		bool writeAudio(const float* samples, size_t sampleFrames, std::string& error);
		bool finish(std::string& error);
		void abort();

	private:
		bool openVideoStream(std::string& error);
		bool openAudioStream(std::string& error);
		bool writePacket(AVPacket* packet, AVStream* stream, int32_t timeBaseDen, std::string& error);
		bool encode(AVCodecContext* codec, AVStream* stream, const AVFrame* frame, std::string& error);
		bool encodeAudioBlock(size_t sampleFrames, std::string& error);
		void close();

	private:
		std::filesystem::path	m_path;
		std::filesystem::path	m_partPath;
		VideoFormat				m_format = VideoFormat::Mp4;
		int32_t					m_width = 0;
		int32_t					m_height = 0;
		int32_t					m_fps = 0;
		int32_t					m_sampleRate = 0;

		AVFormatContext*		m_context = nullptr;
		AVStream*				m_videoStream = nullptr;
		AVStream*				m_audioStream = nullptr;
		AVCodecContext*			m_videoCodec = nullptr;		// MP4 only
		AVCodecContext*			m_audioCodec = nullptr;		// MP4 only
		AVFrame*				m_videoFrame = nullptr;
		AVFrame*				m_audioFrame = nullptr;
		AVPacket*				m_packet = nullptr;
		SwsContext*				m_scaler = nullptr;

		int64_t					m_videoPts = 0;
		int64_t					m_audioPts = 0;
		std::vector<float>		m_pendingAudio;				// AAC needs fixed size blocks
		bool					m_opened = false;
	};

}
