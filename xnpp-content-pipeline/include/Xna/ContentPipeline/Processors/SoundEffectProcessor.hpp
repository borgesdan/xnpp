#pragma once

#include "Xna/ContentPipeline/ContentProcessor.hpp"
#include "Xna/ContentPipeline/Audio/AudioContent.hpp"
#include "Xna/ContentPipeline/Audio/SoundEffectContent.hpp"
#include "Xna/ContentPipeline/Audio/Shared.hpp"
#include <Xna/Macros/Api.hpp>

namespace Xna::Pipeline {
	struct SoundEffectProcessor : public ContentProcessor<AudioContent, SoundEffectContent> {
		XNPP_API SoundEffectContent ProcessT(AudioContent& input, ContentProcessorContext& context) override;

        ConversionQuality Quality{ ConversionQuality::Best };
	};
}
