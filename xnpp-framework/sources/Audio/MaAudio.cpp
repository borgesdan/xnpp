#include "../MaAudioEngine.hpp"
#include "MaAudio.hpp"
#include "../pch.hpp"
#include <Xna/Macros/CoreAssert.hpp>

//////////////////////////////////////////////////////////////////
// SOUND EFFECT													//
//////////////////////////////////////////////////////////////////
namespace Xna {
	void MaSoundEffectImpl::Create(
		std::vector<uint8_t> format,
		std::vector<uint8_t> data,
		size_t offset,
		size_t count,
		size_t loopStart,
		size_t loopLength,
		TimeSpan duration)
	{
		auto wfx = reinterpret_cast<const WAVEFORMATEX*>(format.data());
		waveFormatex = *wfx;

		// Copiar PCM (precisa persistir)
		pcmData.resize(count);
		std::memcpy(
			pcmData.data(),
			data.data() + offset,
			count);

		// Converter formato
		ma_format maFormat;

		XNPP_CORE_ASSERT(wfx->wBitsPerSample <= 32, "Invalid wBitsPerSample");

		switch (wfx->wBitsPerSample)
		{
		case 8:  maFormat = ma_format_u8;  break;
		case 16: maFormat = ma_format_s16; break;
		case 24: maFormat = ma_format_s24; break;
		case 32:
			if (wfx->wFormatTag == 0x0003) //  WAVE_FORMAT_IEEE_FLOAT
				maFormat = ma_format_f32;
			else
				maFormat = ma_format_s32;
			break;
		default:
			return;
		}

		ma_uint64 totalFrames = count / wfx->nBlockAlign;

		bufferConfig =
			ma_audio_buffer_config_init(
				maFormat,
				wfx->nChannels,
				totalFrames,
				pcmData.data(),
				nullptr
			);

		//Criar buffer
		ma_result result =
			ma_audio_buffer_init(
				&bufferConfig,
				&audioBuffer);

		XNPP_CORE_ASSERT(result == MA_SUCCESS, "Failed to create ma_audio_buffer");

		loopStartFrames = static_cast<ma_uint64>(loopStart);
		loopEndFrames = static_cast<ma_uint64>(loopStart + loopLength);
	}
}

//////////////////////////////////////////////////////////////////
// SOUND EFFECT	INSTANCE										//
//////////////////////////////////////////////////////////////////
namespace Xna {
	SoundState MaSoundEffectInstanceImpl::State() const {
		auto isPlaying = ma_sound_is_playing(&sound);

		return isPlaying ? SoundState::Playing : SoundState::Stopped;
	}

	void MaSoundEffectInstanceImpl::AllocateVoice() {
		XNPP_CORE_ASSERT(!isLoaded, "AllocateVoice chamado duas vezes.");

		auto impl = m_parentEffect->GetImpl();
		XNPP_CORE_ASSERT(impl, "Impl is null.");

		auto se = static_cast<MaSoundEffectImpl*>(impl);

		auto bufferConfig = ma_audio_buffer_config_init(
			se->bufferConfig.format,
			se->bufferConfig.channels,
			se->loopEndFrames - se->loopStartFrames,
			se->pcmData.data(),
			nullptr
		);

		auto result = ma_audio_buffer_init(&bufferConfig, &buffer);
		XNPP_CORE_ASSERT(result == MA_SUCCESS, "MA_FAIL");

		ma_sound_config config = ma_sound_config_init();
		config.pDataSource = &buffer;

		auto audioEngine = MaAudioEngine::GetInstance();
		auto& native = audioEngine->GetNative();

		result = ma_sound_init_ex(&native, &config, &sound);
		XNPP_CORE_ASSERT(result == MA_SUCCESS, "MA_FAIL");

		result = ma_data_source_set_loop_point_in_pcm_frames(
			&buffer,
			se->loopStartFrames,
			se->loopEndFrames
		);
		XNPP_CORE_ASSERT(result == MA_SUCCESS, "MA_FAIL");

		isLoaded = true;
	}
}

//////////////////////////////////////////////////////////////////
// WAV FILE														//
//////////////////////////////////////////////////////////////////
namespace Xna {
	namespace {
		int32_t BitConverterToInt32(std::span<const uint8_t> value, size_t startIndex = 0) {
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
				(static_cast<uint32_t>(ptr[3])
					));
		}

		constexpr int32_t MakeFourCC(char a, char b, char c, char d) noexcept {
			return (static_cast<int32_t>(static_cast<uint8_t>(a)) << 24) |
				(static_cast<int32_t>(static_cast<uint8_t>(b)) << 16) |
				(static_cast<int32_t>(static_cast<uint8_t>(c)) << 8) |
				(static_cast<int32_t>(static_cast<uint8_t>(d)));
		}

		constexpr int32_t wave_riffId = MakeFourCC('R', 'I', 'F', 'F');
		constexpr int32_t wave_wavId = MakeFourCC('W', 'A', 'V', 'E');
		constexpr int32_t wave_smplId = MakeFourCC('s', 'm', 'p', 'l');
		constexpr int32_t wave_wsmpId = MakeFourCC('w', 's', 'm', 'p');

		static int32_t Byteswap32(int32_t value) noexcept {
			if constexpr (std::endian::native != std::endian::little) {
				return (value >> 24) | (value << 24) | ((value & 65280) << 8) | ((value & 16711680) >> 8);
			}
			return value;
		}

		ma_result StreamReadCallback(ma_decoder* pDecoder, void* pBufferOut, size_t bytesToRead, size_t* pBytesRead) {
			auto* stream = static_cast<Stream*>(pDecoder->pUserData);
			if (!stream) {
				XNPP_CORE_ASSERT(false, "MA_ERROR");
				return MA_ERROR;
			}

			const int64_t remaining = stream->Length() - stream->Position();
			if (remaining <= 0) {
				if (pBytesRead) *pBytesRead = 0;
				return MA_AT_END;
			}

			const size_t toRead = static_cast<size_t>(std::min<int64_t>(static_cast<int64_t>(bytesToRead), remaining));

			auto bufferOut = static_cast<uint8_t*>(pBufferOut);

			const int32_t read = stream->Read(std::span{ bufferOut, toRead });

			if (pBytesRead) *pBytesRead = static_cast<size_t>(read);
			return (read > 0) ? MA_SUCCESS : MA_AT_END;
		}

		ma_result StreamSeekCallback(ma_decoder* pDecoder, ma_int64 byteOffset, ma_seek_origin origin) {
			auto* stream = static_cast<Stream*>(pDecoder->pUserData);
			if (!stream) {
				XNPP_CORE_ASSERT(false, "MA_ERROR");
				return MA_ERROR;
			}

			SeekOrigin xnaOrigin = SeekOrigin::Begin;
			if (origin == ma_seek_origin_current) xnaOrigin = SeekOrigin::Current;
			else if (origin == ma_seek_origin_end) xnaOrigin = SeekOrigin::End;

			stream->Seek(byteOffset, xnaOrigin);
			return MA_SUCCESS;
		}
	}

	void MaWavFileImpl::Load(Stream* source) {
		XNPP_CORE_ASSERT(source != nullptr && source->Length() > 0, "A stream informada é nula ou está vazia.");

		ExtractLoopChunks(source);

		ma_decoder decoder{};
		// ma_format_unknown preserva o formato nativo; use ma_format_s16 se quiser forçar 16-bit PCM.
		ma_decoder_config config = ma_decoder_config_init(ma_format_s16, 0, 0);

		ma_result result = ma_decoder_init(
			StreamReadCallback,
			StreamSeekCallback,
			source,
			&config,
			&decoder
		);

		XNPP_CORE_ASSERT(result == MA_SUCCESS, "Ocorreu erro ao inicializar o ma_decoder.");
		if (result != MA_SUCCESS) {
			return;
		}

		struct DecoderGuard {
			ma_decoder* dec;
			~DecoderGuard() { ma_decoder_uninit(dec); }
		} guard{ &decoder };

		const uint16_t channels = static_cast<uint16_t>(decoder.outputChannels);
		const uint32_t sampleRate = static_cast<uint32_t>(decoder.outputSampleRate);
		const uint16_t bytesPerSample = static_cast<uint16_t>(ma_get_bytes_per_sample(decoder.outputFormat));
		const uint16_t bitsPerSample = static_cast<uint16_t>(bytesPerSample * 8);
		const uint16_t blockAlign = static_cast<uint16_t>(channels * bytesPerSample);
		const uint32_t avgBytesPerSec = sampleRate * blockAlign;
		const uint16_t formatTag = (decoder.outputFormat == ma_format_f32) ? 3 : 1;

		std::vector<uint8_t> fmtBytes(16);
		std::memcpy(fmtBytes.data() + 0, &formatTag, 2);
		std::memcpy(fmtBytes.data() + 2, &channels, 2);
		std::memcpy(fmtBytes.data() + 4, &sampleRate, 4);
		std::memcpy(fmtBytes.data() + 8, &avgBytesPerSec, 4);
		std::memcpy(fmtBytes.data() + 12, &blockAlign, 2);
		std::memcpy(fmtBytes.data() + 14, &bitsPerSample, 2);

		format = AudioFormat(fmtBytes);

		ma_uint64 totalFrames = 0;
		result = ma_decoder_get_length_in_pcm_frames(&decoder, &totalFrames);
		XNPP_CORE_ASSERT(result == MA_SUCCESS && totalFrames > 0, "Erro ao obter quantidade de frames do WAV.");

		std::vector<uint8_t> pcmData(static_cast<size_t>(totalFrames) * blockAlign);
		ma_uint64 framesRead = 0;

		if (totalFrames > 0) {
			result = ma_decoder_read_pcm_frames(&decoder, pcmData.data(), totalFrames, &framesRead);
			XNPP_CORE_ASSERT(result == MA_SUCCESS || result == MA_AT_END, "Erro ao decodificar frames PCM.");
			pcmData.resize(static_cast<size_t>(framesRead) * blockAlign);
		}

		buffer = std::move(pcmData);

		ParseLoopRegion();
		duration = format->DurationFromSize(static_cast<int32_t>(buffer->size()));
	}

	void MaWavFileImpl::ExtractLoopChunks(Stream* source) {
		const int64_t originalPos = source->Position();
		source->Seek(0, SeekOrigin::Begin);

		BinaryReader reader;
		reader.BaseStream(source);

		const int64_t length = source->Length();
		if (length < 12) {
			source->Seek(originalPos, SeekOrigin::Begin);
			return;
		}

		const auto riffId = Byteswap32(reader.ReadInt32());
		reader.ReadInt32(); // fileSize
		const auto wavId = Byteswap32(reader.ReadInt32());

		if (riffId != wave_riffId || wavId != wave_wavId) {
			source->Seek(originalPos, SeekOrigin::Begin);
			return;
		}

		while (source->Position() + 8 <= length) {
			const auto id = Byteswap32(reader.ReadInt32());
			const auto size = reader.ReadInt32();

			if (id == wave_smplId && size > 0) {
				smplChunk = RiffChunk(id, reader.ReadBytes(size));
			}
			else if (id == wave_wsmpId && size > 0) {
				wsmpChunk = RiffChunk(id, reader.ReadBytes(size));
			}
			else {
				source->Seek(size, SeekOrigin::Current);
			}

			if ((source->Position() % 2L) != 0L && source->Position() < length) {
				reader.ReadByte();
			}
		}

		source->Seek(originalPos, SeekOrigin::Begin);
	}

	void MaWavFileImpl::ParseLoopRegion() {
		loop.Start = 0;
		loop.Length = SampleLength();

		if (wsmpChunk.has_value()) {
			ParseWsmpChunk();
		}
		else if (smplChunk.has_value()) {
			ParseSmplChunk();
		}
	}

	void MaWavFileImpl::ParseWsmpChunk() {
		const auto& data = wsmpChunk->data;
		if (data.size() < 20) return;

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

	void MaWavFileImpl::ParseSmplChunk() {
		const auto& data = smplChunk->data;
		if (data.size() < 36) return;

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