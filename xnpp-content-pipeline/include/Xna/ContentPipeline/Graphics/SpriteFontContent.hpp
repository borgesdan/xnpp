#pragma once

#include "TextureContent.hpp"
#include <Xna/Framework/Framework.hpp>
#include <cstdint>
#include <vector>
#include <optional>

namespace Xna::Pipeline {
	struct SpriteFontContent {
		Texture2DContent Texture;
		int32_t LineSpacing{0};
		float Spacing{0};
		std::vector<Rectangle> Glyphs;
		std::vector<Rectangle> Cropping;
		std::vector<uint32_t> CharacterMap;
		std::vector<Vector3>Kerning;
		std::optional<uint32_t> DefaultCharacter;
	};
}
