
#include "MaAudioEngine.hpp"
#include "Xna/Platform/Cross/third-party/miniaudio/miniaudio_libvorbis.h"
#define MINIAUDIO_IMPLEMENTATION
#include "pch.hpp"
#include <Xna/Macros/CoreAssert.hpp>

#ifndef WAVE_FORMAT_IEEE_FLOAT
#define WAVE_FORMAT_IEEE_FLOAT MA_DR_WAVE_FORMAT_IEEE_FLOAT
#endif

//////////////////////////////////////////////////////////////////
// AUDIO ENGINE													//
//////////////////////////////////////////////////////////////////
namespace Xna {
	std::unique_ptr<MaAudioEngine> MaAudioEngine::instance = nullptr;

	MaAudioEngine* MaAudioEngine::GetInstance() {
		if (!instance)
			instance = std::unique_ptr<MaAudioEngine>(new MaAudioEngine());

		return instance.get();
	}

	void MaAudioEngine::Shutdown()
	{
		ma_engine_uninit(&engine);
		ma_resource_manager_uninit(&resourceManager);
		instance = nullptr;
	}

	void MaAudioEngine::Initialize()
	{
		// Configurar os backends personalizados
		pCustomBackendVTables[0] = ma_decoding_backend_libvorbis;

		// Configurar o resource manager
		ma_resource_manager_config resourceManagerConfig = ma_resource_manager_config_init();
		resourceManagerConfig.ppCustomDecodingBackendVTables = pCustomBackendVTables;
		resourceManagerConfig.customDecodingBackendCount = 1;  // Número de backends
		
		// Inicializar resource manager
		auto init = ma_resource_manager_init(&resourceManagerConfig, &resourceManager);
		XNPP_CORE_ASSERT(init == MA_SUCCESS, "Failed to initialize audio engine.");

		// Configurar o engine com o resource manager
		ma_engine_config engineConfig = ma_engine_config_init();
		engineConfig.pResourceManager = &resourceManager;

		// Inicializar engine
		init = ma_engine_init(&engineConfig, &engine);
		XNPP_CORE_ASSERT(init == MA_SUCCESS, "Failed to initialize audio engine.");
				
		if (init != MA_SUCCESS) {
			// Rollback
			ma_resource_manager_uninit(&resourceManager);
		}
	}
}

//////////////////////////////////////////////////////////////////
// SOUND EFFECT INSTANCE										//
//////////////////////////////////////////////////////////////////
namespace Xna {
	MaSoundEffectInstance::~MaSoundEffectInstance() {
		if (!isLoaded)
			return;

		ma_sound_uninit(&sound);
	}

	SoundState MaSoundEffectInstance::State() const {
		auto isPlaying = ma_sound_is_playing(&sound);

		if (isPlaying)
			return SoundState::Playing;

		auto time = ma_sound_get_time_in_pcm_frames(&sound);

		if (time == 0)
			return SoundState::Stopped;

		return SoundState::Paused;
	}

	void MaSoundEffectInstance::AllocateVoice() {
		XNPP_CORE_ASSERT(!isLoaded, "AllocateVoice chamado duas vezes.");

		auto se = static_cast<MaSoundEffect*>(m_parentEffect);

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

//////////////////////////////////////////////////////////////////
// SOUND EFFECT													//
//////////////////////////////////////////////////////////////////
namespace Xna {
	std::unique_ptr<SoundEffectInstance> MaSoundEffect::CreateSoundEffectInstance() {
		return std::unique_ptr<SoundEffectInstance>(new MaSoundEffectInstance(this));
	}

	void MaSoundEffect::Create(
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
			if (wfx->wFormatTag == 0x0003) // 0x0003 WAVE_FORMAT_IEEE_FLOAT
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
// MEDIA PLAYER													//
//////////////////////////////////////////////////////////////////
namespace Xna {
	std::unique_ptr<MediaPlayer> MaMediaPlayer::s_instance = nullptr;

	void MaMediaPlayer::OnPlay(const Song& song) {
		auto audioEngine = MaAudioEngine::GetInstance();
		auto& nativeEngine = audioEngine->GetNative();

		const auto filename = song.Filename().string();

		ma_result result = ma_sound_init_from_file(
			&nativeEngine,
			filename.c_str(),
			MA_SOUND_FLAG_STREAM,
			nullptr,
			nullptr,
			&music);

		XNPP_CORE_ASSERT(result == MA_SUCCESS, "Failed");

		ma_sound_start(&music);		

		base::OnPlay(song);
	}

	void MaMediaPlayer::OnPause() {
		ma_sound_stop(&music);		

		base::OnPause();
	}

	void MaMediaPlayer::OnResume() {
		ma_sound_start(&music);
		base::OnResume();
	}

	void MaMediaPlayer::OnStop() {
		ma_sound_stop(&music);
		ma_sound_seek_to_pcm_frame(&music, 0);		

		base::OnStop();
	}
}