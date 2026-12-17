#include "MaMedia.hpp"

namespace Xna {
	void MaMediaPlayerImpl::Play(const Song& song) {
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

		base::Play(song);
	}

	void MaMediaPlayerImpl::Pause() {
		ma_sound_stop(&music);

		base::Pause();
	}

	void MaMediaPlayerImpl::Resume() {
		ma_sound_start(&music);
		base::Resume();
	}

	void MaMediaPlayerImpl::Stop() {
		ma_sound_stop(&music);
		ma_sound_seek_to_pcm_frame(&music, 0);

		base::Stop();
	}

	double MaMediaPlayerImpl::GetPositionInMilliseconds() {
		float cursor = 0.0f;
		const auto result = ma_sound_get_cursor_in_seconds(&music, &cursor);

		XNPP_CORE_ASSERT(result, "Failed.");

		//Tempo em milisegundos
		return cursor * 1000.0;
	}

	void MaMediaPlayerImpl::OnIsRepeating(bool value) {
		ma_sound_set_looping(&music, static_cast<ma_bool32>(value));
	}

	void MaMediaPlayerImpl::OnVolume(float value) {
		currentVolume = volume;

		if (!isMuted)
			ma_sound_set_volume(&music, volume);
	}

	void MaMediaPlayerImpl::OnIsMuted(bool value) {
		currentVolume = ma_sound_get_volume(&music);

		if (value)
			ma_sound_set_volume(&music, 0);
		else
			ma_sound_set_volume(&music, currentVolume);

		isMuted = value;
	}
}