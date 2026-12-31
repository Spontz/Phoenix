// VideoWriter.cpp
// Spontz Demogroup

#include "main.h"
#include "core/recording/VideoWriter.h"

#include <algorithm>
#include <cmath>
#include <cstring>

namespace Phoenix {

	namespace {
		constexpr int32_t kChannels = 2;

		std::string ffmpegError(std::string_view what, int code)
		{
			char text[AV_ERROR_MAX_STRING_SIZE] = {};
			av_strerror(code, text, sizeof(text));
			return std::format("{}: {}", what, text);
		}

		std::string utf8(const std::filesystem::path& path)
		{
			const std::u8string value = path.u8string();
			return { reinterpret_cast<const char*>(value.data()), value.size() };
		}

		int16_t toPcm16(float sample)
		{
			return static_cast<int16_t>(std::lround(std::clamp(sample, -1.0f, 1.0f) * 32767.0f));
		}
	}

	VideoWriter::~VideoWriter()
	{
		abort();
	}

	bool VideoWriter::open(const std::filesystem::path& path, VideoFormat format, int32_t width, int32_t height, int32_t fps, int32_t sampleRate, std::string& error)
	{
		m_path = path;
		m_partPath = path;
		m_partPath += ".part";
		m_format = format;
		m_width = width;
		m_height = height;
		m_fps = fps;
		m_sampleRate = sampleRate;

		const std::string partPath = utf8(m_partPath);
		int result = avformat_alloc_output_context2(&m_context, nullptr, format == VideoFormat::Avi ? "avi" : "mp4", partPath.c_str());
		if (result < 0) {
			error = ffmpegError("Could not create the video container", result);
			return false;
		}

		m_packet = av_packet_alloc();
		if (!m_packet || !openVideoStream(error) || !openAudioStream(error)) {
			if (error.empty())
				error = "Not enough memory for the encoder";
			close();
			return false;
		}

		result = avio_open(&m_context->pb, partPath.c_str(), AVIO_FLAG_WRITE);
		if (result < 0) {
			error = ffmpegError("Could not create the file", result);
			close();
			return false;
		}
		m_opened = true;

		AVDictionary* options = nullptr;
		if (format == VideoFormat::Mp4)
			av_dict_set(&options, "movflags", "+faststart", 0);	// Index at the beginning
		result = avformat_write_header(m_context, &options);
		av_dict_free(&options);
		if (result < 0) {
			error = ffmpegError("Could not write the file header", result);
			abort();
			return false;
		}
		return true;
	}

	bool VideoWriter::openVideoStream(std::string& error)
	{
		m_videoStream = avformat_new_stream(m_context, nullptr);
		if (!m_videoStream)
			return false;
		m_videoStream->time_base = { 1, m_fps };
		m_videoStream->avg_frame_rate = { m_fps, 1 };

		if (m_format == VideoFormat::Avi) {
			// Uncompressed frames are written as they are, without an encoder
			AVCodecParameters* parameters = m_videoStream->codecpar;
			parameters->codec_type = AVMEDIA_TYPE_VIDEO;
			parameters->codec_id = AV_CODEC_ID_RAWVIDEO;
			parameters->format = AV_PIX_FMT_BGR24;
			parameters->width = m_width;
			parameters->height = m_height;
			parameters->bits_per_coded_sample = 24;
			parameters->bit_rate = static_cast<int64_t>(m_width) * m_height * 24 * m_fps;
			// Marks the rows as bottom-up, so the AVI header declares a standard (positive height) bitmap
			constexpr char kBottomUp[] = "BottomUp";
			parameters->extradata = static_cast<uint8_t*>(av_mallocz(sizeof(kBottomUp) + AV_INPUT_BUFFER_PADDING_SIZE));
			if (!parameters->extradata)
				return false;
			std::memcpy(parameters->extradata, kBottomUp, sizeof(kBottomUp));
			parameters->extradata_size = sizeof(kBottomUp);
			return true;
		}

		const AVCodec* codec = avcodec_find_encoder_by_name("libx264");
		if (!codec) {
			error = "This FFmpeg build has no H.264 (libx264) encoder";
			return false;
		}
		m_videoCodec = avcodec_alloc_context3(codec);
		if (!m_videoCodec)
			return false;
		m_videoCodec->width = m_width;
		m_videoCodec->height = m_height;
		m_videoCodec->pix_fmt = AV_PIX_FMT_YUV420P;
		m_videoCodec->time_base = { 1, m_fps };
		m_videoCodec->framerate = { m_fps, 1 };
		m_videoCodec->gop_size = m_fps * 2;
		m_videoCodec->color_primaries = AVCOL_PRI_BT709;
		m_videoCodec->color_trc = AVCOL_TRC_BT709;
		m_videoCodec->colorspace = AVCOL_SPC_BT709;
		m_videoCodec->color_range = AVCOL_RANGE_MPEG;
		if (m_context->oformat->flags & AVFMT_GLOBALHEADER)
			m_videoCodec->flags |= AV_CODEC_FLAG_GLOBAL_HEADER;

		AVDictionary* options = nullptr;
		av_dict_set(&options, "preset", "medium", 0);
		av_dict_set(&options, "crf", "16", 0);
		const int result = avcodec_open2(m_videoCodec, codec, &options);
		av_dict_free(&options);
		if (result < 0) {
			error = ffmpegError("Could not open the H.264 encoder", result);
			return false;
		}
		if (avcodec_parameters_from_context(m_videoStream->codecpar, m_videoCodec) < 0)
			return false;

		m_videoFrame = av_frame_alloc();
		if (!m_videoFrame)
			return false;
		m_videoFrame->format = AV_PIX_FMT_YUV420P;
		m_videoFrame->width = m_width;
		m_videoFrame->height = m_height;
		if (av_frame_get_buffer(m_videoFrame, 0) < 0)
			return false;

		m_scaler = sws_getContext(m_width, m_height, AV_PIX_FMT_BGR24, m_width, m_height, AV_PIX_FMT_YUV420P,
			SWS_BICUBIC | SWS_ACCURATE_RND | SWS_FULL_CHR_H_INT, nullptr, nullptr, nullptr);
		if (!m_scaler)
			return false;
		// BT.709 limited range, matching the color description written in the stream
		const int* bt709 = sws_getCoefficients(SWS_CS_ITU709);
		sws_setColorspaceDetails(m_scaler, bt709, 1, bt709, 0, 0, 1 << 16, 1 << 16);
		return true;
	}

	bool VideoWriter::openAudioStream(std::string& error)
	{
		m_audioStream = avformat_new_stream(m_context, nullptr);
		if (!m_audioStream)
			return false;
		m_audioStream->time_base = { 1, m_sampleRate };

		if (m_format == VideoFormat::Avi) {
			AVCodecParameters* parameters = m_audioStream->codecpar;
			parameters->codec_type = AVMEDIA_TYPE_AUDIO;
			parameters->codec_id = AV_CODEC_ID_PCM_S16LE;
			parameters->format = AV_SAMPLE_FMT_S16;
			parameters->sample_rate = m_sampleRate;
			av_channel_layout_default(&parameters->ch_layout, kChannels);
			parameters->bits_per_coded_sample = 16;
			parameters->block_align = kChannels * 2;
			parameters->bit_rate = static_cast<int64_t>(m_sampleRate) * kChannels * 16;
			return true;
		}

		const AVCodec* codec = avcodec_find_encoder(AV_CODEC_ID_AAC);
		if (!codec) {
			error = "This FFmpeg build has no AAC encoder";
			return false;
		}
		m_audioCodec = avcodec_alloc_context3(codec);
		if (!m_audioCodec)
			return false;
		m_audioCodec->sample_rate = m_sampleRate;
		m_audioCodec->sample_fmt = AV_SAMPLE_FMT_FLTP;
		m_audioCodec->bit_rate = 256000;
		m_audioCodec->time_base = { 1, m_sampleRate };
		av_channel_layout_default(&m_audioCodec->ch_layout, kChannels);
		if (m_context->oformat->flags & AVFMT_GLOBALHEADER)
			m_audioCodec->flags |= AV_CODEC_FLAG_GLOBAL_HEADER;

		const int result = avcodec_open2(m_audioCodec, codec, nullptr);
		if (result < 0) {
			error = ffmpegError("Could not open the AAC encoder", result);
			return false;
		}
		if (avcodec_parameters_from_context(m_audioStream->codecpar, m_audioCodec) < 0)
			return false;

		m_audioFrame = av_frame_alloc();
		if (!m_audioFrame)
			return false;
		m_audioFrame->format = AV_SAMPLE_FMT_FLTP;
		m_audioFrame->sample_rate = m_sampleRate;
		m_audioFrame->nb_samples = m_audioCodec->frame_size;
		av_channel_layout_default(&m_audioFrame->ch_layout, kChannels);
		return av_frame_get_buffer(m_audioFrame, 0) >= 0;
	}

	bool VideoWriter::writePacket(AVPacket* packet, AVStream* stream, int32_t timeBaseDen, std::string& error)
	{
		av_packet_rescale_ts(packet, AVRational{ 1, timeBaseDen }, stream->time_base);
		packet->stream_index = stream->index;
		int result = av_interleaved_write_frame(m_context, packet);	// Takes the packet
		if (result >= 0)
			result = m_context->pb->error;
		if (result < 0) {
			error = ffmpegError("Could not write to the file (is the disk full?)", result);
			return false;
		}
		return true;
	}

	bool VideoWriter::encode(AVCodecContext* codec, AVStream* stream, const AVFrame* frame, std::string& error)
	{
		int result = avcodec_send_frame(codec, frame);
		if (result < 0 && result != AVERROR_EOF) {
			error = ffmpegError("The encoder rejected a frame", result);
			return false;
		}
		for (;;) {
			result = avcodec_receive_packet(codec, m_packet);
			if (result == AVERROR(EAGAIN) || result == AVERROR_EOF)
				return true;
			if (result < 0) {
				error = ffmpegError("The encoder failed", result);
				return false;
			}
			if (!writePacket(m_packet, stream, codec->time_base.den, error))
				return false;
		}
	}

	bool VideoWriter::writeVideo(const uint8_t* pixels, std::string& error)
	{
		const size_t stride = static_cast<size_t>(m_width) * 3;

		if (m_format == VideoFormat::Avi) {
			const size_t size = stride * m_height;
			if (av_new_packet(m_packet, static_cast<int>(size)) < 0) {
				error = "Not enough memory for a video frame";
				return false;
			}
			std::memcpy(m_packet->data, pixels, size);
			m_packet->pts = m_packet->dts = m_videoPts++;
			m_packet->duration = 1;
			m_packet->flags |= AV_PKT_FLAG_KEY;
			return writePacket(m_packet, m_videoStream, m_fps, error);
		}

		if (av_frame_make_writable(m_videoFrame) < 0) {
			error = "Not enough memory for a video frame";
			return false;
		}
		// Start at the last row and go backwards, so the image ends up top-down
		const uint8_t* source[1] = { pixels + stride * (m_height - 1) };
		const int sourceStride[1] = { -static_cast<int>(stride) };
		sws_scale(m_scaler, source, sourceStride, 0, m_height, m_videoFrame->data, m_videoFrame->linesize);
		m_videoFrame->pts = m_videoPts++;
		return encode(m_videoCodec, m_videoStream, m_videoFrame, error);
	}

	bool VideoWriter::writeAudio(const float* samples, size_t sampleFrames, std::string& error)
	{
		if (sampleFrames == 0)
			return true;

		if (m_format == VideoFormat::Avi) {
			if (av_new_packet(m_packet, static_cast<int>(sampleFrames * kChannels * sizeof(int16_t))) < 0) {
				error = "Not enough memory for the audio";
				return false;
			}
			auto* output = reinterpret_cast<int16_t*>(m_packet->data);
			for (size_t i = 0; i < sampleFrames * kChannels; ++i)
				output[i] = toPcm16(samples[i]);
			m_packet->pts = m_packet->dts = m_audioPts;
			m_packet->duration = static_cast<int64_t>(sampleFrames);
			m_packet->flags |= AV_PKT_FLAG_KEY;
			m_audioPts += static_cast<int64_t>(sampleFrames);
			return writePacket(m_packet, m_audioStream, m_sampleRate, error);
		}

		m_pendingAudio.insert(m_pendingAudio.end(), samples, samples + sampleFrames * kChannels);
		const size_t blockSize = static_cast<size_t>(m_audioCodec->frame_size);
		while (m_pendingAudio.size() >= blockSize * kChannels) {
			if (!encodeAudioBlock(blockSize, error))
				return false;
		}
		return true;
	}

	bool VideoWriter::encodeAudioBlock(size_t sampleFrames, std::string& error)
	{
		if (av_frame_make_writable(m_audioFrame) < 0) {
			error = "Not enough memory for the audio";
			return false;
		}
		m_audioFrame->nb_samples = static_cast<int>(sampleFrames);
		for (int32_t channel = 0; channel < kChannels; ++channel) {
			auto* output = reinterpret_cast<float*>(m_audioFrame->data[channel]);
			for (size_t i = 0; i < sampleFrames; ++i)
				output[i] = std::clamp(m_pendingAudio[i * kChannels + channel], -1.0f, 1.0f);
		}
		m_pendingAudio.erase(m_pendingAudio.begin(), m_pendingAudio.begin() + sampleFrames * kChannels);
		m_audioFrame->pts = m_audioPts;
		m_audioPts += static_cast<int64_t>(sampleFrames);
		return encode(m_audioCodec, m_audioStream, m_audioFrame, error);
	}

	bool VideoWriter::finish(std::string& error)
	{
		if (!m_opened) {
			error = "No file is open";
			return false;
		}

		if (m_format == VideoFormat::Mp4) {
			// The last audio block may be shorter; then flush both encoders
			if (!m_pendingAudio.empty() && !encodeAudioBlock(m_pendingAudio.size() / kChannels, error))
				return false;
			if (!encode(m_videoCodec, m_videoStream, nullptr, error) || !encode(m_audioCodec, m_audioStream, nullptr, error))
				return false;
		}

		int result = av_write_trailer(m_context);
		if (result >= 0)
			result = m_context->pb->error;
		if (result >= 0)
			result = avio_closep(&m_context->pb);
		if (result < 0) {
			error = ffmpegError("Could not finish the file (is the disk full?)", result);
			return false;
		}

		std::error_code fileError;
		if (std::filesystem::exists(m_path, fileError)) {
			error = "A file with the same name appeared during the recording";
			return false;
		}
		std::filesystem::rename(m_partPath, m_path, fileError);
		if (fileError) {
			// System messages use the ANSI code page; the editor needs UTF-8
			error = std::format("Could not rename the finished file: {}", utf8(std::filesystem::path(fileError.message())));
			return false;
		}
		m_opened = false;
		close();
		return true;
	}

	void VideoWriter::abort()
	{
		const bool remove = m_opened;
		m_opened = false;
		close();
		if (remove) {
			std::error_code error;
			std::filesystem::remove(m_partPath, error);
			if (error)
				Logger::error("Recording: could not delete the partial file: {}", error.message());
		}
	}

	void VideoWriter::close()
	{
		if (m_scaler) {
			sws_freeContext(m_scaler);
			m_scaler = nullptr;
		}
		av_frame_free(&m_videoFrame);
		av_frame_free(&m_audioFrame);
		av_packet_free(&m_packet);
		avcodec_free_context(&m_videoCodec);
		avcodec_free_context(&m_audioCodec);
		if (m_context) {
			if (m_context->pb)
				avio_closep(&m_context->pb);
			avformat_free_context(m_context);
			m_context = nullptr;
		}
		m_videoStream = nullptr;
		m_audioStream = nullptr;
		m_pendingAudio.clear();
		m_videoPts = 0;
		m_audioPts = 0;
	}

}
