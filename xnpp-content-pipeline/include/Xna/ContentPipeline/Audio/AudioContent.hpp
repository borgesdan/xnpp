#pragma once

#include "../ContentItem.hpp"
#include "AudioFormat.hpp"
#include "Shared.hpp"
#include <cstdint>
#include <optional>
#include <vector>
#include <Xna/CSharp/TimeSpan.hpp>


namespace Xna::Pipeline {
	struct AudioContent : public ContentItem {
		~AudioContent() = default;

		int32_t LoopStart{0};
		int32_t LoopLength{0};
		TimeSpan Duration{0};
		std::vector<uint8_t> Data;
		std::optional<AudioFileType> FileType;		
		std::optional<InternalAudioFormat> Format;
	};
}
