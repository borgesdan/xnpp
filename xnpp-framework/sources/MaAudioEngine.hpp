#pragma once

#include <memory>

#include <Xna/Framework/Audio/Audio.hpp>

#include "Xna/Platform/Cross/third-party/miniaudio/miniaudio.h"

//////////////////////////////////////////////////////////////////
// AUDIO ENGINE													//
//////////////////////////////////////////////////////////////////
namespace Xna {
	class MaAudioEngine
	{
	public:
		static MaAudioEngine* GetInstance() {
			if (!instance) 
				instance = std::unique_ptr<MaAudioEngine>(new MaAudioEngine());

			return instance.get();
		}

		void Initialize();

		void Shutdown()
		{
			ma_engine_uninit(&engine);
			ma_resource_manager_uninit(&resourceManager);
			instance = nullptr;
		}

		ma_engine& GetNative() { return engine; }

	private:
		MaAudioEngine() = default;

		ma_resource_manager resourceManager{};
		ma_decoding_backend_vtable* pCustomBackendVTables[1];
		ma_engine engine{};

		static inline std::unique_ptr<MaAudioEngine> instance = nullptr;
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