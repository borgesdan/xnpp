#pragma once

#include "Impls.hpp"
#include <variant>
#include <bgfx/bgfx.h>
#include <SDL3/SDL.h>

//////////////////////////////////////////////////////////////////
// INDEX BUFFER													//
//////////////////////////////////////////////////////////////////
namespace Xna {
    struct BgfxIndexBufferImpl final : IndexBuffer::Impl {
        ~BgfxIndexBufferImpl();
        
        void Init() override;
        void Bind() const override;

        void SetData(size_t offsetInBytes,
            const void* data,
            size_t startIndex,
            size_t elementCount,
            size_t dataElementSize,
            SetDataOptions options) override;

        std::variant<bgfx::IndexBufferHandle, bgfx::DynamicIndexBufferHandle> m_handle;
    };
}

//////////////////////////////////////////////////////////////////
// VERTEX BUFFER												//
//////////////////////////////////////////////////////////////////
namespace Xna {
    // Helper interno para converter Xna::VertexDeclaration -> bgfx::VertexLayout
    bgfx::VertexLayout ConvertToBgfxLayout(const Xna::VertexDeclaration& declaration);

    struct BgfxVertexBufferImpl final : VertexBuffer::Impl {
        ~BgfxVertexBufferImpl() override;

        void Init() override;
        void Bind(uint8_t stream) const override;
        void SetData(size_t offsetInBytes, const void* data, size_t startIndex,
            size_t elementCount, size_t vertexStride, SetDataOptions options) override;

        bgfx::VertexLayout m_bgfxLayout;
        std::variant<bgfx::VertexBufferHandle, bgfx::DynamicVertexBufferHandle> m_handle;
    };
}

//////////////////////////////////////////////////////////////////
// GRAPHICS ADAPTER												//
//////////////////////////////////////////////////////////////////
namespace Xna {
    struct BgfxGraphicsAdapterImpl final : GraphicsAdapter::Impl {
        explicit BgfxGraphicsAdapterImpl(SDL_DisplayID displayId, bool isPrimary);

        DisplayMode GetCurrentDisplayMode() const override;
        void RefreshHardwareInfo() override;

        static std::vector<std::shared_ptr<GraphicsAdapter::Impl>> EnumerateAdapters();

        SDL_DisplayID m_displayId{ 0 };
        bool m_hardwareInfoLoaded{ false };
    };
}

//////////////////////////////////////////////////////////////////
// TEXTURE2D													//
//////////////////////////////////////////////////////////////////
namespace Xna {
    struct BgfxTexture2DImpl final : Texture2D::Impl {
        ~BgfxTexture2DImpl() override;

        void Init() override;
        void Bind(uint8_t stage, uint16_t samplerHandle) const override;

        void SetData(
            size_t level, const Rectangle* rect,
            const void* data, size_t startIndex,
            size_t elementCount, size_t dataElementSize) override;

        bgfx::TextureHandle m_handle{ bgfx::kInvalidHandle };
    };
}

//////////////////////////////////////////////////////////////////
// TEXTURE3D													//
//////////////////////////////////////////////////////////////////
namespace Xna {
    struct BgfxTexture3DImpl final : Texture3D::Impl {
        ~BgfxTexture3DImpl() override;

        void Init() override;
        void Bind(uint8_t stage, uint16_t samplerHandle) const override;

        void SetData(
            size_t level, size_t left, size_t top, size_t right,
            size_t bottom, size_t front, size_t back,
            const void* data, size_t startIndex,
            size_t elementCount, size_t dataElementSize) override;

        bgfx::TextureHandle m_handle{ bgfx::kInvalidHandle };
    };
}

//////////////////////////////////////////////////////////////////
// TEXTURE CUBE													//
//////////////////////////////////////////////////////////////////
namespace Xna {
    struct BgfxTextureCubeImpl final : TextureCube::Impl {
        ~BgfxTextureCubeImpl() override;

        void Init() override;
        void Bind(uint8_t stage, uint16_t samplerHandle) const override;

        void SetData(
            CubeMapFace cubeMapFace,
            size_t level, const Rectangle* rect,
            const void* data, size_t startIndex,
            size_t elementCount, size_t dataElementSize) override;

        bgfx::TextureHandle m_handle{ bgfx::kInvalidHandle };
    };
}

//////////////////////////////////////////////////////////////////
// RENDERTARGET 2D												//
//////////////////////////////////////////////////////////////////
namespace Xna {
    struct BgfxRenderTarget2DImpl final : RenderTarget2D::Impl {
        ~BgfxRenderTarget2DImpl() override;

        void Init() override;
        void Bind(uint8_t stage, uint16_t samplerHandle) const override;
        void BindAsTarget(uint16_t viewId) const override;

        void SetData(
            size_t level, const Rectangle* rect,
            const void* data, size_t startIndex,
            size_t elementCount, size_t dataElementSize) override;

        bgfx::TextureHandle m_colorHandle{ bgfx::kInvalidHandle };
        bgfx::FrameBufferHandle m_fbHandle{ bgfx::kInvalidHandle };
    };
}

//////////////////////////////////////////////////////////////////
// RENDER TARGET CUBE											//
//////////////////////////////////////////////////////////////////
namespace Xna {
    struct BgfxRenderTargetCubeImpl final : RenderTargetCube::Impl {
        ~BgfxRenderTargetCubeImpl() override;

        void Init() override;
        void Bind(uint8_t stage, uint16_t samplerHandle) const override;
        void BindAsTarget(uint16_t viewId, CubeMapFace face) const override;

        void SetData(
            CubeMapFace cubeMapFace,
            size_t level, const Rectangle* rect,
            const void* data, size_t startIndex,
            size_t elementCount, size_t dataElementSize) override;

        bgfx::TextureHandle m_cubeHandle{ bgfx::kInvalidHandle };
        bgfx::TextureHandle m_depthHandle{ bgfx::kInvalidHandle };
        std::array<bgfx::FrameBufferHandle, 6> m_fbHandles{
            bgfx::kInvalidHandle, bgfx::kInvalidHandle, bgfx::kInvalidHandle,
            bgfx::kInvalidHandle, bgfx::kInvalidHandle, bgfx::kInvalidHandle
        };
    };
}