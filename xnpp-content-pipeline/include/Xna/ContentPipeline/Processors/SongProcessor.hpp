#pragma once

#include "Xna/ContentPipeline/ContentProcessor.hpp"
#include "Xna/ContentPipeline/Audio/AudioContent.hpp"
#include "Xna/ContentPipeline/Audio/SongContent.hpp"
#include "Xna/ContentPipeline/Audio/Shared.hpp"
#include <Xna/Macros/Api.hpp>

namespace Xna::Pipeline {
    struct SongProcessor : public ContentProcessor<AudioContent, SongContent> {
        XNPP_API SongContent ProcessT(AudioContent& input, ContentProcessorContext& context) override;

        ConversionQuality Quality{ ConversionQuality::Best };
    };
}