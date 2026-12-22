#include "Xna/ContentPipeline/Importers/WavImporter.hpp"
#include <Xna/Framework/Audio/Audio.hpp>
#include <Xna/CSharp/IO.hpp>
#include <stdexcept>
#include <miniaudio.h>
#include <vector>
#include <stdexcept>
#include <cstring>

namespace Xna::Pipeline {
    namespace {
        struct WavLoopInfo {
            int32_t loopStart{ 0 };
            int32_t loopLength{ 0 };
        };

        WavLoopInfo ReadWavLoopInfo(std::filesystem::path const& filename) {
            WavLoopInfo info{};
            std::ifstream file(filename, std::ios::binary);
            if (!file.is_open()) {
                return info;
            }

            // 1. Verifica cabeçalho RIFF / WAVE (12 bytes)
            char riffHeader[12];
            if (!file.read(riffHeader, 12)) return info;
            if (std::memcmp(riffHeader, "RIFF", 4) != 0 || std::memcmp(riffHeader + 8, "WAVE", 4) != 0) {
                return info;
            }

            // 2. Percorre os chunks do arquivo
            while (file) {
                char chunkId[4];
                uint32_t chunkSize = 0;

                if (!file.read(chunkId, 4)) break;
                if (!file.read(reinterpret_cast<char*>(&chunkSize), sizeof(uint32_t))) break;

                if (std::memcmp(chunkId, "smpl", 4) == 0) {
                    // Um chunk 'smpl' válido com pelo menos 1 loop precisa ter no mínimo 36 (header) + 24 (loop) = 60 bytes
                    if (chunkSize >= 60) {
                        uint32_t smplHeader[9]{}; // 36 bytes
                        file.read(reinterpret_cast<char*>(smplHeader), sizeof(smplHeader));
                        uint32_t numSampleLoops = smplHeader[7];

                        if (numSampleLoops > 0) {
                            uint32_t loopData[6]{}; // 24 bytes do primeiro SampleLoop
                            file.read(reinterpret_cast<char*>(loopData), sizeof(loopData));

                            uint32_t start = loopData[2]; // dwStart (em samples/frames)
                            uint32_t end = loopData[3]; // dwEnd (em samples/frames)

                            if (end >= start) {
                                info.loopStart = static_cast<int32_t>(start);
                                info.loopLength = static_cast<int32_t>((end - start) + 1);
                            }
                        }
                    }
                    break; // Já encontramos o 'smpl', podemos parar
                }

                // Pula para o próximo chunk (alinhado em 2 bytes, regra do formato RIFF)
                std::streamoff skipBytes = chunkSize + (chunkSize % 2);
                file.seekg(skipBytes, std::ios::cur);
            }

            return info;
        }
    }

    AudioContent WavImporter::ImportT(std::filesystem::path const& filename, ContentImporterContext& context) {
        ma_decoder decoder;
        // Configura para manter o formato/canais/sample rate nativos sempre que possível,
        // ou você pode forçar ma_format_s16 / ma_format_f32 se preferir padronizar na engine.
        ma_decoder_config config = ma_decoder_config_init(ma_format_s16, 0, 0);

        // Suporte a caminhos Unicode no Windows (w_str) ou UTF-8
#ifdef _WIN32
        ma_result result = ma_decoder_init_file_w(filename.c_str(), &config, &decoder);
#else
        ma_result result = ma_decoder_init_file(filename.c_str(), &config, &decoder);
#endif

        if (result != MA_SUCCESS) {
            throw std::runtime_error("Error reading WAV file with miniaudio. Code: " + std::to_string(result));
        }

        // Garante que o decoder será liberado mesmo se ocorrer exceção
        struct DecoderGuard {
            ma_decoder* dec;
            ~DecoderGuard() { ma_decoder_uninit(dec); }
        } guard{ &decoder };

        // 1. Extrair informações de formato
        ma_uint32 channels = decoder.outputChannels;
        ma_uint32 sampleRate = decoder.outputSampleRate;
        ma_uint32 bytesPerSample = ma_get_bytes_per_sample(decoder.outputFormat);
        ma_uint32 bitsPerSample = bytesPerSample * 8;
        ma_uint32 blockAlign = channels * bytesPerSample;
        ma_uint32 avgBytesPerSec = sampleRate * blockAlign;

        // 1 = WAVE_FORMAT_PCM, 3 = WAVE_FORMAT_IEEE_FLOAT
        uint16_t formatTag = (decoder.outputFormat == ma_format_f32) ? 3 : 1;

        // Monta a estrutura WaveFormatEx (compatível com o seu InternalAudioFormat)
        WaveFormatEx wf{};
        wf.FormatTag = formatTag;
        wf.Channels = static_cast<uint16_t>(channels);
        wf.SampleRate = sampleRate;
        wf.AvgBytesPerSec = avgBytesPerSec;
        wf.BlockAlign = static_cast<uint16_t>(blockAlign);
        wf.BitsPerSample = static_cast<uint16_t>(bitsPerSample);
        wf.ExtraBytes = 0;

        // 2. Ler todos os frames de áudio (PCM)
        ma_uint64 totalFrames = 0;
        if (ma_decoder_get_length_in_pcm_frames(&decoder, &totalFrames) != MA_SUCCESS) {
            throw std::runtime_error("Failed to get WAV length.");
        }

        std::vector<uint8_t> pcmData(totalFrames * blockAlign);
        ma_uint64 framesRead = 0;

        if (totalFrames > 0) {
            result = ma_decoder_read_pcm_frames(&decoder, pcmData.data(), totalFrames, &framesRead);
            if (result != MA_SUCCESS && result != MA_AT_END) {
                throw std::runtime_error("Failed to read PCM frames.");
            }
            // Ajusta o tamanho caso o arquivo tenha menos frames do que o cabeçalho indicava
            pcmData.resize(framesRead * blockAlign);
        }

        // 3. Calcular duração
        double durationSeconds = (sampleRate > 0) ? static_cast<double>(framesRead) / sampleRate : 0.0;

        // 4. Preencher AudioContent
        //Ler metadados de loop(se existirem)
        WavLoopInfo loopInfo = ReadWavLoopInfo(filename);

        if (loopInfo.loopLength == 0 && framesRead > 0) {
            loopInfo.loopStart = 0;
            loopInfo.loopLength = static_cast<int32_t>(framesRead);
        }

        AudioContent audioContent;
        audioContent.Format = InternalAudioFormat(wf);
        audioContent.Duration = TimeSpan::FromSeconds(durationSeconds);
        audioContent.LoopStart = loopInfo.loopStart;
        audioContent.LoopLength = loopInfo.loopLength;
        audioContent.Data = std::move(pcmData);
        audioContent.FileType = AudioFileType::Wav;
        audioContent.Identity.SourceFileName = filename;

        return audioContent;
    }
}