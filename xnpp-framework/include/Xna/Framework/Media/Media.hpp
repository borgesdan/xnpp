#pragma once

#include <Xna/Macros/Api.hpp>
#include <filesystem>
#include <string_view>
#include <memory>
#include <Xna/CSharp/TimeSpan.hpp>
#include <Xna/CSharp/Collection.hpp>
#include <Xna/CSharp/Event.hpp>
#include <Xna/Macros/Utils.hpp>

//////////////////////////////////////////////////////////////////
// SONG															//
//////////////////////////////////////////////////////////////////
namespace Xna {
	//Provides access to a song in the song library.
	class Song {
	public:
		Song() = default;
		Song(std::filesystem::path const& uri) : Song(uri, 0) {}

		Song(std::filesystem::path const& filename, size_t duration)
			: filename(filename), duration(duration) {}

		//Gets the duration of the Song.
		TimeSpan Duration() const;

		const std::filesystem::path Filename() const noexcept { return filename; }

		bool operator==(const Song& other) const noexcept = default;
	private:
		TimeSpan duration{ TimeSpan::Zero() };
		std::filesystem::path filename;
	};

	struct SongCollection final : public CSharp::Collection<Song> {
		~SongCollection() override = default;
	};
}

//////////////////////////////////////////////////////////////////
// MEDIA PLAYER													//
//////////////////////////////////////////////////////////////////
namespace Xna {
	//Media playback state (playing, paused, or stopped).
	enum class MediaState
	{
		//Media playback is stopped.
		Stopped,
		//Media is currently playing.
		Playing,
		//Media playback is paused.
		Paused,
	};

	//Provides methods and properties to access and control the queue of playing songs.
	class MediaQueue {
	public:
		MediaQueue() = default;

		size_t Count() const noexcept { return m_songCollection ? m_songCollection.Count() : 0; }
		constexpr int32_t ActiveSongIndex() const noexcept { return m_activeSongIndex; }
		//Gets the current Song in the queue of playing songs.
		constexpr const Song& ActiveSong() const noexcept { return m_activeSong; }

		XNPP_API Song operator[](size_t index);		

	private:
		XNPP_API void Play(Song const& song);
		XNPP_API void Play(SongCollection const& songs);
		XNPP_API void Play(SongCollection const& songs, size_t index);
		XNPP_API void MoveNext();
		XNPP_API void MovePrevious();
		XNPP_API TimeSpan PlayPosition() const;

		SongCollection m_songCollection{};
		int32_t m_activeSongIndex{ -1 };
		Song m_activeSong;

		friend struct MediaPlayer;
	};

	// Provides methods and properties to play, pause, resume, and stop songs. 
	// MediaPlayer also exposes shuffle, repeat, volume, play position, and visualization capabilities.
	struct MediaPlayer {
	public:
		virtual ~MediaPlayer() = default;

		//Plays a song or collection of songs.
		static void Play(const Song& song) { s_instance->queue.Play(song); }
		//Plays a song or collection of songs.
		static void Play(const SongCollection& songs) { s_instance->queue.Play(songs); }
		//Plays a song or collection of songs.
		static void Play(const SongCollection& songs, size_t index) { s_instance->queue.Play(songs, index); }
		//Pauses the currently playing song.
		static void Pause() { s_instance->OnPause(); }
		//Resumes a paused song.
		static void Resume() { s_instance->OnResume(); }
		// Stops playing a song.
		static void Stop() { s_instance->OnStop(); }
		//Moves to the next song in the queue of playing songs.
		static void MoveNext() { s_instance->queue.MoveNext(); }
		//Moves to the previous song in the queue of playing songs.
		static void MovePrevious() { s_instance->queue.MovePrevious(); }
		//Gets or sets the repeat setting for the media player.
		static bool IsRepeating() { return s_instance->isRepeating; }
		//Gets or sets the repeat setting for the media player.
		static void IsRepeating(bool value) { s_instance->OnIsRepeating(value); }
		//Gets the media playback queue, MediaQueue.
		static MediaQueue& Queue() { return s_instance->queue; }
		//Gets the media playback state, MediaState.
		static MediaState State() { return s_instance->state; }
		//Gets or sets the media player volume.
		static float Volume() { return s_instance->volume; }
		//Gets or sets the media player volume.
		static void Volume(float value) { s_instance->OnVolume(value); }
		//Gets or set the muted setting for the media player.
		static inline bool IsMuted() { return s_instance->isMuted; }
		//Gets or set the muted setting for the media player.
		static void IsMuted(bool value) { s_instance->OnIsMuted(value); }
		//Gets the play position within the currently playing song.		
		static TimeSpan PlayPosition() { return s_instance->queue.PlayPosition(); }
		//Raised when the active song changes due to active playback or due to explicit calls to the MoveNext or MovePrevious methods.
		IEvent<EventArgs>& ActiveSongChanged() noexcept { return activeSongChanged; }
		//Raised when the media player play state changes.
		IEvent<EventArgs>& MediaStateChanged() noexcept { return mediaStateChanged; }

	protected:
		virtual void OnPlay(const Song& song) {
			OnActiveSongChanged(EventArgs::Empty());
			state = MediaState::Playing;
			OnMediaStateChanged(EventArgs::Empty());
		}

		virtual void OnPause() {
			state = MediaState::Paused;
			OnMediaStateChanged(EventArgs::Empty());
		}

		virtual void OnResume() {
			state = MediaState::Playing;
			OnMediaStateChanged(EventArgs::Empty());
		}

		virtual void OnStop() {
			state = MediaState::Stopped;
			OnMediaStateChanged(EventArgs::Empty());
		}

		virtual double GetPositionInMilliseconds() = 0;
		virtual void OnIsRepeating(bool value) { isRepeating = true; }
		virtual void OnVolume(float value) { volume = value; }
		virtual void OnIsMuted(bool value) { isMuted = value; }

	protected:
		static MediaPlayer* GetInstance() { return s_instance.get(); }

		void OnActiveSongChanged(EventArgs args) { activeSongChanged.Invoke(nullptr, args); }
		void OnMediaStateChanged(EventArgs args) { mediaStateChanged.Invoke(nullptr, args); }

		MediaState state{ MediaState::Stopped };
		MediaQueue queue;
		float volume{ 1.0 };
		bool isMuted{ false };
		bool isRepeating{ false };

		Event<EventArgs> activeSongChanged;
		Event<EventArgs> mediaStateChanged;

	protected:
		static std::unique_ptr<MediaPlayer> s_instance;

		friend class MediaQueue;
	};
}