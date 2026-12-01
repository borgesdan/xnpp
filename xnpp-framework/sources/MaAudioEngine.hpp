#pragma once

#include <memory>
#include <filesystem>

#include <Xna/Framework/Audio/Audio.hpp>
#include <Xna/Framework/Media/Media.hpp>


#include "Xna/Platform/Cross/third-party/miniaudio/miniaudio.h"

//////////////////////////////////////////////////////////////////
// AUDIO ENGINE													//
//////////////////////////////////////////////////////////////////
namespace Xna {
	class MaAudioEngine
	{
	public:
		static MaAudioEngine* GetInstance();
		void Initialize();
		void Shutdown();
		ma_engine& GetNative() { return engine; }

	private:
		MaAudioEngine() = default;

		ma_resource_manager resourceManager{};
		ma_decoding_backend_vtable* pCustomBackendVTables[1];
		ma_engine engine{};

		static std::unique_ptr<MaAudioEngine> instance;
	};
}

//////////////////////////////////////////////////////////////////
// SOUND EFFECT													//
//////////////////////////////////////////////////////////////////
namespace Xna {
#pragma pack(push, 1)
	//The WAVEFORMATEX structure as implemented in the mmeapi.h header.
	struct WAVEFORMATEX
	{
		uint16_t wFormatTag;
		uint16_t nChannels;
		uint32_t nSamplesPerSec;
		uint32_t nAvgBytesPerSec;
		uint16_t nBlockAlign;
		uint16_t wBitsPerSample;
		uint16_t cbSize;
	};
#pragma pack(pop)

	struct MaSoundEffectInstance;

	struct MaSoundEffect final : public SoundEffect {
		using base = SoundEffect;

		MaSoundEffect(
			std::vector<uint8_t> format,
			std::vector<uint8_t> data,
			int32_t loopStart,
			int32_t loopLength,
			TimeSpan duration)
		{
			Create(std::move(format), std::move(data), 0, data.size(), loopStart, loopLength, duration);
		}

		void Create(
			std::vector<uint8_t> format,
			std::vector<uint8_t> data,
			size_t offset,
			size_t count,
			size_t loopStart,
			size_t loopLength,
			TimeSpan duration) override;


		std::unique_ptr<SoundEffectInstance> CreateSoundEffectInstance() override;

		std::vector<uint8_t> pcmData{};
		ma_audio_buffer audioBuffer{};
		ma_audio_buffer_config bufferConfig{};
		ma_uint64 loopStartFrames{};
		ma_uint64 loopEndFrames{};
		WAVEFORMATEX waveFormatex{};
	};
}

//////////////////////////////////////////////////////////////////
// SOUND EFFECT INSTANCE										//
//////////////////////////////////////////////////////////////////
namespace Xna {
	struct MaSoundEffectInstance final : public SoundEffectInstance {
		using base = SoundEffectInstance;

		~MaSoundEffectInstance() override;

		MaSoundEffectInstance(Xna::SoundEffect* parentEffect) : base(parentEffect) {}

		void Play() override {
			ma_sound_start(&sound);
		}

		void Stop() override {
			ma_sound_stop(&sound);
			ma_sound_seek_to_pcm_frame(&sound, 0);
		}

		void Pause() override {
			ma_sound_stop(&sound);
		}

		void Resume() override {
			Play();
		}

		void Volume(float value) override {
			ma_sound_set_volume(&sound, value);
			base::Volume(value);
		}

		void Pitch(float value) override {
			ma_sound_set_pitch(&sound, value);
			base::Pitch(value);
		}

		void Pan(float value) override {
			ma_sound_set_pan(&sound, value);
			base::Pan(value);
		}

		void IsLooped(bool value) override {
			ma_sound_set_looping(&sound, static_cast<ma_bool32>(value));
			base::IsLooped(value);
		}

		SoundState State() const override;

		void AllocateVoice() override;

		ma_sound sound{};
		ma_audio_buffer buffer{};
		bool isLoaded = false;
	};
}

//////////////////////////////////////////////////////////////////
// MEDIA PLAYER													//
//////////////////////////////////////////////////////////////////
namespace Xna {
	struct MaMediaPlayer final : public MediaPlayer {
		using base = MediaPlayer;

		std::filesystem::path currentFile;
		float currentVolume = 1.0f;
		bool isMuted = false;
		ma_sound music{};
		
		~MaMediaPlayer() override {
			ma_sound_uninit(&music);
		}

		static void Initialize() {
			s_instance = std::unique_ptr<MediaPlayer>(new MaMediaPlayer());
		}

		static void Shutdown() {
			s_instance.reset();
		}

		void OnPlay(const Song& song) override;
		void OnPause() override;
		void OnResume() override;
		void OnStop() override;

		//Retorna o tempo em milisegundos
		double GetPositionInMilliseconds() override {
			float cursor = 0.0f;
			const auto result = ma_sound_get_cursor_in_seconds(&music, &cursor);

			XNPP_CORE_ASSERT(result, "Failed.");

			//Tempo em milisegundos
			return cursor * 1000.0;
		}

		void OnIsRepeating(bool value) override {
			ma_sound_set_looping(&music, static_cast<ma_bool32>(value));
		}

		void OnVolume(float volume) override {
			currentVolume = volume;

			if (!isMuted)
				ma_sound_set_volume(&music, volume);
		}

		void OnIsMuted(bool value) override {
			currentVolume = ma_sound_get_volume(&music);

			if (value)
				ma_sound_set_volume(&music, 0);
			else
				ma_sound_set_volume(&music, currentVolume);

			isMuted = value;
		}
	};
}