#pragma once

#include "Impls.hpp"
#include <variant>
#include <bgfx/bgfx.h>
#include <SDL3/SDL.h>
#include <Xna/Macros/Platform.hpp>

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

///-------------------------------------------------------------///
/// Estruturas e funções auxiliares								///
///-------------------------------------------------------------///
namespace Xna {
	struct BgfxColor {
		constexpr BgfxColor() = default;

		constexpr BgfxColor(Color color) {
			uint32_t xnaColor = color.PackedValue();
			uint32_t bgfxColor = ((xnaColor & 0x000000FF) << 24) | // R
				((xnaColor & 0x0000FF00) << 8) | // G
				((xnaColor & 0x00FF0000) >> 8) | // B
				((xnaColor & 0xFF000000) >> 24);  // A

			value = bgfxColor;
		}

		constexpr operator uint32_t() const noexcept { return value; }

		uint32_t value{0};
	};

	struct BgfxBlend {
		static constexpr uint64_t Zero = BGFX_STATE_BLEND_ZERO;
		static constexpr uint64_t One = BGFX_STATE_BLEND_ONE;
		static constexpr uint64_t SourceColor = BGFX_STATE_BLEND_SRC_COLOR;
		static constexpr uint64_t InverseSourceColor = BGFX_STATE_BLEND_INV_SRC_COLOR;
		static constexpr uint64_t SourceAlpha = BGFX_STATE_BLEND_SRC_ALPHA;
		static constexpr uint64_t InverseSourceAlpha = BGFX_STATE_BLEND_INV_SRC_ALPHA;
		static constexpr uint64_t DestinationAlpha = BGFX_STATE_BLEND_DST_ALPHA;
		static constexpr uint64_t InverseDestinationAlpha = BGFX_STATE_BLEND_INV_DST_ALPHA;
		static constexpr uint64_t DestinationColor = BGFX_STATE_BLEND_DST_COLOR;
		static constexpr uint64_t InverseDestinationColor = BGFX_STATE_BLEND_INV_DST_COLOR;
		static constexpr uint64_t SourceAlphaSaturation = BGFX_STATE_BLEND_SRC_ALPHA_SAT;
		static constexpr uint64_t BlendFactor = BGFX_STATE_BLEND_FACTOR;
		static constexpr uint64_t InverseBlendFactor = BGFX_STATE_BLEND_INV_FACTOR;

		constexpr BgfxBlend() = default;
		constexpr BgfxBlend(Blend blend) {
			switch (blend) {
			case Xna::Blend::Zero:                    value = Zero; break;
			case Xna::Blend::One:                     value = One; break;
			case Xna::Blend::SourceColor:             value = SourceColor; break;
			case Xna::Blend::InverseSourceColor:      value = InverseSourceColor; break;
			case Xna::Blend::SourceAlpha:             value = SourceAlpha; break;
			case Xna::Blend::InverseSourceAlpha:      value = InverseSourceAlpha; break;
			case Xna::Blend::DestinationAlpha:        value = DestinationAlpha; break;
			case Xna::Blend::InverseDestinationAlpha: value = InverseDestinationAlpha; break;
			case Xna::Blend::DestinationColor:        value = DestinationColor; break;
			case Xna::Blend::InverseDestinationColor: value = InverseDestinationColor; break;
			case Xna::Blend::SourceAlphaSaturation:   value = SourceAlphaSaturation; break;
			case Xna::Blend::BlendFactor:             value = BlendFactor; break;
			case Xna::Blend::InverseBlendFactor:      value = InverseBlendFactor; break;
			default:                                  value = One; break;
			}
		}

		constexpr operator uint64_t() const noexcept { return value; }
		uint64_t value{ BGFX_STATE_BLEND_ONE };
	};

	struct BgfxBlendOperation {
		static constexpr uint64_t Add = BGFX_STATE_BLEND_EQUATION_ADD;
		static constexpr uint64_t Subtract = BGFX_STATE_BLEND_EQUATION_SUB;
		static constexpr uint64_t ReverseSubtract = BGFX_STATE_BLEND_EQUATION_REVSUB;
		static constexpr uint64_t Min = BGFX_STATE_BLEND_EQUATION_MIN;
		static constexpr uint64_t Max = BGFX_STATE_BLEND_EQUATION_MAX;

		constexpr operator uint64_t() const noexcept { return state; }

		constexpr BgfxBlendOperation() = default;
		constexpr BgfxBlendOperation(BlendFunction op) {
			switch (op) {
			case BlendFunction::Add:
				state = BgfxBlendOperation::Add;
				break;
			case BlendFunction::Subtract:
				state = BgfxBlendOperation::Subtract;
				break;
			case BlendFunction::ReverseSubtract:
				state = BgfxBlendOperation::ReverseSubtract;
				break;
			case BlendFunction::Min:
				state = BgfxBlendOperation::Min;
				break;
			case BlendFunction::Max:
				state = BgfxBlendOperation::Max;
				break;
			}
		}

		uint64_t state{ 0 };
	};

	struct BgfxColorWriteChannel {
		static constexpr uint64_t Red = BGFX_STATE_WRITE_R;
		static constexpr uint64_t Green = BGFX_STATE_WRITE_G;
		static constexpr uint64_t Blue = BGFX_STATE_WRITE_B;
		static constexpr uint64_t Alpha = BGFX_STATE_WRITE_A;
		static constexpr uint64_t All = BGFX_STATE_WRITE_RGB | BGFX_STATE_WRITE_A;

		constexpr BgfxColorWriteChannel() = default;

		constexpr BgfxColorWriteChannel(ColorWriteChannels channel) {
			if (channel == ColorWriteChannels::None)
				return;

			if (channel == ColorWriteChannels::All) {
				state |= All;
			}
			else {
				const auto mask = static_cast<int>(channel);
				state |= (mask & static_cast<int>(ColorWriteChannels::Red)) ? Red : 0;
				state |= (mask & static_cast<int>(ColorWriteChannels::Green)) ? Green : 0;
				state |= (mask & static_cast<int>(ColorWriteChannels::Blue)) ? Blue : 0;
				state |= (mask & static_cast<int>(ColorWriteChannels::Alpha)) ? Alpha : 0;
			}
		}

		constexpr operator uint64_t() const noexcept { return state; }
		uint64_t state{ 0 };
	};

	struct BgfxBlendState {
		static constexpr uint64_t OpaqueFlags = BGFX_STATE_WRITE_RGB | BGFX_STATE_WRITE_A;

		static constexpr uint64_t AlphaBlendFlags = (BGFX_STATE_WRITE_RGB | BGFX_STATE_WRITE_A) |
			BGFX_STATE_BLEND_FUNC_SEPARATE(BGFX_STATE_BLEND_ONE, BGFX_STATE_BLEND_INV_SRC_ALPHA, BGFX_STATE_BLEND_ONE, BGFX_STATE_BLEND_INV_SRC_ALPHA);

		static constexpr uint64_t NonPremultipliedFlags = (BGFX_STATE_WRITE_RGB | BGFX_STATE_WRITE_A) |
			BGFX_STATE_BLEND_FUNC_SEPARATE(BGFX_STATE_BLEND_SRC_ALPHA, BGFX_STATE_BLEND_INV_SRC_ALPHA, BGFX_STATE_BLEND_SRC_ALPHA, BGFX_STATE_BLEND_INV_SRC_ALPHA);

		static constexpr uint64_t AdditiveFlags = (BGFX_STATE_WRITE_RGB | BGFX_STATE_WRITE_A) |
			BGFX_STATE_BLEND_FUNC(BGFX_STATE_BLEND_ONE, BGFX_STATE_BLEND_ONE);

		constexpr BgfxBlendState(BlendState const& b) {
			//Se false instrui o bgfx a manter BlendEnable = FALSE no Direct3D 11,
			//evitando blending desnecessário em objetos 3D opacos.
			const bool isOpaque =
				b.ColorSourceBlend == Blend::One &&
				b.ColorDestinationBlend == Blend::Zero &&
				b.AlphaSourceBlend == Blend::One &&
				b.AlphaDestinationBlend == Blend::Zero &&
				b.ColorBlendFunction == BlendFunction::Add &&
				b.AlphaBlendFunction == BlendFunction::Add;

			if (!isOpaque) {
				const BgfxBlend srcRgb = b.ColorSourceBlend;
				const BgfxBlend destRgb = b.ColorDestinationBlend;
				const BgfxBlend srcAlp = b.AlphaSourceBlend;
				const BgfxBlend destAlp = b.AlphaDestinationBlend;

				state |= BGFX_STATE_BLEND_FUNC_SEPARATE(srcRgb, destRgb, srcAlp, destAlp);
			}

			//XNA suporta ColorWriteChannels0..3
			//bgfx suporta apenas uma máscara por draw
			state |= BgfxColorWriteChannel(b.ColorWriteChannels);

			const BgfxBlendOperation rgbOp = b.ColorBlendFunction;
			const BgfxBlendOperation alphaOp = b.AlphaBlendFunction;

			// 3: Definir a operação
			if (rgbOp != alphaOp)
				state |= BGFX_STATE_BLEND_EQUATION_SEPARATE(rgbOp, alphaOp);
			else if (rgbOp != BgfxBlendOperation::Add) //Add é o padrão no bgfx
				state |= rgbOp;

			blendFactor = BgfxColor(b.BlendFactor);

			
		}

		constexpr BgfxBlendState(uint64_t s, uint32_t bf) : state(s), blendFactor(bf) {}

		constexpr BgfxBlendState() = default;
		constexpr operator uint64_t() const noexcept { return state; }

		uint64_t state{ 0 };
		uint32_t blendFactor{ 0 };
	};

	struct BgfxTextureAddressMode {
		enum Mode {
			U, V, W
		};

		constexpr BgfxTextureAddressMode(TextureAddressMode address, Mode mode) {

			if (mode == U) {
				switch (address)
				{
				case TextureAddressMode::Wrap:
					//Default
					break;
				case TextureAddressMode::Mirror:
					state |= BGFX_SAMPLER_U_MIRROR;
					break;
				case TextureAddressMode::Clamp:
					state |= BGFX_SAMPLER_U_CLAMP;
					break;
				case TextureAddressMode::Border:
					state |= BGFX_SAMPLER_U_BORDER;
					break;
				default:
					break;
				}
			}

			if (mode == V) {
				switch (address)
				{
				case TextureAddressMode::Wrap:
					//Default
					break;
				case TextureAddressMode::Mirror:
					state |= BGFX_SAMPLER_V_MIRROR;
					break;
				case TextureAddressMode::Clamp:
					state |= BGFX_SAMPLER_V_CLAMP;
					break;
				case TextureAddressMode::Border:
					state |= BGFX_SAMPLER_V_BORDER;
					break;
				default:
					break;
				}
			}

			if (mode == W) {
				switch (address)
				{
				case TextureAddressMode::Wrap:
					//Default
					break;
				case TextureAddressMode::Mirror:
					state |= BGFX_SAMPLER_W_MIRROR;
					break;
				case TextureAddressMode::Clamp:
					state |= BGFX_SAMPLER_W_CLAMP;
					break;
				case TextureAddressMode::Border:
					state |= BGFX_SAMPLER_W_BORDER;
					break;
				default:
					break;
				}
			}
		}

		constexpr BgfxTextureAddressMode() = default;
		constexpr operator uint32_t() const noexcept { return state; }
		uint32_t state{ 0 };
	};

	struct BgfxTextureFilter {
		constexpr BgfxTextureFilter(TextureFilter const& f) {
			switch (f) {
			case TextureFilter::Point:
				state |= BGFX_SAMPLER_MIN_POINT | BGFX_SAMPLER_MAG_POINT | BGFX_SAMPLER_MIP_POINT;
				break;
			case TextureFilter::Anisotropic:
				// Nota: No bgfx, o filtro anisotrópico geralmente assume linear como base
				state |= BGFX_SAMPLER_MIN_ANISOTROPIC | BGFX_SAMPLER_MAG_ANISOTROPIC;
				break;
			case TextureFilter::LinearMipPoint:
				// Min/Mag são lineares por padrão, forçamos apenas o Mip como Point
				state |= BGFX_SAMPLER_MIP_POINT;
				break;
			case TextureFilter::PointMipLinear:
				// Mip é linear por padrão, forçamos Min/Mag como Point
				state |= BGFX_SAMPLER_MIN_POINT | BGFX_SAMPLER_MAG_POINT;
				break;
			case TextureFilter::MinLinearMagPointMipLinear:
				state |= BGFX_SAMPLER_MAG_POINT;
				break;
			case TextureFilter::MinLinearMagPointMipPoint:
				state |= BGFX_SAMPLER_MAG_POINT | BGFX_SAMPLER_MIP_POINT;
				break;
			case TextureFilter::MinPointMagLinearMipLinear:
				state |= BGFX_SAMPLER_MIN_POINT;
				break;
			case TextureFilter::MinPointMagLinearMipPoint:
				state |= BGFX_SAMPLER_MIN_POINT | BGFX_SAMPLER_MIP_POINT;
				break;
			case TextureFilter::Linear:
			default:
				state |= 0;
			}
		}

		constexpr BgfxTextureFilter() = default;
		constexpr operator uint32_t() const noexcept { return state; }
		uint32_t state{ 0 };
	};

	struct BgfxSamplerState {
		constexpr BgfxSamplerState(SamplerState const& s) {
			state |= BgfxTextureAddressMode(s.AddressU, BgfxTextureAddressMode::U);
			state |= BgfxTextureAddressMode(s.AddressV, BgfxTextureAddressMode::V);
			state |= BgfxTextureAddressMode(s.AddressW, BgfxTextureAddressMode::W);
			state |= BgfxTextureFilter(s.Filter);
		}

		constexpr BgfxSamplerState() = default;
		constexpr operator uint32_t() const noexcept { return state; }
		uint32_t state{ 0 };
	};

	struct BgfxCompareFunction {

		constexpr BgfxCompareFunction(CompareFunction func) {
			switch (func) {
			case CompareFunction::Never:        state = BGFX_STATE_DEPTH_TEST_NEVER; break;
			case CompareFunction::Less:         state = BGFX_STATE_DEPTH_TEST_LESS; break;
			case CompareFunction::Equal:        state = BGFX_STATE_DEPTH_TEST_EQUAL; break;
			case CompareFunction::LessEqual:    state = BGFX_STATE_DEPTH_TEST_LEQUAL; break;
			case CompareFunction::Greater:      state = BGFX_STATE_DEPTH_TEST_GREATER; break;
			case CompareFunction::NotEqual:     state = BGFX_STATE_DEPTH_TEST_NOTEQUAL; break;
			case CompareFunction::GreaterEqual: state = BGFX_STATE_DEPTH_TEST_GEQUAL; break;
			case CompareFunction::Always:       state = BGFX_STATE_DEPTH_TEST_ALWAYS; break;
			default: state = BGFX_STATE_DEPTH_TEST_LEQUAL; break;
			}
		}

		constexpr BgfxCompareFunction() = default;
		constexpr operator uint64_t() const noexcept { return state; }
		uint64_t state{ 0 };
	};

	struct BgfxStencilCompareFunction {
		constexpr BgfxStencilCompareFunction(CompareFunction func) {
			switch (func) {
			case CompareFunction::Never:        state = BGFX_STENCIL_TEST_NEVER; break;
			case CompareFunction::Less:         state = BGFX_STENCIL_TEST_LESS; break;
			case CompareFunction::Equal:        state = BGFX_STENCIL_TEST_EQUAL; break;
			case CompareFunction::LessEqual:    state = BGFX_STENCIL_TEST_LEQUAL; break;
			case CompareFunction::Greater:      state = BGFX_STENCIL_TEST_GREATER; break;
			case CompareFunction::NotEqual:     state = BGFX_STENCIL_TEST_NOTEQUAL; break;
			case CompareFunction::GreaterEqual: state = BGFX_STENCIL_TEST_GEQUAL; break;
			case CompareFunction::Always:       state = BGFX_STENCIL_TEST_ALWAYS; break;
			default:                            state = BGFX_STENCIL_TEST_ALWAYS; break;
			}
		}

		constexpr BgfxStencilCompareFunction() = default;
		constexpr operator uint32_t() const noexcept { return state; }
		uint32_t state{ BGFX_STENCIL_TEST_ALWAYS };
	};

	struct BgfxStencilOperation {
		constexpr BgfxStencilOperation(StencilOperation op, uint32_t shift) {
			uint32_t val = 0;
			switch (op) {
			case StencilOperation::Keep:                val = BGFX_STENCIL_OP_FAIL_S_KEEP; break;
			case StencilOperation::Zero:                val = BGFX_STENCIL_OP_FAIL_S_ZERO; break;
			case StencilOperation::Replace:             val = BGFX_STENCIL_OP_FAIL_S_REPLACE; break;
			case StencilOperation::IncrementSaturation: val = BGFX_STENCIL_OP_FAIL_S_INCRSAT; break;
			case StencilOperation::DecrementSaturation: val = BGFX_STENCIL_OP_FAIL_S_DECRSAT; break;
			case StencilOperation::Invert:              val = BGFX_STENCIL_OP_FAIL_S_INVERT; break;
			case StencilOperation::Increment:           val = BGFX_STENCIL_OP_FAIL_S_INCR; break;
			case StencilOperation::Decrement:           val = BGFX_STENCIL_OP_FAIL_S_DECR; break;
			}
			state = val << shift;
		}

		constexpr BgfxStencilOperation() = default;
		constexpr operator uint32_t() const noexcept { return state; }
		uint32_t state{ 0 };
	};

	struct BgfxDepthStencilState {
		constexpr BgfxDepthStencilState(DepthStencilState const& depth) {
			depthBuffer = 0; // Não ativar BGFX_STATE_DEPTH_TEST_LESS incondicionalmente!

			if (depth.DepthBufferEnable) {
				depthBuffer |= BgfxCompareFunction(depth.DepthBufferFunction);
				if (depth.DepthBufferWriteEnable) {
					depthBuffer |= BGFX_STATE_WRITE_Z;
				}
			}

			// --- STENCIL SECTION ---
			if (depth.StencilEnable) {
				// Front Face
				frontStencil = BGFX_STENCIL_FUNC_REF(depth.ReferenceStencil)
					| BGFX_STENCIL_FUNC_RMASK(depth.StencilMask)
					| BgfxStencilCompareFunction(depth.StencilFunction)
					| BgfxStencilOperation(depth.StencilFail, 0)             // SFail
					| BgfxStencilOperation(depth.StencilDepthBufferFail, 4)  // ZFail
					| BgfxStencilOperation(depth.StencilPass, 8);            // Pass

				// Back Face (CCW)
				backStencil = BGFX_STENCIL_NONE;
				if (depth.TwoSidedStencilMode) {
					backStencil = BGFX_STENCIL_FUNC_REF(depth.ReferenceStencil)
						| BGFX_STENCIL_FUNC_RMASK(depth.StencilMask)
						| BgfxStencilCompareFunction(depth.CounterClockwiseStencilFunction)
						| BgfxStencilOperation(depth.CounterClockwiseStencilFail, 0)
						| BgfxStencilOperation(depth.CounterClockwiseStencilDepthBufferFail, 4)
						| BgfxStencilOperation(depth.CounterClockwiseStencilPass, 8);
				}

				// Nota: O Write Mask é global para o stencil no bgfx
				// Talvez precisamos gerenciar o write mask via bgfx::setState se for complexo, 
				// mas geralmente setStencil deve resolver.
			}
		}

		constexpr BgfxDepthStencilState() = default;
		constexpr operator uint64_t() const noexcept { return depthBuffer; }

		//fStencil = Front Face
		//bStencil = Back Face (CounterClockWise)
		//bgfx::setStencil(fStencil, bStencil);
		uint64_t depthBuffer{ 0 };
		uint32_t frontStencil{ BGFX_STENCIL_NONE };
		uint32_t backStencil{ BGFX_STENCIL_NONE };
	};

	struct BgfxRasterizerState {
		constexpr BgfxRasterizerState(RasterizerState const& rasterizer) {
			if (rasterizer.MultiSampleAntiAlias)
				state |= BGFX_STATE_MSAA;

			const auto cullMode = rasterizer.CullMode;

			//None: Comportamento padrão do bgfx.
			if (cullMode == CullMode::CullClockwiseFace)
				state |= BGFX_STATE_CULL_CW;
			else if (cullMode == CullMode::CullCounterClockwiseFace)
				state |= BGFX_STATE_CULL_CCW;

			const auto fillMode = rasterizer.FillMode;

			// Solid é comportamento padrão do bgfx.
			// O bgfx não possui flag per-draw de preenchimento de polígono (D3D11_FILL_WIREFRAME).
			// Usar BGFX_STATE_PT_LINES altera a topologia dos índices de triângulos para pares de linhas, 
			// conectando vértices errados em malhas indexadas.
			// Para wireframe real no bgfx, usa-se bgfx::setDebug(BGFX_DEBUG_WIREFRAME) globalmente
			// ou um shader/buffer de linhas dedicado.
			if (fillMode == FillMode::WireFrame) {
				bgfx::setDebug(BGFX_DEBUG_WIREFRAME);
				//state |= BGFX_STATE_PT_LINES;
			}

			scissorTestEnable = rasterizer.ScissorTestEnable;
			depthBias = rasterizer.DepthBias;
			slopeScaleDepthBias = rasterizer.SlopeScaleDepthBias;
		}

		constexpr BgfxRasterizerState() = default;
		constexpr operator uint64_t() const noexcept { return state; }

		uint64_t state{ 0 };

		// Para habilitar (equivalente a ScissorTestEnable = true)
		//bgfx::setScissor(x, y, width, height);
		// Para desabilitar (equivalente a ScissorTestEnable = false)
		//bgfx::setScissor(); // Chama sem argumentos ou com zeros
		bool scissorTestEnable{ false };

		//Não existe uma função no bgfx para aplicar o bias
		//1. aplicar o bias manualmente no Vertex Shader da passagem de sombra ou no Fragment Shader durante a comparação.
		float depthBias{ 0 };
		float slopeScaleDepthBias{ 0 };
	};	

	static std::vector<uint8_t> GetPlatformShaderByte(std::filesystem::path rootPath, std::string_view file) {		
		std::filesystem::path path = "engine/shaders/";
		const auto renderer = bgfx::getRendererType();

#if PLATFORM_WINDOWS
		XNPP_CORE_ASSERT(renderer == bgfx::RendererType::Direct3D11
			|| renderer == bgfx::RendererType::Direct3D12, "Invalid renderer type for Windows.");

		path = path / "windows/" / std::format("{}_dx11.bin", file);

#elif PLATFORM_LINUX
		XNPP_CORE_ASSERT((renderer == bgfx::RendererType::Vulkan ||
			renderer == bgfx::RendererType::OpenGL ||
			renderer == bgfx::RendererType::OpenGLES), "Invalid renderer type for Linux.");

		if (renderer == bgfx::RendererType::Vulkan)
			path = path / "linux/" / std::format("{}_vk.bin", file);
		else
			path = path / "linux/" / std::format("{}_gl.bin", file);
#endif
		
		auto fileStream = FileStream(path, FileMode::Open);		
		std::vector<uint8_t> buffer(fileStream.Length());

		fileStream.Read(buffer, 0, buffer.size());

		return buffer;
	}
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
		~BgfxSpriteBatchImpl() override;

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
		
		void applyViewTransform(uint16_t viewId) const {
			float width = 800.0f;
			float height = 600.0f;

			if (m_graphicsDevice) {
				const auto vp = m_graphicsDevice->Viewport();
				width = static_cast<float>(vp.Width);
				height = static_cast<float>(vp.Height);
			}

			const Matrix view = Matrix::Identity();
			// Mapeia (0,0) no canto superior esquerdo e (width, height) no canto inferior direito
			const Matrix proj = Matrix::CreateOrthographicOffCenter(0.0f, width, height, 0.0f, 0.0f, 1.0f);

			bgfx::setViewTransform(viewId, &view.M11, &proj.M11);
		}		

		bool m_beginCalled{ false };
		uint32_t m_currentSpriteCount{ 0 };
		BgfxBlendState m_blendState{};
		BgfxSamplerState m_samplerState{};
		BgfxDepthStencilState m_depthStencilState{};
		BgfxRasterizerState m_rasterizerState{};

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

		void ApplyViewport();
		uint32_t GetBgfxResetFlags() const;
		uint64_t GetPrimitiveTopologyFlags(PrimitiveType type) const;

		uint16_t m_currentViewId{ 0 };
		uint16_t m_nextViewId{ 1 };
		bool m_ownsBgfxContext{ false };
		uint16_t m_activeProgramHandle{ bgfx::kInvalidHandle };
	};
}

//////////////////////////////////////////////////////////////////
// EFFECT														//
//////////////////////////////////////////////////////////////////
namespace Xna {
	struct BgfxEffectParameterImpl final : EffectParameter::Impl {
		~BgfxEffectParameterImpl() override {			
			if (bgfx::isValid(m_uniformHandle)) {
				bgfx::destroy(m_uniformHandle);
			}
		}

		void Apply(uint8_t& textureStageCounter) override;

		bgfx::UniformHandle m_uniformHandle{ bgfx::kInvalidHandle };
		bgfx::UniformType::Enum m_bgfxType{ bgfx::UniformType::Vec4 };
		uint16_t m_numElements{ 1 };
	};

	struct BgfxEffectPassImpl final : EffectPass::Impl {
		~BgfxEffectPassImpl() override = default; // Posse exclusiva do BgfxEffectImpl

		void Apply() override;
		bgfx::ProgramHandle m_programHandle{ bgfx::kInvalidHandle };
	};

	struct BgfxEffectImpl final : Effect::Impl {
		~BgfxEffectImpl() override {
			if (bgfx::isValid(m_programHandle)) {
				if (m_graphicsDevice) {
					auto deviceImpl = static_cast<BgfxGraphicsDeviceImpl*>(m_graphicsDevice->GetImpl());
					if (deviceImpl && deviceImpl->m_activeProgramHandle == m_programHandle.idx) {
						deviceImpl->m_activeProgramHandle = BGFX_INVALID_HANDLE;
					}
				}
				bgfx::destroy(m_programHandle);
				m_programHandle = BGFX_INVALID_HANDLE;
			}
		}

		void Init(
			std::span<const uint8_t> vsCode,
			std::span<const uint8_t> fsCode,
			std::weak_ptr<Effect::Impl> owner = {});

		bgfx::ProgramHandle m_programHandle{ bgfx::kInvalidHandle };
	};
}
