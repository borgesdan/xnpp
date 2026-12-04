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
		void Bind(uint32_t firstIndex, uint32_t numIndices) const override;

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
		void Bind(uint8_t stream, uint32_t startVertex, uint32_t numVertices) const override;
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

		intptr_t GetNativeHandle() const override { return static_cast<intptr_t>(m_handle.idx); }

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

		intptr_t GetNativeHandle() const override { return static_cast<intptr_t>(m_colorHandle.idx); }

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

//////////////////////////////////////////////////////////////////
// SPRITE BATCH													//
//////////////////////////////////////////////////////////////////
namespace Xna {
	struct SpriteVertex {
		float x, y, z;
		uint32_t color;
		float u, v;

		static void init() {
			ms_layout
				.begin()
				.add(bgfx::Attrib::Position, 3, bgfx::AttribType::Float)
				.add(bgfx::Attrib::Color0, 4, bgfx::AttribType::Uint8, true)
				.add(bgfx::Attrib::TexCoord0, 2, bgfx::AttribType::Float)
				.end();
		}

		static bgfx::VertexLayout ms_layout;
	};	

	struct Sprite {
		float x, y, width, height;
		float u1, v1, u2, v2;
		float originX, originY;
		float scaleX, scaleY;
		float layerDepth;
		float m00, m01;
		float m10, m11;
		float m02, m12;
		uint32_t color;
		uint8_t effects;
		bgfx::TextureHandle texture;
	};

	struct BgfxSpriteBatchImpl final : SpriteBatch::Impl {
		~BgfxSpriteBatchImpl() override {
			if (bgfx::isValid(m_vb)) bgfx::destroy(m_vb);
			if (bgfx::isValid(m_ib)) bgfx::destroy(m_ib);
			if (bgfx::isValid(m_textureUniform)) bgfx::destroy(m_textureUniform);
			if (bgfx::isValid(m_program)) bgfx::destroy(m_program);
		}

		void Init() override;

		void Begin(
			SpriteSortMode sortMode,
			const BlendState* blendState,
			const SamplerState* samplerState,
			const DepthStencilState* depthStencilState,
			const RasterizerState* rasterizerState,
			const Effect* effect,
			const Matrix* transformMatrix) override;

		void Draw(
			Texture2D const& texture,
			Vector2 position,
			Color color,
			const Rectangle* sourceRectangle,
			float rotationInRadians,
			Vector2 origin,
			Vector2 scale,
			SpriteEffects effects,
			float layerDepth) override;

		void End() override;

		void flush();
		void immediateFlush(Sprite const& sprite);
		void sortSprites();
		void updateSpriteVerticesDirect(SpriteVertex* target, Sprite const& s);


		bool m_beginCalled{ false };
		uint32_t m_currentSpriteCount{ 0 };
		uint64_t m_blendState{ 0 };
		uint32_t m_blendFactor{ 0 };
		uint32_t m_samplerState{ 0 };
		uint64_t m_depthStencilBuffer{ 0 };
		uint32_t m_depthStencilFrontStencil{ BGFX_STENCIL_NONE };
		uint32_t m_depthStencilBackStencil{ BGFX_STENCIL_NONE };
		uint64_t m_rasterizerState{ 0 };

		SpriteSortMode m_sortMode{ SpriteSortMode::Deferred };
		Matrix m_transformMatrix{ Matrix::Identity() };

		bgfx::ProgramHandle m_program{ bgfx::kInvalidHandle };
		bgfx::UniformHandle m_textureUniform{ bgfx::kInvalidHandle };
		bgfx::TextureHandle m_currentTexture{ bgfx::kInvalidHandle };
		bgfx::DynamicIndexBufferHandle m_ib{ bgfx::kInvalidHandle };
		bgfx::DynamicVertexBufferHandle m_vb{ bgfx::kInvalidHandle };
		bgfx::VertexLayout m_layout;

		std::vector<Sprite> m_sprites;
		std::vector<uint32_t> m_spriteIndices;

		static constexpr uint16_t MAX_SPRITES = 2048;
		static constexpr uint16_t MAX_VERTICES = MAX_SPRITES * 4;
		static constexpr uint16_t MAX_INDICES = MAX_SPRITES * 6;
	};
}

//////////////////////////////////////////////////////////////////
// EFFECT														//
//////////////////////////////////////////////////////////////////
namespace Xna {
	struct BgfxEffectParameterImpl final : EffectParameter::Impl {
		~BgfxEffectParameterImpl() override;
		void Apply(uint8_t& textureStageCounter) override;

		bgfx::UniformHandle m_uniformHandle{ bgfx::kInvalidHandle };
		bgfx::UniformType::Enum m_bgfxType{ bgfx::UniformType::Vec4 };
		uint16_t m_numElements{ 1 };
	};

	struct BgfxEffectPassImpl final : EffectPass::Impl {
		void Apply() override;
		bgfx::ProgramHandle m_programHandle{ bgfx::kInvalidHandle };
	};

	struct BgfxEffectImpl final : Effect::Impl {
		~BgfxEffectImpl() override;
		void Init(std::span<const uint8_t> vsCode, std::span<const uint8_t> fsCode);

		bgfx::ProgramHandle m_programHandle{ bgfx::kInvalidHandle };
	};
}

//////////////////////////////////////////////////////////////////
// GRAPHICS DEVICE												//
//////////////////////////////////////////////////////////////////
namespace Xna {
	struct BgfxGraphicsDeviceImpl final : GraphicsDevice::Impl {
		~BgfxGraphicsDeviceImpl() override;

		void Init() override;
		void Clear(ClearOptions options, Color const& color, float depth, int32_t stencil) override;
		void Present() override;
		void Reset(Xna::PresentationParameters const& presentationParameters) override;

		void SetRenderTarget(RenderTarget2D const& renderTarget) override;
		void SetRenderTarget(RenderTargetCube const& renderTarget, CubeMapFace cubeMapFace) override;

		void SetVertexBuffer(VertexBuffer const& vertexBuffer, uint32_t vertexOffset) override;
		void DrawPrimitives(PrimitiveType primitiveType, int32_t startVertex, int32_t primitiveCount) override;
		
		void DrawIndexedPrimitives(
			PrimitiveType primitiveType,
			int32_t baseVertex, int32_t minVertexIndex,
			int32_t numVertices, int32_t startIndex,
			int32_t primitiveCount) override;
		
		void DrawUserPrimitives(
			PrimitiveType primitiveType,
			const void* vertexData,
			size_t vertexDataLength,
			int32_t vertexOffset,
			int32_t primitiveCount,
			VertexDeclaration const& vertexDeclaration) override;

		void DrawUserIndexedPrimitives(
			PrimitiveType primitiveType,
			const void* vertexData,
			size_t vertexDataLength,
			int32_t vertexOffset,
			int32_t numVertices,
			const void* indexData,
			size_t indexDataLength,
			size_t indexElementSize,
			int32_t indexOffset,
			int32_t primitiveCount,
			VertexDeclaration const& vertexDeclaration) override;

		uint16_t CurrentViewId() const override { return m_currentViewId; }
		void SetActiveProgram(uint16_t handle) override { m_activeProgramHandle = handle; }

	private:
		void ApplyViewport();
		uint32_t GetBgfxResetFlags() const;
		uint64_t GetPrimitiveTopologyFlags(PrimitiveType type) const;

		uint16_t m_currentViewId{ 0 };
		uint16_t m_nextViewId{ 1 };
		bool m_ownsBgfxContext{ false };
		uint16_t m_activeProgramHandle{ bgfx::kInvalidHandle };
	};
}