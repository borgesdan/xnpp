#include "MaAudio.hpp"
#include <Xna/Macros/CoreAssert.hpp>
#include "../MaAudioEngine.hpp"

//////////////////////////////////////////////////////////////////
// SOUND EFFECT													//
//////////////////////////////////////////////////////////////////
namespace Xna {
	void MaSoundEffectImpl::Create(
		std::vector<uint8_t> format,
		std::vector<uint8_t> data,
		size_t offset,
		size_t count,
		size_t loopStart,
		size_t loopLength,
		TimeSpan duration)
	{
		auto wfx = reinterpret_cast<const WAVEFORMATEX*>(format.data());
		waveFormatex = *wfx;

		// Copiar PCM (precisa persistir)
		pcmData.resize(count);
		std::memcpy(
			pcmData.data(),
			data.data() + offset,
			count);

		// Converter formato
		ma_format maFormat;

		XNPP_CORE_ASSERT(wfx->wBitsPerSample <= 32, "Invalid wBitsPerSample");

		switch (wfx->wBitsPerSample)
		{
		case 8:  maFormat = ma_format_u8;  break;
		case 16: maFormat = ma_format_s16; break;
		case 24: maFormat = ma_format_s24; break;
		case 32:
			if (wfx->wFormatTag == 0x0003) //  WAVE_FORMAT_IEEE_FLOAT
				maFormat = ma_format_f32;
			else
				maFormat = ma_format_s32;
			break;
		default:
			return;
		}

		ma_uint64 totalFrames = count / wfx->nBlockAlign;

		bufferConfig =
			ma_audio_buffer_config_init(
				maFormat,
				wfx->nChannels,
				totalFrames,
				pcmData.data(),
				nullptr
			);

		//Criar buffer
		ma_result result =
			ma_audio_buffer_init(
				&bufferConfig,
				&audioBuffer);

		XNPP_CORE_ASSERT(result == MA_SUCCESS, "Failed to create ma_audio_buffer");

		loopStartFrames = static_cast<ma_uint64>(loopStart);
		loopEndFrames = static_cast<ma_uint64>(loopStart + loopLength);
	}
}

//////////////////////////////////////////////////////////////////
// SOUND EFFECT	INSTANCE										//
//////////////////////////////////////////////////////////////////
namespace Xna {
	SoundState MaSoundEffectInstanceImpl::State() const {
		auto isPlaying = ma_sound_is_playing(&sound);

		if (isPlaying)
			return SoundState::Playing;

		auto time = ma_sound_get_time_in_pcm_frames(&sound);

		if (time == 0)
			return SoundState::Stopped;

		return SoundState::Paused;
	}

	void MaSoundEffectInstanceImpl::AllocateVoice() {
		XNPP_CORE_ASSERT(!isLoaded, "AllocateVoice chamado duas vezes.");

		auto impl = m_parentEffect->GetImpl();
		XNPP_CORE_ASSERT(impl, "Impl is null.");

		auto se = static_cast<MaSoundEffectImpl*>(impl);

		auto bufferConfig = ma_audio_buffer_config_init(
			se->bufferConfig.format,
			se->bufferConfig.channels,
			se->loopEndFrames - se->loopStartFrames,
			se->pcmData.data(),
			nullptr
		);

		ma_audio_buffer_init(&bufferConfig, &buffer);

		ma_sound_config config = ma_sound_config_init();
		config.pDataSource = &buffer;

		auto audioEngine = MaAudioEngine::GetInstance();
		auto& native = audioEngine->GetNative();

		ma_sound_init_ex(&native, &config, &sound);

		ma_data_source_set_loop_point_in_pcm_frames(
			&buffer,
			se->loopStartFrames,
			se->loopEndFrames
		);

		isLoaded = true;
	}
}