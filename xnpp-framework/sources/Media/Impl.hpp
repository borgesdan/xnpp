#pragma once

#include <Xna/Framework/Media/Media.hpp>

namespace Xna {
	struct MediaPlayer::Impl {
		MediaState state{ MediaState::Stopped };
		MediaQueue queue;
		float volume{ 1.0 };
		bool isMuted{ false };
		bool isRepeating{ false };

		Event<EventArgs> activeSongChanged;
		Event<EventArgs> mediaStateChanged;

		virtual ~Impl() = default;

		virtual void Play(const Song& song) {			
			state = MediaState::Playing;
		}

		virtual void Pause() {
			state = MediaState::Paused;
		}

		virtual void Resume() {
			state = MediaState::Playing;
		}

		virtual void Stop() {
			state = MediaState::Stopped;
		}

		virtual double GetPositionInMilliseconds() = 0;
		virtual void OnIsRepeating(bool value) = 0;
		virtual void OnVolume(float value) = 0;
		virtual void OnIsMuted(bool value) = 0;
	};
}