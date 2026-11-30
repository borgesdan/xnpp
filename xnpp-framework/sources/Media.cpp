#include <Xna/Framework/Media/Media.hpp>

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
		if (m_songCollection && m_songCollection.Count() == 0)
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
		if (m_songCollection && m_songCollection.Count() == 0)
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