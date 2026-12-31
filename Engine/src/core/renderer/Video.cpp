// Video.cpp
// Spontz Demogroup

// FFmpeg refence: https://ffmpeg.org/doxygen/trunk
// TODO: double buffer

#include "core/renderer/Video.h"
#include <main.h>
#include <algorithm>

namespace Phoenix {

	Video::Video(bool bDebug)
		:
		m_bDebug(bDebug)
	{
		resetData();
	}

	void Video::resetData()
	{
		m_iWidth = 0;
		m_iHeight = 0;
		m_uiTextureOGLName = 0;
		m_pFormatContext = nullptr;
		m_pAVCodec = nullptr;
		m_pAVCodecParameters = nullptr;
		m_pCodecContext = nullptr;
		m_pFrame = nullptr;
		m_pGLFrame = nullptr;
		m_pConvertContext = nullptr;
		m_pAVPacket = nullptr;
		m_dNextFrameTime = 0;
		m_bNewFrame = false;
		m_puiInternalBuffer = nullptr;
		m_dTime = 0.;
		m_bStopWorkerThread = false;
	}

	Video::~Video()
	{
		unload();
	}

	void Video::unload()
	{
		Logger::info(LogLevel::low, "Video: Unloading video {}", m_VideoSource.m_sPath);

		if (!loaded()) {
			Logger::info(LogLevel::low, "Video: Video not loaded");
			return;
			//throw std::exception();
		}

		if (m_bStopWorkerThread) {
			Logger::info(LogLevel::low, "Video: Worker thread stop already requested");
			return;
			//throw std::exception();
		}

		stopWorker();
		m_bLoaded = false;
		m_bOffline = false;

		if (m_uiTextureOGLName != 0) {
			glDeleteTextures(1, &m_uiTextureOGLName);
			m_uiTextureOGLName = 0;
		}

		if (m_pFormatContext) {
			avformat_close_input(&m_pFormatContext);
			m_pFormatContext = nullptr;
		}

		if (m_pAVPacket) {
			av_packet_unref(m_pAVPacket);
			av_packet_free(&m_pAVPacket);
			m_pAVPacket = nullptr;
		}

		if (m_puiInternalBuffer) {
			av_free((void*)m_puiInternalBuffer);
			m_puiInternalBuffer = nullptr;
		}

		if (m_pFrame) {
			av_frame_unref(m_pFrame);
			av_frame_free(&m_pFrame);
			m_pFrame = nullptr;
		}

		if (m_pGLFrame) {
			av_frame_unref(m_pGLFrame);
			av_frame_free(&m_pGLFrame);
			m_pGLFrame = nullptr;
		}

		if (m_pConvertContext) {
			sws_freeContext(m_pConvertContext);
			m_pConvertContext = nullptr;
		}

		if (m_pCodecContext) {
			avcodec_free_context(&m_pCodecContext);
			m_pCodecContext = nullptr;
		}
	}

	bool Video::load(CVideoSource const& videoSource)
	{
		Logger::info(LogLevel::low, "Video: Loading video {}", videoSource.m_sPath);

		if (loaded())
			throw std::exception();

		m_VideoSource = videoSource;

		m_pFormatContext = avformat_alloc_context();
		if (!m_pFormatContext) {
			Logger::error("Video: could not allocate memory for AVFormatContext");
			return false;
		}

		// Open file and read header
		// Codecs are not opened
		if (m_bDebug)
			Logger::info(LogLevel::low, "Video: Opening \"{}\" and loading format (container) header", m_VideoSource.m_sPath);

		if (avformat_open_input(&m_pFormatContext, m_VideoSource.m_sPath.c_str(), nullptr, nullptr) != 0) {
			Logger::error("Video: Error opening: {}", m_VideoSource.m_sPath);
			return false;
		}

		// Show info
		Logger::info(LogLevel::low,"Video: {}, {}ms, {}bits/s", m_pFormatContext->iformat->name, m_pFormatContext->duration / (AV_TIME_BASE / 1000), m_pFormatContext->bit_rate);

		// Read Packets from AVFormatContext to get stream information
		// avformat_find_streainfo populates pFormatContext_->streams (of size equals to pFormatContext->nb_streams)
		if (m_bDebug)
			Logger::info(LogLevel::low, "Video: Finding stream info from format");
		if (avformat_find_stream_info(m_pFormatContext, nullptr) < 0) {
			Logger::error("Video: Could not get the stream info");
			return false;
		}

		for (int32_t i = 0; i < static_cast<int32_t>(m_pFormatContext->nb_streams); ++i) {
			int64_t numFrames = 0;
			AVPacket pkt;
			while (av_read_frame(m_pFormatContext, &pkt) >= 0) {
				if (pkt.stream_index == i)
					++numFrames;
				av_packet_unref(&pkt);
			}
			m_numFrames = std::max(m_numFrames, numFrames);
		}

		for (int32_t i = 0; i < static_cast<int32_t>(m_pFormatContext->nb_streams); ++i) {
			const auto pAVStream = m_pFormatContext->streams[i];
			const auto pAVCodecParameters = pAVStream->codecpar;

			if (m_bDebug) {
				Logger::info(LogLevel::low, "Video: AVStream->time_base before open coded {}/{}", pAVStream->time_base.num, pAVStream->time_base.den);
				Logger::info(LogLevel::low,	"Video: AVStream->r_frame_rate before open coded {}/{}", pAVStream->r_frame_rate.num, pAVStream->r_frame_rate.den);
				Logger::info(LogLevel::low, "Video: AVStream->start_time {:lld}", pAVStream->start_time);
				Logger::info(LogLevel::low, "Video: AVStream->duration {:lld}", pAVStream->duration);
				Logger::info(LogLevel::low, "Video: finding the proper decoder (CODEC)");
			}

			// Find AVCodec given an AVCodecID
			const auto pAVCodec = avcodec_find_decoder(pAVCodecParameters->codec_id);
			if (pAVCodec == nullptr) {
				Logger::error("Video: Unsupported codec");
				return false;
			}

			switch (pAVCodecParameters->codec_type) {
			case AVMEDIA_TYPE_VIDEO:
				// Show video stream info
				Logger::info(LogLevel::low,"Video: {} Video stream[CodecID:{}], {}, {}x{}, {}hz, {}bps",
					i,
					avcodec_get_name(pAVCodec->id),
					pAVCodec->name, pAVCodecParameters->width,
					pAVCodecParameters->height,
					pAVCodecParameters->sample_rate,
					pAVCodecParameters->bit_rate);

				// Store video stream index, codec parameters and codec
				if (m_VideoSource.m_iVideoStreamIndex == -1) {
					if (videoSource.m_iVideoStreamIndex == -1 || videoSource.m_iVideoStreamIndex == i) {
						Logger::info(LogLevel::low, "Video: Using video stream #{}", i);

						m_VideoSource.m_iVideoStreamIndex = i;
						m_pAVCodec = pAVCodec;
						m_pAVCodecParameters = pAVCodecParameters;
						m_iWidth = pAVCodecParameters->width;
						m_iHeight = pAVCodecParameters->height;
					}
				}
				break;

			default:
				// Show extra stream info
				Logger::info(
					LogLevel::low,
					"Video: #{} {} stream[CodecID:{}], {}, {}hz, {}bps",
					i,
					pAVCodecParameters->codec_type == AVMEDIA_TYPE_AUDIO ? "Audio" : "Extra",
					avcodec_get_name(pAVCodec->id),
					pAVCodec->name,
					pAVCodecParameters->sample_rate,
					pAVCodecParameters->bit_rate
				);

				break;
			}
		}

		m_pCodecContext = avcodec_alloc_context3(m_pAVCodec);
		if (!m_pCodecContext) {
			Logger::error("Video: failed to allocated memory for AVCodecContext");
			return false;
		}
		m_pCodecContext->thread_count = m_VideoSource.m_uiDecodingThreadCount;

		// Fill the codec context based on the values from the supplied codec parameters
		if (avcodec_parameters_to_context(m_pCodecContext, m_pAVCodecParameters) < 0) {
			Logger::error("Video: failed to copy codec params to codec context");
			return false;
		}

		// Initialize the AVCodecContext to use the given AVCodec.
		if (avcodec_open2(m_pCodecContext, m_pAVCodec, nullptr) < 0) {
			Logger::error("Video: failed to open codec through avcodec_open2");
			return false;
		}

		m_pFrame = av_frame_alloc();
		if (!m_pFrame) {
			Logger::error("Video: failed to allocated memory for m_pFrame");
			return false;
		}

		m_pGLFrame = av_frame_alloc();
		if (!m_pGLFrame) {
			Logger::error("Video: failed to allocated memory for m_pGLFrame");
			return false;
		}

		// Allocate te data buffer for the glFrame
		const auto iSize = av_image_get_buffer_size(
			AV_PIX_FMT_RGB24,
			m_pCodecContext->width,
			m_pCodecContext->height,
			1
		);

		m_puiInternalBuffer = static_cast<const uint8_t*>(
			av_malloc(iSize * sizeof(uint8_t))
			);

		av_image_fill_arrays(
			m_pGLFrame->data,
			m_pGLFrame->linesize,
			m_puiInternalBuffer,
			AV_PIX_FMT_RGB24,
			m_pCodecContext->width,
			m_pCodecContext->height,
			1
		);

		// Create the convert Context, used by the OpenGLFrame
		m_pConvertContext = sws_getContext(
			m_pCodecContext->width,
			m_pCodecContext->height,
			m_pCodecContext->pix_fmt,	// Source
			m_pCodecContext->width,
			m_pCodecContext->height,
			AV_PIX_FMT_RGB24,			// Destiny (we change the format only)
			0,							// No interpolation
			nullptr,
			nullptr,
			nullptr
		);

		if (!m_pConvertContext) {
			Logger::error("Video: Could not create the convert context for OpenGL");
			return false;
		}

		m_pAVPacket = av_packet_alloc();
		if (!m_pAVPacket) {
			Logger::error("Video: failed to allocated memory for AVPacket");
			return false;
		}

		// Allocate the OpenGL texture
		glActiveTexture(GL_TEXTURE0);
		glGenTextures(1, &m_uiTextureOGLName);
		glBindTexture(GL_TEXTURE_2D, m_uiTextureOGLName);
		glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
		glTexImage2D(
			GL_TEXTURE_2D,
			0,
			GL_RGB,
			m_pAVCodecParameters->width,
			m_pAVCodecParameters->height,
			0,
			GL_RGB,
			GL_UNSIGNED_BYTE,
			nullptr
		);

		m_bLoaded = true;
		startWorker();

		return true;
	}

	void Video::startWorker()
	{
		m_bStopWorkerThread = false;
		m_WorkerThread = std::thread([&] {
			while (!m_bStopWorkerThread)
				decode();
			});
	}

	void Video::stopWorker()
	{
		if (!m_WorkerThread.joinable())
			return;
		m_bStopWorkerThread = true;
		m_WorkerThread.join();
		m_bStopWorkerThread = false;
	}

	void Video::setOfflineDecoding(bool offline)
	{
		if (!m_bLoaded || offline == m_bOffline)
			return;

		if (offline) {
			stopWorker();
			m_bSeekPending = true;
			m_bDecodeError = false;
		}
		else {
			avcodec_flush_buffers(m_pCodecContext);	// The decoder may be drained
			m_dNextFrameTime = -1.0e9;				// Makes the worker seek to the current time
		}
		m_bOffline = offline;
		if (!offline)
			startWorker();
	}

	bool Video::takeDecodeError()
	{
		const bool failed = m_bDecodeError;
		m_bDecodeError = false;
		return failed;
	}

	// Decodes the next frame of the video stream into m_pFrame
	bool Video::receiveNextFrame()
	{
		for (;;) {
			int result = avcodec_receive_frame(m_pCodecContext, m_pFrame);
			if (result == 0) {
				const AVRational timeBase = m_pFormatContext->streams[m_VideoSource.m_iVideoStreamIndex]->time_base;
				const int64_t timestamp = m_pFrame->best_effort_timestamp != AV_NOPTS_VALUE ? m_pFrame->best_effort_timestamp : m_pFrame->pts;
				m_dPendingTime = timestamp != AV_NOPTS_VALUE ? av_q2d(timeBase) * timestamp : m_dShownTime + avgFramePeriod();
				return true;
			}
			if (result == AVERROR_EOF)
				return false;
			if (result != AVERROR(EAGAIN)) {
				m_bDecodeError = true;
				return false;
			}

			if (av_read_frame(m_pFormatContext, m_pAVPacket) < 0) {
				avcodec_send_packet(m_pCodecContext, nullptr);	// End of file: drain the decoder
				continue;
			}
			if (m_pAVPacket->stream_index == m_VideoSource.m_iVideoStreamIndex && avcodec_send_packet(m_pCodecContext, m_pAVPacket) < 0)
				m_bDecodeError = true;
			av_packet_unref(m_pAVPacket);
		}
	}

	// Shows the last frame whose time is not later than dTime
	void Video::decodeOffline(double dTime)
	{
		const AVStream* stream = m_pFormatContext->streams[m_VideoSource.m_iVideoStreamIndex];
		const double timeBase = av_q2d(stream->time_base);
		const double startTime = stream->start_time != AV_NOPTS_VALUE ? stream->start_time * timeBase : 0.0;
		const double target = startTime + dTime;
		const double tolerance = 0.001;

		// Seek on the first frame, when going back (loops) and on long jumps forward
		if (m_bSeekPending || target < m_dShownTime - tolerance || target > m_dShownTime + 2.0) {
			if (av_seek_frame(m_pFormatContext, m_VideoSource.m_iVideoStreamIndex, static_cast<int64_t>(target / timeBase), AVSEEK_FLAG_BACKWARD) < 0)
				m_bDecodeError = true;
			avcodec_flush_buffers(m_pCodecContext);
			m_bSeekPending = false;
			m_bFramePending = false;
			m_dShownTime = -1.0;
		}

		for (;;) {
			if (!m_bFramePending) {
				if (!receiveNextFrame())
					return;
				m_bFramePending = true;
			}
			// Later frames wait for their time, except when there is nothing to show yet
			if (m_dPendingTime > target + tolerance && m_dShownTime >= 0.0)
				return;
			convertFrame();
			m_dShownTime = m_dPendingTime;
			m_bFramePending = false;
		}
	}

	void Video::convertFrame()
	{
		// Scale the image (pFrame) to the OpenGL image (glFrame), using the Convertex cotext
		sws_scale(
			m_pConvertContext,
			m_pFrame->data,
			m_pFrame->linesize,
			0,
			m_pCodecContext->height,
			m_pGLFrame->data,
			m_pGLFrame->linesize
		);

		m_bNewFrame = true;
	}

	void Video::decode()
	{
		if (std::abs(m_dTime - m_dNextFrameTime) > avgFramePeriod() * 2.0) {
			Logger::info(LogLevel::low, "Seeking {} @ {:.4f}s [desynced by {:.4f}s]...", m_VideoSource.m_sPath, m_dTime, m_dTime - m_dNextFrameTime);
			seekTime(m_dTime);
			m_dNextFrameTime = av_q2d(m_pFormatContext->streams[m_VideoSource.m_iVideoStreamIndex]->time_base) * m_pFrame->pts;
		}
		else if (m_dTime < m_dNextFrameTime)
		{
			// Calculate the time difference in milliseconds
			auto timeToSleepMs = static_cast<int>((m_dNextFrameTime - m_dTime) * 1000);

			// Sleep for the required duration
			std::this_thread::sleep_for(std::chrono::milliseconds(timeToSleepMs));
		}

		if (m_bDebug) {
			Logger::info(LogLevel::low,	"Time: {:.4f}s, Next Frame time: {.4f}s", m_dTime, m_dNextFrameTime);
		}

		// Retrieve new frame
		while (m_dNextFrameTime <= m_dTime)
		{
			// fill the Packet with data from the Stream
			if (av_read_frame(m_pFormatContext, m_pAVPacket) >= 0) {
				// if it's the video stream
				if (m_pAVPacket->stream_index == m_VideoSource.m_iVideoStreamIndex)
				{
					if (decodePacket() < 0)
					{
						Logger::error("Packet cannot be decoded, Time: {:.4f}", m_dTime);
					}
						
				}
			}
			else {
				// Loop: Start the video again
				seekTime(0);
				// av_seek_frame(pFormatContext, video_streaindex, 0, 0);
			}
			av_packet_unref(m_pAVPacket);
		}
	}

	void Video::renderVideo(const double dTime)
	{
		if (!loaded())
		{
			m_dTime = 0;
			Logger::info(LogLevel::low, "Video: {}, {}: Video not loaded", __FUNCTION__, __LINE__);
			return;
		}

		if (m_pCodecContext == nullptr)
		{
			Logger::info(LogLevel::low, "Video: {}, {}: Null codec context", __FUNCTION__, __LINE__);
			return;
		}

		m_dTime = dTime;

		if (m_bOffline)
			decodeOffline(dTime);

		if (!m_bNewFrame)
			return;

		glBindTextureUnit(0, m_uiTextureOGLName);
		glTexSubImage2D(
			GL_TEXTURE_2D,
			0,
			0,
			0,
			m_pCodecContext->width,
			m_pCodecContext->height,
			GL_RGB,
			GL_UNSIGNED_BYTE,
			m_pGLFrame->data[0]
		);

		m_bNewFrame = false;
	}

	void Video::bind(GLuint uiTexUnit) const
	{
		glBindTextureUnit(uiTexUnit, m_uiTextureOGLName);
	}

	int64_t Video::seekTime(const double dSeconds) const
	{
		const auto iTimeMicroSecs = static_cast<int64_t>(dSeconds * 100000.);
		const auto AVStream = m_pFormatContext->streams[m_VideoSource.m_iVideoStreamIndex];
		const auto iFrameNumber = std::min(m_numFrames, av_rescale_q(iTimeMicroSecs, { 1, 100000 }, av_inv_q(AVStream->avg_frame_rate)) + AVStream->start_time);
		//Logger::info(LogLevel::low, "Seeking {:.4f}s, FrameNumber: {}, NumFrames: {}", dSeconds, iFrameNumber, m_numFrames);
		
		if (dSeconds > videoDurationSecs())
		{
			Logger::error("{} {}: Seek time out of range: {:.4f}s, frame: {}. Using frame 0", __FUNCTION__, __LINE__, dSeconds, iFrameNumber);
			return -5;
		}

		/*
		#define AVSEEK_FLAG_BACKWARD 1 ///< seek backward
		#define AVSEEK_FLAG_BYTE     2 ///< seeking based on position in bytes
		#define AVSEEK_FLAG_ANY      4 ///< seek to any frame, even non-keyframes
		#define AVSEEK_FLAG_FRAME    8 ///< seeking based on frame number
		 */
		const auto rc = av_seek_frame(m_pFormatContext, m_VideoSource.m_iVideoStreamIndex, iFrameNumber, AVSEEK_FLAG_BACKWARD | AVSEEK_FLAG_ANY | AVSEEK_FLAG_FRAME);
		switch (rc)
		{
		case -EINVAL:
			Logger::info(LogLevel::low, "Video: {} {}: Invalid Argument error: {:.4f}s, frame: {}. Using frame 0", __FUNCTION__, __LINE__, dSeconds, iFrameNumber);
			return -1;
		case -EIO:
			Logger::info(LogLevel::low, "Video: {} {}: Input/output error: {:.4f}s, frame: {}. Using frame 0", __FUNCTION__, __LINE__, dSeconds, iFrameNumber);
			return -2;
		case -ENOSYS:
			Logger::info(LogLevel::low, "Video: {} {}: Seek not supported on this stream: {:.4f}s, frame: {}. Using frame 0", __FUNCTION__, __LINE__, dSeconds, iFrameNumber);
			return -3;
		}

		if (rc != 0)
		{
			Logger::error("Video: {} {}: Unknown error: {:.4f}s, frame: {}. Using frame 0", __FUNCTION__, __LINE__, dSeconds, iFrameNumber);
			return -4;
		}

		return iFrameNumber;
	}

	int32_t Video::decodePacket()
	{
		// Supply raw packet data as input to a decoder
		auto iResponse = avcodec_send_packet(m_pCodecContext, m_pAVPacket);

		if (iResponse < 0) {
			Logger::error("Video: decodePacket Error while sending a packet to the decoder"); // : %s", av_err2str(response));
			return iResponse;
		}

		while (iResponse >= 0)
		{
			// Return decoded output data (into a frame) from a decoder
			iResponse = avcodec_receive_frame(m_pCodecContext, m_pFrame);
			if (iResponse == AVERROR(EAGAIN) || iResponse == AVERROR_EOF)
				break;
			else if (iResponse < 0) {
				Logger::error("Video: Error while receiving a frame from the decoder"); // : %s", av_err2str(response));
				return iResponse;
			}

			if (iResponse >= 0) {
				if (m_bDebug) {
					Logger::info(LogLevel::low,"Frame {} (type={})",m_pCodecContext->frame_num, av_get_picture_type_char(m_pFrame->pict_type));
				}

				// Scale the image (pFrame) to the OpenGL image (glFrame), using the Convertex cotext
				convertFrame();
				// Calculate the exact display time based on PTS
				if (m_pFrame->pts != AV_NOPTS_VALUE)
				{
					// Convert the PTS (presentation timestamp) to seconds
					m_dNextFrameTime = av_q2d(m_pFormatContext->streams[m_VideoSource.m_iVideoStreamIndex]->time_base) * m_pFrame->pts;
				}
				else
				{
					//Logger::warning("Video: PTS is invalid or unavailable, using avgFramePeriod.");
					m_dNextFrameTime = m_dTime + avgFramePeriod(); // Fallback if no PTS is available
				}
			}
		}

		return 0;
	}

	std::string const& Video::getFileName() const
	{
		return m_VideoSource.m_sPath;
	}

	GLuint Video::getTexID() const
	{
		return m_uiTextureOGLName;
	}

	int32_t Video::getWidth() const
	{
		return m_iWidth;
	}

	int32_t Video::getHeight() const
	{
		return m_iHeight;
	}
}
