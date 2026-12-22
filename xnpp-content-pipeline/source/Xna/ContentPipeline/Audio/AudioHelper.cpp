#include "Xna/ContentPipeline/Audio/AudioHelper.hpp"
#include "Xna/ContentPipeline/Audio/WaveFormatEx.hpp"
#include "Xna/ContentPipeline/Audio/AudioContent.hpp"
#include <optional>
#include <fstream>
#include <array>
#include <cstring>
#include <Xna/Framework/Audio/Audio.hpp>
#include <Xna/CSharp/IO.hpp>

#include <miniaudio.h>
#include <miniaudio_libvorbis.h>

namespace Xna::Pipeline {
#pragma pack(push, 1)
	struct RiffHeader {
		char id[4] = { 'R','I','F','F' };       // "RIFF"
		int32_t size = 0;
		char format[4] = { 'W','A','V','E' };   // "WAVE"
	};

	struct ChunkHeader {
		char id[4] = { 'f','m','t',' ' };
		int32_t size = 16;
	};

	struct WaveFormatPCM {
		int16_t audioFormat = 1; // PCM
		int16_t numChannels = 0;
		int32_t sampleRate = 0;
		int32_t byteRate = 0;
		int16_t blockAlign = 0;
		int16_t bitsPerSample = 16;
	};

	struct WavHeader {
		RiffHeader riff{};
		ChunkHeader chunk{};
		WaveFormatPCM pcm{};
		char data[4] = { 'd','a','t','a' };
		int32_t dataSize = 0;
	};
#pragma pack(pop)

	namespace {
		// Identifica o formato real pelos magic bytes do cabeçalho do arquivo,
		// já que o ma_decoder abstrai o container após a inicialização.
		std::optional<AudioFileType> DetectAudioFormat(const std::filesystem::path& filepath) {
			std::ifstream file(filepath, std::ios::binary);
			if (!file.is_open()) {
				return std::nullopt;
			}

			std::array<uint8_t, 16> header{};
			file.read(reinterpret_cast<char*>(header.data()), header.size());
			const auto bytesRead = file.gcount();

			if (bytesRead < 4) {
				return std::nullopt;
			}

			// WAV: "RIFF" .... "WAVE"
			if (bytesRead >= 12 &&
				std::memcmp(header.data(), "RIFF", 4) == 0 &&
				std::memcmp(header.data() + 8, "WAVE", 4) == 0) {
				return AudioFileType::Wav;
			}

			// OGG: "OggS"
			if (std::memcmp(header.data(), "OggS", 4) == 0) {
				return AudioFileType::Ogg;
			}

			// MP3: Tag "ID3" ou frame sync MPEG (0xFF 0xFB / 0xF3 / 0xF2 / 0xFA)
			if (std::memcmp(header.data(), "ID3", 3) == 0 ||
				(header[0] == 0xFF && (header[1] & 0xE0) == 0xE0)) {
				return AudioFileType::Mp3;
			}

			// WMA (ASF Header Object GUID: 30 26 B2 75 8E 66 CF 11 A6 D9 00 AA 00 62 CE 6C)
			constexpr std::array<uint8_t, 16> asfGuid = {
				0x30, 0x26, 0xB2, 0x75, 0x8E, 0x66, 0xCF, 0x11,
				0xA6, 0xD9, 0x00, 0xAA, 0x00, 0x62, 0xCE, 0x6C
			};
			if (bytesRead >= 16 && header == asfGuid) {
				return AudioFileType::Wma;
			}

			return std::nullopt;
		}
	}

	struct AudioHelper::Implementation {
		ma_decoder decoder{};
		bool isInitialized = false;
		std::filesystem::path targetFilename;

		~Implementation() {
			Reset();
		}

		void Reset() {
			if (isInitialized) {
				ma_decoder_uninit(&decoder);
				isInitialized = false;
			}
			targetFilename.clear();
		}
	};

	AudioHelper::AudioHelper() {
		impl = std::make_shared<Implementation>();
	}

	bool AudioHelper::OpenFile(std::filesystem::path const& filename) {
		impl->Reset();

		// Mantém o formato, canais e sample rate originais do arquivo
		ma_decoder_config config = ma_decoder_config_init_default();

		static ma_decoding_backend_vtable* pCustomBackendVTables[] = {
			ma_decoding_backend_libvorbis
		};
		config.pCustomBackendUserData = nullptr;
		config.ppCustomBackendVTables = pCustomBackendVTables;
		config.customBackendCount = sizeof(pCustomBackendVTables) / sizeof(pCustomBackendVTables[0]);

#ifdef _WIN32
		ma_result result = ma_decoder_init_file_w(filename.wstring().c_str(), &config, &impl->decoder);
#else
		ma_result result = ma_decoder_init_file(filename.string().c_str(), &config, &impl->decoder);
#endif

		if (result != MA_SUCCESS) {
			return false; // Erro ao abrir ou codec não suportado
		}

		impl->isInitialized = true;
		impl->targetFilename = filename;

		return true;
	}

	bool AudioHelper::IsSupportedAudioFile(AudioFileType& audioFileType) {
		if (!impl->isInitialized) {
			return false;
		}

		auto detectedType = DetectAudioFormat(impl->targetFilename);
		if (!detectedType.has_value()) {
			return false;
		}

		// Garante que o tipo detectado faz parte dos formatos aceitos pelo XNA
		switch (*detectedType) {
		case AudioFileType::Wma:
		case AudioFileType::Mp3:
		case AudioFileType::Wav:
		case AudioFileType::Ogg:
			audioFileType = *detectedType;
			return true;
		default:
			return false;
		}
	}

	int64_t AudioHelper::GetDuration() {
		if (!impl->isInitialized || impl->decoder.outputSampleRate == 0) {
			return -1;
		}

		ma_uint64 totalFrames = 0;
		if (ma_decoder_get_length_in_pcm_frames(&impl->decoder, &totalFrames) != MA_SUCCESS) {
			return -1;
		}

		// Converte frames PCM para milissegundos (equivalente ao cálculo com AV_TIME_BASE)
		return static_cast<int64_t>((totalFrames * 1000) / impl->decoder.outputSampleRate);
	}
}