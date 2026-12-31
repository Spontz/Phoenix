// VideoManager.h
// Spontz Demogroup

#pragma once

#include "core/renderer/Video.h"

namespace Phoenix {

	class VideoManager final {
		friend class ImGuiLayer;

	private:
		using CVideoMap = std::map<CVideoSource, SP_Video>;

	public:
		~VideoManager();

	public:
		// Returns a video (and loads it if required)
		SP_Video	addVideo(CVideoSource const& videoDesc, bool ForceReload);
		void		clear();
		// Video recording: decode every video on the main thread (see Video::setOfflineDecoding)
		void		setOfflineDecoding(bool offline);
		// Paths of the videos that failed to decode since the last call
		std::vector<std::string> takeDecodeErrors();

	private:
		CVideoMap VideoMap_;
	};
}