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
		auto _buffer = std::vector<uint8_t>(buffer);
		//Aqui vamos mover o buffer!
		//TODO:avaliar código
		auto stream = std::unique_ptr<Stream>(new MemoryStream(_buffer));

		auto binaryReader = BinaryReader(std::move(stream));
		FormatTag = binaryReader.ReadInt16();
		Channels = binaryReader.ReadInt16();
		SampleRate = binaryReader.ReadInt32();
		AvgBytesPerSec = binaryReader.ReadInt32();
		BlockAlign = binaryReader.ReadInt16();
		BitsPerSample = binaryReader.ReadInt16();
		binaryReader.Close();

		_buffer = dynamic_cast<MemoryStream*>(stream.get())->CloseAndMove(); //Retorna o buffer

		RawBuffer = AudioHelper::LocalizeFormat(std::move(_buffer));
	}
}

//////////////////////////////////////////////////////////////////
// WAV FILE														//
//////////////////////////////////////////////////////////////////
namespace Xna {
	static int32_t BitConverterToInt32(std::span<const uint8_t> value, size_t startIndex = 0) {
		XNPP_CORE_ASSERT(!value.empty(), "value is empty.");
		XNPP_CORE_ASSERT(startIndex < value.size(), "Out of range: startIndex >= value.size()");
		XNPP_CORE_ASSERT(startIndex <= (value.size() - 4), "Out of range: startIndex > value.size() - 4");

		const uint8_t* ptr = value.data() + startIndex;

		if ((startIndex & 0x3) == 0) {
			int32_t result{};
			std::memcpy(&result, ptr, sizeof(int32_t));
			return result;
		}

		if constexpr (std::endian::native == std::endian::little) {
			return static_cast<int32_t>(
				static_cast<uint32_t>(ptr[0]) |
				(static_cast<uint32_t>(ptr[1]) << 8) |
				(static_cast<uint32_t>(ptr[2]) << 16) |
				(static_cast<uint32_t>(ptr[3]) << 24)
				);
		}

		return static_cast<int32_t>(
			(static_cast<uint32_t>(ptr[0]) << 24) |
			(static_cast<uint32_t>(ptr[1]) << 16) |
			(static_cast<uint32_t>(ptr[2]) << 8) |
			static_cast<uint32_t>(ptr[3])
			);
	}

	namespace {
		constexpr int32_t MakeFourCC(char a, char b, char c, char d) noexcept {
			return (static_cast<int32_t>(static_cast<uint8_t>(a)) << 24) |
				(static_cast<int32_t>(static_cast<uint8_t>(b)) << 16) |
				(static_cast<int32_t>(static_cast<uint8_t>(c)) << 8) |
				static_cast<int32_t>(static_cast<uint8_t>(d));
		}

		constexpr int32_t wave_riffId = MakeFourCC('R', 'I', 'F', 'F');
		constexpr int32_t wave_wavId = MakeFourCC('W', 'A', 'V', 'E');
		constexpr int32_t wave_fmtId = MakeFourCC('f', 'm', 't', ' ');
		constexpr int32_t wave_dataId = MakeFourCC('d', 'a', 't', 'a');
		constexpr int32_t wave_smplId = MakeFourCC('s', 'm', 'p', 'l');
		constexpr int32_t wave_wsmpId = MakeFourCC('w', 's', 'm', 'p');
	}

	WavFile::WavFile(Stream* source) {
		XNPP_CORE_ASSERT(source != nullptr && source->Length() > 0, "A stream informada é nula ou está vazia.");

		BinaryReader reader;
		reader.BaseStream(source);

		ParseWavHeader(reader);

		const auto length = reader.BaseStream()->Length();
		while (reader.BaseStream()->Position() < length) {
			ReadChunk(reader);
		}

		reader.Close();

		XNPP_CORE_ASSERT(format.has_value() && buffer.has_value(), "Ocorreu erro no parse do wav file.");
		if (!format || !buffer) {
			return;
		}

		ParseLoopRegion();
		duration = format->DurationFromSize(buffer->size());
	}

	void WavFile::ParseWavHeader(BinaryReader& reader) {
		const auto riffId = AudioHelper::Byteswap(reader.ReadInt32());
		const auto fileSize = reader.ReadInt32();
		const auto wavId = AudioHelper::Byteswap(reader.ReadInt32());
		const auto expectedSize = reader.BaseStream()->Length() - 8L;

		XNPP_CORE_ASSERT(
			riffId == wave_riffId && expectedSize == fileSize && wavId == wave_wavId,
			"Ocorreu erro no parse do cabeçalho."
		);
	}

	void WavFile::ReadChunk(BinaryReader& reader) {
		XNPP_CORE_ASSERT((reader.BaseStream()->Position() % 2L) == 0L, "Ocorreu erro de alinhamento no parse do chunk.");

		const auto id = AudioHelper::Byteswap(reader.ReadInt32());

		if (id == wave_fmtId) {
			ParseFormat(reader);
		}
		else if (id == wave_dataId) {
			ParseData(reader);
		}
		else if (id == wave_smplId) {
			const auto size = reader.ReadInt32();
			smplChunk = RiffChunk(id, reader.ReadBytes(size));
		}
		else if (id == wave_wsmpId) {
			const auto size = reader.ReadInt32();
			wsmpChunk = RiffChunk(id, reader.ReadBytes(size));
		}
		else {
			const auto skipBytes = reader.ReadInt32();
			reader.BaseStream()->Seek(skipBytes, SeekOrigin::Current);
		}

		// Chunks RIFF têm alinhamento par (2 bytes); pula o byte de padding se houver
		if ((reader.BaseStream()->Position() % 2L) != 0L) {
			reader.ReadByte();
		}
	}

	void WavFile::ParseFormat(BinaryReader& reader) {
		const auto count = reader.ReadInt32();
		XNPP_CORE_ASSERT(count >= 16, "Ocorreu erro no parse do formato.");

		format = AudioFormat(reader.ReadBytes(count));

		const bool tagOk = format->FormatTag == 1;
		const bool channelsOk = format->Channels == 1 || format->Channels == 2;
		const bool sampleRateOk = format->SampleRate >= 8000 && format->SampleRate <= 48000;
		const bool bitsPerSampleOk = format->BitsPerSample == 8 || format->BitsPerSample == 16;
		const bool blockAlignOk = format->BlockAlign == (format->Channels * format->BitsPerSample / 8);

		XNPP_CORE_ASSERT(
			tagOk && channelsOk && sampleRateOk && bitsPerSampleOk && blockAlignOk,
			"Erro no parse do formato."
		);
	}

	void WavFile::ParseData(BinaryReader& reader) {
		XNPP_CORE_ASSERT(format.has_value(), "Chunk 'data' encontrado antes do chunk 'fmt '.");

		const auto numBytes = reader.ReadInt32();
		XNPP_CORE_ASSERT(numBytes >= format->BlockAlign, "Erro no parse do chunk de dados.");

		const auto remainder = numBytes % format->BlockAlign;
		buffer = reader.ReadBytes(numBytes - remainder);

		// Descarta bytes excedentes fora do alinhamento de bloco, se existirem
		if (remainder > 0) {
			reader.BaseStream()->Seek(remainder, SeekOrigin::Current);
		}

		XNPP_CORE_ASSERT(
			(buffer->size() + static_cast<size_t>(remainder)) == static_cast<size_t>(numBytes),
			"Erro no parse do buffer de áudio."
		);

		// Converte endianness em sistemas Big-Endian de forma segura (sem violar strict aliasing)
		if constexpr (std::endian::native == std::endian::big) {
			if (format->BitsPerSample == 16) {
				auto* rawPtr = buffer->data();
				const size_t length = buffer->size();

				for (size_t i = 0; i + 1 < length; i += 2) {
					int16_t sample{};
					std::memcpy(&sample, rawPtr + i, sizeof(int16_t));
					sample = AudioHelper::Byteswap(sample);
					std::memcpy(rawPtr + i, &sample, sizeof(int16_t));
				}
			}
		}
	}

	void WavFile::ParseLoopRegion() {
		loop.Start = 0;
		loop.Length = SampleLength();

		if (wsmpChunk.has_value()) {
			ParseWsmpChunk();
		}
		else if (smplChunk.has_value()) {
			ParseSmplChunk();
		}
	}

	void WavFile::ParseWsmpChunk() {
		const auto& data = wsmpChunk->data;
		if (data.size() < 20) {
			return;
		}

		const int32_t totalSamples = SampleLength();
		const int32_t loopCount = BitConverterToInt32(data, 16);
		size_t offset = 20;

		for (int32_t i = 0; i < loopCount && (offset + 16) <= data.size(); ++i) {
			const int32_t loopType = BitConverterToInt32(data, offset + 4);

			if (loopType == 0 || loopType == 1) {
				const int32_t start = BitConverterToInt32(data, offset + 8);
				const int32_t length = BitConverterToInt32(data, offset + 12);

				if (start >= 0 && (start + length) <= totalSamples) {
					loop.Start = start;
					loop.Length = length;
					return;
				}
			}

			offset += 16;
		}
	}

	void WavFile::ParseSmplChunk() {
		const auto& data = smplChunk->data;
		if (data.size() < 36) {
			return;
		}

		const int32_t totalSamples = SampleLength();
		const int32_t loopCount = BitConverterToInt32(data, 28);
		size_t offset = 36;

		for (int32_t i = 0; i < loopCount && (offset + 24) <= data.size(); ++i) {
			const int32_t loopType = BitConverterToInt32(data, offset + 4);

			if (loopType == 0) {
				const int32_t start = BitConverterToInt32(data, offset + 8);
				const int32_t end = BitConverterToInt32(data, offset + 12);

				if (start < 0 || start >= totalSamples || start >= end || end > totalSamples) {
					break;
				}

				loop.Start = start;
				loop.Length = end - start + 1;
				return;
			}

			offset += 24;
		}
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

		const auto wavFile = WavFile(stream);
		Create(wavFile.Format()->RawBuffer, *wavFile.Data(), 0, wavFile.Data()->size(), wavFile.LoopStart(), wavFile.LoopLength(), wavFile.Duration());
	}

	SoundEffect::SoundEffect(std::vector<uint8_t>buffer, int32_t sampleRate, AudioChannels channels) {
		m_impl = std::make_shared<MaSoundEffectImpl>();

		FromBuffer(buffer, 0, buffer.size(), sampleRate, channels, 0, 0);
	}

	SoundEffect::SoundEffect(
		std::vector<uint8_t> buffer,
		int32_t offset,	int32_t count,
		int32_t sampleRate,	AudioChannels channels,
		int32_t loopStart, int32_t loopLength) 
	{
		m_impl = std::make_shared<MaSoundEffectImpl>();
		FromBuffer(buffer, offset, count, sampleRate, channels, loopStart, loopLength);
	}

	SoundEffect::SoundEffect(
		std::vector<uint8_t> format,
		std::vector<uint8_t> data,
		int32_t loopStart, int32_t loopLength, TimeSpan duration) 
	{
		m_impl = std::make_shared<MaSoundEffectImpl>();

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

		audioFormat = AudioFormat::Create(sampleRate, channels, 16);

		XNPP_CORE_ASSERT(!(buffer.empty() || buffer.size() == 0 || !audioFormat->IsAligned(buffer.size())), "");

		if (offset >= 0 && offset < buffer.size())
		{
			if (audioFormat->IsAligned(offset))
			{
				size_t num1;

				auto safe = safe_addition(offset, count, num1);
				XNPP_CORE_ASSERT(safe, "");

				if (num1 <= buffer.size() && count > 0)
				{
					if (audioFormat->IsAligned(count))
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

						Create(audioFormat->RawBuffer, buffer, offset, count, loopStart, loopLength, audioFormat->DurationFromSize(count));
						return;
					}
				}
			}
		}

		XNPP_ENGINE_ERROR("FromBuffer failed.");
	}

	bool SoundEffect::Play(float volume, float pitch, float pan) {
		return m_impl->Play(volume, pitch, pan);
	}

	std::unique_ptr<SoundEffectInstance> SoundEffect::CreateInstance() {
		auto ins = m_impl->CreateInstance();
		ins->SoundEffect(this);

		return ins;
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