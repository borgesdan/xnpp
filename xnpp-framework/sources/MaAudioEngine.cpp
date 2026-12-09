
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