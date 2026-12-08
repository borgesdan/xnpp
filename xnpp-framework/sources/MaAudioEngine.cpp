
#include "MaAudioEngine.hpp"
#include <miniaudio.h>
#include <miniaudio_libvorbis.h>
#include "pch.hpp"
#include <Xna/Macros/CoreAssert.hpp>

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