#pragma once

#include "Impl.hpp"
#include "../MaAudioEngine.hpp"

namespace Xna {
	struct MaMediaPlayerImpl final : public MediaPlayer::Impl {
		using base = MediaPlayer::Impl;

		~MaMediaPlayerImpl() override {
			ma_sound_uninit(&music);
		}		

		std::filesystem::path currentFile;
		float currentVolume = 1.0f;
		bool isMuted = false;
		ma_sound music{};

		void Play(const Song& song) override;
		void Pause() override;
		void Resume() override;
		void Stop() override;
		double GetPositionInMilliseconds() override;
		void OnIsRepeating(bool value) override;
		void OnVolume(float value) override;
		void OnIsMuted(bool value) override;
	};
}