#pragma once

#include <filesystem>
#include <cstdint>

namespace Xna {
	struct SongContent {
		SongContent() = default;

		SongContent(std::filesystem::path const& filename, int32_t duration)
			: FileName(filename), Duration(duration) {}

		std::filesystem::path FileName{};
		int32_t Duration{ 0 };
	};
}