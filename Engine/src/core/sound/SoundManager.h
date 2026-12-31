// SoundManager.h
// Spontz Demogroup

#pragma once

#include <string>
#include <string_view>
#include <vector>
#include <memory>
#include <functional>
#include <mutex>

#include <kiss_fft.h>
#include <kiss_fftr.h>

#include "core/sound/Sound.h"
#include "core/sound/Spectrogram.h"

namespace Phoenix {

	#define FFT_SIZE 1024
	#define CHANNEL_COUNT 2
	#define SAMPLE_RATE 44100
	#define SAMPLE_FORMAT ma_format_f32
	#define SAMPLE_STORAGE	4096 // Sample storage size (4096 float samples)

	class SoundManager final {

	public:
		SoundManager();
		~SoundManager();

	public:
		bool init();						// Init 
		bool setMasterVolume(float volume);
		SP_Sound addSound(const std::string_view filePath);
		SP_Sound getSoundbyID(uint32_t id);
		void clearSounds();
		std::string getVersion();

		void playDevice();
		void stopDevice();
		void setStreamingAudioSink(std::function<bool(const float*, uint32_t, uint32_t, uint32_t)> sink);

		void stopAllSounds();

		// Offline rendering, for video recording: the device is stopped and the caller mixes the
		// sounds at its own pace, so the audio does not depend on the speed of the machine
		void beginOfflineRender();
		void renderOffline(float* output, uint32_t frameCount);	// Stereo, "frameCount" samples per channel
		void endOfflineRender();
		uint32_t getSampleRate() const { return m_sampleRate; }
		uint32_t getChannels() const { return m_channels; }

		void enumerateDevices();

	private:
		static void dataCallback (ma_device* pDevice, void* pOutput, const void* pInput, ma_uint32 frameCount);
		// Mixes the playing sounds: "output" with their volume, "analysis" without it
		void mixSounds(float* output, float* analysis, uint32_t frameCount);
		void appendAnalysisSamples(const float* samples, uint32_t frameCount);
		void destroyDevice();
		void resetBeatDetection();
	
	public:
		bool performFFT(float frameTime);
		void fillSpectrogram();	// Fill spectrum FFT analysis, we should fill this only if we are in debug mode

	private:
		ma_device*		m_pDevice;		// Internal miniaudio device for playback
		ma_event		m_stopEvent;	// Signaled by the audio thread, waited on by the main thread.

		int32_t			m_LoadedSounds; // Loaded sounds
		bool			m_inited;

		uint32_t		m_channels;
		uint32_t		m_sampleRate;
		std::mutex		m_soundListMutex;
		std::mutex		m_streamingAudioSinkMutex;
		std::mutex		m_fftSampleMutex;
		std::function<bool(const float*, uint32_t, uint32_t, uint32_t)> m_streamingAudioSink;
	
		// FFT capture and analysis
		kiss_fftr_cfg	m_fftcfg;
		float*			m_pSampleBuf;				// Sample buffer used to capture Buffer values, to be sent to the FFT analyzer, Size is: (FFT_SIZE * 2)
		float			m_fAmplification = 1.0f;
		float*			m_pOutputFFTF32;			// Buffer for storing the output samples, removing the impacts of the volume control, size is: SAMPLE_STORAGE
		
		// Group magnitudes into low, mid, and high frequency bands
		float			m_lowFreqMax = 400.0f;		// Low frequency max value: Adjustable parameter
		float			m_midFreqMax = 2000.0f;		// Mid frequency max value: Adjustable parameter

		// BEAT detection
		float			m_fBeatBaseline = 0.0f;
		bool			m_beatBaselineInitialized = false;
		bool			m_beatArmed = true;
	public:
		float			m_fBeatRatio = 1.4f;		// Beat Ratio: Adjustable parameter
		float			m_fFadeOut = 4.0f;			// Fade Out: Adjustable parameter
		float			m_fBeat = 0;				// Beat detection (0 to 1)

		
	private:
		float*			m_pFFTFrequencies;		// FFT frequencies analyzed, size is: FFT_SIZE
	public:
		float*			m_pFFTBuffer;			// FFT magnitues, size is: FFT_SIZE
		float			m_fLowFreqLevel = 0.0f;
		float			m_fMidFreqLevel = 0.0f;
		float			m_fHighFreqLevel = 0.0f;

	public:
		bool					m_forceLoad;	// Force sound loading each time we add a sound (should be enabled when working on slave mode)
		std::vector<SP_Sound>	sound;			// Sound list
		Spectrogram				m_spectrogram;	// Spectrogram with the FFT values
	};
}
