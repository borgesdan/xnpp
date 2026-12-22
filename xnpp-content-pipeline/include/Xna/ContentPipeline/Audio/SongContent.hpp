#pragma once

#include <filesystem>
#include <cstdint>

namespace Xna::Pipeline {
	struct SongContent {
		SongContent() noexcept = default;

		SongContent(std::filesystem::path const& filename, int32_t duration)
			noexcept : FileName(filename), Duration(duration) {}

		std::filesystem::path FileName{};
		int32_t Duration{ 0 };
	};
}