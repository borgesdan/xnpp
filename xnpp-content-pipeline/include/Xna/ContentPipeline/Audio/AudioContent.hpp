#pragma once

#include "../ContentItem.hpp"
#include "AudioFormat.hpp"
#include "Shared.hpp"
#include <cstdint>
#include <optional>
#include <vector>
#include <Xna/CSharp/TimeSpan.hpp>
#include <Xna/Framework/Audio/Audio.hpp>

namespace Xna {
	struct AudioContent final : public ContentItem {
		~AudioContent() = default;

		std::optional<InternalAudioFormat> Format;
		TimeSpan Duration{0};
		int32_t LoopStart{0};
		int32_t LoopLength{0};
		std::vector<uint8_t> Data;
		std::optional<AudioFileType> FileType;		
	};
}
