#pragma once

#include "BitmapContent.hpp"
#include <Xna/Framework/Graphics/Graphics.hpp>
#include <vector>
#include <cstdint>
#include <exception>
#include <cstddef>
#include <span>

//---------------------------------------------------//
//DX BITMAP CONTENT
//---------------------------------------------------//
namespace Xna {
	struct DxtBitmapContent : public BitmapContent {
		using base = BitmapContent;

		DxtBitmapContent(size_t blockSize) 
			: blockSize(blockSize) {}

		DxtBitmapContent(size_t blockSize, size_t width, size_t height) 
			: blockSize(blockSize), base(width, height) 
		{
			auto pxSize = PixelDataSize(blockSize, width, height);
			pixelData.resize(pxSize);
		}

		~DxtBitmapContent() override = default;

		constexpr bool operator==(const DxtBitmapContent& other) const noexcept = default;

		void SetPixelData(std::span<const uint8_t> sourceData) override {
			if (sourceData.empty())
				throw std::invalid_argument("sourceData");
			if (sourceData.size() != pixelData.size())
				throw std::invalid_argument("sourceData");

			std::copy(sourceData.begin(), sourceData.end(), pixelData.begin());
		}

		std::span<const uint8_t> GetPixelData() const override {
			return pixelData;
		}

	private:
		static constexpr size_t PixelDataSize(size_t blockSize, size_t width, size_t height) {
			width = width + 3 >> 2;
			height = height + 3 >> 2;
			return width * height * blockSize;
		}

		std::vector<uint8_t> pixelData;
		size_t blockSize{ 0 };
	};

}

//---------------------------------------------------//
//DXT3 BITMAP CONTENT
//---------------------------------------------------//
namespace Xna {
	struct Dxt3BitmapContent : public DxtBitmapContent {
		using base = DxtBitmapContent;

		Dxt3BitmapContent() : base(BlockSize) {}

		Dxt3BitmapContent(size_t width, size_t height) : base(BlockSize, width, height) {}

		~Dxt3BitmapContent() override = default;

		constexpr bool operator==(const Dxt3BitmapContent& other) const noexcept = default;		

		bool TryGetFormat(SurfaceFormat& format) override {
			format = GpuFormat;
			return true;
		}

	private:
		static constexpr size_t BlockSize = 16;
		static constexpr SurfaceFormat GpuFormat = SurfaceFormat::Dxt3;
	};
}