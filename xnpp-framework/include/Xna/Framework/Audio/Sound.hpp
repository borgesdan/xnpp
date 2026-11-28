#pragma once

#include <cstdint>
#include <Xna/Framework/MathTypes.hpp>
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

	enum class VoiceState
	{
		Paused = 8,
		Stopped = 4,
		Stopping = 2,
		Playing = 1,
	};

	enum class SoundState
	{
		Playing,
		Paused,
		Stopped,
	};

	enum class MicrophoneState
	{
		Started,
		Stopped,
	};

	enum class MicrophoneCaptureState
	{
		MicStopped = 2,
		MicStarted = 1,
	};
}

//////////////////////////////////////////////////////////////////
// STRUCTS														//
//////////////////////////////////////////////////////////////////
namespace Xna {
	struct LoopRegion
	{
		constexpr LoopRegion() noexcept = default;
		constexpr LoopRegion(int32_t start, int32_t len) noexcept: Start(start), Length(len){}

		int32_t Start;
		int32_t Length;
	};

	struct XACT_LISTENER_DATA {
		Vector3 _Forward;
		Vector3 _Up;
		Vector3 _Position;
		Vector3 _Velocity;
	};

	struct XACT_EMITTER_DATA
	{
		float _innerRadius;
		float _innerRadiusAngle;
		float ChannelRadius;
		float CurveDistanceScaler;
		float _DopplerScale;
		uint32_t ChannelCount;
		Vector3 _Forward;
		Vector3 _Up;
		Vector3 _Position;
		Vector3 _Velocity;
	};

	struct NativeStructures {
		[[nodiscard]] static constexpr Vector3 FlipHandedness(Vector3 const& vector) noexcept {
			return { vector.X, vector.Y, -vector.Z };
		}
	};

	struct AudioEmitter {
		[[nodiscard]] constexpr Vector3 Position() const  noexcept {
			return NativeStructures::FlipHandedness(emitterData._Position);
		}

		constexpr void Position(Vector3 const& value) noexcept {
			emitterData._Position = NativeStructures::FlipHandedness(value);
		}

		[[nodiscard]] constexpr Vector3 Velocity() const noexcept {
			return NativeStructures::FlipHandedness(emitterData._Velocity);
		}

		constexpr void Velocity(Vector3 const& value) noexcept {
			emitterData._Velocity = NativeStructures::FlipHandedness(value);
		}

		[[nodiscard]] constexpr Vector3 Forward() const noexcept {
			return NativeStructures::FlipHandedness(emitterData._Forward);
		}

		constexpr void Forward(Vector3 const& value) noexcept {
			emitterData._Forward = NativeStructures::FlipHandedness(value);
		}

		[[nodiscard]] constexpr Vector3 Up() const noexcept {
			return NativeStructures::FlipHandedness(emitterData._Up);
		}

		constexpr void Up(Vector3 const& value) noexcept {
			emitterData._Up = NativeStructures::FlipHandedness(value);
		}

		[[nodiscard]] constexpr float DopplerScale() const noexcept {
			return emitterData._DopplerScale;
		}

		constexpr void DopplerScale(float const& value) noexcept {
			if (value >= 0.0)
				return;

			emitterData._DopplerScale = value;
		}

		XACT_EMITTER_DATA emitterData;
	};

	struct AudioListener {
		AudioListener() noexcept
		{
			listenerData._Position = Vector3::Zero();
			listenerData._Velocity = Vector3::Zero();
			listenerData._Forward = NativeStructures::FlipHandedness(Vector3::Forward());
			listenerData._Up = NativeStructures::FlipHandedness(Vector3::Up());
		}

		constexpr void Position(Vector3 const& value) noexcept {
			listenerData._Position = NativeStructures::FlipHandedness(value);
		}

		[[nodiscard]] constexpr Vector3 Velocity() const noexcept {
			return NativeStructures::FlipHandedness(listenerData._Velocity);
		}

		constexpr void Velocity(Vector3 const& value) noexcept {
			listenerData._Velocity = NativeStructures::FlipHandedness(value);
		}

		[[nodiscard]] constexpr Vector3 Forward() const noexcept {
			return NativeStructures::FlipHandedness(listenerData._Forward);
		}

		constexpr void Forward(Vector3 const& value) noexcept {
			listenerData._Forward = NativeStructures::FlipHandedness(value);
		}

		[[nodiscard]] constexpr Vector3 Up() const noexcept {
			return NativeStructures::FlipHandedness(listenerData._Up);
		}

		constexpr void Up(Vector3 const& value) noexcept {
			listenerData._Up = NativeStructures::FlipHandedness(value);
		}

		XACT_LISTENER_DATA listenerData;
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
	class SoundEffectInstance {
	public:		
		SoundEffectInstance(SoundEffect* parentEffect) : m_parentEffect(parentEffect){}

		virtual ~SoundEffectInstance() = default;

		virtual void AllocateVoice() = 0;

		//Plays or resumes a SoundEffectInstance.
		virtual void Play() = 0;
		//Stops playing a SoundEffectInstance.
		virtual void Stop() = 0;
		//Pauses a SoundEffectInstance.
		virtual void Pause() = 0;
		//Resumes playback for a SoundEffectInstance.
		virtual void Resume() = 0;
		//Gets or sets the volume of the SoundEffectInstance.
		virtual void Volume(float value) { m_currentVolume = value; }
		//Gets or sets the pitch adjustment for the SoundEffectInstance.
		virtual void Pitch(float value) { m_currentPitch = value; }
		//Gets or sets the panning for the SoundEffectInstance.
		virtual void Pan(float value) { m_currentPan = value; }
		//Gets or sets a value that indicates whether looping is enabled for the SoundEffectInstance.
		virtual void IsLooped(bool value) { m_looped = value; }
		//Gets the current state (playing, paused, or stopped) of the SoundEffectInstance.
		[[nodiscard]] virtual SoundState State() const = 0;

		//Gets or sets the volume of the SoundEffectInstance.
		[[nodiscard]] constexpr float Volume() const noexcept { return m_currentVolume; }
		//Gets or sets the panning for the SoundEffectInstance.
		[[nodiscard]] constexpr float Pan() const noexcept { return m_currentPan; }
		//Gets or sets the pitch adjustment for the SoundEffectInstance.
		[[nodiscard]] constexpr float Pitch() const noexcept { return m_currentPitch; }
		//Gets or sets a value that indicates whether looping is enabled for the SoundEffectInstance.
		[[nodiscard]] constexpr bool IsLooped() const noexcept { return m_looped; }

		[[nodiscard]] SoundEffect* SoundEffect() const noexcept { return m_parentEffect; }

	protected:
		bool m_looped{ false };
		float m_currentVolume{ 1 };
		float m_currentPitch{ 0 };
		float m_currentPan{ 0 };
		Xna::SoundEffect* m_parentEffect;		
	};
}

//////////////////////////////////////////////////////////////////
// SOUND EFFECT													//
//////////////////////////////////////////////////////////////////
namespace Xna {
	//Provides a loaded sound resource. You can play multiple instances of the SoundEffect by calling Play.
	class SoundEffect {
	public:
		SoundEffect(Stream* stream) {
			const auto wavFile = WavFile(stream);
			Create(
				wavFile.Format()->RawBuffer,
				*wavFile.Data(), 
				0,
				wavFile.Data()->size(),
				wavFile.LoopStart(),
				wavFile.LoopLength(),
				wavFile.Duration());
		}

		//Initializes a new instance of SoundEffect based on an audio buffer, sample rate, and number of audio channels.
		SoundEffect(std::vector<uint8_t> const& buffer, int32_t sampleRate, AudioChannels channels) {
			FromBuffer(std::move(buffer), 0, buffer.size(), sampleRate, channels, 0, 0);
		}

		//nitializes a new instance of SoundEffect with specified parameters such as audio sample rate, channels, looping criteria, and a buffer to hold the audio.
		SoundEffect(
			std::vector<uint8_t> buffer,
			int32_t offset,
			int32_t count,
			int32_t sampleRate,
			AudioChannels channels,
			int32_t loopStart,
			int32_t loopLength) {
			FromBuffer(std::move(buffer), offset, count, sampleRate, channels, loopStart, loopLength);
		}

		//Creates a new SoundEffectInstance for this SoundEffect.
		std::unique_ptr<SoundEffectInstance> CreateInstance() {	return CreateSoundEffectInstance(); }
		void StopAllPooled();

		//Plays a sound.
		bool Play() { return Play(1.0f, 0, 0); }
		//Plays a sound.
		XNPP_API bool Play(float volume, float pitch, float pan);

		//Returns the size of the audio sample based on duration, sample rate, and audio channels.
		XNPP_API static int32_t GetSampleSizeInBytes(TimeSpan duration,	int32_t sampleRate,	AudioChannels channels);

		//Returns the sample duration based on the specified sample size and sample rate.
		XNPP_API static TimeSpan GetSampleDuration(int32_t sizeInBytes,	int32_t sampleRate,	AudioChannels channels);

		//Gets or sets the asset name of the SoundEffect.
		const std::string& Name() const noexcept { return effectName; }
		//Gets or sets the duration of the SoundEffect.
		constexpr TimeSpan Duration() const noexcept { return duration; }		
		
		// Função removidas e não implementadas:
		// MasterVolume(float value);
		// SpeedOfSound(float value); 
		// DopplerScale(float value);
		// DistanceScale(float value);

	protected:
		virtual std::unique_ptr<SoundEffectInstance> CreateSoundEffectInstance() = 0;

	private:
		SoundEffect(
			std::vector<uint8_t> format,
			std::vector<uint8_t> data,
			int32_t loopStart,
			int32_t loopLength,
			TimeSpan const& duration) {
			Create(std::move(format), std::move(data), 0, data.size(), loopStart, loopLength, duration);
		}

		void FromBuffer(
			std::vector<uint8_t> const& buffer,
			size_t offset,
			size_t count,
			size_t sampleRate,
			AudioChannels channels,
			size_t loopStart,
			size_t loopLength);

		virtual void Create(
			std::vector<uint8_t> format,
			std::vector<uint8_t> data,
			size_t offset,
			size_t count,
			size_t loopStart,
			size_t loopLength,
			TimeSpan const& duration) = 0;
		
	private:
		LoopRegion loopInfo{};
		TimeSpan duration;
		std::string effectName;			

		// Pool de instâncias reutilizáveis
		std::vector<std::unique_ptr<SoundEffectInstance>> instancePool;
		static constexpr size_t MaxPoolSize = 16; // Limite de sons simultâneos do mesmo efeito
	};
}