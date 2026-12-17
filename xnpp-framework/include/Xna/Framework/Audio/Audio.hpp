#pragma once

#include <cstdint>
#include <Xna/Framework/Framework.hpp>
#include <vector>
#include <limits>
#include <string>
#include <stack>
#include <cstddef>
#include <memory>
#include <optional>
#include <unordered_map>
#include <Xna/CSharp/TimeSpan.hpp>
#include <Xna/Macros/Api.hpp>
#include <Xna/CSharp/IO.hpp>

//////////////////////////////////////////////////////////////////
// ENUMS														//
//////////////////////////////////////////////////////////////////
namespace Xna {

	enum class AudioChannels
	{
		Mono = 1,
		Stereo = 2,
	};

	enum class SoundState
	{
		Playing,
		Paused,
		Stopped,
	};
}

//////////////////////////////////////////////////////////////////
// STRUCTS														//
//////////////////////////////////////////////////////////////////
namespace Xna {
	struct LoopRegion
	{
		constexpr LoopRegion() noexcept = default;
		constexpr LoopRegion(int32_t start, int32_t len) noexcept : Start(start), Length(len) {}

		int32_t Start;
		int32_t Length;
	};
}

//////////////////////////////////////////////////////////////////
// AUDIO FORMAT													//
//////////////////////////////////////////////////////////////////
namespace Xna {
	class XNPP_API AudioFormat {
	public:
		int16_t FormatTag;
		int16_t Channels;
		int32_t SampleRate;
		int32_t AvgBytesPerSec;
		int16_t BlockAlign;
		int16_t BitsPerSample;
		std::vector<uint8_t> RawBuffer;

	public:
		[[nodiscard]] static AudioFormat Create(int32_t sampleRate, AudioChannels channels, int16_t bitDepth);
		AudioFormat(std::vector<uint8_t> const& buffer);

		[[nodiscard]] constexpr bool IsAligned(int32_t value) const noexcept {
			return (value % static_cast<int32_t>(BlockAlign)) == 0;
		}

		[[nodiscard]] constexpr TimeSpan DurationFromSize(int32_t sizeInBytes) const noexcept {
			return TimeSpan::FromMilliseconds(static_cast<double>(sizeInBytes / BlockAlign) * 1000.0 / static_cast<double>(SampleRate));
		}

		//TODO: verificar no original
		[[nodiscard]] constexpr int32_t SizeFromDuration(TimeSpan const& duration) const noexcept {
			const double rawSamples = duration.TotalMilliseconds() * static_cast<double>(SampleRate) / 1000.0;

			// Evita UB no static_cast<int32_t>
			if (rawSamples >= static_cast<double>(std::numeric_limits<int32_t>::max())) {
				return std::numeric_limits<int32_t>::max();
			}
			if (rawSamples <= 0.0) {
				return 0;
			}

			const auto num = static_cast<int32_t>(rawSamples);

			// Faça a conta intermediária em int64_t para evitar overflow antes do retorno
			const int64_t result = static_cast<int64_t>(num) +
				(static_cast<int64_t>(num % static_cast<int32_t>(Channels)) * static_cast<int64_t>(BlockAlign));

			if (result > std::numeric_limits<int32_t>::max()) {
				return std::numeric_limits<int32_t>::max();
			}

			return static_cast<int32_t>(result);
		}
	};

}

//////////////////////////////////////////////////////////////////
// WAV FILE														//
//////////////////////////////////////////////////////////////////
namespace Xna {
	class XNPP_API WavFile final {
	public:
		WavFile() = default;
		explicit WavFile(Stream* source);

		// Desabilita cópia
		WavFile(const WavFile&) = delete;
		WavFile& operator=(const WavFile&) = delete;

		// Habilita movimentação
		WavFile(WavFile&&) noexcept = default;
		WavFile& operator=(WavFile&&) noexcept = default;

		// Getters sem cópia (lvalue) e com transferência de posse (rvalue)
		const std::optional<AudioFormat>& Format() const& noexcept { return format; }
		const std::optional<std::vector<uint8_t>>& Data() const& noexcept { return buffer; }
		std::optional<std::vector<uint8_t>> Data() && noexcept { return std::move(buffer); }

		constexpr int32_t LoopStart() const noexcept { return loop.Start; }
		constexpr int32_t LoopLength() const noexcept { return loop.Length; }
		constexpr TimeSpan Duration() const noexcept { return duration; }

		int32_t SampleLength() const noexcept {
			if (!buffer || !format || format->BlockAlign == 0) {
				return 0;
			}
			return static_cast<int32_t>(buffer->size() / format->BlockAlign);
		}

	private:
		void ParseWavHeader(BinaryReader& reader);
		void ReadChunk(BinaryReader& reader);
		void ParseFormat(BinaryReader& reader);
		void ParseData(BinaryReader& reader);
		void ParseLoopRegion();
		void ParseWsmpChunk();
		void ParseSmplChunk();

		struct RiffChunk {
			int32_t id{};
			std::vector<uint8_t> data;

			RiffChunk() = default;
			RiffChunk(int32_t id, std::vector<uint8_t>&& data) noexcept
				: id(id), data(std::move(data)) {}
		};

		std::optional<AudioFormat> format;
		std::optional<std::vector<uint8_t>> buffer;
		std::optional<RiffChunk> smplChunk;
		std::optional<RiffChunk> wsmpChunk;
		LoopRegion loop{};
		TimeSpan duration{};
	};
}

//////////////////////////////////////////////////////////////////
// SOUND EFFECT INSTANCE										//
//////////////////////////////////////////////////////////////////
namespace Xna {
	class SoundEffect;

	//Provides a single playing, paused, or stopped instance of a SoundEffect sound.
	class XNPP_API SoundEffectInstance {
	public:
		SoundEffectInstance() = default;
		SoundEffectInstance(SoundEffect* parentEffect);

		void AllocateVoice();

		//Plays or resumes a SoundEffectInstance.
		void Play();
		//Stops playing a SoundEffectInstance.
		void Stop();
		//Pauses a SoundEffectInstance.
		void Pause();
		//Resumes playback for a SoundEffectInstance.
		void Resume();
		//Gets or sets the volume of the SoundEffectInstance.
		void Volume(float value);
		//Gets or sets the pitch adjustment for the SoundEffectInstance.
		void Pitch(float value);
		//Gets or sets the panning for the SoundEffectInstance.
		void Pan(float value);
		//Gets or sets a value that indicates whether looping is enabled for the SoundEffectInstance.
		void IsLooped(bool value);
		//Gets the current state (playing, paused, or stopped) of the SoundEffectInstance.
		SoundState State() const;

		//Gets or sets the volume of the SoundEffectInstance.
		 float Volume() const;
		//Gets or sets the panning for the SoundEffectInstance.
		 float Pan() const;
		//Gets or sets the pitch adjustment for the SoundEffectInstance.
		 float Pitch() const;
		//Gets or sets a value that indicates whether looping is enabled for the SoundEffectInstance.
		 bool IsLooped() const;

		 SoundEffect* SoundEffect() const;		 

		struct Impl;
	private:
		void SoundEffect(Xna::SoundEffect* value);
		std::shared_ptr<Impl> m_impl;

		friend class SoundEffect;
	};
}

//////////////////////////////////////////////////////////////////
// SOUND EFFECT													//
//////////////////////////////////////////////////////////////////
namespace Xna {
	//Provides a loaded sound resource. You can play multiple instances of the SoundEffect by calling Play.
	class XNPP_API SoundEffect {
	public:
		SoundEffect() = default;
		SoundEffect(Stream* stream);

		SoundEffect(std::vector<uint8_t>buffer, int32_t sampleRate, AudioChannels channels);

		SoundEffect(
			std::vector<uint8_t> buffer,
			int32_t offset,
			int32_t count,
			int32_t sampleRate,
			AudioChannels channels,
			int32_t loopStart,
			int32_t loopLength);

		SoundEffect(
			std::vector<uint8_t> format,
			std::vector<uint8_t> data,
			int32_t loopStart, int32_t loopLength, TimeSpan duration);

		//Gets or sets the asset name of the SoundEffect.
		const std::string& Name() const;
		//Gets or sets the duration of the SoundEffect.
		TimeSpan Duration() const;

		//Creates a new SoundEffectInstance for this SoundEffect.
		std::unique_ptr<SoundEffectInstance> CreateInstance();
		
		void SetMaxPoolSize(size_t value);
		
		void StopAllPooled();
		
		//Plays a sound.
		bool Play() { return Play(1.0f, 0, 0); }
		
		//Plays a sound.
		bool Play(float volume, float pitch, float pan);

		//Returns the size of the audio sample based on duration, sample rate, and audio channels.
		static int32_t GetSampleSizeInBytes(TimeSpan duration, int32_t sampleRate, AudioChannels channels);

		//Returns the sample duration based on the specified sample size and sample rate.
		static TimeSpan GetSampleDuration(int32_t sizeInBytes, int32_t sampleRate, AudioChannels channels);		

	protected:
		void FromBuffer(
			std::vector<uint8_t> buffer,
			size_t offset,
			size_t count,
			size_t sampleRate,
			AudioChannels channels,
			size_t loopStart,
			size_t loopLength);

		void Create(
			std::vector<uint8_t> format,
			std::vector<uint8_t> data,
			size_t offset,
			size_t count,
			size_t loopStart,
			size_t loopLength,
			TimeSpan duration);

	public:
		struct Impl;
		Impl* GetImpl() const noexcept { return m_impl.get(); }

	private:		
		std::shared_ptr<Impl> m_impl;		
	};
}