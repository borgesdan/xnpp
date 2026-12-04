#include "../pch.hpp"
#include "BgfxGraphics.hpp"
#include <Xna/Macros/Platform.hpp>

///-------------------------------------------------------------///
/// Estruturas e funções auxiliares								///
///-------------------------------------------------------------///
namespace Xna {
	namespace {
		constexpr bgfx::TextureFormat::Enum SwapXnaSurfaceFormat(SurfaceFormat f) {
			switch (f)
			{
			case Xna::SurfaceFormat::Color:
				return bgfx::TextureFormat::RGBA8;
			case Xna::SurfaceFormat::Bgr565:
				return bgfx::TextureFormat::B5G6R5;
			case Xna::SurfaceFormat::Bgra5551:
				return bgfx::TextureFormat::BGR5A1;
			case Xna::SurfaceFormat::Bgra4444:
				return bgfx::TextureFormat::BGRA4;
			case Xna::SurfaceFormat::Dxt1:
				return bgfx::TextureFormat::BC1;
			case Xna::SurfaceFormat::Dxt3:
				return bgfx::TextureFormat::BC2;
			case Xna::SurfaceFormat::Dxt5:
				return bgfx::TextureFormat::BC3;
			case Xna::SurfaceFormat::Rgba1010102:
				return bgfx::TextureFormat::RGB10A2;
			case Xna::SurfaceFormat::Rg32:
				return bgfx::TextureFormat::RG32U;
			case Xna::SurfaceFormat::Rgba64:
				return bgfx::TextureFormat::RGBA32U;
			case Xna::SurfaceFormat::Alpha8:
				return bgfx::TextureFormat::A8;
			case Xna::SurfaceFormat::NormalizedByte2: //2 bytes normalizados (SNORM)
				return bgfx::TextureFormat::RG8S;
			case Xna::SurfaceFormat::NormalizedByte4: //4 bytes normalizados (SNORM)
				return bgfx::TextureFormat::RGBA8S;
			case Xna::SurfaceFormat::Single: //float 32-bit
				return bgfx::TextureFormat::R32F;
			case Xna::SurfaceFormat::Vector2: //2 floats
				return bgfx::TextureFormat::RG32F;
			case Xna::SurfaceFormat::Vector4: //4 floats
				return bgfx::TextureFormat::RGBA32F;
			case Xna::SurfaceFormat::HalfSingle: //half float
				return bgfx::TextureFormat::R16F;
			case Xna::SurfaceFormat::HalfVector2: //2 half floats
				return bgfx::TextureFormat::RG16F; //TODO: RG32U?
			case Xna::SurfaceFormat::HalfVector4: //4 half floats
				return bgfx::TextureFormat::RGBA16F; //TODO: RGBA32U
			case Xna::SurfaceFormat::HdrBlendable: //HDR 16-bit float RGBA
				return bgfx::TextureFormat::RGBA16F;
			case Xna::SurfaceFormat::Unknown:
			default:
				return bgfx::TextureFormat::Unknown;
			}
		}

		uint32_t GetElementCount(PrimitiveType type, int32_t primitiveCount) {
			switch (type) {
			case PrimitiveType::TriangleList:  return static_cast<uint32_t>(primitiveCount * 3);
			case PrimitiveType::TriangleStrip: return static_cast<uint32_t>(primitiveCount + 2);
			case PrimitiveType::LineList:      return static_cast<uint32_t>(primitiveCount * 2);
			case PrimitiveType::LineStrip:     return static_cast<uint32_t>(primitiveCount + 1);
			default:                           return 0;
			}
		}

		bgfx::Attrib::Enum ToBgfxAttrib(VertexElementUsage usage, uint32_t usageIndex) {
			switch (usage) {
			case VertexElementUsage::Position:          return bgfx::Attrib::Position;
			case VertexElementUsage::Normal:            return bgfx::Attrib::Normal;
			case VertexElementUsage::Tangent:           return bgfx::Attrib::Tangent;
			case VertexElementUsage::Binormal:          return bgfx::Attrib::Bitangent;
			case VertexElementUsage::Color:             return usageIndex == 0 ? bgfx::Attrib::Color0 : bgfx::Attrib::Color1;
			case VertexElementUsage::BlendIndices:      return bgfx::Attrib::Indices;
			case VertexElementUsage::BlendWeight:       return bgfx::Attrib::Weight;
			case VertexElementUsage::TextureCoordinate:
				return static_cast<bgfx::Attrib::Enum>(bgfx::Attrib::TexCoord0 + std::min<uint32_t>(usageIndex, 7));
			default:
				return bgfx::Attrib::Count;
			}
		}

		struct BgfxFormatInfo {
			uint8_t num;
			bgfx::AttribType::Enum type;
			bool normalized;
		};

		BgfxFormatInfo ToBgfxFormat(VertexElementFormat format) {
			switch (format) {
			case VertexElementFormat::Single:           return { 1, bgfx::AttribType::Float, false };
			case VertexElementFormat::Vector2:          return { 2, bgfx::AttribType::Float, false };
			case VertexElementFormat::Vector3:          return { 3, bgfx::AttribType::Float, false };
			case VertexElementFormat::Vector4:          return { 4, bgfx::AttribType::Float, false };
			case VertexElementFormat::Color:            return { 4, bgfx::AttribType::Uint8, true };
			case VertexElementFormat::Byte4:            return { 4, bgfx::AttribType::Uint8, false };
			case VertexElementFormat::Short2:           return { 2, bgfx::AttribType::Int16, false };
			case VertexElementFormat::Short4:           return { 4, bgfx::AttribType::Int16, false };
			case VertexElementFormat::NormalizedShort2: return { 2, bgfx::AttribType::Int16, true };
			case VertexElementFormat::NormalizedShort4: return { 4, bgfx::AttribType::Int16, true };
			case VertexElementFormat::HalfVector2:      return { 2, bgfx::AttribType::Half,  false };
			case VertexElementFormat::HalfVector4:      return { 4, bgfx::AttribType::Half,  false };
			default:
				XNPP_CORE_ASSERT(false, "VertexElementFormat invalido.");
				return { 0, bgfx::AttribType::Count, false };
			}
		}

		SurfaceFormat MapSDLFormatToSurface(SDL_PixelFormat sdlFormat) {
			switch (sdlFormat) {
			case SDL_PIXELFORMAT_RGBA8888:
			case SDL_PIXELFORMAT_XRGB8888:
				return SurfaceFormat::Color;
			case SDL_PIXELFORMAT_BGR565:
				return SurfaceFormat::Bgr565;
			case SDL_PIXELFORMAT_BGRA5551:
				return SurfaceFormat::Bgra5551;
			case SDL_PIXELFORMAT_BGRA4444:
				return SurfaceFormat::Bgra4444;
			default:
				return SurfaceFormat::Unknown;
			}
		}

		bgfx::TextureFormat::Enum ToBgfxTextureFormat(SurfaceFormat format) {
			switch (format) {
			case SurfaceFormat::Color:           return bgfx::TextureFormat::RGBA8;
			case SurfaceFormat::Bgr565:          return bgfx::TextureFormat::B5G6R5;
			case SurfaceFormat::Bgra5551:        return bgfx::TextureFormat::BGR5A1;
			case SurfaceFormat::Bgra4444:        return bgfx::TextureFormat::BGRA4;
			case SurfaceFormat::Dxt1:            return bgfx::TextureFormat::BC1;
			case SurfaceFormat::Dxt3:            return bgfx::TextureFormat::BC2;
			case SurfaceFormat::Dxt5:            return bgfx::TextureFormat::BC3;
			case SurfaceFormat::NormalizedByte2: return bgfx::TextureFormat::RG8S;
			case SurfaceFormat::NormalizedByte4: return bgfx::TextureFormat::RGBA8S;
			case SurfaceFormat::Rgba1010102:     return bgfx::TextureFormat::RGB10A2;
			case SurfaceFormat::Rg32:            return bgfx::TextureFormat::RG16;
			case SurfaceFormat::Rgba64:          return bgfx::TextureFormat::RGBA16;
			case SurfaceFormat::Alpha8:          return bgfx::TextureFormat::A8;
			case SurfaceFormat::Single:          return bgfx::TextureFormat::R32F;
			case SurfaceFormat::Vector2:         return bgfx::TextureFormat::RG32F;
			case SurfaceFormat::Vector4:         return bgfx::TextureFormat::RGBA32F;
			case SurfaceFormat::HalfSingle:      return bgfx::TextureFormat::R16F;
			case SurfaceFormat::HalfVector2:     return bgfx::TextureFormat::RG16F;
			case SurfaceFormat::HalfVector4:
			case SurfaceFormat::HdrBlendable:    return bgfx::TextureFormat::RGBA16F;
			default:
				XNPP_CORE_ASSERT(false, "SurfaceFormat nao mapeado para bgfx.");
				return bgfx::TextureFormat::Unknown;
			}
		}

		uint8_t ToBgfxCubeSide(CubeMapFace face) {
			switch (face) {
			case CubeMapFace::PositiveX: return BGFX_CUBE_MAP_POSITIVE_X;
			case CubeMapFace::NegativeX: return BGFX_CUBE_MAP_NEGATIVE_X;
			case CubeMapFace::PositiveY: return BGFX_CUBE_MAP_POSITIVE_Y;
			case CubeMapFace::NegativeY: return BGFX_CUBE_MAP_NEGATIVE_Y;
			case CubeMapFace::PositiveZ: return BGFX_CUBE_MAP_POSITIVE_Z;
			case CubeMapFace::NegativeZ: return BGFX_CUBE_MAP_NEGATIVE_Z;
			default:
				XNPP_CORE_ASSERT(false, "CubeMapFace invalido.");
				return BGFX_CUBE_MAP_POSITIVE_X;
			}
		}

		bgfx::TextureFormat::Enum ToBgfxDepthFormat(DepthFormat format) {
			switch (format) {
			case DepthFormat::Depth16:         return bgfx::TextureFormat::D16;
			case DepthFormat::Depth24:         return bgfx::TextureFormat::D24;
			case DepthFormat::Depth24Stencil8: return bgfx::TextureFormat::D24S8;
			case DepthFormat::Depth32:         return bgfx::TextureFormat::D32F;
			default:                           return bgfx::TextureFormat::Unknown;
			}
		}

		uint64_t ToBgfxMsaaFlags(int32_t sampleCount) {
			if (sampleCount >= 16) return BGFX_TEXTURE_RT_MSAA_X16;
			if (sampleCount >= 8)  return BGFX_TEXTURE_RT_MSAA_X8;
			if (sampleCount >= 4)  return BGFX_TEXTURE_RT_MSAA_X4;
			if (sampleCount >= 2)  return BGFX_TEXTURE_RT_MSAA_X2;
			return BGFX_TEXTURE_RT;
		}

		bgfx::VertexLayout ToBgfxVertexLayout(VertexDeclaration const& declaration) {
			bgfx::VertexLayout layout;
			layout.begin();

			for (const auto& elem : declaration.GetVertexElements()) {
				const bgfx::Attrib::Enum attrib = ToBgfxAttrib(elem.VertexElementUsage, elem.UsageIndex);
				if (attrib == bgfx::Attrib::Count) continue;

				switch (elem.VertexElementFormat) {
				case VertexElementFormat::Single:
					layout.add(attrib, 1, bgfx::AttribType::Float);
					break;
				case VertexElementFormat::Vector2:
					layout.add(attrib, 2, bgfx::AttribType::Float);
					break;
				case VertexElementFormat::Vector3:
					layout.add(attrib, 3, bgfx::AttribType::Float);
					break;
				case VertexElementFormat::Vector4:
					layout.add(attrib, 4, bgfx::AttribType::Float);
					break;
				case VertexElementFormat::Color:
					layout.add(attrib, 4, bgfx::AttribType::Uint8, true);
					break;
				case VertexElementFormat::Byte4:
					layout.add(attrib, 4, bgfx::AttribType::Uint8, false);
					break;
				case VertexElementFormat::Short2:
					layout.add(attrib, 2, bgfx::AttribType::Int16, false);
					break;
				case VertexElementFormat::Short4:
					layout.add(attrib, 4, bgfx::AttribType::Int16, false);
					break;
				case VertexElementFormat::NormalizedShort2:
					layout.add(attrib, 2, bgfx::AttribType::Int16, true);
					break;
				case VertexElementFormat::NormalizedShort4:
					layout.add(attrib, 4, bgfx::AttribType::Int16, true);
					break;
				case VertexElementFormat::HalfVector2:
					layout.add(attrib, 2, bgfx::AttribType::Half);
					break;
				case VertexElementFormat::HalfVector4:
					layout.add(attrib, 4, bgfx::AttribType::Half);
					break;
				}
			}

			layout.end();
			// Garante que o stride do bgfx corresponda exatamente ao stride da estrutura C++
			layout.m_stride = static_cast<uint16_t>(declaration.VertexStride());
			return layout;
		}
	}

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

		uint32_t value;
	};

	struct BgfxBlend {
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
		static constexpr uint64_t InverseBlendFactor = BGFX_STATE_WRITE_RGB | BGFX_STATE_WRITE_A;

		constexpr BgfxBlend() = default;
		constexpr BgfxBlend(Blend blend) {
			switch (blend)
			{
			case Xna::Blend::One:
				value = One;
				break;
			case Xna::Blend::SourceColor:
				value = SourceColor;
				break;
			case Xna::Blend::InverseSourceColor:
				value = InverseSourceColor;
				break;
			case Xna::Blend::SourceAlpha:
				value = SourceAlpha;
				break;
			case Xna::Blend::InverseSourceAlpha:
				value = InverseSourceAlpha;
				break;
			case Xna::Blend::DestinationAlpha:
				value = DestinationAlpha;
				break;
			case Xna::Blend::InverseDestinationAlpha:
				value = InverseDestinationAlpha;
				break;
			case Xna::Blend::DestinationColor:
				value = DestinationColor;
				break;
			case Xna::Blend::InverseDestinationColor:
				value = InverseDestinationColor;
				break;
			case Xna::Blend::SourceAlphaSaturation:
				value = SourceAlphaSaturation;
				break;
			case Xna::Blend::BlendFactor:
				value = BlendFactor;
				break;
			case Xna::Blend::InverseBlendFactor:
				value = InverseBlendFactor;
				break;
			default:
				break;
			}
		}

		constexpr operator uint64_t() const noexcept { return value; }
		uint64_t value{ 0 };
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

			if (channel == ColorWriteChannels::All)
				state |= BGFX_STATE_WRITE_RGB | BGFX_STATE_WRITE_A;
			else {
				state |= ((int)channel & (int)ColorWriteChannels::Red) == (int)ColorWriteChannels::Red ? BGFX_STATE_WRITE_R : 0;
				state |= ((int)channel & (int)ColorWriteChannels::Green) == (int)ColorWriteChannels::Green ? BGFX_STATE_WRITE_G : 0;
				state |= ((int)channel & (int)ColorWriteChannels::Blue) == (int)ColorWriteChannels::Blue ? BGFX_STATE_WRITE_B : 0;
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
			const BgfxBlend srcRgb = b.ColorSourceBlend;
			const BgfxBlend destRgb = b.ColorDestinationBlend;
			const BgfxBlend srcAlp = b.AlphaSourceBlend;
			const BgfxBlend destAlp = b.AlphaDestinationBlend;

			state |= BGFX_STATE_BLEND_FUNC_SEPARATE(srcRgb, destRgb, srcAlp, destAlp);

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

		constexpr BgfxBlendState(uint64_t s, uint64_t bf) : state(s), blendFactor(bf) {}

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
			depthBuffer = 0 | BGFX_STATE_DEPTH_TEST_LESS;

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
					| (uint32_t)BgfxCompareFunction(depth.StencilFunction) // Reutiliza mapeamento de comparação
					| BgfxStencilOperation(depth.StencilFail, 0)             // SFail
					| BgfxStencilOperation(depth.StencilDepthBufferFail, 4)  // ZFail
					| BgfxStencilOperation(depth.StencilPass, 8);            // Pass

				// Back Face (CCW)
				backStencil = BGFX_STENCIL_NONE;
				if (depth.TwoSidedStencilMode) {
					backStencil = BGFX_STENCIL_FUNC_REF(depth.ReferenceStencil)
						| BGFX_STENCIL_FUNC_RMASK(depth.StencilMask)
						| (uint32_t)BgfxCompareFunction(depth.CounterClockwiseStencilFunction)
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

			//Solid: Comportamento padrão do bgfx.
			if (fillMode == FillMode::WireFrame)
				state |= BGFX_STATE_PT_LINES;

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
}

//////////////////////////////////////////////////////////////////
// INDEX BUFFER													//
//////////////////////////////////////////////////////////////////
namespace Xna {
	BgfxIndexBufferImpl::~BgfxIndexBufferImpl() {
		if (m_isDynamic) {
			auto handle = std::get<bgfx::DynamicIndexBufferHandle>(m_handle);
			if (bgfx::isValid(handle)) bgfx::destroy(handle);
		}
		else {
			auto handle = std::get<bgfx::IndexBufferHandle>(m_handle);
			if (bgfx::isValid(handle)) bgfx::destroy(handle);
		}
	}

	void BgfxIndexBufferImpl::Init() {
		const size_t totalBytes = m_indexCount * static_cast<size_t>(m_elementSize);
		if (m_usage == BufferUsage::None) {
			m_cpuShadowBuffer.resize(totalBytes, 0);
		}

		uint16_t flags = (m_elementSize == IndexElementSize::ThirtyTwoBits)
			? BGFX_BUFFER_INDEX32
			: BGFX_BUFFER_NONE;

		if (m_isDynamic) {
			m_handle = bgfx::createDynamicIndexBuffer(static_cast<uint32_t>(m_indexCount), flags);
		}
		else {
			m_handle = bgfx::IndexBufferHandle{ bgfx::kInvalidHandle };
		}
	}

	void BgfxIndexBufferImpl::Bind(uint32_t firstIndex, uint32_t numIndices) const {
		if (m_isDynamic) {
			auto handle = std::get<bgfx::DynamicIndexBufferHandle>(m_handle);
			assert(bgfx::isValid(handle));
			bgfx::setIndexBuffer(handle, firstIndex, numIndices);
		}
		else {
			auto handle = std::get<bgfx::IndexBufferHandle>(m_handle);
			assert(bgfx::isValid(handle) && "IndexBuffer estatico usado antes de SetData()!");
			bgfx::setIndexBuffer(handle, firstIndex, numIndices);
		}
	}

	void BgfxIndexBufferImpl::SetData(size_t offsetInBytes,
		const void* data,
		size_t startIndex,
		size_t elementCount,
		size_t dataElementSize,
		SetDataOptions options)
	{
		XNPP_CORE_ASSERT(data != nullptr, "O ponteiro de dados nao pode ser nulo.");
		XNPP_CORE_ASSERT(elementCount > 0, "elementCount deve ser maior que zero.");

		const size_t indexByteSize = static_cast<size_t>(m_elementSize); // 2 ou 4 bytes
		const size_t totalBufferBytes = m_indexCount * indexByteSize;
		const size_t copyBytes = elementCount * dataElementSize;

		XNPP_CORE_ASSERT(offsetInBytes % indexByteSize == 0, "offsetInBytes deve ser alinhado ao tamanho do indice.");
		XNPP_CORE_ASSERT(offsetInBytes + copyBytes <= totalBufferBytes, "Tentativa de escrita alem do tamanho do IndexBuffer.");

		// Avança o ponteiro em bytes usando uint8_t* (aritmética de ponteiro em void* é ilegal no C++ padrão)
		const uint8_t* srcPtr = static_cast<const uint8_t*>(data) + (startIndex * dataElementSize);

		// Atualiza cópia espelho na CPU se BufferUsage::None estiver ativo
		if (m_usage == BufferUsage::None) {
			std::memcpy(m_cpuShadowBuffer.data() + offsetInBytes, srcPtr, copyBytes);
		}

		if (m_isDynamic) {
			auto handle = std::get<bgfx::DynamicIndexBufferHandle>(m_handle);
			const uint32_t startIdx = static_cast<uint32_t>(offsetInBytes / indexByteSize);
			const bgfx::Memory* mem = bgfx::copy(srcPtr, static_cast<uint32_t>(copyBytes));
			bgfx::update(handle, startIdx, mem);
		}
		else {
			auto& handle = std::get<bgfx::IndexBufferHandle>(m_handle);
			XNPP_CORE_ASSERT(!bgfx::isValid(handle), "IndexBuffer estatico nao pode ser atualizado mais de uma vez.");
			XNPP_CORE_ASSERT(offsetInBytes == 0 && copyBytes == totalBufferBytes, "IndexBuffer estatico exige envio completo.");

			const uint16_t flags = (m_elementSize == IndexElementSize::ThirtyTwoBits)
				? BGFX_BUFFER_INDEX32
				: BGFX_BUFFER_NONE;

			const bgfx::Memory* mem = bgfx::copy(srcPtr, static_cast<uint32_t>(copyBytes));
			handle = bgfx::createIndexBuffer(mem, flags);
		}
	}
}

//////////////////////////////////////////////////////////////////
// VERTEX BUFFER												//
//////////////////////////////////////////////////////////////////
namespace Xna {
	BgfxVertexBufferImpl::~BgfxVertexBufferImpl() {
		if (m_isDynamic) {
			auto handle = std::get<bgfx::DynamicVertexBufferHandle>(m_handle);
			if (bgfx::isValid(handle)) bgfx::destroy(handle);
		}
		else {
			auto handle = std::get<bgfx::VertexBufferHandle>(m_handle);
			if (bgfx::isValid(handle)) bgfx::destroy(handle);
		}
	}

	void BgfxVertexBufferImpl::Bind(uint8_t stream, uint32_t startVertex, uint32_t numVertices) const {
		if (m_isDynamic) {
			auto handle = std::get<bgfx::DynamicVertexBufferHandle>(m_handle);
			XNPP_CORE_ASSERT(bgfx::isValid(handle), "Handle do VertexBuffer dinamico e invalido.");
			bgfx::setVertexBuffer(stream, handle, startVertex, numVertices);
		}
		else {
			auto handle = std::get<bgfx::VertexBufferHandle>(m_handle);
			XNPP_CORE_ASSERT(bgfx::isValid(handle), "Handle do VertexBuffer estatico e invalido.");
			bgfx::setVertexBuffer(stream, handle, startVertex, numVertices);
		}
	}

	void BgfxVertexBufferImpl::SetData(size_t offsetInBytes, const void* data, size_t startIndex,
		size_t elementCount, size_t vertexStride, SetDataOptions /*options*/) {
		XNPP_CORE_ASSERT(data != nullptr, "O ponteiro de dados nao pode ser nulo.");
		XNPP_CORE_ASSERT(elementCount > 0, "elementCount deve ser maior que zero.");

		const size_t stride = (vertexStride == 0) ? m_vertexDeclaration.VertexStride() : vertexStride;
		const size_t byteLength = elementCount * stride;
		const size_t totalBufferBytes = m_vertexCount * m_vertexDeclaration.VertexStride();

		XNPP_CORE_ASSERT(offsetInBytes % stride == 0, "offsetInBytes deve ser multiplo do VertexStride.");
		XNPP_CORE_ASSERT(offsetInBytes + byteLength <= totalBufferBytes, "Escrita alem do tamanho do VertexBuffer.");

		// Multiplica startIndex pelo stride!
		const uint8_t* srcPtr = static_cast<const uint8_t*>(data) + (startIndex * stride);

		if (m_usage == BufferUsage::None) {
			std::memcpy(m_cpuShadowBuffer.data() + offsetInBytes, srcPtr, byteLength);
		}

		if (m_isDynamic) {
			auto handle = std::get<bgfx::DynamicVertexBufferHandle>(m_handle);
			const uint32_t startVertex = static_cast<uint32_t>(offsetInBytes / stride);
			const bgfx::Memory* mem = bgfx::copy(srcPtr, static_cast<uint32_t>(byteLength));
			bgfx::update(handle, startVertex, mem);
		}
		else {
			auto& handle = std::get<bgfx::VertexBufferHandle>(m_handle);
			XNPP_CORE_ASSERT(!bgfx::isValid(handle), "VertexBuffer estatico nao pode ser atualizado mais de uma vez.");
			XNPP_CORE_ASSERT(offsetInBytes == 0 && byteLength == totalBufferBytes, "VertexBuffer estatico exige envio completo.");

			const bgfx::Memory* mem = bgfx::copy(srcPtr, static_cast<uint32_t>(byteLength));
			handle = bgfx::createVertexBuffer(mem, m_bgfxLayout);
		}
	}	

	bgfx::VertexLayout ConvertToBgfxLayout(const Xna::VertexDeclaration& declaration) {
		// Copia e ordena por Offset, pois o bgfx exige adicao sequencial
		std::vector<VertexElement> sortedElements = declaration.GetVertexElements();
		std::sort(sortedElements.begin(), sortedElements.end(),
			[](const VertexElement& a, const VertexElement& b) {
				return a.Offset < b.Offset;
			});

		bgfx::VertexLayout layout;
		layout.begin();

		uint16_t currentOffset = 0;

		for (const auto& element : sortedElements) {
			// Se houver padding entre o atributo anterior e este, avanca o offset no bgfx
			if (element.Offset > currentOffset) {
				layout.skip(static_cast<uint8_t>(element.Offset - currentOffset));
				currentOffset = static_cast<uint16_t>(element.Offset);
			}

			const auto attrib = ToBgfxAttrib(element.VertexElementUsage, element.UsageIndex);
			const auto fmt = ToBgfxFormat(element.VertexElementFormat);

			layout.add(attrib, fmt.num, fmt.type, fmt.normalized);
			currentOffset += static_cast<uint16_t>(VertexElementValidator::GetTypeSize(element.VertexElementFormat));
		}

		// Se o VertexStride total for maior que o fim do ultimo atributo (padding no final da struct)
		const uint16_t targetStride = static_cast<uint16_t>(declaration.VertexStride());
		if (targetStride > currentOffset) {
			layout.skip(static_cast<uint8_t>(targetStride - currentOffset));
		}

		layout.end();
		return layout;
	}

	void BgfxVertexBufferImpl::Init() {
		m_bgfxLayout = ConvertToBgfxLayout(m_vertexDeclaration);

		const size_t totalBytes = m_vertexCount * m_vertexDeclaration.VertexStride();
		if (m_usage == BufferUsage::None) {
			m_cpuShadowBuffer.resize(totalBytes, 0);
		}

		if (m_isDynamic) {
			m_handle = bgfx::createDynamicVertexBuffer(static_cast<uint32_t>(m_vertexCount), m_bgfxLayout);
		}
		else {
			m_handle = bgfx::VertexBufferHandle{ bgfx::kInvalidHandle };
		}
	}
}

//////////////////////////////////////////////////////////////////
// GRAPHICS ADAPTER												//
//////////////////////////////////////////////////////////////////
namespace Xna {
	BgfxGraphicsAdapterImpl::BgfxGraphicsAdapterImpl(SDL_DisplayID displayId, bool isPrimary)
		: m_displayId(displayId) {

		const char* name = SDL_GetDisplayName(displayId);
		m_description.deviceName = name ? name : "Unknown Display";
		m_description.description = m_description.deviceName;
		m_description.isDefaultAdapter = isPrimary;
		m_description.monitorHandle = static_cast<intptr_t>(displayId);

		// Enumera modos fullscreen via SDL3
		int modeCount = 0;
		SDL_DisplayMode** modes = SDL_GetFullscreenDisplayModes(displayId, &modeCount);

		if (modes != nullptr) {
			for (int i = 0; i < modeCount; ++i) {
				const SDL_DisplayMode* sdlMode = modes[i];
				if (!sdlMode) continue;

				const SurfaceFormat format = MapSDLFormatToSurface(sdlMode->format);
				if (format == SurfaceFormat::Unknown) continue;

				DisplayMode mode(sdlMode->w, sdlMode->h, format);

				// Evita duplicatas causadas por taxas de atualizacao diferentes (60Hz, 120Hz, 144Hz)
				const bool alreadyExists = std::any_of(
					m_supportedDisplayModes.begin(),
					m_supportedDisplayModes.end(),
					[&mode](const DisplayMode& existing) {
						return existing.Width == mode.Width
							&& existing.Height == mode.Height
							&& existing.Format == mode.Format;
					});

				if (!alreadyExists) {
					m_supportedDisplayModes.Add(mode);
				}
			}
			SDL_free(modes);
		}

		// Garante que o modo atual esteja presente na colecao
		DisplayMode current = GetCurrentDisplayMode();
		if (current.Width > 0 && current.Height > 0) {
			const bool hasCurrent = std::any_of(
				m_supportedDisplayModes.begin(),
				m_supportedDisplayModes.end(),
				[&current](const DisplayMode& existing) {
					return existing.Width == current.Width
						&& existing.Height == current.Height
						&& existing.Format == current.Format;
				});

			if (!hasCurrent) {
				m_supportedDisplayModes.Add(current);
			}
		}
	}

	DisplayMode BgfxGraphicsAdapterImpl::GetCurrentDisplayMode() const {
		const SDL_DisplayMode* mode = SDL_GetCurrentDisplayMode(m_displayId);
		if (!mode) {
			return DisplayMode{};
		}

		SurfaceFormat format = MapSDLFormatToSurface(mode->format);
		if (format == SurfaceFormat::Unknown) {
			format = SurfaceFormat::Color; // Fallback seguro para desktops modernos (32-bit)
		}

		return DisplayMode(mode->w, mode->h, format);
	}

	void BgfxGraphicsAdapterImpl::RefreshHardwareInfo() {
		if (m_hardwareInfoLoaded) return;

		// bgfx::getCaps() so possui dados validos apos bgfx::init()
		if (bgfx::getRendererType() == bgfx::RendererType::Count) {
			return;
		}

		const bgfx::Caps* caps = bgfx::getCaps();
		if (caps) {
			m_description.vendorId = caps->vendorId;
			m_description.deviceId = caps->deviceId;

			const char* rendererName = bgfx::getRendererName(caps->rendererType);
			if (rendererName) {
				m_description.description = std::string(rendererName) + " (" + m_description.deviceName + ")";
			}

			m_hardwareInfoLoaded = true;
		}
	}

	std::vector<std::shared_ptr<GraphicsAdapter::Impl>> BgfxGraphicsAdapterImpl::EnumerateAdapters() {
		std::vector<std::shared_ptr<GraphicsAdapter::Impl>> result;

		int displayCount = 0;
		SDL_DisplayID* displays = SDL_GetDisplays(&displayCount);
		const SDL_DisplayID primaryDisplay = SDL_GetPrimaryDisplay();

		if (displays != nullptr && displayCount > 0) {
			result.reserve(displayCount);
			for (int i = 0; i < displayCount; ++i) {
				const SDL_DisplayID id = displays[i];
				const bool isPrimary = (id == primaryDisplay) || (primaryDisplay == 0 && i == 0);
				result.push_back(std::make_shared<BgfxGraphicsAdapterImpl>(id, isPrimary));
			}
			SDL_free(displays);
		}

		return result;
	}
}

//////////////////////////////////////////////////////////////////
// TEXTURE2D													//
//////////////////////////////////////////////////////////////////
namespace Xna {
	BgfxTexture2DImpl::~BgfxTexture2DImpl() {
		if (bgfx::isValid(m_handle)) {
			bgfx::destroy(m_handle);
		}
	}

	void BgfxTexture2DImpl::Init() {
		m_levelCount = m_mipMap ? CalculateMipLevels(m_width, m_height) : 1;
		const size_t texelSize = GetFormatBytesPerPixel(m_format);

		// Aloca os buffers de CPU para cada nivel de mipmap
		// Só aloca cópia espelho na RAM se o usuário habilitar leitura via BufferUsage::None
		if (m_usage == BufferUsage::None) {
			const size_t texelSize = GetFormatBytesPerPixel(m_format);
			m_mipBuffers.resize(m_levelCount);

			for (int32_t level = 0; level < m_levelCount; ++level) {
				const size_t w = std::max<size_t>(1, m_width >> level);
				const size_t h = std::max<size_t>(1, m_height >> level);
				m_mipBuffers[level].resize(w * h * texelSize, 0);
			}
		}

		// Passar nullptr no ultimo parametro cria uma textura mutavel no bgfx
		m_handle = bgfx::createTexture2D(
			static_cast<uint16_t>(m_width),
			static_cast<uint16_t>(m_height),
			m_mipMap,
			1, // numLayers
			ToBgfxTextureFormat(m_format),
			BGFX_TEXTURE_NONE,
			nullptr
		);

		XNPP_CORE_ASSERT(bgfx::isValid(m_handle), "Falha ao criar Texture2D no bgfx.");
	}

	void BgfxTexture2DImpl::Bind(uint8_t stage, uint16_t samplerHandle) const {
		XNPP_CORE_ASSERT(bgfx::isValid(m_handle), "Tentativa de fazer Bind em Texture2D invalida.");
		bgfx::UniformHandle uniform{ samplerHandle };
		bgfx::setTexture(stage, uniform, m_handle);
	}

	void BgfxTexture2DImpl::SetData(
		size_t level, const Rectangle* rect,
		const void* data, size_t startIndex,
		size_t elementCount, size_t dataElementSize) {

		XNPP_CORE_ASSERT(data != nullptr, "Ponteiro de dados nulo.");
		XNPP_CORE_ASSERT(level < static_cast<size_t>(m_levelCount), "Nivel de mipmap fora dos limites.");
		XNPP_CORE_ASSERT(bgfx::isValid(m_handle), "Texture2D invalida.");

		const size_t mipWidth = std::max<size_t>(1, m_width >> level);
		const size_t mipHeight = std::max<size_t>(1, m_height >> level);
		const size_t texelSize = GetFormatBytesPerPixel(m_format);
		const size_t copyBytes = elementCount * dataElementSize;

		const Rectangle targetRect = rect ? *rect : Rectangle{ 0, 0, static_cast<int32_t>(mipWidth), static_cast<int32_t>(mipHeight) };

		XNPP_CORE_ASSERT(targetRect.X >= 0 && targetRect.Y >= 0, "Rectangle fora dos limites.");
		XNPP_CORE_ASSERT(static_cast<size_t>(targetRect.X + targetRect.Width) <= mipWidth, "Rectangle excede largura.");
		XNPP_CORE_ASSERT(static_cast<size_t>(targetRect.Y + targetRect.Height) <= mipHeight, "Rectangle excede altura.");
		XNPP_CORE_ASSERT(static_cast<size_t>(targetRect.Width * targetRect.Height) * texelSize == copyBytes, "Tamanho dos dados incompativel com o Rectangle.");

		const uint8_t* srcPtr = static_cast<const uint8_t*>(data) + (startIndex * dataElementSize);
		const size_t rowBytes = static_cast<size_t>(targetRect.Width) * texelSize;

		// 1. Atualiza a cópia espelho apenas se BufferUsage::None estiver ativo
		if (m_usage == BufferUsage::None) {
			auto& dstMip = m_mipBuffers[level];
			if (!rect || (targetRect.X == 0 && targetRect.Y == 0 &&
				static_cast<size_t>(targetRect.Width) == mipWidth &&
				static_cast<size_t>(targetRect.Height) == mipHeight)) {
				std::memcpy(dstMip.data(), srcPtr, copyBytes);
			}
			else {
				const size_t dstPitch = mipWidth * texelSize;
				for (int32_t y = 0; y < targetRect.Height; ++y) {
					const size_t dstOffset = ((targetRect.Y + y) * dstPitch) + (targetRect.X * texelSize);
					const size_t srcOffset = y * rowBytes;
					std::memcpy(dstMip.data() + dstOffset, srcPtr + srcOffset, rowBytes);
				}
			}
		}

		// 2. Envia os dados atualizados para a GPU via bgfx
		const bgfx::Memory* mem = bgfx::copy(srcPtr, static_cast<uint32_t>(copyBytes));
		bgfx::updateTexture2D(
			m_handle,
			0, // layer
			static_cast<uint8_t>(level),
			static_cast<uint16_t>(targetRect.X),
			static_cast<uint16_t>(targetRect.Y),
			static_cast<uint16_t>(targetRect.Width),
			static_cast<uint16_t>(targetRect.Height),
			mem,
			static_cast<uint16_t>(rowBytes)
		);
	}
}

//////////////////////////////////////////////////////////////////
// TEXTURE3D													//
//////////////////////////////////////////////////////////////////
namespace Xna {
	BgfxTexture3DImpl::~BgfxTexture3DImpl() {
		if (bgfx::isValid(m_handle)) {
			bgfx::destroy(m_handle);
		}
	}

	void BgfxTexture3DImpl::Init() {
		m_levelCount = m_mipMap ? CalculateMipLevels3D(m_width, m_height, m_depth) : 1;

		if (m_usage == BufferUsage::None) {
			const size_t texelSize = Texture2D::Impl::GetFormatBytesPerPixel(m_format);
			m_mipBuffers.resize(m_levelCount);

			for (int32_t level = 0; level < m_levelCount; ++level) {
				const size_t w = std::max<size_t>(1, m_width >> level);
				const size_t h = std::max<size_t>(1, m_height >> level);
				const size_t d = std::max<size_t>(1, m_depth >> level);
				m_mipBuffers[level].resize(w * h * d * texelSize, 0);
			}
		}

		m_handle = bgfx::createTexture3D(
			static_cast<uint16_t>(m_width),
			static_cast<uint16_t>(m_height),
			static_cast<uint16_t>(m_depth),
			m_mipMap,
			ToBgfxTextureFormat(m_format),
			BGFX_TEXTURE_NONE,
			nullptr
		);

		XNPP_CORE_ASSERT(bgfx::isValid(m_handle), "Falha ao criar Texture3D no bgfx.");
	}

	void BgfxTexture3DImpl::Bind(uint8_t stage, uint16_t samplerHandle) const {
		XNPP_CORE_ASSERT(bgfx::isValid(m_handle), "Tentativa de fazer Bind em Texture3D invalida.");
		bgfx::UniformHandle uniform{ samplerHandle };
		bgfx::setTexture(stage, uniform, m_handle);
	}

	void BgfxTexture3DImpl::SetData(
		size_t level, size_t left, size_t top, size_t right,
		size_t bottom, size_t front, size_t back,
		const void* data, size_t startIndex,
		size_t elementCount, size_t dataElementSize) {

		XNPP_CORE_ASSERT(data != nullptr, "Ponteiro de dados nulo.");
		XNPP_CORE_ASSERT(level < static_cast<size_t>(m_levelCount), "Nivel de mipmap fora dos limites.");
		XNPP_CORE_ASSERT(bgfx::isValid(m_handle), "Texture3D invalida.");

		const size_t mipWidth = std::max<size_t>(1, m_width >> level);
		const size_t mipHeight = std::max<size_t>(1, m_height >> level);
		const size_t mipDepth = std::max<size_t>(1, m_depth >> level);

		XNPP_CORE_ASSERT(left < right && right <= mipWidth, "Coordenadas X (left/right) fora dos limites.");
		XNPP_CORE_ASSERT(top < bottom && bottom <= mipHeight, "Coordenadas Y (top/bottom) fora dos limites.");
		XNPP_CORE_ASSERT(front < back && back <= mipDepth, "Coordenadas Z (front/back) fora dos limites.");

		const size_t boxWidth = right - left;
		const size_t boxHeight = bottom - top;
		const size_t boxDepth = back - front;

		const size_t texelSize = Texture2D::Impl::GetFormatBytesPerPixel(m_format);
		const size_t copyBytes = elementCount * dataElementSize;

		XNPP_CORE_ASSERT(boxWidth * boxHeight * boxDepth * texelSize == copyBytes, "Tamanho dos dados incompativel com o sub-volume.");

		const uint8_t* srcPtr = static_cast<const uint8_t*>(data) + (startIndex * dataElementSize);

		// 1. Atualiza a cópia espelho na CPU apenas se BufferUsage::None estiver ativo
		if (m_usage == BufferUsage::None) {
			auto& dstMip = m_mipBuffers[level];

			if (left == 0 && top == 0 && front == 0 &&
				boxWidth == mipWidth && boxHeight == mipHeight && boxDepth == mipDepth) {
				std::memcpy(dstMip.data(), srcPtr, copyBytes);
			}
			else {
				const size_t dstRowPitch = mipWidth * texelSize;
				const size_t dstSlicePitch = mipHeight * dstRowPitch;
				const size_t srcRowBytes = boxWidth * texelSize;
				const size_t srcSliceBytes = boxHeight * srcRowBytes;

				for (size_t z = 0; z < boxDepth; ++z) {
					for (size_t y = 0; y < boxHeight; ++y) {
						const size_t dstOffset = ((front + z) * dstSlicePitch) + ((top + y) * dstRowPitch) + (left * texelSize);
						const size_t srcOffset = (z * srcSliceBytes) + (y * srcRowBytes);
						std::memcpy(dstMip.data() + dstOffset, srcPtr + srcOffset, srcRowBytes);
					}
				}
			}
		}

		// 2. Envia o volume/sub-volume para a GPU via bgfx
		const bgfx::Memory* mem = bgfx::copy(srcPtr, static_cast<uint32_t>(copyBytes));
		bgfx::updateTexture3D(
			m_handle,
			static_cast<uint8_t>(level),
			static_cast<uint16_t>(left),
			static_cast<uint16_t>(top),
			static_cast<uint16_t>(front),
			static_cast<uint16_t>(boxWidth),
			static_cast<uint16_t>(boxHeight),
			static_cast<uint16_t>(boxDepth),
			mem
		);
	}
}

//////////////////////////////////////////////////////////////////
// TEXTURE CUBE													//
//////////////////////////////////////////////////////////////////
namespace Xna {
	BgfxTextureCubeImpl::~BgfxTextureCubeImpl() {
		if (bgfx::isValid(m_handle)) {
			bgfx::destroy(m_handle);
		}
	}

	void BgfxTextureCubeImpl::Init() {
		m_levelCount = m_mipMap ? Texture2D::Impl::CalculateMipLevels(m_size, m_size) : 1;

		if (m_usage == BufferUsage::None) {
			const size_t texelSize = Texture2D::Impl::GetFormatBytesPerPixel(m_format);
			for (size_t face = 0; face < 6; ++face) {
				m_faceMipBuffers[face].resize(m_levelCount);
				for (int32_t level = 0; level < m_levelCount; ++level) {
					const size_t mipSize = std::max<size_t>(1, m_size >> level);
					m_faceMipBuffers[face][level].resize(mipSize * mipSize * texelSize, 0);
				}
			}
		}

		m_handle = bgfx::createTextureCube(
			static_cast<uint16_t>(m_size),
			m_mipMap,
			1, // numLayers
			ToBgfxTextureFormat(m_format),
			BGFX_TEXTURE_NONE,
			nullptr
		);

		XNPP_CORE_ASSERT(bgfx::isValid(m_handle), "Falha ao criar TextureCube no bgfx.");
	}

	void BgfxTextureCubeImpl::Bind(uint8_t stage, uint16_t samplerHandle) const {
		XNPP_CORE_ASSERT(bgfx::isValid(m_handle), "Tentativa de fazer Bind em TextureCube invalido.");
		bgfx::UniformHandle uniform{ samplerHandle };
		bgfx::setTexture(stage, uniform, m_handle);
	}

	void BgfxTextureCubeImpl::SetData(
		CubeMapFace cubeMapFace,
		size_t level, const Rectangle* rect,
		const void* data, size_t startIndex,
		size_t elementCount, size_t dataElementSize) {

		XNPP_CORE_ASSERT(data != nullptr, "Ponteiro de dados nulo.");
		XNPP_CORE_ASSERT(level < static_cast<size_t>(m_levelCount), "Nivel de mipmap fora dos limites.");
		XNPP_CORE_ASSERT(bgfx::isValid(m_handle), "TextureCube invalido.");

		const size_t faceIndex = static_cast<size_t>(cubeMapFace);
		XNPP_CORE_ASSERT(faceIndex < 6, "CubeMapFace invalido.");

		const size_t mipSize = std::max<size_t>(1, m_size >> level);
		const size_t texelSize = Texture2D::Impl::GetFormatBytesPerPixel(m_format);
		const size_t copyBytes = elementCount * dataElementSize;

		const Rectangle targetRect = rect ? *rect : Rectangle{ 0, 0, static_cast<int32_t>(mipSize), static_cast<int32_t>(mipSize) };

		XNPP_CORE_ASSERT(targetRect.X >= 0 && targetRect.Y >= 0, "Rectangle fora dos limites.");
		XNPP_CORE_ASSERT(static_cast<size_t>(targetRect.X + targetRect.Width) <= mipSize, "Rectangle excede largura da face.");
		XNPP_CORE_ASSERT(static_cast<size_t>(targetRect.Y + targetRect.Height) <= mipSize, "Rectangle excede altura da face.");
		XNPP_CORE_ASSERT(static_cast<size_t>(targetRect.Width * targetRect.Height) * texelSize == copyBytes, "Tamanho dos dados incompativel com o Rectangle.");

		const uint8_t* srcPtr = static_cast<const uint8_t*>(data) + (startIndex * dataElementSize);
		const size_t rowBytes = static_cast<size_t>(targetRect.Width) * texelSize;

		// 1. Atualiza cópia espelho na CPU apenas se BufferUsage::None estiver ativo
		if (m_usage == BufferUsage::None) {
			auto& dstMip = m_faceMipBuffers[faceIndex][level];
			if (!rect || (targetRect.X == 0 && targetRect.Y == 0 &&
				static_cast<size_t>(targetRect.Width) == mipSize &&
				static_cast<size_t>(targetRect.Height) == mipSize)) {
				std::memcpy(dstMip.data(), srcPtr, copyBytes);
			}
			else {
				const size_t dstPitch = mipSize * texelSize;
				for (int32_t y = 0; y < targetRect.Height; ++y) {
					const size_t dstOffset = ((targetRect.Y + y) * dstPitch) + (targetRect.X * texelSize);
					const size_t srcOffset = y * rowBytes;
					std::memcpy(dstMip.data() + dstOffset, srcPtr + srcOffset, rowBytes);
				}
			}
		}

		// 2. Envia os dados da face para a GPU via bgfx
		const bgfx::Memory* mem = bgfx::copy(srcPtr, static_cast<uint32_t>(copyBytes));
		bgfx::updateTextureCube(
			m_handle,
			0, // layer
			ToBgfxCubeSide(cubeMapFace),
			static_cast<uint8_t>(level),
			static_cast<uint16_t>(targetRect.X),
			static_cast<uint16_t>(targetRect.Y),
			static_cast<uint16_t>(targetRect.Width),
			static_cast<uint16_t>(targetRect.Height),
			mem,
			static_cast<uint16_t>(rowBytes)
		);
	}
}

//////////////////////////////////////////////////////////////////
// RENDERTARGET 2D												//
//////////////////////////////////////////////////////////////////
namespace Xna {
	BgfxRenderTarget2DImpl::~BgfxRenderTarget2DImpl() {
		// destroyTextures = true na criação do FrameBuffer já destrói m_colorHandle e o depth buffer
		if (bgfx::isValid(m_fbHandle)) {
			bgfx::destroy(m_fbHandle);
		}
	}

	void BgfxRenderTarget2DImpl::Init() {
		m_levelCount = m_mipMap ? CalculateMipLevels(m_width, m_height) : 1;

		if (m_usage == BufferUsage::None) {
			const size_t texelSize = GetFormatBytesPerPixel(m_format);
			m_mipBuffers.resize(m_levelCount);
			for (int32_t level = 0; level < m_levelCount; ++level) {
				const size_t w = std::max<size_t>(1, m_width >> level);
				const size_t h = std::max<size_t>(1, m_height >> level);
				m_mipBuffers[level].resize(w * h * texelSize, 0);
			}
		}

		const uint64_t rtFlags = ToBgfxMsaaFlags(m_multiSampleCount);
		bgfx::TextureHandle attachments[2];
		uint8_t attachmentCount = 0;

		// 1. Attachment de Cor
		attachments[attachmentCount++] = bgfx::createTexture2D(
			static_cast<uint16_t>(m_width),
			static_cast<uint16_t>(m_height),
			m_mipMap,
			1,
			ToBgfxTextureFormat(m_format),
			rtFlags,
			nullptr
		);

		// 2. Attachment de Depth/Stencil opcional
		if (m_depthFormat != DepthFormat::None) {
			attachments[attachmentCount++] = bgfx::createTexture2D(
				static_cast<uint16_t>(m_width),
				static_cast<uint16_t>(m_height),
				false,
				1,
				ToBgfxDepthFormat(m_depthFormat),
				rtFlags | BGFX_TEXTURE_RT_WRITE_ONLY,
				nullptr
			);
		}

		// _destroyTextures = true delega a limpeza das texturas para bgfx::destroy(m_fbHandle)
		m_fbHandle = bgfx::createFrameBuffer(attachmentCount, attachments, true);
		XNPP_CORE_ASSERT(bgfx::isValid(m_fbHandle), "Falha ao criar FrameBuffer para RenderTarget2D no bgfx.");

		m_colorHandle = bgfx::getTexture(m_fbHandle, 0);
	}

	void BgfxRenderTarget2DImpl::Bind(uint8_t stage, uint16_t samplerHandle) const {
		XNPP_CORE_ASSERT(bgfx::isValid(m_colorHandle), "RenderTarget2D invalido para Bind como textura.");
		bgfx::UniformHandle uniform{ samplerHandle };
		bgfx::setTexture(stage, uniform, m_colorHandle);
	}

	void BgfxRenderTarget2DImpl::BindAsTarget(uint16_t viewId) const {
		XNPP_CORE_ASSERT(bgfx::isValid(m_fbHandle), "FrameBuffer do RenderTarget2D invalido.");
		bgfx::setViewFrameBuffer(viewId, m_fbHandle);
	}

	void BgfxRenderTarget2DImpl::SetData(
		size_t level, const Rectangle* rect,
		const void* data, size_t startIndex,
		size_t elementCount, size_t dataElementSize) {

		XNPP_CORE_ASSERT(data != nullptr, "Ponteiro de dados nulo.");
		XNPP_CORE_ASSERT(level < static_cast<size_t>(m_levelCount), "Nivel de mipmap fora dos limites.");
		XNPP_CORE_ASSERT(bgfx::isValid(m_colorHandle), "RenderTarget2D invalido.");

		const size_t mipWidth = std::max<size_t>(1, m_width >> level);
		const size_t mipHeight = std::max<size_t>(1, m_height >> level);
		const size_t texelSize = GetFormatBytesPerPixel(m_format);
		const size_t copyBytes = elementCount * dataElementSize;

		const Rectangle targetRect = rect ? *rect : Rectangle{ 0, 0, static_cast<int32_t>(mipWidth), static_cast<int32_t>(mipHeight) };
		const uint8_t* srcPtr = static_cast<const uint8_t*>(data) + (startIndex * dataElementSize);
		const size_t rowBytes = static_cast<size_t>(targetRect.Width) * texelSize;

		if (m_usage == BufferUsage::None) {
			auto& dstMip = m_mipBuffers[level];
			if (!rect || (targetRect.X == 0 && targetRect.Y == 0 &&
				static_cast<size_t>(targetRect.Width) == mipWidth &&
				static_cast<size_t>(targetRect.Height) == mipHeight)) {
				std::memcpy(dstMip.data(), srcPtr, copyBytes);
			}
			else {
				const size_t dstPitch = mipWidth * texelSize;
				for (int32_t y = 0; y < targetRect.Height; ++y) {
					const size_t dstOffset = ((targetRect.Y + y) * dstPitch) + (targetRect.X * texelSize);
					const size_t srcOffset = y * rowBytes;
					std::memcpy(dstMip.data() + dstOffset, srcPtr + srcOffset, rowBytes);
				}
			}
		}

		const bgfx::Memory* mem = bgfx::copy(srcPtr, static_cast<uint32_t>(copyBytes));
		bgfx::updateTexture2D(
			m_colorHandle,
			0,
			static_cast<uint8_t>(level),
			static_cast<uint16_t>(targetRect.X),
			static_cast<uint16_t>(targetRect.Y),
			static_cast<uint16_t>(targetRect.Width),
			static_cast<uint16_t>(targetRect.Height),
			mem,
			static_cast<uint16_t>(rowBytes)
		);
	}
}

//////////////////////////////////////////////////////////////////
// RENDER TARGET CUBE											//
//////////////////////////////////////////////////////////////////
namespace Xna {
	BgfxRenderTargetCubeImpl::~BgfxRenderTargetCubeImpl() {
		for (auto& fb : m_fbHandles) {
			if (bgfx::isValid(fb)) {
				bgfx::destroy(fb);
			}
		}

		if (bgfx::isValid(m_depthHandle)) {
			bgfx::destroy(m_depthHandle);
		}

		if (bgfx::isValid(m_cubeHandle)) {
			bgfx::destroy(m_cubeHandle);
		}
	}

	void BgfxRenderTargetCubeImpl::Init() {
		m_levelCount = m_mipMap ? Texture2D::Impl::CalculateMipLevels(m_size, m_size) : 1;

		if (m_usage == BufferUsage::None) {
			const size_t texelSize = Texture2D::Impl::GetFormatBytesPerPixel(m_format);
			for (size_t face = 0; face < 6; ++face) {
				m_faceMipBuffers[face].resize(m_levelCount);
				for (int32_t level = 0; level < m_levelCount; ++level) {
					const size_t mipSize = std::max<size_t>(1, m_size >> level);
					m_faceMipBuffers[face][level].resize(mipSize * mipSize * texelSize, 0);
				}
			}
		}

		const uint64_t rtFlags = ToBgfxMsaaFlags(m_multiSampleCount);

		// 1. Cria a textura Cubemap com flag de Render Target
		m_cubeHandle = bgfx::createTextureCube(
			static_cast<uint16_t>(m_size),
			m_mipMap,
			1,
			ToBgfxTextureFormat(m_format),
			rtFlags,
			nullptr
		);
		XNPP_CORE_ASSERT(bgfx::isValid(m_cubeHandle), "Falha ao criar textura Cubemap para RenderTargetCube.");

		// 2. Cria um Depth Buffer 2D compartilhado entre as 6 faces (se solicitado)
		const bool hasDepth = (m_depthFormat != DepthFormat::None);
		if (hasDepth) {
			m_depthHandle = bgfx::createTexture2D(
				static_cast<uint16_t>(m_size),
				static_cast<uint16_t>(m_size),
				false,
				1,
				ToBgfxDepthFormat(m_depthFormat),
				rtFlags | BGFX_TEXTURE_RT_WRITE_ONLY,
				nullptr
			);
			XNPP_CORE_ASSERT(bgfx::isValid(m_depthHandle), "Falha ao criar Depth Buffer para RenderTargetCube.");
		}

		// 3. Cria um FrameBufferHandle apontando para cada uma das 6 faces
		for (uint16_t face = 0; face < 6; ++face) {
			bgfx::Attachment attachments[2];
			uint8_t attachmentCount = 0;

			attachments[attachmentCount++].init(m_cubeHandle, bgfx::Access::Write, face, 1, 0);

			if (hasDepth) {
				attachments[attachmentCount++].init(m_depthHandle, bgfx::Access::Write);
			}

			// _destroyTextures = false porque m_cubeHandle e m_depthHandle são compartilhados entre as 6 faces
			m_fbHandles[face] = bgfx::createFrameBuffer(attachmentCount, attachments, false);
			XNPP_CORE_ASSERT(bgfx::isValid(m_fbHandles[face]), "Falha ao criar FrameBuffer da face do RenderTargetCube.");
		}
	}

	void BgfxRenderTargetCubeImpl::Bind(uint8_t stage, uint16_t samplerHandle) const {
		XNPP_CORE_ASSERT(bgfx::isValid(m_cubeHandle), "RenderTargetCube invalido para Bind como textura.");
		bgfx::UniformHandle uniform{ samplerHandle };
		bgfx::setTexture(stage, uniform, m_cubeHandle);
	}

	void BgfxRenderTargetCubeImpl::BindAsTarget(uint16_t viewId, CubeMapFace face) const {
		const size_t faceIndex = static_cast<size_t>(face);
		XNPP_CORE_ASSERT(faceIndex < 6, "CubeMapFace invalido.");
		XNPP_CORE_ASSERT(bgfx::isValid(m_fbHandles[faceIndex]), "FrameBuffer da face do RenderTargetCube invalido.");

		bgfx::setViewFrameBuffer(viewId, m_fbHandles[faceIndex]);
	}

	void BgfxRenderTargetCubeImpl::SetData(
		CubeMapFace cubeMapFace,
		size_t level, const Rectangle* rect,
		const void* data, size_t startIndex,
		size_t elementCount, size_t dataElementSize) {

		XNPP_CORE_ASSERT(data != nullptr, "Ponteiro de dados nulo.");
		XNPP_CORE_ASSERT(level < static_cast<size_t>(m_levelCount), "Nivel de mipmap fora dos limites.");
		XNPP_CORE_ASSERT(bgfx::isValid(m_cubeHandle), "RenderTargetCube invalido.");

		const size_t faceIndex = static_cast<size_t>(cubeMapFace);
		XNPP_CORE_ASSERT(faceIndex < 6, "CubeMapFace invalido.");

		const size_t mipSize = std::max<size_t>(1, m_size >> level);
		const size_t texelSize = Texture2D::Impl::GetFormatBytesPerPixel(m_format);
		const size_t copyBytes = elementCount * dataElementSize;

		const Rectangle targetRect = rect ? *rect : Rectangle{ 0, 0, static_cast<int32_t>(mipSize), static_cast<int32_t>(mipSize) };
		const uint8_t* srcPtr = static_cast<const uint8_t*>(data) + (startIndex * dataElementSize);
		const size_t rowBytes = static_cast<size_t>(targetRect.Width) * texelSize;

		if (m_usage == BufferUsage::None) {
			auto& dstMip = m_faceMipBuffers[faceIndex][level];
			if (!rect || (targetRect.X == 0 && targetRect.Y == 0 &&
				static_cast<size_t>(targetRect.Width) == mipSize &&
				static_cast<size_t>(targetRect.Height) == mipSize)) {
				std::memcpy(dstMip.data(), srcPtr, copyBytes);
			}
			else {
				const size_t dstPitch = mipSize * texelSize;
				for (int32_t y = 0; y < targetRect.Height; ++y) {
					const size_t dstOffset = ((targetRect.Y + y) * dstPitch) + (targetRect.X * texelSize);
					const size_t srcOffset = y * rowBytes;
					std::memcpy(dstMip.data() + dstOffset, srcPtr + srcOffset, rowBytes);
				}
			}
		}

		const bgfx::Memory* mem = bgfx::copy(srcPtr, static_cast<uint32_t>(copyBytes));
		bgfx::updateTextureCube(
			m_cubeHandle,
			0,
			ToBgfxCubeSide(cubeMapFace),
			static_cast<uint8_t>(level),
			static_cast<uint16_t>(targetRect.X),
			static_cast<uint16_t>(targetRect.Y),
			static_cast<uint16_t>(targetRect.Width),
			static_cast<uint16_t>(targetRect.Height),
			mem,
			static_cast<uint16_t>(rowBytes)
		);
	}
}

//////////////////////////////////////////////////////////////////
// EFFECT														//
//////////////////////////////////////////////////////////////////
namespace Xna {
	// =========================================================================
	// EFFECT PARAMETER
	// =========================================================================
	BgfxEffectParameterImpl::~BgfxEffectParameterImpl() {
		// Nota: bgfx::destroy(m_uniformHandle) pode ser chamado apenas se este Impl detiver a posse exclusiva
		if (bgfx::isValid(m_uniformHandle)) {
			bgfx::destroy(m_uniformHandle);
		}
	}

	void BgfxEffectParameterImpl::Apply(uint8_t& textureStageCounter) {
		if (!bgfx::isValid(m_uniformHandle)) return;

		if (m_type == EffectParameterType::Texture2D) {
			if (!m_texture2D.IsDisposed()) {
				const uint8_t stage = textureStageCounter++;
				bgfx::TextureHandle tex{ m_texture2D.GetImpl()->GetNativeHandle() };
				bgfx::setTexture(stage, m_uniformHandle, tex);
			}
			return;
		}

		// No bgfx, uniforms não-textura são enviados como Vec4 / Mat3 / Mat4 via setUniform
		if (!m_floatData.empty()) {
			bgfx::setUniform(m_uniformHandle, m_floatData.data(), m_numElements);
		}
		else if (!m_intData.empty()) {
			// bgfx espera float[4] mesmo para valores inteiros/booleanos em uniforms Vec4
			float padded[4] = {
				m_intData.size() > 0 ? static_cast<float>(m_intData[0]) : 0.0f,
				m_intData.size() > 1 ? static_cast<float>(m_intData[1]) : 0.0f,
				m_intData.size() > 2 ? static_cast<float>(m_intData[2]) : 0.0f,
				m_intData.size() > 3 ? static_cast<float>(m_intData[3]) : 0.0f
			};
			bgfx::setUniform(m_uniformHandle, padded, 1);
		}

		m_dirty = false;
	}

	// =========================================================================
	// EFFECT PASS
	// =========================================================================
	void BgfxEffectPassImpl::Apply() {
		XNPP_CORE_ASSERT(m_graphicsDevice != nullptr, "GraphicsDevice nulo no EffectPass.");
		XNPP_CORE_ASSERT(bgfx::isValid(m_programHandle), "ProgramHandle invalido no EffectPass.");

		uint8_t textureStage = 0;
		for (auto& param : m_parameters) {
			param->Apply(textureStage);
		}

		m_graphicsDevice->SetActiveProgram(m_programHandle.idx);
	}

	// =========================================================================
	// EFFECT
	// =========================================================================
	BgfxEffectImpl::~BgfxEffectImpl() {
		if (bgfx::isValid(m_programHandle)) {
			bgfx::destroy(m_programHandle);
		}
	}

	void BgfxEffectImpl::Init(std::span<const uint8_t> vsCode, std::span<const uint8_t> fsCode) {
		XNPP_CORE_ASSERT(!vsCode.empty() && !fsCode.empty(), "Binarios de shader vazios.");

		const bgfx::Memory* vsMem = bgfx::copy(vsCode.data(), static_cast<uint32_t>(vsCode.size()));
		const bgfx::Memory* fsMem = bgfx::copy(fsCode.data(), static_cast<uint32_t>(fsCode.size()));

		bgfx::ShaderHandle vsHandle = bgfx::createShader(vsMem);
		bgfx::ShaderHandle fsHandle = bgfx::createShader(fsMem);

		// Inspeciona os uniforms declarados dentro dos shaders compilados
		std::vector<bgfx::UniformHandle> discoveredUniforms(64);
		uint16_t vsUniformCount = bgfx::getShaderUniforms(vsHandle, discoveredUniforms.data(), 32);
		uint16_t fsUniformCount = bgfx::getShaderUniforms(fsHandle, discoveredUniforms.data() + vsUniformCount, 32);
		uint16_t totalUniforms = vsUniformCount + fsUniformCount;

		std::vector<EffectParameter> publicParams;
		std::vector<std::shared_ptr<EffectParameter::Impl>> internalParams;

		for (uint16_t i = 0; i < totalUniforms; ++i) {
			bgfx::UniformInfo info{};
			bgfx::getUniformInfo(discoveredUniforms[i], info);

			auto paramImpl = std::make_shared<BgfxEffectParameterImpl>();
			paramImpl->m_name = info.name;
			paramImpl->m_numElements = info.num;
			paramImpl->m_bgfxType = info.type;
			// Recria ou referencia o uniform handle para manter o tempo de vida vinculado ao EffectParameter
			paramImpl->m_uniformHandle = bgfx::createUniform(info.name, info.type, info.num);

			switch (info.type) {
			case bgfx::UniformType::Sampler:
				paramImpl->m_class = EffectParameterClass::Object;
				paramImpl->m_type = EffectParameterType::Texture2D;
				break;
			case bgfx::UniformType::Mat4:
				paramImpl->m_class = EffectParameterClass::Matrix;
				paramImpl->m_type = EffectParameterType::Single;
				paramImpl->m_rowCount = 4;
				paramImpl->m_columnCount = 4;
				paramImpl->m_floatData.resize(16 * info.num, 0.0f);
				break;
			case bgfx::UniformType::Mat3:
				paramImpl->m_class = EffectParameterClass::Matrix;
				paramImpl->m_type = EffectParameterType::Single;
				paramImpl->m_rowCount = 3;
				paramImpl->m_columnCount = 3;
				paramImpl->m_floatData.resize(9 * info.num, 0.0f);
				break;
			case bgfx::UniformType::Vec4:
			default:
				paramImpl->m_class = EffectParameterClass::Vector;
				paramImpl->m_type = EffectParameterType::Single;
				paramImpl->m_rowCount = 1;
				paramImpl->m_columnCount = 4;
				paramImpl->m_floatData.resize(4 * info.num, 0.0f);
				break;
			}

			internalParams.push_back(paramImpl);
			publicParams.emplace_back(paramImpl);
		}

		// Cria o programa e destrói os ShaderHandles intermediários
		m_programHandle = bgfx::createProgram(vsHandle, fsHandle, true);
		XNPP_CORE_ASSERT(bgfx::isValid(m_programHandle), "Falha ao criar bgfx::ProgramHandle no Effect.");

		m_parameters = EffectParameterCollection(std::move(publicParams));

		// Monta a técnica e o passe padrão
		auto passImpl = std::make_shared<BgfxEffectPassImpl>();
		passImpl->m_name = "Pass0";
		passImpl->m_graphicsDevice = m_graphicsDevice;
		passImpl->m_programHandle = m_programHandle;
		passImpl->m_parameters = std::move(internalParams);

		auto techImpl = std::make_shared<EffectTechnique::Impl>();
		techImpl->m_name = "DefaultTechnique";
		techImpl->m_passes = EffectPassCollection({ EffectPass(passImpl) });

		EffectTechnique defaultTech(techImpl);
		m_techniques = EffectTechniqueCollection({ defaultTech });
		m_currentTechnique = defaultTech;
	}
}

//////////////////////////////////////////////////////////////////
// SPRITE BATCH													//
//////////////////////////////////////////////////////////////////
namespace Xna {
	namespace {
		struct WindowsEmbeddedShaders {
			static constexpr unsigned char sprite_vs_bytes[] = {
			  0x56, 0x53, 0x48, 0x0b, 0x00, 0x00, 0x00, 0x00, 0x01, 0x83, 0xf2, 0xe1,
			  0x01, 0x00, 0x0f, 0x75, 0x5f, 0x6d, 0x6f, 0x64, 0x65, 0x6c, 0x56, 0x69,
			  0x65, 0x77, 0x50, 0x72, 0x6f, 0x6a, 0x04, 0x00, 0x00, 0x00, 0x04, 0x00,
			  0x00, 0x00, 0x00, 0x00, 0xd0, 0x02, 0x00, 0x00, 0x44, 0x58, 0x42, 0x43,
			  0x4c, 0xf7, 0xa9, 0xc4, 0x97, 0x68, 0x5e, 0x1a, 0xd3, 0x76, 0xfb, 0x54,
			  0x69, 0x8f, 0x86, 0x6d, 0x01, 0x00, 0x00, 0x00, 0xd0, 0x02, 0x00, 0x00,
			  0x03, 0x00, 0x00, 0x00, 0x2c, 0x00, 0x00, 0x00, 0x9c, 0x00, 0x00, 0x00,
			  0x10, 0x01, 0x00, 0x00, 0x49, 0x53, 0x47, 0x4e, 0x68, 0x00, 0x00, 0x00,
			  0x03, 0x00, 0x00, 0x00, 0x08, 0x00, 0x00, 0x00, 0x50, 0x00, 0x00, 0x00,
			  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x03, 0x00, 0x00, 0x00,
			  0x00, 0x00, 0x00, 0x00, 0x0f, 0x0f, 0x00, 0x00, 0x56, 0x00, 0x00, 0x00,
			  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x03, 0x00, 0x00, 0x00,
			  0x01, 0x00, 0x00, 0x00, 0x07, 0x07, 0x00, 0x00, 0x5f, 0x00, 0x00, 0x00,
			  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x03, 0x00, 0x00, 0x00,
			  0x02, 0x00, 0x00, 0x00, 0x03, 0x03, 0x00, 0x00, 0x43, 0x4f, 0x4c, 0x4f,
			  0x52, 0x00, 0x50, 0x4f, 0x53, 0x49, 0x54, 0x49, 0x4f, 0x4e, 0x00, 0x54,
			  0x45, 0x58, 0x43, 0x4f, 0x4f, 0x52, 0x44, 0x00, 0x4f, 0x53, 0x47, 0x4e,
			  0x6c, 0x00, 0x00, 0x00, 0x03, 0x00, 0x00, 0x00, 0x08, 0x00, 0x00, 0x00,
			  0x50, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00,
			  0x03, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x0f, 0x00, 0x00, 0x00,
			  0x5c, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
			  0x03, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x0f, 0x00, 0x00, 0x00,
			  0x62, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
			  0x03, 0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00, 0x03, 0x0c, 0x00, 0x00,
			  0x53, 0x56, 0x5f, 0x50, 0x4f, 0x53, 0x49, 0x54, 0x49, 0x4f, 0x4e, 0x00,
			  0x43, 0x4f, 0x4c, 0x4f, 0x52, 0x00, 0x54, 0x45, 0x58, 0x43, 0x4f, 0x4f,
			  0x52, 0x44, 0x00, 0xab, 0x53, 0x48, 0x45, 0x58, 0xb8, 0x01, 0x00, 0x00,
			  0x50, 0x00, 0x01, 0x00, 0x6e, 0x00, 0x00, 0x00, 0x6a, 0x88, 0x00, 0x01,
			  0x59, 0x00, 0x00, 0x04, 0x46, 0x8e, 0x20, 0x00, 0x00, 0x00, 0x00, 0x00,
			  0x04, 0x00, 0x00, 0x00, 0x5f, 0x00, 0x00, 0x03, 0xf2, 0x10, 0x10, 0x00,
			  0x00, 0x00, 0x00, 0x00, 0x5f, 0x00, 0x00, 0x03, 0x72, 0x10, 0x10, 0x00,
			  0x01, 0x00, 0x00, 0x00, 0x5f, 0x00, 0x00, 0x03, 0x32, 0x10, 0x10, 0x00,
			  0x02, 0x00, 0x00, 0x00, 0x67, 0x00, 0x00, 0x04, 0xf2, 0x20, 0x10, 0x00,
			  0x00, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x65, 0x00, 0x00, 0x03,
			  0xf2, 0x20, 0x10, 0x00, 0x01, 0x00, 0x00, 0x00, 0x65, 0x00, 0x00, 0x03,
			  0x32, 0x20, 0x10, 0x00, 0x02, 0x00, 0x00, 0x00, 0x68, 0x00, 0x00, 0x02,
			  0x03, 0x00, 0x00, 0x00, 0x38, 0x00, 0x00, 0x08, 0xf2, 0x00, 0x10, 0x00,
			  0x00, 0x00, 0x00, 0x00, 0x06, 0x10, 0x10, 0x00, 0x01, 0x00, 0x00, 0x00,
			  0x46, 0x8e, 0x20, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
			  0x38, 0x00, 0x00, 0x08, 0xf2, 0x00, 0x10, 0x00, 0x01, 0x00, 0x00, 0x00,
			  0x56, 0x15, 0x10, 0x00, 0x01, 0x00, 0x00, 0x00, 0x46, 0x8e, 0x20, 0x00,
			  0x00, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x07,
			  0xf2, 0x00, 0x10, 0x00, 0x00, 0x00, 0x00, 0x00, 0x46, 0x0e, 0x10, 0x00,
			  0x00, 0x00, 0x00, 0x00, 0x46, 0x0e, 0x10, 0x00, 0x01, 0x00, 0x00, 0x00,
			  0x38, 0x00, 0x00, 0x08, 0xf2, 0x00, 0x10, 0x00, 0x01, 0x00, 0x00, 0x00,
			  0xa6, 0x1a, 0x10, 0x00, 0x01, 0x00, 0x00, 0x00, 0x46, 0x8e, 0x20, 0x00,
			  0x00, 0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x07,
			  0xf2, 0x00, 0x10, 0x00, 0x00, 0x00, 0x00, 0x00, 0x46, 0x0e, 0x10, 0x00,
			  0x00, 0x00, 0x00, 0x00, 0x46, 0x0e, 0x10, 0x00, 0x01, 0x00, 0x00, 0x00,
			  0x38, 0x00, 0x00, 0x0b, 0xf2, 0x00, 0x10, 0x00, 0x01, 0x00, 0x00, 0x00,
			  0x46, 0x8e, 0x20, 0x00, 0x00, 0x00, 0x00, 0x00, 0x03, 0x00, 0x00, 0x00,
			  0x02, 0x40, 0x00, 0x00, 0x00, 0x00, 0x80, 0x3f, 0x00, 0x00, 0x80, 0x3f,
			  0x00, 0x00, 0x80, 0x3f, 0x00, 0x00, 0x80, 0x3f, 0x00, 0x00, 0x00, 0x07,
			  0xf2, 0x00, 0x10, 0x00, 0x00, 0x00, 0x00, 0x00, 0x46, 0x0e, 0x10, 0x00,
			  0x00, 0x00, 0x00, 0x00, 0x46, 0x0e, 0x10, 0x00, 0x01, 0x00, 0x00, 0x00,
			  0x36, 0x00, 0x00, 0x05, 0xf2, 0x00, 0x10, 0x00, 0x01, 0x00, 0x00, 0x00,
			  0x46, 0x1e, 0x10, 0x00, 0x00, 0x00, 0x00, 0x00, 0x36, 0x00, 0x00, 0x05,
			  0x32, 0x00, 0x10, 0x00, 0x02, 0x00, 0x00, 0x00, 0x46, 0x10, 0x10, 0x00,
			  0x02, 0x00, 0x00, 0x00, 0x36, 0x00, 0x00, 0x05, 0xf2, 0x20, 0x10, 0x00,
			  0x00, 0x00, 0x00, 0x00, 0x46, 0x0e, 0x10, 0x00, 0x00, 0x00, 0x00, 0x00,
			  0x36, 0x00, 0x00, 0x05, 0xf2, 0x20, 0x10, 0x00, 0x01, 0x00, 0x00, 0x00,
			  0x46, 0x0e, 0x10, 0x00, 0x01, 0x00, 0x00, 0x00, 0x36, 0x00, 0x00, 0x05,
			  0x32, 0x20, 0x10, 0x00, 0x02, 0x00, 0x00, 0x00, 0x46, 0x00, 0x10, 0x00,
			  0x02, 0x00, 0x00, 0x00, 0x3e, 0x00, 0x00, 0x01, 0x00, 0x03, 0x05, 0x00,
			  0x01, 0x00, 0x10, 0x00, 0x40, 0x00
			};

			static constexpr unsigned char sprite_fs_bytes[] = {
			  0x46, 0x53, 0x48, 0x0b, 0x01, 0x83, 0xf2, 0xe1, 0x00, 0x00, 0x00, 0x00,
			  0x01, 0x00, 0x09, 0x73, 0x5f, 0x74, 0x65, 0x78, 0x74, 0x75, 0x72, 0x65,
			  0x30, 0x01, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x90, 0x01,
			  0x00, 0x00, 0x44, 0x58, 0x42, 0x43, 0x20, 0x19, 0x9e, 0xef, 0x46, 0xd7,
			  0xd2, 0x3f, 0xe3, 0xed, 0x65, 0x99, 0xfb, 0x76, 0x3c, 0xf8, 0x01, 0x00,
			  0x00, 0x00, 0x90, 0x01, 0x00, 0x00, 0x03, 0x00, 0x00, 0x00, 0x2c, 0x00,
			  0x00, 0x00, 0xa0, 0x00, 0x00, 0x00, 0xd4, 0x00, 0x00, 0x00, 0x49, 0x53,
			  0x47, 0x4e, 0x6c, 0x00, 0x00, 0x00, 0x03, 0x00, 0x00, 0x00, 0x08, 0x00,
			  0x00, 0x00, 0x50, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x00,
			  0x00, 0x00, 0x03, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x0f, 0x00,
			  0x00, 0x00, 0x5c, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
			  0x00, 0x00, 0x03, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x0f, 0x0f,
			  0x00, 0x00, 0x62, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
			  0x00, 0x00, 0x03, 0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00, 0x03, 0x03,
			  0x00, 0x00, 0x53, 0x56, 0x5f, 0x50, 0x4f, 0x53, 0x49, 0x54, 0x49, 0x4f,
			  0x4e, 0x00, 0x43, 0x4f, 0x4c, 0x4f, 0x52, 0x00, 0x54, 0x45, 0x58, 0x43,
			  0x4f, 0x4f, 0x52, 0x44, 0x00, 0xab, 0x4f, 0x53, 0x47, 0x4e, 0x2c, 0x00,
			  0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x08, 0x00, 0x00, 0x00, 0x20, 0x00,
			  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x03, 0x00,
			  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x0f, 0x00, 0x00, 0x00, 0x53, 0x56,
			  0x5f, 0x54, 0x41, 0x52, 0x47, 0x45, 0x54, 0x00, 0xab, 0xab, 0x53, 0x48,
			  0x45, 0x58, 0xb4, 0x00, 0x00, 0x00, 0x50, 0x00, 0x00, 0x00, 0x2d, 0x00,
			  0x00, 0x00, 0x6a, 0x88, 0x00, 0x01, 0x5a, 0x00, 0x00, 0x03, 0x00, 0x60,
			  0x10, 0x00, 0x00, 0x00, 0x00, 0x00, 0x58, 0x18, 0x00, 0x04, 0x00, 0x70,
			  0x10, 0x00, 0x00, 0x00, 0x00, 0x00, 0x55, 0x55, 0x00, 0x00, 0x62, 0x10,
			  0x00, 0x03, 0xf2, 0x10, 0x10, 0x00, 0x01, 0x00, 0x00, 0x00, 0x62, 0x10,
			  0x00, 0x03, 0x32, 0x10, 0x10, 0x00, 0x02, 0x00, 0x00, 0x00, 0x65, 0x00,
			  0x00, 0x03, 0xf2, 0x20, 0x10, 0x00, 0x00, 0x00, 0x00, 0x00, 0x68, 0x00,
			  0x00, 0x02, 0x01, 0x00, 0x00, 0x00, 0x45, 0x00, 0x00, 0x8b, 0xc2, 0x00,
			  0x00, 0x80, 0x43, 0x55, 0x15, 0x00, 0xf2, 0x00, 0x10, 0x00, 0x00, 0x00,
			  0x00, 0x00, 0x46, 0x10, 0x10, 0x00, 0x02, 0x00, 0x00, 0x00, 0x46, 0x7e,
			  0x10, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x60, 0x10, 0x00, 0x00, 0x00,
			  0x00, 0x00, 0x36, 0x00, 0x00, 0x05, 0xf2, 0x00, 0x10, 0x00, 0x00, 0x00,
			  0x00, 0x00, 0x46, 0x0e, 0x10, 0x00, 0x00, 0x00, 0x00, 0x00, 0x38, 0x00,
			  0x00, 0x07, 0xf2, 0x20, 0x10, 0x00, 0x00, 0x00, 0x00, 0x00, 0x46, 0x0e,
			  0x10, 0x00, 0x00, 0x00, 0x00, 0x00, 0x46, 0x1e, 0x10, 0x00, 0x01, 0x00,
			  0x00, 0x00, 0x3e, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00
			};

			static constexpr unsigned int sprite_vs_len = 774;
			static constexpr unsigned int sprite_fs_len = 442;
		};

		struct LinuxEmbeddedShaders {
			static constexpr unsigned char sprite_fs_bytes[] = {
			  0x46, 0x53, 0x48, 0x0b, 0x01, 0x83, 0xf2, 0xe1, 0x00, 0x00, 0x00, 0x00,
			  0x01, 0x00, 0x09, 0x73, 0x5f, 0x74, 0x65, 0x78, 0x74, 0x75, 0x72, 0x65,
			  0x30, 0x00, 0x02, 0x00, 0x00, 0x00, 0x00, 0x02, 0x26, 0x00, 0x34, 0x03,
			  0x00, 0x00, 0x03, 0x02, 0x23, 0x07, 0x00, 0x00, 0x01, 0x00, 0x0b, 0x00,
			  0x08, 0x00, 0x92, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x11, 0x00,
			  0x02, 0x00, 0x01, 0x00, 0x00, 0x00, 0x0b, 0x00, 0x06, 0x00, 0x01, 0x00,
			  0x00, 0x00, 0x47, 0x4c, 0x53, 0x4c, 0x2e, 0x73, 0x74, 0x64, 0x2e, 0x34,
			  0x35, 0x30, 0x00, 0x00, 0x00, 0x00, 0x0e, 0x00, 0x03, 0x00, 0x00, 0x00,
			  0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x0f, 0x00, 0x08, 0x00, 0x04, 0x00,
			  0x00, 0x00, 0x04, 0x00, 0x00, 0x00, 0x6d, 0x61, 0x69, 0x6e, 0x00, 0x00,
			  0x00, 0x00, 0x4e, 0x00, 0x00, 0x00, 0x52, 0x00, 0x00, 0x00, 0x5f, 0x00,
			  0x00, 0x00, 0x10, 0x00, 0x03, 0x00, 0x04, 0x00, 0x00, 0x00, 0x07, 0x00,
			  0x00, 0x00, 0x03, 0x00, 0x03, 0x00, 0x05, 0x00, 0x00, 0x00, 0xf4, 0x01,
			  0x00, 0x00, 0x05, 0x00, 0x04, 0x00, 0x04, 0x00, 0x00, 0x00, 0x6d, 0x61,
			  0x69, 0x6e, 0x00, 0x00, 0x00, 0x00, 0x05, 0x00, 0x07, 0x00, 0x23, 0x00,
			  0x00, 0x00, 0x73, 0x5f, 0x74, 0x65, 0x78, 0x74, 0x75, 0x72, 0x65, 0x53,
			  0x61, 0x6d, 0x70, 0x6c, 0x65, 0x72, 0x00, 0x00, 0x00, 0x00, 0x05, 0x00,
			  0x07, 0x00, 0x26, 0x00, 0x00, 0x00, 0x73, 0x5f, 0x74, 0x65, 0x78, 0x74,
			  0x75, 0x72, 0x65, 0x54, 0x65, 0x78, 0x74, 0x75, 0x72, 0x65, 0x00, 0x00,
			  0x00, 0x00, 0x05, 0x00, 0x05, 0x00, 0x4e, 0x00, 0x00, 0x00, 0x76, 0x5f,
			  0x63, 0x6f, 0x6c, 0x6f, 0x72, 0x30, 0x00, 0x00, 0x00, 0x00, 0x05, 0x00,
			  0x05, 0x00, 0x52, 0x00, 0x00, 0x00, 0x76, 0x5f, 0x74, 0x65, 0x78, 0x63,
			  0x6f, 0x6f, 0x72, 0x64, 0x30, 0x00, 0x05, 0x00, 0x06, 0x00, 0x5f, 0x00,
			  0x00, 0x00, 0x62, 0x67, 0x66, 0x78, 0x5f, 0x46, 0x72, 0x61, 0x67, 0x44,
			  0x61, 0x74, 0x61, 0x30, 0x00, 0x00, 0x47, 0x00, 0x04, 0x00, 0x23, 0x00,
			  0x00, 0x00, 0x21, 0x00, 0x00, 0x00, 0x12, 0x00, 0x00, 0x00, 0x47, 0x00,
			  0x04, 0x00, 0x23, 0x00, 0x00, 0x00, 0x22, 0x00, 0x00, 0x00, 0x00, 0x00,
			  0x00, 0x00, 0x47, 0x00, 0x04, 0x00, 0x26, 0x00, 0x00, 0x00, 0x21, 0x00,
			  0x00, 0x00, 0x02, 0x00, 0x00, 0x00, 0x47, 0x00, 0x04, 0x00, 0x26, 0x00,
			  0x00, 0x00, 0x22, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x47, 0x00,
			  0x04, 0x00, 0x4e, 0x00, 0x00, 0x00, 0x1e, 0x00, 0x00, 0x00, 0x00, 0x00,
			  0x00, 0x00, 0x47, 0x00, 0x04, 0x00, 0x52, 0x00, 0x00, 0x00, 0x1e, 0x00,
			  0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x47, 0x00, 0x04, 0x00, 0x5f, 0x00,
			  0x00, 0x00, 0x1e, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x13, 0x00,
			  0x02, 0x00, 0x02, 0x00, 0x00, 0x00, 0x21, 0x00, 0x03, 0x00, 0x03, 0x00,
			  0x00, 0x00, 0x02, 0x00, 0x00, 0x00, 0x1a, 0x00, 0x02, 0x00, 0x06, 0x00,
			  0x00, 0x00, 0x16, 0x00, 0x03, 0x00, 0x07, 0x00, 0x00, 0x00, 0x20, 0x00,
			  0x00, 0x00, 0x19, 0x00, 0x09, 0x00, 0x08, 0x00, 0x00, 0x00, 0x07, 0x00,
			  0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
			  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00,
			  0x00, 0x00, 0x17, 0x00, 0x04, 0x00, 0x0b, 0x00, 0x00, 0x00, 0x07, 0x00,
			  0x00, 0x00, 0x02, 0x00, 0x00, 0x00, 0x17, 0x00, 0x04, 0x00, 0x0d, 0x00,
			  0x00, 0x00, 0x07, 0x00, 0x00, 0x00, 0x04, 0x00, 0x00, 0x00, 0x20, 0x00,
			  0x04, 0x00, 0x22, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x06, 0x00,
			  0x00, 0x00, 0x3b, 0x00, 0x04, 0x00, 0x22, 0x00, 0x00, 0x00, 0x23, 0x00,
			  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x20, 0x00, 0x04, 0x00, 0x25, 0x00,
			  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x08, 0x00, 0x00, 0x00, 0x3b, 0x00,
			  0x04, 0x00, 0x25, 0x00, 0x00, 0x00, 0x26, 0x00, 0x00, 0x00, 0x00, 0x00,
			  0x00, 0x00, 0x1b, 0x00, 0x03, 0x00, 0x32, 0x00, 0x00, 0x00, 0x08, 0x00,
			  0x00, 0x00, 0x20, 0x00, 0x04, 0x00, 0x4a, 0x00, 0x00, 0x00, 0x01, 0x00,
			  0x00, 0x00, 0x0d, 0x00, 0x00, 0x00, 0x3b, 0x00, 0x04, 0x00, 0x4a, 0x00,
			  0x00, 0x00, 0x4e, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x20, 0x00,
			  0x04, 0x00, 0x51, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x0b, 0x00,
			  0x00, 0x00, 0x3b, 0x00, 0x04, 0x00, 0x51, 0x00, 0x00, 0x00, 0x52, 0x00,
			  0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x20, 0x00, 0x04, 0x00, 0x5e, 0x00,
			  0x00, 0x00, 0x03, 0x00, 0x00, 0x00, 0x0d, 0x00, 0x00, 0x00, 0x3b, 0x00,
			  0x04, 0x00, 0x5e, 0x00, 0x00, 0x00, 0x5f, 0x00, 0x00, 0x00, 0x03, 0x00,
			  0x00, 0x00, 0x36, 0x00, 0x05, 0x00, 0x02, 0x00, 0x00, 0x00, 0x04, 0x00,
			  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x03, 0x00, 0x00, 0x00, 0xf8, 0x00,
			  0x02, 0x00, 0x05, 0x00, 0x00, 0x00, 0x3d, 0x00, 0x04, 0x00, 0x06, 0x00,
			  0x00, 0x00, 0x24, 0x00, 0x00, 0x00, 0x23, 0x00, 0x00, 0x00, 0x3d, 0x00,
			  0x04, 0x00, 0x08, 0x00, 0x00, 0x00, 0x27, 0x00, 0x00, 0x00, 0x26, 0x00,
			  0x00, 0x00, 0x3d, 0x00, 0x04, 0x00, 0x0d, 0x00, 0x00, 0x00, 0x4f, 0x00,
			  0x00, 0x00, 0x4e, 0x00, 0x00, 0x00, 0x3d, 0x00, 0x04, 0x00, 0x0b, 0x00,
			  0x00, 0x00, 0x53, 0x00, 0x00, 0x00, 0x52, 0x00, 0x00, 0x00, 0x56, 0x00,
			  0x05, 0x00, 0x32, 0x00, 0x00, 0x00, 0x8f, 0x00, 0x00, 0x00, 0x27, 0x00,
			  0x00, 0x00, 0x24, 0x00, 0x00, 0x00, 0x57, 0x00, 0x05, 0x00, 0x0d, 0x00,
			  0x00, 0x00, 0x91, 0x00, 0x00, 0x00, 0x8f, 0x00, 0x00, 0x00, 0x53, 0x00,
			  0x00, 0x00, 0x85, 0x00, 0x05, 0x00, 0x0d, 0x00, 0x00, 0x00, 0x84, 0x00,
			  0x00, 0x00, 0x91, 0x00, 0x00, 0x00, 0x4f, 0x00, 0x00, 0x00, 0x3e, 0x00,
			  0x03, 0x00, 0x5f, 0x00, 0x00, 0x00, 0x84, 0x00, 0x00, 0x00, 0xfd, 0x00,
			  0x01, 0x00, 0x38, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00
			};

			static constexpr unsigned char sprite_vs_bytes[] = {
			  0x56, 0x53, 0x48, 0x0b, 0x00, 0x00, 0x00, 0x00, 0x01, 0x83, 0xf2, 0xe1,
			  0x01, 0x00, 0x0f, 0x75, 0x5f, 0x6d, 0x6f, 0x64, 0x65, 0x6c, 0x56, 0x69,
			  0x65, 0x77, 0x50, 0x72, 0x6f, 0x6a, 0x04, 0x01, 0x00, 0x00, 0x04, 0x00,
			  0x00, 0x00, 0x00, 0x00, 0xc0, 0x04, 0x00, 0x00, 0x03, 0x02, 0x23, 0x07,
			  0x00, 0x00, 0x01, 0x00, 0x0b, 0x00, 0x08, 0x00, 0x6c, 0x00, 0x00, 0x00,
			  0x00, 0x00, 0x00, 0x00, 0x11, 0x00, 0x02, 0x00, 0x01, 0x00, 0x00, 0x00,
			  0x0b, 0x00, 0x06, 0x00, 0x01, 0x00, 0x00, 0x00, 0x47, 0x4c, 0x53, 0x4c,
			  0x2e, 0x73, 0x74, 0x64, 0x2e, 0x34, 0x35, 0x30, 0x00, 0x00, 0x00, 0x00,
			  0x0e, 0x00, 0x03, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00,
			  0x0f, 0x00, 0x0b, 0x00, 0x00, 0x00, 0x00, 0x00, 0x04, 0x00, 0x00, 0x00,
			  0x6d, 0x61, 0x69, 0x6e, 0x00, 0x00, 0x00, 0x00, 0x32, 0x00, 0x00, 0x00,
			  0x36, 0x00, 0x00, 0x00, 0x3a, 0x00, 0x00, 0x00, 0x45, 0x00, 0x00, 0x00,
			  0x48, 0x00, 0x00, 0x00, 0x4c, 0x00, 0x00, 0x00, 0x03, 0x00, 0x03, 0x00,
			  0x05, 0x00, 0x00, 0x00, 0xf4, 0x01, 0x00, 0x00, 0x05, 0x00, 0x04, 0x00,
			  0x04, 0x00, 0x00, 0x00, 0x6d, 0x61, 0x69, 0x6e, 0x00, 0x00, 0x00, 0x00,
			  0x05, 0x00, 0x06, 0x00, 0x21, 0x00, 0x00, 0x00, 0x55, 0x6e, 0x69, 0x66,
			  0x6f, 0x72, 0x6d, 0x42, 0x6c, 0x6f, 0x63, 0x6b, 0x00, 0x00, 0x00, 0x00,
			  0x06, 0x00, 0x07, 0x00, 0x21, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
			  0x75, 0x5f, 0x6d, 0x6f, 0x64, 0x65, 0x6c, 0x56, 0x69, 0x65, 0x77, 0x50,
			  0x72, 0x6f, 0x6a, 0x00, 0x05, 0x00, 0x03, 0x00, 0x23, 0x00, 0x00, 0x00,
			  0x00, 0x00, 0x00, 0x00, 0x05, 0x00, 0x05, 0x00, 0x32, 0x00, 0x00, 0x00,
			  0x61, 0x5f, 0x63, 0x6f, 0x6c, 0x6f, 0x72, 0x30, 0x00, 0x00, 0x00, 0x00,
			  0x05, 0x00, 0x05, 0x00, 0x36, 0x00, 0x00, 0x00, 0x61, 0x5f, 0x70, 0x6f,
			  0x73, 0x69, 0x74, 0x69, 0x6f, 0x6e, 0x00, 0x00, 0x05, 0x00, 0x05, 0x00,
			  0x3a, 0x00, 0x00, 0x00, 0x61, 0x5f, 0x74, 0x65, 0x78, 0x63, 0x6f, 0x6f,
			  0x72, 0x64, 0x30, 0x00, 0x05, 0x00, 0x0a, 0x00, 0x45, 0x00, 0x00, 0x00,
			  0x40, 0x65, 0x6e, 0x74, 0x72, 0x79, 0x50, 0x6f, 0x69, 0x6e, 0x74, 0x4f,
			  0x75, 0x74, 0x70, 0x75, 0x74, 0x2e, 0x67, 0x6c, 0x5f, 0x50, 0x6f, 0x73,
			  0x69, 0x74, 0x69, 0x6f, 0x6e, 0x00, 0x00, 0x00, 0x05, 0x00, 0x09, 0x00,
			  0x48, 0x00, 0x00, 0x00, 0x40, 0x65, 0x6e, 0x74, 0x72, 0x79, 0x50, 0x6f,
			  0x69, 0x6e, 0x74, 0x4f, 0x75, 0x74, 0x70, 0x75, 0x74, 0x2e, 0x76, 0x5f,
			  0x63, 0x6f, 0x6c, 0x6f, 0x72, 0x30, 0x00, 0x00, 0x05, 0x00, 0x0a, 0x00,
			  0x4c, 0x00, 0x00, 0x00, 0x40, 0x65, 0x6e, 0x74, 0x72, 0x79, 0x50, 0x6f,
			  0x69, 0x6e, 0x74, 0x4f, 0x75, 0x74, 0x70, 0x75, 0x74, 0x2e, 0x76, 0x5f,
			  0x74, 0x65, 0x78, 0x63, 0x6f, 0x6f, 0x72, 0x64, 0x30, 0x00, 0x00, 0x00,
			  0x47, 0x00, 0x03, 0x00, 0x21, 0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00,
			  0x48, 0x00, 0x04, 0x00, 0x21, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
			  0x04, 0x00, 0x00, 0x00, 0x48, 0x00, 0x05, 0x00, 0x21, 0x00, 0x00, 0x00,
			  0x00, 0x00, 0x00, 0x00, 0x07, 0x00, 0x00, 0x00, 0x10, 0x00, 0x00, 0x00,
			  0x48, 0x00, 0x05, 0x00, 0x21, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
			  0x23, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x47, 0x00, 0x04, 0x00,
			  0x23, 0x00, 0x00, 0x00, 0x21, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
			  0x47, 0x00, 0x04, 0x00, 0x23, 0x00, 0x00, 0x00, 0x22, 0x00, 0x00, 0x00,
			  0x00, 0x00, 0x00, 0x00, 0x47, 0x00, 0x04, 0x00, 0x32, 0x00, 0x00, 0x00,
			  0x1e, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x47, 0x00, 0x04, 0x00,
			  0x36, 0x00, 0x00, 0x00, 0x1e, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00,
			  0x47, 0x00, 0x04, 0x00, 0x3a, 0x00, 0x00, 0x00, 0x1e, 0x00, 0x00, 0x00,
			  0x02, 0x00, 0x00, 0x00, 0x47, 0x00, 0x04, 0x00, 0x45, 0x00, 0x00, 0x00,
			  0x0b, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x47, 0x00, 0x04, 0x00,
			  0x48, 0x00, 0x00, 0x00, 0x1e, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
			  0x47, 0x00, 0x04, 0x00, 0x4c, 0x00, 0x00, 0x00, 0x1e, 0x00, 0x00, 0x00,
			  0x01, 0x00, 0x00, 0x00, 0x13, 0x00, 0x02, 0x00, 0x02, 0x00, 0x00, 0x00,
			  0x21, 0x00, 0x03, 0x00, 0x03, 0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00,
			  0x16, 0x00, 0x03, 0x00, 0x06, 0x00, 0x00, 0x00, 0x20, 0x00, 0x00, 0x00,
			  0x17, 0x00, 0x04, 0x00, 0x07, 0x00, 0x00, 0x00, 0x06, 0x00, 0x00, 0x00,
			  0x04, 0x00, 0x00, 0x00, 0x17, 0x00, 0x04, 0x00, 0x09, 0x00, 0x00, 0x00,
			  0x06, 0x00, 0x00, 0x00, 0x03, 0x00, 0x00, 0x00, 0x17, 0x00, 0x04, 0x00,
			  0x0b, 0x00, 0x00, 0x00, 0x06, 0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00,
			  0x15, 0x00, 0x04, 0x00, 0x16, 0x00, 0x00, 0x00, 0x20, 0x00, 0x00, 0x00,
			  0x01, 0x00, 0x00, 0x00, 0x2b, 0x00, 0x04, 0x00, 0x16, 0x00, 0x00, 0x00,
			  0x19, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x2b, 0x00, 0x04, 0x00,
			  0x06, 0x00, 0x00, 0x00, 0x1b, 0x00, 0x00, 0x00, 0x00, 0x00, 0x80, 0x3f,
			  0x18, 0x00, 0x04, 0x00, 0x20, 0x00, 0x00, 0x00, 0x07, 0x00, 0x00, 0x00,
			  0x04, 0x00, 0x00, 0x00, 0x1e, 0x00, 0x03, 0x00, 0x21, 0x00, 0x00, 0x00,
			  0x20, 0x00, 0x00, 0x00, 0x20, 0x00, 0x04, 0x00, 0x22, 0x00, 0x00, 0x00,
			  0x02, 0x00, 0x00, 0x00, 0x21, 0x00, 0x00, 0x00, 0x3b, 0x00, 0x04, 0x00,
			  0x22, 0x00, 0x00, 0x00, 0x23, 0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00,
			  0x20, 0x00, 0x04, 0x00, 0x24, 0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00,
			  0x20, 0x00, 0x00, 0x00, 0x20, 0x00, 0x04, 0x00, 0x31, 0x00, 0x00, 0x00,
			  0x01, 0x00, 0x00, 0x00, 0x07, 0x00, 0x00, 0x00, 0x3b, 0x00, 0x04, 0x00,
			  0x31, 0x00, 0x00, 0x00, 0x32, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00,
			  0x20, 0x00, 0x04, 0x00, 0x35, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00,
			  0x09, 0x00, 0x00, 0x00, 0x3b, 0x00, 0x04, 0x00, 0x35, 0x00, 0x00, 0x00,
			  0x36, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x20, 0x00, 0x04, 0x00,
			  0x39, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x0b, 0x00, 0x00, 0x00,
			  0x3b, 0x00, 0x04, 0x00, 0x39, 0x00, 0x00, 0x00, 0x3a, 0x00, 0x00, 0x00,
			  0x01, 0x00, 0x00, 0x00, 0x20, 0x00, 0x04, 0x00, 0x44, 0x00, 0x00, 0x00,
			  0x03, 0x00, 0x00, 0x00, 0x07, 0x00, 0x00, 0x00, 0x3b, 0x00, 0x04, 0x00,
			  0x44, 0x00, 0x00, 0x00, 0x45, 0x00, 0x00, 0x00, 0x03, 0x00, 0x00, 0x00,
			  0x3b, 0x00, 0x04, 0x00, 0x44, 0x00, 0x00, 0x00, 0x48, 0x00, 0x00, 0x00,
			  0x03, 0x00, 0x00, 0x00, 0x20, 0x00, 0x04, 0x00, 0x4b, 0x00, 0x00, 0x00,
			  0x03, 0x00, 0x00, 0x00, 0x0b, 0x00, 0x00, 0x00, 0x3b, 0x00, 0x04, 0x00,
			  0x4b, 0x00, 0x00, 0x00, 0x4c, 0x00, 0x00, 0x00, 0x03, 0x00, 0x00, 0x00,
			  0x36, 0x00, 0x05, 0x00, 0x02, 0x00, 0x00, 0x00, 0x04, 0x00, 0x00, 0x00,
			  0x00, 0x00, 0x00, 0x00, 0x03, 0x00, 0x00, 0x00, 0xf8, 0x00, 0x02, 0x00,
			  0x05, 0x00, 0x00, 0x00, 0x3d, 0x00, 0x04, 0x00, 0x07, 0x00, 0x00, 0x00,
			  0x33, 0x00, 0x00, 0x00, 0x32, 0x00, 0x00, 0x00, 0x3d, 0x00, 0x04, 0x00,
			  0x09, 0x00, 0x00, 0x00, 0x37, 0x00, 0x00, 0x00, 0x36, 0x00, 0x00, 0x00,
			  0x3d, 0x00, 0x04, 0x00, 0x0b, 0x00, 0x00, 0x00, 0x3b, 0x00, 0x00, 0x00,
			  0x3a, 0x00, 0x00, 0x00, 0x51, 0x00, 0x05, 0x00, 0x06, 0x00, 0x00, 0x00,
			  0x65, 0x00, 0x00, 0x00, 0x37, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
			  0x51, 0x00, 0x05, 0x00, 0x06, 0x00, 0x00, 0x00, 0x66, 0x00, 0x00, 0x00,
			  0x37, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x51, 0x00, 0x05, 0x00,
			  0x06, 0x00, 0x00, 0x00, 0x67, 0x00, 0x00, 0x00, 0x37, 0x00, 0x00, 0x00,
			  0x02, 0x00, 0x00, 0x00, 0x50, 0x00, 0x07, 0x00, 0x07, 0x00, 0x00, 0x00,
			  0x68, 0x00, 0x00, 0x00, 0x65, 0x00, 0x00, 0x00, 0x66, 0x00, 0x00, 0x00,
			  0x67, 0x00, 0x00, 0x00, 0x1b, 0x00, 0x00, 0x00, 0x41, 0x00, 0x05, 0x00,
			  0x24, 0x00, 0x00, 0x00, 0x69, 0x00, 0x00, 0x00, 0x23, 0x00, 0x00, 0x00,
			  0x19, 0x00, 0x00, 0x00, 0x3d, 0x00, 0x04, 0x00, 0x20, 0x00, 0x00, 0x00,
			  0x6a, 0x00, 0x00, 0x00, 0x69, 0x00, 0x00, 0x00, 0x90, 0x00, 0x05, 0x00,
			  0x07, 0x00, 0x00, 0x00, 0x6b, 0x00, 0x00, 0x00, 0x68, 0x00, 0x00, 0x00,
			  0x6a, 0x00, 0x00, 0x00, 0x3e, 0x00, 0x03, 0x00, 0x45, 0x00, 0x00, 0x00,
			  0x6b, 0x00, 0x00, 0x00, 0x3e, 0x00, 0x03, 0x00, 0x48, 0x00, 0x00, 0x00,
			  0x33, 0x00, 0x00, 0x00, 0x3e, 0x00, 0x03, 0x00, 0x4c, 0x00, 0x00, 0x00,
			  0x3b, 0x00, 0x00, 0x00, 0xfd, 0x00, 0x01, 0x00, 0x38, 0x00, 0x01, 0x00,
			  0x00, 0x03, 0x05, 0x00, 0x01, 0x00, 0x10, 0x00, 0x40, 0x00
			};

			static constexpr unsigned int sprite_vs_len = 1270;
			static constexpr unsigned int sprite_fs_len = 862;
		};

		struct LinuxOpenglEmbeddedShaders {
			static constexpr unsigned char sprite_fs_bytes[] = {
			  0x46, 0x53, 0x48, 0x0b, 0x01, 0x83, 0xf2, 0xe1, 0x00, 0x00, 0x00, 0x00,
			  0x01, 0x00, 0x09, 0x73, 0x5f, 0x74, 0x65, 0x78, 0x74, 0x75, 0x72, 0x65,
			  0x30, 0x00, 0x02, 0x00, 0x00, 0x00, 0x00, 0x02, 0x26, 0x00, 0x34, 0x03,
			  0x00, 0x00, 0x03, 0x02, 0x23, 0x07, 0x00, 0x00, 0x01, 0x00, 0x0b, 0x00,
			  0x08, 0x00, 0x92, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x11, 0x00,
			  0x02, 0x00, 0x01, 0x00, 0x00, 0x00, 0x0b, 0x00, 0x06, 0x00, 0x01, 0x00,
			  0x00, 0x00, 0x47, 0x4c, 0x53, 0x4c, 0x2e, 0x73, 0x74, 0x64, 0x2e, 0x34,
			  0x35, 0x30, 0x00, 0x00, 0x00, 0x00, 0x0e, 0x00, 0x03, 0x00, 0x00, 0x00,
			  0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x0f, 0x00, 0x08, 0x00, 0x04, 0x00,
			  0x00, 0x00, 0x04, 0x00, 0x00, 0x00, 0x6d, 0x61, 0x69, 0x6e, 0x00, 0x00,
			  0x00, 0x00, 0x4e, 0x00, 0x00, 0x00, 0x52, 0x00, 0x00, 0x00, 0x5f, 0x00,
			  0x00, 0x00, 0x10, 0x00, 0x03, 0x00, 0x04, 0x00, 0x00, 0x00, 0x07, 0x00,
			  0x00, 0x00, 0x03, 0x00, 0x03, 0x00, 0x05, 0x00, 0x00, 0x00, 0xf4, 0x01,
			  0x00, 0x00, 0x05, 0x00, 0x04, 0x00, 0x04, 0x00, 0x00, 0x00, 0x6d, 0x61,
			  0x69, 0x6e, 0x00, 0x00, 0x00, 0x00, 0x05, 0x00, 0x07, 0x00, 0x23, 0x00,
			  0x00, 0x00, 0x73, 0x5f, 0x74, 0x65, 0x78, 0x74, 0x75, 0x72, 0x65, 0x53,
			  0x61, 0x6d, 0x70, 0x6c, 0x65, 0x72, 0x00, 0x00, 0x00, 0x00, 0x05, 0x00,
			  0x07, 0x00, 0x26, 0x00, 0x00, 0x00, 0x73, 0x5f, 0x74, 0x65, 0x78, 0x74,
			  0x75, 0x72, 0x65, 0x54, 0x65, 0x78, 0x74, 0x75, 0x72, 0x65, 0x00, 0x00,
			  0x00, 0x00, 0x05, 0x00, 0x05, 0x00, 0x4e, 0x00, 0x00, 0x00, 0x76, 0x5f,
			  0x63, 0x6f, 0x6c, 0x6f, 0x72, 0x30, 0x00, 0x00, 0x00, 0x00, 0x05, 0x00,
			  0x05, 0x00, 0x52, 0x00, 0x00, 0x00, 0x76, 0x5f, 0x74, 0x65, 0x78, 0x63,
			  0x6f, 0x6f, 0x72, 0x64, 0x30, 0x00, 0x05, 0x00, 0x06, 0x00, 0x5f, 0x00,
			  0x00, 0x00, 0x62, 0x67, 0x66, 0x78, 0x5f, 0x46, 0x72, 0x61, 0x67, 0x44,
			  0x61, 0x74, 0x61, 0x30, 0x00, 0x00, 0x47, 0x00, 0x04, 0x00, 0x23, 0x00,
			  0x00, 0x00, 0x21, 0x00, 0x00, 0x00, 0x12, 0x00, 0x00, 0x00, 0x47, 0x00,
			  0x04, 0x00, 0x23, 0x00, 0x00, 0x00, 0x22, 0x00, 0x00, 0x00, 0x00, 0x00,
			  0x00, 0x00, 0x47, 0x00, 0x04, 0x00, 0x26, 0x00, 0x00, 0x00, 0x21, 0x00,
			  0x00, 0x00, 0x02, 0x00, 0x00, 0x00, 0x47, 0x00, 0x04, 0x00, 0x26, 0x00,
			  0x00, 0x00, 0x22, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x47, 0x00,
			  0x04, 0x00, 0x4e, 0x00, 0x00, 0x00, 0x1e, 0x00, 0x00, 0x00, 0x00, 0x00,
			  0x00, 0x00, 0x47, 0x00, 0x04, 0x00, 0x52, 0x00, 0x00, 0x00, 0x1e, 0x00,
			  0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x47, 0x00, 0x04, 0x00, 0x5f, 0x00,
			  0x00, 0x00, 0x1e, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x13, 0x00,
			  0x02, 0x00, 0x02, 0x00, 0x00, 0x00, 0x21, 0x00, 0x03, 0x00, 0x03, 0x00,
			  0x00, 0x00, 0x02, 0x00, 0x00, 0x00, 0x1a, 0x00, 0x02, 0x00, 0x06, 0x00,
			  0x00, 0x00, 0x16, 0x00, 0x03, 0x00, 0x07, 0x00, 0x00, 0x00, 0x20, 0x00,
			  0x00, 0x00, 0x19, 0x00, 0x09, 0x00, 0x08, 0x00, 0x00, 0x00, 0x07, 0x00,
			  0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
			  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00,
			  0x00, 0x00, 0x17, 0x00, 0x04, 0x00, 0x0b, 0x00, 0x00, 0x00, 0x07, 0x00,
			  0x00, 0x00, 0x02, 0x00, 0x00, 0x00, 0x17, 0x00, 0x04, 0x00, 0x0d, 0x00,
			  0x00, 0x00, 0x07, 0x00, 0x00, 0x00, 0x04, 0x00, 0x00, 0x00, 0x20, 0x00,
			  0x04, 0x00, 0x22, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x06, 0x00,
			  0x00, 0x00, 0x3b, 0x00, 0x04, 0x00, 0x22, 0x00, 0x00, 0x00, 0x23, 0x00,
			  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x20, 0x00, 0x04, 0x00, 0x25, 0x00,
			  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x08, 0x00, 0x00, 0x00, 0x3b, 0x00,
			  0x04, 0x00, 0x25, 0x00, 0x00, 0x00, 0x26, 0x00, 0x00, 0x00, 0x00, 0x00,
			  0x00, 0x00, 0x1b, 0x00, 0x03, 0x00, 0x32, 0x00, 0x00, 0x00, 0x08, 0x00,
			  0x00, 0x00, 0x20, 0x00, 0x04, 0x00, 0x4a, 0x00, 0x00, 0x00, 0x01, 0x00,
			  0x00, 0x00, 0x0d, 0x00, 0x00, 0x00, 0x3b, 0x00, 0x04, 0x00, 0x4a, 0x00,
			  0x00, 0x00, 0x4e, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x20, 0x00,
			  0x04, 0x00, 0x51, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x0b, 0x00,
			  0x00, 0x00, 0x3b, 0x00, 0x04, 0x00, 0x51, 0x00, 0x00, 0x00, 0x52, 0x00,
			  0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x20, 0x00, 0x04, 0x00, 0x5e, 0x00,
			  0x00, 0x00, 0x03, 0x00, 0x00, 0x00, 0x0d, 0x00, 0x00, 0x00, 0x3b, 0x00,
			  0x04, 0x00, 0x5e, 0x00, 0x00, 0x00, 0x5f, 0x00, 0x00, 0x00, 0x03, 0x00,
			  0x00, 0x00, 0x36, 0x00, 0x05, 0x00, 0x02, 0x00, 0x00, 0x00, 0x04, 0x00,
			  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x03, 0x00, 0x00, 0x00, 0xf8, 0x00,
			  0x02, 0x00, 0x05, 0x00, 0x00, 0x00, 0x3d, 0x00, 0x04, 0x00, 0x06, 0x00,
			  0x00, 0x00, 0x24, 0x00, 0x00, 0x00, 0x23, 0x00, 0x00, 0x00, 0x3d, 0x00,
			  0x04, 0x00, 0x08, 0x00, 0x00, 0x00, 0x27, 0x00, 0x00, 0x00, 0x26, 0x00,
			  0x00, 0x00, 0x3d, 0x00, 0x04, 0x00, 0x0d, 0x00, 0x00, 0x00, 0x4f, 0x00,
			  0x00, 0x00, 0x4e, 0x00, 0x00, 0x00, 0x3d, 0x00, 0x04, 0x00, 0x0b, 0x00,
			  0x00, 0x00, 0x53, 0x00, 0x00, 0x00, 0x52, 0x00, 0x00, 0x00, 0x56, 0x00,
			  0x05, 0x00, 0x32, 0x00, 0x00, 0x00, 0x8f, 0x00, 0x00, 0x00, 0x27, 0x00,
			  0x00, 0x00, 0x24, 0x00, 0x00, 0x00, 0x57, 0x00, 0x05, 0x00, 0x0d, 0x00,
			  0x00, 0x00, 0x91, 0x00, 0x00, 0x00, 0x8f, 0x00, 0x00, 0x00, 0x53, 0x00,
			  0x00, 0x00, 0x85, 0x00, 0x05, 0x00, 0x0d, 0x00, 0x00, 0x00, 0x84, 0x00,
			  0x00, 0x00, 0x91, 0x00, 0x00, 0x00, 0x4f, 0x00, 0x00, 0x00, 0x3e, 0x00,
			  0x03, 0x00, 0x5f, 0x00, 0x00, 0x00, 0x84, 0x00, 0x00, 0x00, 0xfd, 0x00,
			  0x01, 0x00, 0x38, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00
			};

			static constexpr unsigned char sprite_vs_bytes[] = {
			  0x56, 0x53, 0x48, 0x0b, 0x00, 0x00, 0x00, 0x00, 0x01, 0x83, 0xf2, 0xe1,
			  0x01, 0x00, 0x0f, 0x75, 0x5f, 0x6d, 0x6f, 0x64, 0x65, 0x6c, 0x56, 0x69,
			  0x65, 0x77, 0x50, 0x72, 0x6f, 0x6a, 0x04, 0x01, 0x00, 0x00, 0x04, 0x00,
			  0x00, 0x00, 0x00, 0x00, 0x38, 0x01, 0x00, 0x00, 0x69, 0x6e, 0x20, 0x76,
			  0x65, 0x63, 0x34, 0x20, 0x61, 0x5f, 0x63, 0x6f, 0x6c, 0x6f, 0x72, 0x30,
			  0x3b, 0x0a, 0x69, 0x6e, 0x20, 0x76, 0x65, 0x63, 0x33, 0x20, 0x61, 0x5f,
			  0x70, 0x6f, 0x73, 0x69, 0x74, 0x69, 0x6f, 0x6e, 0x3b, 0x0a, 0x69, 0x6e,
			  0x20, 0x76, 0x65, 0x63, 0x32, 0x20, 0x61, 0x5f, 0x74, 0x65, 0x78, 0x63,
			  0x6f, 0x6f, 0x72, 0x64, 0x30, 0x3b, 0x0a, 0x6f, 0x75, 0x74, 0x20, 0x76,
			  0x65, 0x63, 0x34, 0x20, 0x76, 0x5f, 0x63, 0x6f, 0x6c, 0x6f, 0x72, 0x30,
			  0x3b, 0x0a, 0x6f, 0x75, 0x74, 0x20, 0x76, 0x65, 0x63, 0x32, 0x20, 0x76,
			  0x5f, 0x74, 0x65, 0x78, 0x63, 0x6f, 0x6f, 0x72, 0x64, 0x30, 0x3b, 0x0a,
			  0x75, 0x6e, 0x69, 0x66, 0x6f, 0x72, 0x6d, 0x20, 0x6d, 0x61, 0x74, 0x34,
			  0x20, 0x75, 0x5f, 0x6d, 0x6f, 0x64, 0x65, 0x6c, 0x56, 0x69, 0x65, 0x77,
			  0x50, 0x72, 0x6f, 0x6a, 0x3b, 0x0a, 0x76, 0x6f, 0x69, 0x64, 0x20, 0x6d,
			  0x61, 0x69, 0x6e, 0x20, 0x28, 0x29, 0x0a, 0x7b, 0x0a, 0x20, 0x20, 0x76,
			  0x65, 0x63, 0x34, 0x20, 0x74, 0x6d, 0x70, 0x76, 0x61, 0x72, 0x5f, 0x31,
			  0x3b, 0x0a, 0x20, 0x20, 0x74, 0x6d, 0x70, 0x76, 0x61, 0x72, 0x5f, 0x31,
			  0x2e, 0x77, 0x20, 0x3d, 0x20, 0x31, 0x2e, 0x30, 0x3b, 0x0a, 0x20, 0x20,
			  0x74, 0x6d, 0x70, 0x76, 0x61, 0x72, 0x5f, 0x31, 0x2e, 0x78, 0x79, 0x7a,
			  0x20, 0x3d, 0x20, 0x61, 0x5f, 0x70, 0x6f, 0x73, 0x69, 0x74, 0x69, 0x6f,
			  0x6e, 0x3b, 0x0a, 0x20, 0x20, 0x67, 0x6c, 0x5f, 0x50, 0x6f, 0x73, 0x69,
			  0x74, 0x69, 0x6f, 0x6e, 0x20, 0x3d, 0x20, 0x28, 0x75, 0x5f, 0x6d, 0x6f,
			  0x64, 0x65, 0x6c, 0x56, 0x69, 0x65, 0x77, 0x50, 0x72, 0x6f, 0x6a, 0x20,
			  0x2a, 0x20, 0x74, 0x6d, 0x70, 0x76, 0x61, 0x72, 0x5f, 0x31, 0x29, 0x3b,
			  0x0a, 0x20, 0x20, 0x76, 0x5f, 0x63, 0x6f, 0x6c, 0x6f, 0x72, 0x30, 0x20,
			  0x3d, 0x20, 0x61, 0x5f, 0x63, 0x6f, 0x6c, 0x6f, 0x72, 0x30, 0x3b, 0x0a,
			  0x20, 0x20, 0x76, 0x5f, 0x74, 0x65, 0x78, 0x63, 0x6f, 0x6f, 0x72, 0x64,
			  0x30, 0x20, 0x3d, 0x20, 0x61, 0x5f, 0x74, 0x65, 0x78, 0x63, 0x6f, 0x6f,
			  0x72, 0x64, 0x30, 0x3b, 0x0a, 0x7d, 0x0a, 0x0a, 0x00
			};

			static constexpr unsigned int sprite_vs_len = 357;
			static constexpr unsigned int sprite_fs_len = 862;
		};

		bgfx::ShaderHandle GetEmbeddedVertexShader() {
			bgfx::RendererType::Enum renderer = bgfx::getRendererType();

#if PLATFORM_WINDOWS
			XNPP_CORE_ASSERT((renderer == bgfx::RendererType::Direct3D11 ||
				renderer == bgfx::RendererType::Direct3D12), "Invalid renderer type for Windows.");

			const bgfx::Memory* vsMem = bgfx::makeRef(WindowsEmbeddedShaders::sprite_vs_bytes, WindowsEmbeddedShaders::sprite_vs_len);
			return bgfx::createShader(vsMem);
#elif PLATFORM_LINUX
			XNPP_CORE_ASSERT((renderer == bgfx::RendererType::Vulkan ||
				renderer == bgfx::RendererType::OpenGL ||
				renderer == bgfx::RendererType::OpenGLES), "Invalid renderer type for Linux.");

			const bgfx::Memory* vsMem = nullptr;

			if (renderer == bgfx::RendererType::Vulkan) {
				vsMem = bgfx::makeRef(LinuxEmbeddedShaders::sprite_vs_bytes, LinuxEmbeddedShaders::sprite_vs_len);
			}
			else if (renderer == bgfx::RendererType::OpenGL || renderer == bgfx::RendererType::OpenGLES) {
				vsMem = bgfx::makeRef(LinuxOpenglEmbeddedShaders::sprite_vs_bytes, LinuxOpenglEmbeddedShaders::sprite_vs_len);
			}

			// Prevenção de crash em Release mode caso o renderer seja inesperado
			if (vsMem != nullptr) {
				return bgfx::createShader(vsMem);
			}

			return BGFX_INVALID_HANDLE;
#else
			XNPP_CORE_ASSERT(false, "Not supported");
			return BGFX_INVALID_HANDLE;
#endif
		}

		bgfx::ShaderHandle GetEmbeddedFragmentShader() {
			bgfx::RendererType::Enum renderer = bgfx::getRendererType();

#if PLATFORM_WINDOWS
			XNPP_CORE_ASSERT((renderer == bgfx::RendererType::Direct3D11 ||
				renderer == bgfx::RendererType::Direct3D12), "Invalid renderer type for Windows.");

			const bgfx::Memory* fsMem = bgfx::makeRef(WindowsEmbeddedShaders::sprite_fs_bytes, WindowsEmbeddedShaders::sprite_fs_len);
			return bgfx::createShader(fsMem);

#elif PLATFORM_LINUX
			XNPP_CORE_ASSERT((renderer == bgfx::RendererType::Vulkan ||
				renderer == bgfx::RendererType::OpenGL ||
				renderer == bgfx::RendererType::OpenGLES), "Invalid renderer type for Linux.");

			const bgfx::Memory* fsMem = nullptr;

			if (renderer == bgfx::RendererType::Vulkan) {
				fsMem = bgfx::makeRef(LinuxEmbeddedShaders::sprite_fs_bytes, LinuxEmbeddedShaders::sprite_fs_len);
			}
			else if (renderer == bgfx::RendererType::OpenGL || renderer == bgfx::RendererType::OpenGLES) {
				fsMem = bgfx::makeRef(LinuxOpenglEmbeddedShaders::sprite_fs_bytes, LinuxOpenglEmbeddedShaders::sprite_fs_len);
			}

			if (fsMem != nullptr) {
				return bgfx::createShader(fsMem);
			}

			return BGFX_INVALID_HANDLE;
#else
			XNPP_CORE_ASSERT(false, "Not supported");
			return BGFX_INVALID_HANDLE;
#endif
		}
	}

	bgfx::VertexLayout SpriteVertex::ms_layout;

	void BgfxSpriteBatchImpl::Init() {
		SpriteVertex::init();
		m_layout = SpriteVertex::ms_layout;

		// Criar buffers com tamanho máximo
		m_vb = bgfx::createDynamicVertexBuffer(
			MAX_VERTICES,    // Capacidade total pré-alocada
			m_layout,        // Layout dos vértices
			BGFX_BUFFER_NONE // Ou BGFX_BUFFER_ALLOW_RESIZE se quiser que ele cresça dinamicamente
		);

		XNPP_CORE_ASSERT(bgfx::isValid(m_vb), "Falha ao criar VertexBuffer para SpriteBatch.");

		// Índices estáticos (triângulos para quads)
		uint16_t* indices = new uint16_t[MAX_INDICES];
		for (uint16_t i = 0; i < MAX_SPRITES; ++i) {
			uint16_t base = i * 4;
			uint16_t idx = i * 6;
			indices[idx + 0] = base;
			indices[idx + 1] = base + 1;
			indices[idx + 2] = base + 2;
			indices[idx + 3] = base + 2;
			indices[idx + 4] = base + 3;
			indices[idx + 5] = base;
		}

		m_ib = bgfx::createDynamicIndexBuffer(
			bgfx::copy(indices, MAX_INDICES * sizeof(uint16_t)),
			BGFX_BUFFER_NONE
		);

		delete[] indices;

		XNPP_CORE_ASSERT(bgfx::isValid(m_ib), "Falha ao criar IndexBuffer para SpriteBatch.");

		// Criar uniform para textura
		m_textureUniform = bgfx::createUniform("s_texture", bgfx::UniformType::Sampler);

		XNPP_CORE_ASSERT(bgfx::isValid(m_textureUniform), "Falha ao criar uniform para textura.");

		bgfx::ShaderHandle fsHandle = GetEmbeddedFragmentShader();
		bgfx::ShaderHandle vsHandle = GetEmbeddedVertexShader();

		// O parâmetro 'true' no final diz para destruir as handles dos shaders assim que o programa for criado.
		m_program = bgfx::createProgram(vsHandle, fsHandle, true);

		XNPP_CORE_ASSERT(bgfx::isValid(m_program), "Falha ao criar programa de shader para SpriteBatch.");
	}

	void BgfxSpriteBatchImpl::Begin(SpriteSortMode sortMode, const BlendState* blendState,
		const SamplerState* samplerState, const DepthStencilState* depthStencilState, const RasterizerState* rasterizerState,
		const Effect* effect, const Matrix* transformMatrix)
	{
		m_beginCalled = true;
		m_currentSpriteCount = 0;
		m_sprites.clear();
		m_currentTexture.idx = bgfx::kInvalidHandle;

		m_sortMode = sortMode;

		BgfxBlendState bgfxBlendState(BgfxBlendState::NonPremultipliedFlags, 0);

		if (blendState) 
			bgfxBlendState = BgfxBlendState(*blendState);

		m_blendState = bgfxBlendState.state;
		m_blendFactor = bgfxBlendState.blendFactor;
		m_samplerState = samplerState ? BgfxSamplerState(*samplerState) : BgfxSamplerState();

		auto ds = depthStencilState ? BgfxDepthStencilState(*depthStencilState) : BgfxDepthStencilState();
		m_depthStencilBuffer = ds.depthBuffer;
		m_depthStencilFrontStencil = ds.frontStencil;
		m_depthStencilBackStencil = ds.backStencil;

		m_rasterizerState = rasterizerState ? BgfxRasterizerState(*rasterizerState) : BgfxRasterizerState();
		m_transformMatrix = transformMatrix ? *transformMatrix : Matrix::Identity();
	}

	void BgfxSpriteBatchImpl::Draw(Texture2D const& texture, Vector2 position, Color color,
		const Rectangle* sourceRectangle, float rotationInRadians, Vector2 origin,
		Vector2 scale, SpriteEffects effects, float layerDepth)
	{
		if (!m_beginCalled) return;

		float width, height;
		float u1 = 0.0f, v1 = 0.0f, u2 = 1.0f, v2 = 1.0f;

		if (sourceRectangle) {
			width = static_cast<float>(sourceRectangle->Width);
			height = static_cast<float>(sourceRectangle->Height);

			// Calcular UVs baseado nas dimensões da textura
			if (texture.Width() > 0 && texture.Height() > 0) {
				u1 = sourceRectangle->X / static_cast<float>(texture.Width());
				v1 = sourceRectangle->Y / static_cast<float>(texture.Height());
				u2 = (sourceRectangle->X + sourceRectangle->Width) / static_cast<float>(texture.Width());
				v2 = (sourceRectangle->Y + sourceRectangle->Height) / static_cast<float>(texture.Height());
			}
		}
		else {
			width = static_cast<float>(texture.Width());
			height = static_cast<float>(texture.Height());
		}

		Sprite sprite{};
		sprite.x = position.X;
		sprite.y = position.Y;
		sprite.width = width;
		sprite.height = height;
		sprite.originX = origin.X;
		sprite.originY = origin.Y;
		sprite.scaleY = scale.Y;
		sprite.scaleX = scale.X;
		sprite.u1 = u1;
		sprite.v1 = v1;
		sprite.u2 = u2;
		sprite.v2 = v2;
		sprite.color = color;
		sprite.layerDepth = layerDepth;

		const auto cosR = std::cos(rotationInRadians);
		const auto sinR = std::sin(rotationInRadians);
		const auto m00 = cosR * scale.X;
		const auto m01 = -sinR * scale.Y;
		const auto m10 = sinR * scale.X;
		const auto m11 = cosR * scale.Y;
		const auto m02 = position.X - origin.X * m00 - origin.Y * m01;
		const auto m12 = position.Y - origin.X * m10 - origin.Y * m11;

		sprite.m00 = m00;
		sprite.m01 = m01;
		sprite.m10 = m10;
		sprite.m11 = m11;
		sprite.m02 = m02;
		sprite.m12 = m12;

		XNPP_CORE_ASSERT(!texture.IsDisposed(), "Tentativa de desenhar uma Texture2D nula ou descartada.");
		const auto nativeHandle = texture.GetImpl()->GetNativeHandle();
		
		sprite.texture = bgfx::TextureHandle{ static_cast<uint16_t>(nativeHandle) };		
		sprite.effects = static_cast<uint8_t>(effects);

		if (m_sortMode != SpriteSortMode::Immediate) {

			if (m_sprites.size() >= MAX_SPRITES) {
				flush(); // Desenha o que tem até agora e limpa a lista
			}

			m_sprites.push_back(sprite);
		}
		else
			immediateFlush(sprite);
	}

	void BgfxSpriteBatchImpl::End() {
		XNPP_CORE_ASSERT(m_beginCalled, "End() called without a matching Begin().");		

		if (!m_sprites.empty()) {
			flush();
		}

		m_beginCalled = false;
	}

	void BgfxSpriteBatchImpl::flush() {
		if (m_sprites.size() == 0) return;

		// 1. Ordenação (se necessário)
		sortSprites();

		// 2. Preparar buffer de vértices
		// Usamos alloc para que o bgfx gerencie a memória de transição de forma thread-safe
		const bgfx::Memory* mem = bgfx::alloc(static_cast<uint32_t>(m_sprites.size() * 4 * sizeof(SpriteVertex)));
		SpriteVertex* verts = (SpriteVertex*)mem->data;

		for (size_t i = 0; i < m_sprites.size(); ++i) {
			// Se usou índices na ordenação, acessamos via m_spriteIndices
			uint32_t spriteIdx = (m_sortMode == SpriteSortMode::Deferred) ? (uint32_t)i : m_spriteIndices[i];

			// Pequeno ajuste: passamos o ponteiro destino para evitar cópias extras
			updateSpriteVerticesDirect(verts + (i * 4), m_sprites[spriteIdx]);
		}

		bgfx::update(m_vb, 0, mem);

		//Aplicar transformação
		Matrix transposed = Matrix::Transpose(m_transformMatrix);
		bgfx::setTransform(&transposed.M11);

		// 3. Renderização por Batches (O "Pulo do Gato")
		uint32_t batchStart = 0;
		bgfx::TextureHandle currentBatchTexture = (m_sortMode == SpriteSortMode::Deferred)
			? m_sprites[0].texture
			: m_sprites[m_spriteIndices[0]].texture;

		for (uint32_t i = 0; i <= m_sprites.size(); ++i) {
			bool isLast = (i == m_sprites.size());
			bgfx::TextureHandle tex = BGFX_INVALID_HANDLE;

			if (!isLast) {
				uint32_t idx = (m_sortMode == SpriteSortMode::Deferred) ? i : m_spriteIndices[i];
				tex = m_sprites[idx].texture;
			}

			// Se a textura mudou ou é o fim da lista, desenhamos o batch anterior
			if (isLast || tex.idx != currentBatchTexture.idx) {
				uint32_t spriteCount = i - batchStart;

				bgfx::setVertexBuffer(0, m_vb, 0, m_sprites.size() * 4); // VB inteiro
				// Setamos o range correto do Index Buffer
				bgfx::setIndexBuffer(m_ib, batchStart * 6, spriteCount * 6);

				//Aplicamos textura e estados					
				bgfx::setStencil(m_depthStencilFrontStencil, m_depthStencilBackStencil);
				uint64_t state = m_blendState | m_depthStencilBuffer | m_rasterizerState;
				bgfx::setState(state, m_blendFactor);

				const auto samplerStateFlags = m_samplerState > 0 ? m_samplerState : UINT32_MAX;
				bgfx::setTexture(0, m_textureUniform, currentBatchTexture, samplerStateFlags);

				const uint16_t viewId = m_graphicsDevice ? m_graphicsDevice->CurrentViewId() : 0;
				bgfx::submit(viewId, m_program);

				// Inicia novo batch
				if (!isLast) {
					batchStart = i;
					currentBatchTexture = tex;
				}
			}
		}

		m_sprites.clear();
		m_spriteIndices.clear();
	}

	void BgfxSpriteBatchImpl::immediateFlush(Sprite const& sprite) {
		// 1. Alocamos memória transiente apenas para 4 vértices (1 quad)
		const bgfx::Memory* mem = bgfx::alloc(4 * sizeof(SpriteVertex));
		SpriteVertex* verts = reinterpret_cast<SpriteVertex*>(mem->data);

		// 2. Preenchemos os vértices diretamente na memória alocada
		updateSpriteVerticesDirect(verts, sprite);

		// 3. Atualizamos o Dynamic Vertex Buffer
		// Importante: usamos o offset 0 porque estamos submetendo IMEDIATAMENTE
		bgfx::update(m_vb, 0, mem);

		//Aplicar transformação
		Matrix transposed = Matrix::Transpose(m_transformMatrix);
		bgfx::setTransform(&transposed.M11);

		// 4. Configuração de estado
		uint64_t state = m_blendState | m_depthStencilBuffer | m_rasterizerState;

		// 5. Submissão
		// Usamos apenas os primeiros 6 índices do IB (referentes a 1 quad)
		bgfx::setVertexBuffer(0, m_vb, 0, 4);
		bgfx::setIndexBuffer(m_ib, 0, 6);		

		bgfx::setStencil(m_depthStencilFrontStencil, m_depthStencilBackStencil);
		bgfx::setState(state, m_blendFactor);

		const auto samplerStateFlags = m_samplerState > 0 ? m_samplerState : UINT32_MAX;
		bgfx::setTexture(0, m_textureUniform, sprite.texture, samplerStateFlags);

		const uint16_t viewId = m_graphicsDevice ? m_graphicsDevice->CurrentViewId() : 0;
		bgfx::submit(viewId, m_program);
	}

	void BgfxSpriteBatchImpl::sortSprites() {
		if (m_spriteIndices.size() != m_sprites.size())
			m_spriteIndices.resize(m_sprites.size());

		switch (m_sortMode)
		{
		case Xna::SpriteSortMode::Texture:
			std::sort(m_spriteIndices.begin(), m_spriteIndices.end(), [&](uint32_t a, uint32_t b) {
				return m_sprites[a].texture.idx < m_sprites[b].texture.idx;
				});
			break;
		case Xna::SpriteSortMode::BackToFront:
			std::stable_sort(m_spriteIndices.begin(), m_spriteIndices.end(), [&](uint32_t a, uint32_t b) {
				return m_sprites[a].layerDepth < m_sprites[b].layerDepth;
				});
			break;
		case Xna::SpriteSortMode::FrontToBack:
			std::stable_sort(m_spriteIndices.begin(), m_spriteIndices.end(), [&](uint32_t a, uint32_t b) {
				return m_sprites[a].layerDepth > m_sprites[b].layerDepth;
				});
			break;
		default:
			return;
		}
	}

	void BgfxSpriteBatchImpl::updateSpriteVerticesDirect(SpriteVertex* target, Sprite const& s) {
		// Definimos os cantos locais (0,0 até width, height)
		float w = s.width;
		float h = s.height;

		// Coordenadas locais dos 4 vértices
		float px[4] = { 0.0f, w,    w,    0.0f };
		float py[4] = { 0.0f, 0.0f, h,    h };

		// Aplicamos a matriz de transformação pré-calculada no Draw()
		for (int i = 0; i < 4; ++i) {
			target[i].x = px[i] * s.m00 + py[i] * s.m01 + s.m02;
			target[i].y = px[i] * s.m10 + py[i] * s.m11 + s.m12;
			target[i].z = s.layerDepth; // Usamos o depth para o Z-buffer se necessário
			target[i].color = s.color;
		}

		// Cálculo de UVs com suporte a Flip
		float u1 = s.u1, v1 = s.v1, u2 = s.u2, v2 = s.v2;
		if (s.effects & (uint8_t)SpriteEffects::FlipHorizontally) std::swap(u1, u2);
		if (s.effects & (uint8_t)SpriteEffects::FlipVertically)   std::swap(v1, v2);

		target[0].u = u1; target[0].v = v1;
		target[1].u = u2; target[1].v = v1;
		target[2].u = u2; target[2].v = v2;
		target[3].u = u1; target[3].v = v2;
	}
}

//////////////////////////////////////////////////////////////////
// GRAPHICS DEVICE												//
//////////////////////////////////////////////////////////////////
namespace Xna {
	BgfxGraphicsDeviceImpl::~BgfxGraphicsDeviceImpl() {
		if (m_ownsBgfxContext) {
			bgfx::shutdown();
		}
	}

	uint32_t BgfxGraphicsDeviceImpl::GetBgfxResetFlags() const {
		uint32_t flags = BGFX_RESET_NONE;

		if (m_presentationParameters.PresentationInterval != PresentationInterval::Immediate) {
			flags |= BGFX_RESET_VSYNC;
		}

		if (m_presentationParameters.MultiSampleCount >= 16)     flags |= BGFX_RESET_MSAA_X16;
		else if (m_presentationParameters.MultiSampleCount >= 8) flags |= BGFX_RESET_MSAA_X8;
		else if (m_presentationParameters.MultiSampleCount >= 4) flags |= BGFX_RESET_MSAA_X4;
		else if (m_presentationParameters.MultiSampleCount >= 2) flags |= BGFX_RESET_MSAA_X2;

		return flags;
	}

	uint64_t BgfxGraphicsDeviceImpl::GetPrimitiveTopologyFlags(PrimitiveType type) const {
		switch (type) {
		case PrimitiveType::TriangleStrip: return BGFX_STATE_PT_TRISTRIP;
		case PrimitiveType::LineList:      return BGFX_STATE_PT_LINES;
		case PrimitiveType::LineStrip:     return BGFX_STATE_PT_LINESTRIP;
		case PrimitiveType::TriangleList:
		default:                           return 0; // TriList é o padrão no bgfx
		}
	}

	void BgfxGraphicsDeviceImpl::ApplyViewport() {
		bgfx::setViewRect(
			m_currentViewId,
			static_cast<uint16_t>(m_viewport.X),
			static_cast<uint16_t>(m_viewport.Y),
			static_cast<uint16_t>(m_viewport.Width),
			static_cast<uint16_t>(m_viewport.Height)
		);
	}

	void BgfxGraphicsDeviceImpl::Init() {
		// Inicializa o bgfx caso ainda não tenha sido inicializado pela camada de janela/plataforma
		if (bgfx::getRendererType() == bgfx::RendererType::Noop) {
			bgfx::Init init{};
			init.type = GraphicsAdapter::UseNullDevice
				? bgfx::RendererType::Noop
				: bgfx::RendererType::Count; // Autodetect (D3D11/12, Vulkan, OpenGL)

			if (GraphicsAdapter::UseReferenceDevice) {
				init.vendorId = BGFX_PCI_ID_SOFTWARE_RASTERIZER;
			}

			init.platformData.nwh = reinterpret_cast<void*>(m_presentationParameters.DeviceWindowHandle);

			if(m_presentationParameters.DeviceDisplayHandle != 0)
				init.platformData.ndt = reinterpret_cast<void*>(m_presentationParameters.DeviceDisplayHandle);

			init.resolution.width = static_cast<uint32_t>(m_presentationParameters.BackBufferWidth);
			init.resolution.height = static_cast<uint32_t>(m_presentationParameters.BackBufferHeight);
			init.resolution.reset = GetBgfxResetFlags();
			init.resolution.format = SwapXnaSurfaceFormat(m_presentationParameters.BackBufferFormat);

			const bool ok = bgfx::init(init);
			XNPP_CORE_ASSERT(ok, "Falha ao inicializar o contexto bgfx no GraphicsDevice.");
			m_ownsBgfxContext = ok;
		}

		m_viewport = Viewport(
			0.0f, 0.0f,
			static_cast<float>(m_presentationParameters.BackBufferWidth),
			static_cast<float>(m_presentationParameters.BackBufferHeight),
			0.0f, 1.0f
		);

		m_currentViewId = 0;
		m_nextViewId = 1;
		bgfx::setViewFrameBuffer(0, BGFX_INVALID_HANDLE);
		ApplyViewport();
	}

	void BgfxGraphicsDeviceImpl::Reset(Xna::PresentationParameters const& presentationParameters) {
		m_presentationParameters = presentationParameters;

		bgfx::reset(
			static_cast<uint32_t>(m_presentationParameters.BackBufferWidth),
			static_cast<uint32_t>(m_presentationParameters.BackBufferHeight),
			GetBgfxResetFlags()
		);

		m_viewport = Viewport(
			0.0f, 0.0f,
			static_cast<float>(m_presentationParameters.BackBufferWidth),
			static_cast<float>(m_presentationParameters.BackBufferHeight),
			0.0f, 1.0f
		);

		ApplyViewport();
	}

	void BgfxGraphicsDeviceImpl::Clear(ClearOptions options, Color const& color, float depth, int32_t stencil) {
		uint16_t flags = BGFX_CLEAR_NONE;
		if (HasFlag(options, ClearOptions::Target))      flags |= BGFX_CLEAR_COLOR;
		if (HasFlag(options, ClearOptions::DepthBuffer)) flags |= BGFX_CLEAR_DEPTH;
		if (HasFlag(options, ClearOptions::Stencil))     flags |= BGFX_CLEAR_STENCIL;

		// bgfx::setViewClear espera cor em formato RGBA8 (R no byte mais significativo)
		const uint32_t rgba =
			(static_cast<uint32_t>(color.R()) << 24) |
			(static_cast<uint32_t>(color.G()) << 16) |
			(static_cast<uint32_t>(color.B()) << 8) |
			static_cast<uint32_t>(color.A());

		bgfx::setViewClear(m_currentViewId, flags, rgba, depth, static_cast<uint8_t>(stencil));
		bgfx::touch(m_currentViewId); // Garante execução do clear mesmo sem draw calls na view
	}

	void BgfxGraphicsDeviceImpl::Present() {
		bgfx::frame();

		// Reinicia alocação de views para o próximo frame e restaura o backbuffer padrão
		m_currentViewId = 0;
		m_nextViewId = 1;
		m_currentRenderTarget2D = RenderTarget2D{};
		m_currentRenderTargetCube = RenderTargetCube{};

		bgfx::setViewFrameBuffer(0, BGFX_INVALID_HANDLE);
		ApplyViewport();
	}

	void BgfxGraphicsDeviceImpl::SetRenderTarget(RenderTarget2D const& renderTarget) {
		m_currentRenderTargetCube = RenderTargetCube{};
		m_currentRenderTarget2D = renderTarget;

		if (renderTarget.IsDisposed()) {
			m_currentViewId = 0;
			bgfx::setViewFrameBuffer(0, BGFX_INVALID_HANDLE);
			m_viewport = Viewport(
				0.0f, 0.0f,
				static_cast<float>(m_presentationParameters.BackBufferWidth),
				static_cast<float>(m_presentationParameters.BackBufferHeight),
				0.0f, 1.0f
			);
		}
		else {
			// Cada troca de RenderTarget no mesmo frame precisa de uma viewId própria no bgfx
			m_currentViewId = m_nextViewId++;
			renderTarget.BindAsTarget(m_currentViewId);
			m_viewport = Viewport(
				0.0f, 0.0f,
				static_cast<float>(renderTarget.Width()),
				static_cast<float>(renderTarget.Height()),
				0.0f, 1.0f
			);
		}

		ApplyViewport();
	}

	void BgfxGraphicsDeviceImpl::SetRenderTarget(RenderTargetCube const& renderTarget, CubeMapFace cubeMapFace) {
		m_currentRenderTarget2D = RenderTarget2D{};
		m_currentRenderTargetCube = renderTarget;

		if (renderTarget.IsDisposed()) {
			m_currentViewId = 0;
			bgfx::setViewFrameBuffer(0, BGFX_INVALID_HANDLE);
			m_viewport = Viewport(
				0.0f, 0.0f,
				static_cast<float>(m_presentationParameters.BackBufferWidth),
				static_cast<float>(m_presentationParameters.BackBufferHeight),
				0.0f, 1.0f
			);
		}
		else {
			m_currentViewId = m_nextViewId++;
			renderTarget.BindAsTarget(m_currentViewId, cubeMapFace);
			const float size = static_cast<float>(renderTarget.Size());
			m_viewport = Viewport(0.0f, 0.0f, size, size, 0.0f, 1.0f);
		}

		ApplyViewport();
	}

	void BgfxGraphicsDeviceImpl::SetVertexBuffer(VertexBuffer const& vertexBuffer, uint32_t vertexOffset) {
		m_currentVertexBuffer = vertexBuffer;
		m_currentVertexOffset = vertexOffset;
	}

	void BgfxGraphicsDeviceImpl::DrawPrimitives(PrimitiveType primitiveType, int32_t startVertex, int32_t primitiveCount) {
		XNPP_CORE_ASSERT(!m_currentVertexBuffer.IsDisposed(), "Nenhum VertexBuffer vinculado.");
		XNPP_CORE_ASSERT(m_activeProgramHandle != bgfx::kInvalidHandle, "Nenhum EffectPass aplicado antes de DrawPrimitives.");

		const uint32_t vertexCount = GetElementCount(primitiveType, primitiveCount);
		m_currentVertexBuffer.Bind(0, m_currentVertexOffset + static_cast<uint32_t>(startVertex), vertexCount);

		const BgfxBlendState blend(m_blendState);
		const BgfxDepthStencilState ds(m_depthStencilState);
		const BgfxRasterizerState rast(m_rasterizerState);

		bgfx::setStencil(ds.frontStencil, ds.backStencil);
		bgfx::setState(blend.state | ds.depthBuffer | rast.state | GetPrimitiveTopologyFlags(primitiveType), blend.blendFactor);
		bgfx::submit(m_currentViewId, bgfx::ProgramHandle{ m_activeProgramHandle });
	}

	void BgfxGraphicsDeviceImpl::DrawIndexedPrimitives(
		PrimitiveType primitiveType,
		int32_t baseVertex, int32_t /*minVertexIndex*/,
		int32_t numVertices, int32_t startIndex,
		int32_t primitiveCount) {

		XNPP_CORE_ASSERT(!m_currentVertexBuffer.IsDisposed(), "Nenhum VertexBuffer vinculado.");
		XNPP_CORE_ASSERT(!m_currentIndexBuffer.IsDisposed(), "Nenhum IndexBuffer vinculado.");
		XNPP_CORE_ASSERT(m_activeProgramHandle != bgfx::kInvalidHandle, "Nenhum EffectPass aplicado antes de DrawIndexedPrimitives.");

		const uint32_t indexCount = GetElementCount(primitiveType, primitiveCount);
		m_currentVertexBuffer.Bind(0, m_currentVertexOffset + static_cast<uint32_t>(baseVertex), static_cast<uint32_t>(numVertices));
		m_currentIndexBuffer.Bind(static_cast<uint32_t>(startIndex), indexCount);

		const BgfxBlendState blend(m_blendState);
		const BgfxDepthStencilState ds(m_depthStencilState);
		const BgfxRasterizerState rast(m_rasterizerState);

		bgfx::setStencil(ds.frontStencil, ds.backStencil);
		bgfx::setState(blend.state | ds.depthBuffer | rast.state | GetPrimitiveTopologyFlags(primitiveType), blend.blendFactor);
		bgfx::submit(m_currentViewId, bgfx::ProgramHandle{ m_activeProgramHandle });
	}

	void BgfxGraphicsDeviceImpl::DrawUserPrimitives(
		PrimitiveType primitiveType,
		const void* vertexData,
		size_t vertexDataLength,
		int32_t vertexOffset,
		int32_t primitiveCount,
		VertexDeclaration const& vertexDeclaration) {

		XNPP_CORE_ASSERT(vertexData != nullptr, "vertexData nulo em DrawUserPrimitives.");
		XNPP_CORE_ASSERT(primitiveCount > 0, "primitiveCount deve ser maior que zero.");
		XNPP_CORE_ASSERT(m_activeProgramHandle != bgfx::kInvalidHandle, "Nenhum EffectPass aplicado antes de DrawUserPrimitives.");

		const uint32_t vertexCount = GetElementCount(primitiveType, primitiveCount);
		XNPP_CORE_ASSERT(static_cast<size_t>(vertexOffset) + vertexCount <= vertexDataLength, "DrawUserPrimitives fora dos limites de vertexData.");

		const bgfx::VertexLayout layout = ToBgfxVertexLayout(vertexDeclaration);
		if (bgfx::getAvailTransientVertexBuffer(vertexCount, layout) < vertexCount) {
			XNPP_CORE_ASSERT(false, "Espaco insuficiente no TransientVertexBuffer do bgfx.");
			return;
		}

		bgfx::TransientVertexBuffer tvb{};
		bgfx::allocTransientVertexBuffer(&tvb, vertexCount, layout);

		const size_t stride = vertexDeclaration.VertexStride();
		const uint8_t* srcBytes = static_cast<const uint8_t*>(vertexData) + (static_cast<size_t>(vertexOffset) * stride);
		std::memcpy(tvb.data, srcBytes, vertexCount * stride);

		bgfx::setVertexBuffer(0, &tvb, 0, vertexCount);

		const BgfxBlendState blend(m_blendState);
		const BgfxDepthStencilState ds(m_depthStencilState);
		const BgfxRasterizerState rast(m_rasterizerState);

		bgfx::setStencil(ds.frontStencil, ds.backStencil);
		bgfx::setState(blend.state | ds.depthBuffer | rast.state | GetPrimitiveTopologyFlags(primitiveType), blend.blendFactor);
		bgfx::submit(m_currentViewId, bgfx::ProgramHandle{ m_activeProgramHandle });
	}

	void BgfxGraphicsDeviceImpl::DrawUserIndexedPrimitives(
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
		VertexDeclaration const& vertexDeclaration) {

		XNPP_CORE_ASSERT(vertexData != nullptr && indexData != nullptr, "Ponteiro de dados nulo em DrawUserIndexedPrimitives.");
		XNPP_CORE_ASSERT(numVertices > 0 && primitiveCount > 0, "numVertices e primitiveCount devem ser maiores que zero.");
		XNPP_CORE_ASSERT(m_activeProgramHandle != bgfx::kInvalidHandle, "Nenhum EffectPass aplicado antes de DrawUserIndexedPrimitives.");

		const uint32_t indexCount = GetElementCount(primitiveType, primitiveCount);
		const uint32_t uNumVertices = static_cast<uint32_t>(numVertices);
		const bool is32BitIndex = (indexElementSize == 4);

		XNPP_CORE_ASSERT(static_cast<size_t>(vertexOffset) + uNumVertices <= vertexDataLength, "DrawUserIndexedPrimitives fora dos limites de vertexData.");
		XNPP_CORE_ASSERT(static_cast<size_t>(indexOffset) + indexCount <= indexDataLength, "DrawUserIndexedPrimitives fora dos limites de indexData.");

		const bgfx::VertexLayout layout = ToBgfxVertexLayout(vertexDeclaration);
		if (bgfx::getAvailTransientVertexBuffer(uNumVertices, layout) < uNumVertices ||
			bgfx::getAvailTransientIndexBuffer(indexCount, is32BitIndex) < indexCount) {
			XNPP_CORE_ASSERT(false, "Espaco insuficiente nos TransientBuffers do bgfx.");
			return;
		}

		bgfx::TransientVertexBuffer tvb{};
		bgfx::allocTransientVertexBuffer(&tvb, uNumVertices, layout);

		const size_t stride = vertexDeclaration.VertexStride();
		const uint8_t* srcVertices = static_cast<const uint8_t*>(vertexData) + (static_cast<size_t>(vertexOffset) * stride);
		std::memcpy(tvb.data, srcVertices, uNumVertices * stride);

		bgfx::TransientIndexBuffer tib{};
		bgfx::allocTransientIndexBuffer(&tib, indexCount, is32BitIndex);

		const uint8_t* srcIndices = static_cast<const uint8_t*>(indexData) + (static_cast<size_t>(indexOffset) * indexElementSize);
		std::memcpy(tib.data, srcIndices, indexCount * indexElementSize);

		bgfx::setVertexBuffer(0, &tvb, 0, uNumVertices);
		bgfx::setIndexBuffer(&tib, 0, indexCount);

		const BgfxBlendState blend(m_blendState);
		const BgfxDepthStencilState ds(m_depthStencilState);
		const BgfxRasterizerState rast(m_rasterizerState);

		bgfx::setStencil(ds.frontStencil, ds.backStencil);
		bgfx::setState(blend.state | ds.depthBuffer | rast.state | GetPrimitiveTopologyFlags(primitiveType), blend.blendFactor);
		bgfx::submit(m_currentViewId, bgfx::ProgramHandle{ m_activeProgramHandle });
	}
}