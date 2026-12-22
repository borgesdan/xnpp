#pragma once

#include <vector>
#include <cstdint>

namespace Xna::Pipeline {
	struct SoundEffectContent {
		std::vector<uint8_t> Format;
		std::vector<uint8_t> Data;
		int32_t LoopStart;
		int32_t LoopLength;
		int32_t Duration;

		SoundEffectContent() noexcept = default;

		SoundEffectContent(
			std::vector<uint8_t> format,
			std::vector<uint8_t> data,
			int32_t loopStart,
			int32_t loopLength,
			int32_t duration)
			: Format(std::move(format)), Data(std::move(data)),
			LoopStart(loopStart), LoopLength(loopLength), Duration(duration) {}
	};
}
