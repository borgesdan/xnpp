#include <Xna/Framework/Media/Media.hpp>
#include "MaMedia.hpp"

std::unique_ptr<Xna::MediaPlayer> Xna::MediaPlayer::s_instance = nullptr;

//////////////////////////////////////////////////////////////////
// MEDIA QUEUE													//
//////////////////////////////////////////////////////////////////
namespace Xna {
	void MediaQueue::Play(Song const& song) {
		m_activeSong = song;
		m_activeSongIndex = 0;
		m_songCollection.Clear();

		auto instance = MediaPlayer::GetInstance();

		instance->OnStop();
		instance->OnPlay(song);
	}

	void MediaQueue::Play(SongCollection const& songCollection) {
		if (songCollection.Count() == 0)
			return;

		m_songCollection = songCollection;
		m_activeSongIndex = 0;
		m_activeSong = m_songCollection[m_activeSongIndex];

		auto instance = MediaPlayer::GetInstance();

		instance->OnPlay(m_activeSong);
	}

	void MediaQueue::Play(SongCollection const& songCollection, size_t index) {
		if (songCollection.Count() == 0)
			return;

		if (index >= songCollection.Count())
			index = 0;

		m_songCollection = songCollection;
		m_activeSongIndex = index;
		m_activeSong = m_songCollection[m_activeSongIndex];

		auto instance = MediaPlayer::GetInstance();
		instance->OnPlay(m_activeSong);
	}

	void MediaQueue::MoveNext() {
		if (m_songCollection.Count() == 0)
			return;

		if (m_activeSongIndex < m_songCollection.Count() - 1)
			m_activeSongIndex += 1;
		else
			m_activeSongIndex = 0;

		m_activeSong = m_songCollection[m_activeSongIndex];

		auto instance = MediaPlayer::GetInstance();
		instance->OnPlay(m_activeSong);
	}

	void MediaQueue::MovePrevious() {
		if (m_songCollection.Count() == 0)
			return;		

		if (m_activeSongIndex > 0)
			m_activeSongIndex -= 1;
		else
			m_activeSongIndex = m_songCollection.Count() - 1;

		auto instance = MediaPlayer::GetInstance();
		instance->OnPlay(m_activeSong);
	}

	Song MediaQueue::operator[](size_t index) {
		if (index >= m_songCollection.Count())
			index = m_songCollection.Count() - 1;

		return m_songCollection[index];
	}

	TimeSpan MediaQueue::PlayPosition() const {
		auto instance = MediaPlayer::GetInstance();
		const auto position = instance->GetPositionInMilliseconds();

		return TimeSpan(0, 0, 0, 0, position);
	}
}

//////////////////////////////////////////////////////////////////
// MEDIA PLAYER													//
//////////////////////////////////////////////////////////////////
namespace Xna {
	void MediaPlayer::OnPlay(const Song& song) {
		m_impl->Play(song);
		m_impl->activeSongChanged.Invoke(this, EventArgs::Empty());
		m_impl->mediaStateChanged.Invoke(this, EventArgs::Empty());
	}

	void MediaPlayer::OnPause() {
		m_impl->Pause();
		m_impl->mediaStateChanged.Invoke(this, EventArgs::Empty());
	}

	void MediaPlayer::OnResume() {
		m_impl->Resume();
		m_impl->mediaStateChanged.Invoke(this, EventArgs::Empty());
	}

	void MediaPlayer::OnStop() {
		m_impl->Stop();
		m_impl->mediaStateChanged.Invoke(this, EventArgs::Empty());
	}

	double MediaPlayer::GetPositionInMilliseconds() {
		return m_impl->GetPositionInMilliseconds();
	}

	void MediaPlayer::SetIsRepeating(bool value) {
		m_impl->OnIsRepeating(value);
	}

	void MediaPlayer::SetVolume(float value) {
		m_impl->OnVolume(value);
	}

	void MediaPlayer::SetIsMuted(bool value) {
		m_impl->OnIsMuted(value);
	}
	
	void MediaPlayer::Play(const Song& song) {
		s_instance->m_impl->queue.Play(song);
	}
	void MediaPlayer::Play(const SongCollection& songs) {
		s_instance->m_impl->queue.Play(songs); 
	}
	void MediaPlayer::Play(const SongCollection& songs, size_t index) { 
		s_instance->m_impl->queue.Play(songs, index);
	
	}
	void MediaPlayer::Pause() {
		s_instance->OnPause();
	}
	
	void MediaPlayer::Resume() {
		s_instance->OnResume(); 
	}
	
	void MediaPlayer::Stop() {
		s_instance->OnStop(); 
	}
	
	void MediaPlayer::MoveNext() { 
		s_instance->m_impl->queue.MoveNext(); 
	}
	
	void MediaPlayer::MovePrevious() {
		s_instance->m_impl->queue.MovePrevious(); 
	}
	
	bool MediaPlayer::IsRepeating() { 
		return s_instance->m_impl->isRepeating; 
	}
	
	void MediaPlayer::IsRepeating(bool value) { 
		s_instance->m_impl->OnIsRepeating(value); 
	}
	
	MediaQueue& MediaPlayer::Queue() {
		return s_instance->m_impl->queue; 
	}
	
	MediaState MediaPlayer::State() { 
		return s_instance->m_impl->state; 
	}
	
	float MediaPlayer::Volume() { 
		return s_instance->m_impl->volume;
	}
	
	void MediaPlayer::Volume(float value) { 
		s_instance->SetVolume(value); 
	}
	
	bool MediaPlayer::IsMuted() { 
		return s_instance->m_impl->isMuted; 
	}
	
	void MediaPlayer::IsMuted(bool value) { 
		s_instance->m_impl->OnIsMuted(value); 
	}
	
	TimeSpan MediaPlayer::PlayPosition() { 
		return s_instance->m_impl->queue.PlayPosition(); 
	}
	
	IEvent<EventArgs>& MediaPlayer::ActiveSongChanged() {
		return m_impl->activeSongChanged;
	}

	IEvent<EventArgs>& MediaPlayer::MediaStateChanged() {
		return m_impl->mediaStateChanged;
	}

	void MediaPlayer::Initialize() {
		s_instance = std::unique_ptr<MediaPlayer>(new MediaPlayer());
	}

	void MediaPlayer::Shutdown() {
		s_instance.reset();
	}

	MediaPlayer::MediaPlayer() {
		m_impl = std::make_unique<MaMediaPlayerImpl>();
	}

	MediaPlayer::~MediaPlayer() = default;
}