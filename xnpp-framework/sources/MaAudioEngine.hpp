#pragma once

#include <memory>
#include <filesystem>
#include <Xna/Framework/Media/Media.hpp>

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