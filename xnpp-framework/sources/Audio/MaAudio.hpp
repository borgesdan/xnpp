#pragma once

#include "Impl.hpp"
#include <miniaudio.h>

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

	struct MaSoundEffectImpl : public SoundEffect::Impl {
		std::vector<uint8_t> pcmData{};
		ma_audio_buffer audioBuffer{};
		ma_audio_buffer_config bufferConfig{};
		ma_uint64 loopStartFrames{};
		ma_uint64 loopEndFrames{};
		WAVEFORMATEX waveFormatex{};

		~MaSoundEffectImpl() override {
			ma_audio_buffer_uninit(&audioBuffer);
		}

		void Create(
			std::vector<uint8_t> format,
			std::vector<uint8_t> data,
			size_t offset,
			size_t count,
			size_t loopStart,
			size_t loopLength,
			TimeSpan duration) override;
	};
}

//////////////////////////////////////////////////////////////////
// SOUND EFFECT	INSTANCE										//
//////////////////////////////////////////////////////////////////
namespace Xna {
	struct MaSoundEffectInstanceImpl final : public SoundEffectInstance::Impl {
		using base = SoundEffectInstance::Impl;

		~MaSoundEffectInstanceImpl() override {
			if (!isLoaded)
				return;

			ma_sound_uninit(&sound);
		}

		void AllocateVoice() override;
		
		void Play() override {
			auto result = ma_sound_start(&sound);
			XNPP_CORE_ASSERT(result == MA_SUCCESS, "MA_ERROR");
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

		SoundState State() const override;
		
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

		ma_sound sound{};
		ma_audio_buffer buffer{};
		bool isLoaded = false;
	};
}

//////////////////////////////////////////////////////////////////
// WAV FILE														//
//////////////////////////////////////////////////////////////////
namespace Xna {
	struct MaWavFileImpl final : public WavFile::Impl {
		void Load(Stream* source) override;

	private:
		void ExtractLoopChunks(Stream* source);
		void ParseLoopRegion();
		void ParseWsmpChunk();
		void ParseSmplChunk();

		struct RiffChunk {
			int32_t id{};
			std::vector<uint8_t> data;

			RiffChunk() = default;
			RiffChunk(int32_t id, std::vector<uint8_t>&& data) noexcept
				: id(id), data(std::move(data)) {}
		};

		std::optional<RiffChunk> smplChunk;
		std::optional<RiffChunk> wsmpChunk;
	};
}
