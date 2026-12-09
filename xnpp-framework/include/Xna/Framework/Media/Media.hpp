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

	struct SongCollection final : public Collection<Song> {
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

		size_t Count() const noexcept { return m_songCollection.Count(); }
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
		//Plays a song or collection of songs.
		static void Play(const Song& song);
		//Plays a song or collection of songs.
		static void Play(const SongCollection& songs);
		//Plays a song or collection of songs.
		static void Play(const SongCollection& songs, size_t index);
		//Pauses the currently playing song.
		static void Pause();
		//Resumes a paused song.
		static void Resume();
		// Stops playing a song.
		static void Stop();
		//Moves to the next song in the queue of playing songs.
		static void MoveNext();
		//Moves to the previous song in the queue of playing songs.
		static void MovePrevious();
		//Gets or sets the repeat setting for the media player.
		static bool IsRepeating();
		//Gets or sets the repeat setting for the media player.
		static void IsRepeating(bool value);
		//Gets the media playback queue, MediaQueue.
		static MediaQueue& Queue();
		//Gets the media playback state, MediaState.
		static MediaState State();
		//Gets or sets the media player volume.
		static float Volume();
		//Gets or sets the media player volume.
		static void Volume(float value);
		//Gets or set the muted setting for the media player.
		static bool IsMuted();
		//Gets or set the muted setting for the media player.
		static void IsMuted(bool value);
		//Gets the play position within the currently playing song.		
		static TimeSpan PlayPosition();
		//Raised when the active song changes due to active playback or due to explicit calls to the MoveNext or MovePrevious methods.
		IEvent<EventArgs>& ActiveSongChanged();
		//Raised when the media player play state changes.
		IEvent<EventArgs>& MediaStateChanged();

	private:
		virtual void OnPlay(const Song& song);
		virtual void OnPause();
		virtual void OnResume();
		virtual void OnStop();
		double GetPositionInMilliseconds();
		void SetIsRepeating(bool value);
		void SetVolume(float value);
		void SetIsMuted(bool value);

		static MediaPlayer* GetInstance() { return s_instance.get(); }
		static void Initialize();
		static void Shutdown();

		MediaPlayer();

	public:
		struct Impl;
	protected:
		std::unique_ptr<Impl> m_impl;

		static std::unique_ptr<MediaPlayer> s_instance;

		friend class MediaQueue;
		friend class App;
	};
}