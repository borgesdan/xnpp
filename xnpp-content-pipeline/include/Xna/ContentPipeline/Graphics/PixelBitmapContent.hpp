#pragma once

#include "BitmapContent.hpp"
#include <vector>
#include <cstddef>
#include <cstring>
#include <span>
#include <stdexcept>
#include <concepts>
#include <Xna/Framework/Framework.hpp>

namespace Xna::Pipeline {
    template <class T>
    struct PixelBitmapContent : public BitmapContent {
        static_assert(std::is_trivially_copyable_v<T>,
            "PixelBitmapContent<T> requires T to be trivially copyable");

        PixelBitmapContent() = default;

        PixelBitmapContent(size_t width, size_t height) : BitmapContent(width, height) {
            pixelData.resize(width * height * sizeof(T));
        }

        ~PixelBitmapContent() override = default;

        constexpr bool operator==(const PixelBitmapContent& other) const noexcept = default;

        // ---- GetPixelData / SetPixelData no novo padrão ----

        std::span<const uint8_t> GetPixelData() const override {
            return { pixelData.data(), pixelData.size() };
        }

        void SetPixelData(std::span<const uint8_t> sourceData) override {
            if (sourceData.empty())
                throw std::invalid_argument("sourceData");
            if (sourceData.size() != pixelData.size())
                throw std::invalid_argument("sourceData");

            std::memcpy(pixelData.data(), sourceData.data(), sourceData.size());
        }

        bool TryGetFormat(SurfaceFormat& format) override {
            if constexpr (std::same_as<std::remove_cvref_t<T>, Color>) {
                format = SurfaceFormat::Color;
                return true;
            }
            if constexpr (std::same_as<std::remove_cvref_t<T>, float>) {
                format = SurfaceFormat::Single;
                return true;
            }
            if constexpr (std::same_as<std::remove_cvref_t<T>, Vector2>) {
                format = SurfaceFormat::Vector2;
                return true;
            }
            if constexpr (std::same_as<std::remove_cvref_t<T>, Vector4>) {
                format = SurfaceFormat::Vector4;
                return true;
            }
            return false;
        }

        // ---- Acesso a pixel ----

        void SetPixel(size_t x, size_t y, T value) {
            if (x >= Width)  throw std::runtime_error("x >= Width");
            if (y >= Height) throw std::runtime_error("y >= Height");
            At(x, y) = value;
        }

        T GetPixel(size_t x, size_t y) const {
            if (x >= Width)  throw std::runtime_error("x >= Width");
            if (y >= Height) throw std::runtime_error("y >= Height");
            return At(x, y);
        }

        inline T& At(size_t x, size_t y) {
            return reinterpret_cast<T*>(pixelData.data())[y * Width + x];
        }

        inline const T& At(size_t x, size_t y) const {
            return reinterpret_cast<const T*>(pixelData.data())[y * Width + x];
        }

        // ---- Blit ----

        void Blit(PixelBitmapContent<T> const& source, size_t destX, size_t destY) {
            for (size_t y = 0; y < source.Height; ++y) {
                const auto destRowStart = (destY + y) * Width + destX;
                const auto srcRowStart = y * source.Width;
                for (size_t x = 0; x < source.Width; ++x) {
                    pixelData[destRowStart + x] = source.pixelData[srcRowStart + x];
                }
            }
        }

        void BlitFast(const PixelBitmapContent& source, int destX, int destY) {
            if (destX + static_cast<int>(source.Width) > static_cast<int>(this->Width) ||
                destY + static_cast<int>(source.Height) > static_cast<int>(this->Height)) {
                return;
            }

            const size_t rowBytes = source.Width * sizeof(T);
            for (int y = 0; y < static_cast<int>(source.Height); ++y) {
                T* destPtr = reinterpret_cast<T*>(pixelData.data())
                    + (destY + y) * Width + destX;
                const T* srcPtr = reinterpret_cast<const T*>(source.pixelData.data())
                    + y * source.Width;
                std::memcpy(destPtr, srcPtr, rowBytes);
            }
        }

        // ---- Utilidades ----        

        std::span<T> Pixels() {
            return { reinterpret_cast<T*>(pixelData.data()),
                     pixelData.size() / sizeof(T) };
        }
        std::span<const T> Pixels() const {
            return { reinterpret_cast<const T*>(pixelData.data()),
                     pixelData.size() / sizeof(T) };
        }

        void ReplaceColor(T const& originalColor, T const& newColor) {
            auto* data = reinterpret_cast<T*>(pixelData.data());
            const size_t count = pixelData.size() / sizeof(T);
            for (size_t i = 0; i < count; ++i) {
                if (data[i] == originalColor)
                    data[i] = newColor;
            }
        }

        T* GetRow(size_t y) {
            return reinterpret_cast<T*>(pixelData.data()) + y * Width;
        }

        const T* GetRow(size_t y) const {
            return reinterpret_cast<const T*>(pixelData.data()) + y * Width;
        }

        size_t RowPitch() const { return Width * sizeof(T); }

    private:
        std::vector<uint8_t> pixelData;
    };
}