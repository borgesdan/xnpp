#include "Xna/ContentPipeline/Processors/SoundEffectProcessor.hpp"
#include "Xna/ContentPipeline/Audio/Shared.hpp"
#include "Xna/ContentPipeline/Audio/AudioHelper.hpp"

namespace Xna::Pipeline {
    SoundEffectContent SoundEffectProcessor::ProcessT(AudioContent& input, ContentProcessorContext& context) {
        if(input.FileType != AudioFileType::Wav) {
            throw std::runtime_error("Currently, song processor only supports WAV.");
        }

        auto content = SoundEffectContent(
            input.Format->NativeWaveFormat(),
            input.Data,
            input.LoopStart,
            input.LoopLength,
            static_cast<int32_t>(input.Duration.TotalMilliseconds()));

        return content;
    }
}