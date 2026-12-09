#pragma once

#include <memory>
#include <filesystem>
#include <miniaudio.h>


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
