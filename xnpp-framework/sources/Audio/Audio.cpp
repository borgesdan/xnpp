#include "MaAudio.hpp"
#include "../pch.hpp"
#include <Xna/Macros/CoreAssert.hpp>

//////////////////////////////////////////////////////////////////
// AUDIO HELPER													//
//////////////////////////////////////////////////////////////////
namespace Xna {
	struct AudioHelper {
	public:
		static constexpr int16_t Byteswap(int16_t value) noexcept {
			if constexpr (std::endian::native != std::endian::little) {
				return static_cast<int16_t>(((value & 65280) >> 8) | ((value & 255) << 8));
			}

			return value;
		}

		static constexpr int32_t Byteswap(int32_t value) noexcept {
			if constexpr (std::endian::native != std::endian::little) {
				return value = value >> 24 | value << 24 | (value & 65280) << 8 | (value & 16711680) >> 8;
			}

			return value;
		}

		static std::vector<uint8_t> MakeFormat(int32_t sampleRate, AudioChannels channels, int16_t bitDepth) {
			auto stream = std::make_unique<MemoryStream>(18);
			auto binaryWriter = BinaryWriter(dynamic_cast<Stream*>(stream.get()));

			binaryWriter.Write(static_cast<int16_t>(1));
			binaryWriter.Write(static_cast<int16_t>(channels));
			binaryWriter.Write(sampleRate);
			binaryWriter.Write(sampleRate * static_cast<int>(bitDepth) / 8 * static_cast<int>(channels));
			binaryWriter.Write(static_cast<int16_t>(static_cast<int>(channels) * static_cast<int>(bitDepth) / 8));
			binaryWriter.Write(bitDepth);
			binaryWriter.Write(static_cast<int16_t>(0));
			binaryWriter.Close();

			return stream->CloseAndMove();
		}

		static std::vector<uint8_t> LocalizeFormat(std::vector<uint8_t> source) {
			auto sourceStream = std::make_unique<MemoryStream>(source);
			auto binaryReader = BinaryReader(sourceStream.get());

			const auto bufferSize = source.size() < 18 ? 18 : source.size();
			auto bufferStream = std::make_unique<MemoryStream>(bufferSize);

			auto binaryWriter = BinaryWriter(bufferStream.get());

			binaryWriter.Write(AudioHelper::Byteswap(binaryReader.ReadInt16()));
			binaryWriter.Write(AudioHelper::Byteswap(binaryReader.ReadInt16()));
			binaryWriter.Write(AudioHelper::Byteswap(binaryReader.ReadInt32()));
			binaryWriter.Write(AudioHelper::Byteswap(binaryReader.ReadInt32()));
			binaryWriter.Write(AudioHelper::Byteswap(binaryReader.ReadInt16()));
			binaryWriter.Write(AudioHelper::Byteswap(binaryReader.ReadInt16()));

			return  bufferStream->CloseAndMove();
		}

		static TimeSpan GetSampleDuration(int32_t sizeInBytes, int32_t sampleRate, AudioChannels channels) {
			return AudioFormat::Create(sampleRate, channels, 16).DurationFromSize(sizeInBytes);
		}

		static int32_t GetSampleSizeInBytes(TimeSpan const& duration, int32_t sampleRate, AudioChannels channels) {
			return AudioFormat::Create(sampleRate, channels, 16).SizeFromDuration(duration);
		}

	public:
		static constexpr int32_t waveFormatExSize = 18;

	private:
		AudioHelper(AudioHelper&) = default;
		AudioHelper(AudioHelper&&) = default;
	};
}

//////////////////////////////////////////////////////////////////
// AUDIO FORMAT													//
//////////////////////////////////////////////////////////////////
namespace Xna {
	AudioFormat AudioFormat::Create(int32_t sampleRate, AudioChannels channels, int16_t bitDepth) {
		return AudioFormat(AudioHelper::MakeFormat(sampleRate, channels, bitDepth));
	}

	AudioFormat::AudioFormat(std::vector<uint8_t> const& buffer) {
		//Aqui vamos mover o buffer!
		//TODO:avaliar código
		auto stream = MemoryStream(buffer);

		auto binaryReader = BinaryReader(static_cast<Stream*>(&stream));
		FormatTag = binaryReader.ReadInt16();
		Channels = binaryReader.ReadInt16();
		SampleRate = binaryReader.ReadInt32();
		AvgBytesPerSec = binaryReader.ReadInt32();
		BlockAlign = binaryReader.ReadInt16();
		BitsPerSample = binaryReader.ReadInt16();
		binaryReader.Close();

		//auto outbuffer = stream.CloseAndMove(); //Retorna o buffer

		RawBuffer = buffer;
	}
}

//////////////////////////////////////////////////////////////////
// WAV FILE														//
//////////////////////////////////////////////////////////////////
namespace Xna {
	WavFile::WavFile()
		: m_impl(std::make_shared<MaWavFileImpl>()) {}

	WavFile::WavFile(Stream* source)
		: m_impl(std::make_shared<MaWavFileImpl>()) {
		m_impl->Load(source);
	}

	const std::optional<AudioFormat>& WavFile::Format() const& noexcept {
		static const std::optional<AudioFormat> empty{};
		return m_impl ? m_impl->format : empty;
	}

	const std::optional<std::vector<uint8_t>>& WavFile::Data() const& noexcept {
		static const std::optional<std::vector<uint8_t>> empty{};
		return m_impl ? m_impl->buffer : empty;
	}

	std::optional<std::vector<uint8_t>> WavFile::Data() && noexcept {
		return m_impl ? std::move(m_impl->buffer) : std::nullopt;
	}

	int32_t WavFile::LoopStart() const noexcept {
		return m_impl ? m_impl->loop.Start : 0;
	}

	int32_t WavFile::LoopLength() const noexcept {
		return m_impl ? m_impl->loop.Length : 0;
	}

	TimeSpan WavFile::Duration() const noexcept {
		return m_impl ? m_impl->duration : TimeSpan{};
	}

	int32_t WavFile::SampleLength() const noexcept {
		return m_impl ? m_impl->SampleLength() : 0;
	}
}

//////////////////////////////////////////////////////////////////
// SOUND EFFECT													//
//////////////////////////////////////////////////////////////////
namespace Xna {
	static constexpr bool safe_addition(size_t a, size_t b, size_t& result) {
		if (a > SIZE_MAX - b) {
			// Overflow ocorreria
			return false;
		}
		result = a + b;
		return true;
	}

	SoundEffect::SoundEffect(Stream* stream) {
		m_impl = std::make_shared<MaSoundEffectImpl>();
		m_impl->owner = this;

		const auto wavFile = WavFile(stream);
		Create(wavFile.Format()->RawBuffer, *wavFile.Data(), 0, wavFile.Data()->size(), wavFile.LoopStart(), wavFile.LoopLength(), wavFile.Duration());
	}

	SoundEffect::SoundEffect(std::vector<uint8_t>buffer, int32_t sampleRate, AudioChannels channels) {
		m_impl = std::make_shared<MaSoundEffectImpl>();
		m_impl->owner = this;

		FromBuffer(buffer, 0, buffer.size(), sampleRate, channels, 0, 0);
	}

	SoundEffect::SoundEffect(
		std::vector<uint8_t> buffer,
		int32_t offset, int32_t count,
		int32_t sampleRate, AudioChannels channels,
		int32_t loopStart, int32_t loopLength)
	{
		m_impl = std::make_shared<MaSoundEffectImpl>();
		m_impl->owner = this;
		FromBuffer(buffer, offset, count, sampleRate, channels, loopStart, loopLength);
	}

	SoundEffect::SoundEffect(
		std::vector<uint8_t> format,
		std::vector<uint8_t> data,
		int32_t loopStart, int32_t loopLength, TimeSpan duration)
	{
		m_impl = std::make_shared<MaSoundEffectImpl>();
		m_impl->owner = this;

		m_impl->loopInfo.Start = loopStart;
		m_impl->loopInfo.Length = loopLength;
		m_impl->duration = duration;

		Create(format, data, 0, data.size(), loopStart, loopLength, duration);
	}


	void SoundEffect::FromBuffer(
		std::vector<uint8_t> buffer,
		size_t offset,
		size_t count,
		size_t sampleRate,
		AudioChannels channels,
		size_t loopStart,
		size_t loopLength) {

		XNPP_CORE_ASSERT(sampleRate >= 8000 && sampleRate <= 48000, "");

		std::optional<AudioFormat> audioFormat;

		audioFormat = AudioFormat::Create(static_cast<int32_t>(sampleRate), channels, 16);

		XNPP_CORE_ASSERT(!(buffer.empty() || buffer.size() == 0 || !audioFormat->IsAligned(static_cast<int32_t>(buffer.size()))), "Invalid from buffer");

		if (offset >= 0 && offset < buffer.size())
		{
			if (audioFormat->IsAligned(static_cast<int32_t>(offset)))
			{
				size_t num1;

				auto safe = safe_addition(offset, count, num1);
				XNPP_CORE_ASSERT(safe, "");

				if (num1 <= buffer.size() && count > 0)
				{
					if (audioFormat->IsAligned(static_cast<int32_t>(count)))
					{
						size_t num2;
						safe = safe_addition(loopStart, loopLength, num2);
						XNPP_CORE_ASSERT(safe, "");

						const auto num3 = count / static_cast<size_t>(audioFormat->BlockAlign);

						XNPP_CORE_ASSERT(!(loopStart < 0 || loopLength < 0 || num2 > num3), "");

						if (loopLength == 0)
						{
							loopStart = 0;
							loopLength = num3;
						}

						Create(audioFormat->RawBuffer, buffer, offset, count, loopStart, loopLength, audioFormat->DurationFromSize(static_cast<int32_t>(count)));
						return;
					}
				}
			}
		}

		XNPP_ENGINE_ERROR("FromBuffer failed.");
	}

	bool SoundEffect::Play(float volume, float pitch, float pan) {
		//return m_impl->Play(volume, pitch, pan);
		SoundEffectInstance* availableInstance = nullptr;

		// 1. Procura uma instância livre (Stopped) no pool
		for (auto& instance : m_impl->instancePool) {
			if (instance->State() == SoundState::Stopped) {
				availableInstance = instance.get();
				break;
			}
		}

		// 2. Se não encontrou nenhuma livre, cria uma nova se houver espaço no pool
		if (!availableInstance) {
			if (m_impl->instancePool.size() >= m_impl->maxPoolSize) {
				return false; // Limite atingido, ignora o som (comportamento padrão do XNA)
			}

			auto newInstance = CreateInstance();
			availableInstance = newInstance.get();
			m_impl->instancePool.push_back(std::move(newInstance));
		}

		// 3. Configura os parâmetros e dispara o áudio
		availableInstance->Volume(volume);
		availableInstance->Pitch(pitch);
		availableInstance->Pan(pan);
		availableInstance->Play();

		return true;
	}

	std::unique_ptr<SoundEffectInstance> SoundEffect::CreateInstance() {
		auto instance = std::make_unique<SoundEffectInstance>(this);
		instance->AllocateVoice();
		return instance;
	}

	void SoundEffect::StopAllPooled() {
		m_impl->StopAllPooled();
	}

	void SoundEffect::SetMaxPoolSize(size_t value) {
		m_impl->SetMaxPoolSize(value);
	}

	int32_t SoundEffect::GetSampleSizeInBytes(
		TimeSpan duration,
		int32_t sampleRate,
		AudioChannels channels) {
		XNPP_CORE_ASSERT(duration.TotalMilliseconds() >= 0.0 && duration.TotalMilliseconds() <= static_cast<double>((std::numeric_limits<int32_t>::max)()), "Invalid duration.");
		XNPP_CORE_ASSERT(sampleRate < 8000 || sampleRate > 48000, "Invalid sample rate");

		if (duration == TimeSpan::Zero())
			return 0;

		return AudioHelper::GetSampleSizeInBytes(duration, sampleRate, channels);
	}

	TimeSpan SoundEffect::GetSampleDuration(
		int32_t sizeInBytes,
		int32_t sampleRate,
		AudioChannels channels) {

		XNPP_CORE_ASSERT(sampleRate < 8000 || sampleRate > 48000, "Invalid sample rate");

		return AudioHelper::GetSampleDuration(sizeInBytes, sampleRate, channels);
	}

	const std::string& SoundEffect::Name() const {
		return m_impl->Name();
	}

	TimeSpan SoundEffect::Duration() const {
		return m_impl->Duration();
	}

	void SoundEffect::Create(
		std::vector<uint8_t> format,
		std::vector<uint8_t> data,
		size_t offset,
		size_t count,
		size_t loopStart,
		size_t loopLength,
		TimeSpan duration)
	{
		m_impl->Create(std::move(format), std::move(data), offset, count, loopStart, loopLength, duration);
	}
}

//////////////////////////////////////////////////////////////////
// SOUND EFFECT	INSTANCE										//
//////////////////////////////////////////////////////////////////
namespace Xna {
	SoundEffectInstance::SoundEffectInstance(Xna::SoundEffect* parentEffect) {
		m_impl = std::make_shared<MaSoundEffectInstanceImpl>();
		m_impl->m_parentEffect = parentEffect;		
	}

	void SoundEffectInstance::AllocateVoice() {
		m_impl->AllocateVoice();
	}

	void SoundEffectInstance::Play() {
		m_impl->Play();
	}

	void SoundEffectInstance::Stop() {
		m_impl->Stop();
	}

	void SoundEffectInstance::Pause() {
		m_impl->Pause();
	}

	void SoundEffectInstance::Resume() {
		m_impl->Resume();
	}

	void SoundEffectInstance::Volume(float value) {
		m_impl->Volume(value);
	}

	void SoundEffectInstance::Pitch(float value) {
		m_impl->Pitch(value);
	}

	void SoundEffectInstance::Pan(float value) {
		m_impl->Pan(value);
	}

	void SoundEffectInstance::IsLooped(bool value) {
		m_impl->IsLooped(value);
	}

	SoundState SoundEffectInstance::State() const {
		return m_impl->State();
	}

	float SoundEffectInstance::Volume() const {
		return m_impl->m_volume;
	}

	float SoundEffectInstance::Pan() const {
		return m_impl->m_pan;
	}

	float SoundEffectInstance::Pitch() const {
		return m_impl->m_pitch;
	}

	bool SoundEffectInstance::IsLooped() const {
		return m_impl->m_looped;
	}

	SoundEffect* SoundEffectInstance::SoundEffect() const {
		return m_impl->m_parentEffect;
	}

	void SoundEffectInstance::SoundEffect(Xna::SoundEffect* parent) {
		m_impl->m_parentEffect = parent;
	}
}