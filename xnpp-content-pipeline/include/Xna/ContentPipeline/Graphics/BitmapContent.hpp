#pragma once

#include "Xna/ContentPipeline/ContentItem.hpp"
#include <Xna/Framework/Graphics/Graphics.hpp>
#include <cstddef>
#include <vector>
#include <span>

namespace Xna {
	struct BitmapContent : public ContentItem {			
		BitmapContent() = default;

		BitmapContent(size_t width, size_t height)
			: Width(width), Height(height) {}

		virtual ~BitmapContent() = default;		

		constexpr bool operator==(const BitmapContent& other) const noexcept = default;		

		virtual std::span<const uint8_t> GetPixelData() const = 0;
		virtual void SetPixelData(std::span<const uint8_t> sourceData) = 0;
		virtual bool TryGetFormat(SurfaceFormat& format) = 0;

		size_t Width{ 0 };
		size_t Height{ 0 };
	};
}

