#pragma once

#include <Xna/Framework/Graphics/Graphics.hpp>
#include <algorithm>
#include <cmath>
#include <cstring>
#include <vector>
#include <array>

//////////////////////////////////////////////////////////////////
// INDEX BUFFER													//
//////////////////////////////////////////////////////////////////
namespace Xna {
    struct IndexBuffer::Impl {
        virtual ~Impl() = default;
        virtual void Init() {}
        virtual void Bind(uint32_t firstIndex, uint32_t numIndices) const {}

        virtual void SetData(size_t offsetInBytes, const void* data, size_t startIndex,
            size_t elementCount, size_t dataElementSize, SetDataOptions options) = 0;

        virtual void GetData(size_t offsetInBytes, void* data, size_t startIndex,
            size_t elementCount, size_t dataElementSize) const {
            XNPP_CORE_ASSERT(m_usage != BufferUsage::WriteOnly, "Nao e possivel chamar GetData em buffer WriteOnly.");

            const size_t copyBytes = elementCount * dataElementSize;
            XNPP_CORE_ASSERT(offsetInBytes + copyBytes <= m_cpuShadowBuffer.size(), "Leitura alem do tamanho do IndexBuffer.");

            auto* dstPtr = static_cast<uint8_t*>(data) + (startIndex * dataElementSize);
            std::memcpy(dstPtr, m_cpuShadowBuffer.data() + offsetInBytes, copyBytes);
        }

        bool m_isDynamic = false;
        Xna::BufferUsage m_usage = BufferUsage::None;
        Xna::IndexElementSize m_elementSize = IndexElementSize::SixteenBits;
        size_t m_indexCount = 0;
        std::vector<uint8_t> m_cpuShadowBuffer;

		//Cache para sustentar o encerramento correto do dispositivo gráfico
		std::shared_ptr<GraphicsDevice::Impl> m_deviceImpl;
    };
}

//////////////////////////////////////////////////////////////////
// VERTEX BUFFER												//
//////////////////////////////////////////////////////////////////
namespace Xna {
    struct VertexBuffer::Impl {
        virtual ~Impl() = default;
        virtual void Init() {}
        virtual void Bind(uint8_t stream, uint32_t startVertex, uint32_t numVertices) const {}

        virtual void SetData(size_t offsetInBytes, const void* data, size_t startIndex,
            size_t elementCount, size_t vertexStride, SetDataOptions options) = 0;

        virtual void GetData(size_t offsetInBytes, void* data, size_t startIndex,
            size_t elementCount, size_t vertexStride) const {
            XNPP_CORE_ASSERT(m_usage != BufferUsage::WriteOnly, "Nao e possivel chamar GetData em buffer WriteOnly.");

            const size_t stride = (vertexStride == 0) ? m_vertexDeclaration.VertexStride() : vertexStride;
            const size_t copyBytes = elementCount * stride;
            XNPP_CORE_ASSERT(offsetInBytes + copyBytes <= m_cpuShadowBuffer.size(), "Leitura alem do tamanho do VertexBuffer.");

            auto* dstPtr = static_cast<uint8_t*>(data) + (startIndex * stride);
            std::memcpy(dstPtr, m_cpuShadowBuffer.data() + offsetInBytes, copyBytes);
        }

        size_t m_vertexCount = 0;
        Xna::BufferUsage m_usage = BufferUsage::None;
        bool m_isDynamic = false;
        std::vector<uint8_t> m_cpuShadowBuffer;
        Xna::VertexDeclaration m_vertexDeclaration;

		//Cache para sustentar o encerramento correto do dispositivo gráfico
		std::shared_ptr<GraphicsDevice::Impl> m_deviceImpl;
    };
}

//////////////////////////////////////////////////////////////////
// GRAPHICS ADAPTER												//
//////////////////////////////////////////////////////////////////
namespace Xna {
    struct GraphicsAdapter::Impl {
        virtual ~Impl() = default;

        virtual DisplayMode GetCurrentDisplayMode() const = 0;
        virtual void RefreshHardwareInfo() {}

		constexpr bool operator==(const Impl& other) const noexcept {
			return m_description == other.m_description;
		}

        AdapterDescription m_description;
        DisplayModeCollection m_supportedDisplayModes;
    };
}

//////////////////////////////////////////////////////////////////
// TEXTURE2D													//
//////////////////////////////////////////////////////////////////
namespace Xna {
	struct Texture2D::Impl {
		virtual ~Impl() = default;

		virtual void Init() = 0;
		virtual void Bind(uint8_t stage, uint16_t samplerHandle) const = 0;

		virtual intptr_t GetNativeHandle() const = 0;

		virtual void SetData(
			size_t level, const Rectangle* rect,
			const void* data, size_t startIndex,
			size_t elementCount, size_t dataElementSize) = 0;

		virtual void GetData(
			size_t level, const Rectangle* rect,
			void* data, size_t startIndex,
			size_t elementCount, size_t dataElementSize) const {

			XNPP_CORE_ASSERT(m_usage == BufferUsage::None, "Nao e possivel chamar GetData em uma Texture2D criada com BufferUsage::WriteOnly.");
			XNPP_CORE_ASSERT(data != nullptr, "Ponteiro de destino nulo.");
			XNPP_CORE_ASSERT(level < m_mipBuffers.size(), "Nivel de mipmap invalido.");

			XNPP_CORE_ASSERT(data != nullptr, "Ponteiro de destino nulo.");
			XNPP_CORE_ASSERT(level < m_mipBuffers.size(), "Nivel de mipmap invalido.");

			const size_t mipWidth = std::max<size_t>(1, m_width >> level);
			const size_t mipHeight = std::max<size_t>(1, m_height >> level);
			const size_t texelSize = GetFormatBytesPerPixel(m_format);
			const size_t copyBytes = elementCount * dataElementSize;

			const Rectangle targetRect = rect ? *rect : Rectangle{ 0, 0, static_cast<int32_t>(mipWidth), static_cast<int32_t>(mipHeight) };
			XNPP_CORE_ASSERT(targetRect.X >= 0 && targetRect.Y >= 0, "Rectangle fora dos limites.");
			XNPP_CORE_ASSERT(static_cast<size_t>(targetRect.X + targetRect.Width) <= mipWidth, "Rectangle excede largura do mip.");
			XNPP_CORE_ASSERT(static_cast<size_t>(targetRect.Y + targetRect.Height) <= mipHeight, "Rectangle excede altura do mip.");
			XNPP_CORE_ASSERT(static_cast<size_t>(targetRect.Width * targetRect.Height) * texelSize == copyBytes, "Tamanho de destino incompativel com o Rectangle.");

			uint8_t* dstPtr = static_cast<uint8_t*>(data) + (startIndex * dataElementSize);
			const auto& srcMip = m_mipBuffers[level];

			// Se for a textura inteira, copia em bloco unico
			if (!rect || (targetRect.X == 0 && targetRect.Y == 0 &&
				static_cast<size_t>(targetRect.Width) == mipWidth &&
				static_cast<size_t>(targetRect.Height) == mipHeight)) {
				std::memcpy(dstPtr, srcMip.data(), copyBytes);
				return;
			}

			// Copia linha por linha para sub-retangulos
			const size_t srcPitch = mipWidth * texelSize;
			const size_t rowBytes = static_cast<size_t>(targetRect.Width) * texelSize;

			for (int32_t y = 0; y < targetRect.Height; ++y) {
				const size_t srcOffset = ((targetRect.Y + y) * srcPitch) + (targetRect.X * texelSize);
				const size_t dstOffset = y * rowBytes;
				std::memcpy(dstPtr + dstOffset, srcMip.data() + srcOffset, rowBytes);
			}
		}

		static size_t GetFormatBytesPerPixel(SurfaceFormat format) {
			switch (format) {
			case SurfaceFormat::Alpha8:
				return 1;
			case SurfaceFormat::Bgr565:
			case SurfaceFormat::Bgra5551:
			case SurfaceFormat::Bgra4444:
			case SurfaceFormat::NormalizedByte2:
			case SurfaceFormat::HalfSingle:
				return 2;
			case SurfaceFormat::Color:
			case SurfaceFormat::NormalizedByte4:
			case SurfaceFormat::Rgba1010102:
			case SurfaceFormat::Rg32:
			case SurfaceFormat::Single:
			case SurfaceFormat::HalfVector2:
				return 4;
			case SurfaceFormat::Rgba64:
			case SurfaceFormat::Vector2:
			case SurfaceFormat::HalfVector4:
				return 8;
			case SurfaceFormat::Vector4:
			case SurfaceFormat::HdrBlendable:
				return 16;
			default:
				XNPP_CORE_ASSERT(false, "SurfaceFormat nao suportado para calculo linear de bytes.");
				return 4;
			}
		}

		static int32_t CalculateMipLevels(size_t width, size_t height) {
			int32_t levels = 1;
			while (width > 1 || height > 1) {
				width = std::max<size_t>(1, width >> 1);
				height = std::max<size_t>(1, height >> 1);
				++levels;
			}
			return levels;
		}

		static bool IsCompressedFormat(SurfaceFormat format) noexcept {
			return format == SurfaceFormat::Dxt1 ||
				format == SurfaceFormat::Dxt3 ||
				format == SurfaceFormat::Dxt5;
		}

		static size_t GetBlockSize(SurfaceFormat format) noexcept {
			return (format == SurfaceFormat::Dxt1) ? 8 : 16;
		}

		static size_t GetRowPitch(SurfaceFormat format, size_t width) {
			if (IsCompressedFormat(format)) {
				const size_t blocksWide = (width + 3) / 4;
				return blocksWide * GetBlockSize(format);
			}
			return width * GetFormatBytesPerPixel(format);
		}

		static size_t GetRowCount(SurfaceFormat format, size_t height) noexcept {
			if (IsCompressedFormat(format)) {
				return (height + 3) / 4;
			}
			return height;
		}

		static size_t GetTextureDataSize(SurfaceFormat format, size_t width, size_t height) {
			return GetRowPitch(format, width) * GetRowCount(format, height);
		}

		size_t m_width{ 0 };
		size_t m_height{ 0 };
		bool m_mipMap{ false };
		int32_t m_levelCount{ 1 };
		Xna::BufferUsage m_usage{ BufferUsage::WriteOnly };
		SurfaceFormat m_format{ SurfaceFormat::Color };
		std::vector<std::vector<uint8_t>> m_mipBuffers;

		//Cache para sustentar o encerramento correto do dispositivo gráfico
		std::shared_ptr<GraphicsDevice::Impl> m_deviceImpl;
	};
}

//////////////////////////////////////////////////////////////////
// TEXTURE3D													//
//////////////////////////////////////////////////////////////////
namespace Xna {
	struct Texture3D::Impl {
		virtual ~Impl() = default;

		virtual void Init() = 0;
		virtual void Bind(uint8_t stage, uint16_t samplerHandle) const = 0;

		virtual void SetData(
			size_t level, size_t left, size_t top, size_t right,
			size_t bottom, size_t front, size_t back,
			const void* data, size_t startIndex,
			size_t elementCount, size_t dataElementSize) = 0;

		virtual void GetData(
			size_t level, size_t left, size_t top, size_t right,
			size_t bottom, size_t front, size_t back,
			void* data, size_t startIndex,
			size_t elementCount, size_t dataElementSize) const {

			XNPP_CORE_ASSERT(m_usage == BufferUsage::None, "Nao e possivel chamar GetData em uma Texture3D criada com BufferUsage::WriteOnly.");
			XNPP_CORE_ASSERT(data != nullptr, "Ponteiro de destino nulo.");
			XNPP_CORE_ASSERT(level < m_mipBuffers.size(), "Nivel de mipmap invalido.");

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

			XNPP_CORE_ASSERT(boxWidth * boxHeight * boxDepth * texelSize == copyBytes, "Tamanho do buffer incompativel com o sub-volume.");

			uint8_t* dstPtr = static_cast<uint8_t*>(data) + (startIndex * dataElementSize);
			const auto& srcMip = m_mipBuffers[level];

			// Cópia direta se for o volume inteiro
			if (left == 0 && top == 0 && front == 0 &&
				boxWidth == mipWidth && boxHeight == mipHeight && boxDepth == mipDepth) {
				std::memcpy(dstPtr, srcMip.data(), copyBytes);
				return;
			}

			// Cópia fatia por fatia (Z) e linha por linha (Y) para sub-volumes
			const size_t srcRowPitch = mipWidth * texelSize;
			const size_t srcSlicePitch = mipHeight * srcRowPitch;
			const size_t dstRowBytes = boxWidth * texelSize;
			const size_t dstSliceBytes = boxHeight * dstRowBytes;

			for (size_t z = 0; z < boxDepth; ++z) {
				for (size_t y = 0; y < boxHeight; ++y) {
					const size_t srcOffset = ((front + z) * srcSlicePitch) + ((top + y) * srcRowPitch) + (left * texelSize);
					const size_t dstOffset = (z * dstSliceBytes) + (y * dstRowBytes);
					std::memcpy(dstPtr + dstOffset, srcMip.data() + srcOffset, dstRowBytes);
				}
			}
		}

		static int32_t CalculateMipLevels3D(size_t width, size_t height, size_t depth) {
			int32_t levels = 1;
			while (width > 1 || height > 1 || depth > 1) {
				width = std::max<size_t>(1, width >> 1);
				height = std::max<size_t>(1, height >> 1);
				depth = std::max<size_t>(1, depth >> 1);
				++levels;
			}
			return levels;
		}

		size_t m_width{ 0 };
		size_t m_height{ 0 };
		size_t m_depth{ 0 };
		bool m_mipMap{ false };
		int32_t m_levelCount{ 1 };
		SurfaceFormat m_format{ SurfaceFormat::Color };
		Xna::BufferUsage m_usage{ BufferUsage::WriteOnly };
		std::vector<std::vector<uint8_t>> m_mipBuffers;

		//Cache para sustentar o encerramento correto do dispositivo gráfico
		std::shared_ptr<GraphicsDevice::Impl> m_deviceImpl;
	};
}

//////////////////////////////////////////////////////////////////
// TEXTURE CUBE													//
//////////////////////////////////////////////////////////////////
namespace Xna {
	struct TextureCube::Impl {
		virtual ~Impl() = default;

		virtual void Init() = 0;
		virtual void Bind(uint8_t stage, uint16_t samplerHandle) const = 0;

		virtual void SetData(
			CubeMapFace cubeMapFace,
			size_t level, const Rectangle* rect,
			const void* data, size_t startIndex,
			size_t elementCount, size_t dataElementSize) = 0;

		virtual void GetData(
			CubeMapFace cubeMapFace,
			size_t level, const Rectangle* rect,
			void* data, size_t startIndex,
			size_t elementCount, size_t dataElementSize) const {

			XNPP_CORE_ASSERT(m_usage == BufferUsage::None, "Nao e possivel chamar GetData em um TextureCube criado com BufferUsage::WriteOnly.");
			XNPP_CORE_ASSERT(data != nullptr, "Ponteiro de destino nulo.");

			const size_t faceIndex = static_cast<size_t>(cubeMapFace);
			XNPP_CORE_ASSERT(faceIndex < 6, "CubeMapFace invalido.");
			XNPP_CORE_ASSERT(level < m_faceMipBuffers[faceIndex].size(), "Nivel de mipmap invalido.");

			const size_t mipSize = std::max<size_t>(1, m_size >> level);
			const size_t texelSize = Texture2D::Impl::GetFormatBytesPerPixel(m_format);
			const size_t copyBytes = elementCount * dataElementSize;

			const Rectangle targetRect = rect ? *rect : Rectangle{ 0, 0, static_cast<int32_t>(mipSize), static_cast<int32_t>(mipSize) };
			XNPP_CORE_ASSERT(targetRect.X >= 0 && targetRect.Y >= 0, "Rectangle fora dos limites.");
			XNPP_CORE_ASSERT(static_cast<size_t>(targetRect.X + targetRect.Width) <= mipSize, "Rectangle excede largura da face.");
			XNPP_CORE_ASSERT(static_cast<size_t>(targetRect.Y + targetRect.Height) <= mipSize, "Rectangle excede altura da face.");
			XNPP_CORE_ASSERT(static_cast<size_t>(targetRect.Width * targetRect.Height) * texelSize == copyBytes, "Tamanho de destino incompativel com o Rectangle.");

			uint8_t* dstPtr = static_cast<uint8_t*>(data) + (startIndex * dataElementSize);
			const auto& srcMip = m_faceMipBuffers[faceIndex][level];

			if (!rect || (targetRect.X == 0 && targetRect.Y == 0 &&
				static_cast<size_t>(targetRect.Width) == mipSize &&
				static_cast<size_t>(targetRect.Height) == mipSize)) {
				std::memcpy(dstPtr, srcMip.data(), copyBytes);
				return;
			}

			const size_t srcPitch = mipSize * texelSize;
			const size_t rowBytes = static_cast<size_t>(targetRect.Width) * texelSize;

			for (int32_t y = 0; y < targetRect.Height; ++y) {
				const size_t srcOffset = ((targetRect.Y + y) * srcPitch) + (targetRect.X * texelSize);
				const size_t dstOffset = y * rowBytes;
				std::memcpy(dstPtr + dstOffset, srcMip.data() + srcOffset, rowBytes);
			}
		}

		size_t m_size{ 0 };
		bool m_mipMap{ false };
		int32_t m_levelCount{ 1 };
		SurfaceFormat m_format{ SurfaceFormat::Color };
		Xna::BufferUsage m_usage{ BufferUsage::WriteOnly };
		std::array<std::vector<std::vector<uint8_t>>, 6> m_faceMipBuffers;

		//Cache para sustentar o encerramento correto do dispositivo gráfico
		std::shared_ptr<GraphicsDevice::Impl> m_deviceImpl;
	};
}

//////////////////////////////////////////////////////////////////
// RENDERTARGET 2D												//
//////////////////////////////////////////////////////////////////
namespace Xna {
	struct RenderTarget2D::Impl : public Texture2D::Impl {
		~Impl() override = default;

		virtual void BindAsTarget(uint16_t viewId) const = 0;

		DepthFormat m_depthFormat{ DepthFormat::None };
		int32_t m_multiSampleCount{ 0 };
		Xna::RenderTargetUsage m_rtUsage{ RenderTargetUsage::DiscardContents };
	};
}

//////////////////////////////////////////////////////////////////
// RENDER TARGET CUBE											//
//////////////////////////////////////////////////////////////////
namespace Xna {
	struct RenderTargetCube::Impl : public TextureCube::Impl {
		~Impl() override = default;

		virtual void BindAsTarget(uint16_t viewId, CubeMapFace face) const = 0;

		DepthFormat m_depthFormat{ DepthFormat::None };
		int32_t m_multiSampleCount{ 0 };
		Xna::RenderTargetUsage m_rtUsage{ RenderTargetUsage::DiscardContents };
	};
}

//////////////////////////////////////////////////////////////////
// SPRITE BATCH													//
//////////////////////////////////////////////////////////////////
namespace Xna {
	struct SpriteBatch::Impl {
		virtual ~Impl() = default;

		virtual void Init() = 0;

		virtual void Begin(
			SpriteSortMode sortMode,
			const BlendState* blendState,
			const SamplerState* samplerState,
			const DepthStencilState* depthStencilState,
			const RasterizerState* rasterizerState,
			const Effect* effect,
			const Matrix* transformMatrix) = 0;

		virtual void Draw(
			Texture2D const& texture,
			Vector2 position,
			Color color,
			const Rectangle* sourceRectangle = nullptr,
			float rotationInRadians = 0,
			Vector2 origin = Vector2::Zero(),
			Vector2 scale = Vector2::One(),
			SpriteEffects effects = SpriteEffects::None,
			float layerDepth = 0) = 0;

		virtual void End() = 0;

		GraphicsDevice* m_graphicsDevice;
		//Cache para sustentar o encerramento correto do dispositivo gráfico
		std::shared_ptr<GraphicsDevice::Impl> m_deviceImpl;
	};
}

//////////////////////////////////////////////////////////////////
// EFFECT														//
//////////////////////////////////////////////////////////////////
namespace Xna {
	struct EffectParameter::Impl {
		virtual ~Impl() = default;
		virtual void Apply(uint8_t& textureStageCounter) = 0;

		std::string m_name;
		EffectParameterClass m_class{ EffectParameterClass::Scalar };
		EffectParameterType m_type{ EffectParameterType::Single };
		size_t m_rowCount{ 1 };
		size_t m_columnCount{ 1 };
		bool m_dirty{ false };

		// Armazenamento em CPU para GetValue* e upload sob demanda
		std::vector<float> m_floatData;
		std::vector<int32_t> m_intData;
		Texture2D m_texture2D;
		Texture3D m_texture3D;
		TextureCube m_textureCube;
	};

	struct EffectPass::Impl {
		virtual ~Impl() = default;
		virtual void Apply() = 0;

		std::string m_name{ "Pass0" };
		GraphicsDevice* m_graphicsDevice{ nullptr };
		std::weak_ptr<Effect::Impl> m_effectImpl;
		std::vector<std::shared_ptr<EffectParameter::Impl>> m_parameters;
	};

	struct EffectTechnique::Impl {
		std::string m_name{ "DefaultTechnique" };
		EffectPassCollection m_passes;
	};

	struct Effect::Impl : std::enable_shared_from_this<Effect::Impl> {
		virtual ~Impl() = default;

		GraphicsDevice* m_graphicsDevice{ nullptr };
		EffectParameterCollection m_parameters;
		EffectTechniqueCollection m_techniques;
		EffectTechnique m_currentTechnique;
		std::function<void()> m_onApply;

		// Mantém o backend gráfico (ex.: BgfxEffectImpl) vivo enquanto este Effect/State existir
		std::shared_ptr<Effect::Impl> m_backend;
	};	
}

//////////////////////////////////////////////////////////////////
// GRAPHICS DEVICE												//
//////////////////////////////////////////////////////////////////
namespace Xna {
	struct GraphicsDevice::Impl {
		virtual ~Impl() = default;

		virtual void Init() = 0;
		virtual void Clear(ClearOptions options, Color const& color, float depth, int32_t stencil) = 0;
		virtual void Present() = 0;
		virtual void Reset(Xna::PresentationParameters const& presentationParameters) = 0;

		virtual void SetRenderTarget(RenderTarget2D const& renderTarget) = 0;
		virtual void SetRenderTarget(RenderTargetCube const& renderTarget, CubeMapFace cubeMapFace) = 0;

		virtual void SetVertexBuffer(VertexBuffer const& vertexBuffer, uint32_t vertexOffset) = 0;
		virtual void DrawPrimitives(PrimitiveType primitiveType, int32_t startVertex, int32_t primitiveCount) = 0;
		virtual void DrawIndexedPrimitives(
			PrimitiveType primitiveType,
			int32_t baseVertex, int32_t minVertexIndex,
			int32_t numVertices, int32_t startIndex,
			int32_t primitiveCount) = 0;

		virtual void DrawUserPrimitives(
			PrimitiveType primitiveType,
			const void* vertexData,
			size_t vertexDataLength,
			int32_t vertexOffset,
			int32_t primitiveCount,
			VertexDeclaration const& vertexDeclaration) = 0;

		virtual void DrawUserIndexedPrimitives(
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
			VertexDeclaration const& vertexDeclaration) = 0;

		virtual uint16_t CurrentViewId() const = 0;
		// Comunicação com o shader ativo ao dispositivo
		virtual void SetActiveProgram(uint16_t programHandle) = 0;

		// Estados cacheados
		Xna::PresentationParameters m_presentationParameters{};
		Xna::BlendState m_blendState{ BlendState::Opaque() };
		Xna::DepthStencilState m_depthStencilState{ DepthStencilState::Default() };
		Xna::RasterizerState m_rasterizerState{ RasterizerState::CullCounterClockwise() };
		SamplerStateCollection m_samplerStates{ 16 };
		Xna::Viewport m_viewport{};

		// Recursos vinculados atualmente
		RenderTarget2D m_currentRenderTarget2D{};
		RenderTargetCube m_currentRenderTargetCube{};
		VertexBuffer m_currentVertexBuffer{};
		uint32_t m_currentVertexOffset{ 0 };
		IndexBuffer m_currentIndexBuffer{};
	};
}

//////////////////////////////////////////////////////////////////
// MODEL		                                                //
//////////////////////////////////////////////////////////////////
namespace Xna {
	struct ModelBone::Impl {
		std::string m_name;
		int32_t m_index{ 0 };
		Matrix m_transform{ Matrix::Identity() };
		std::weak_ptr<ModelBone::Impl> m_parent;
		std::vector<ModelBone> m_children;
	};

	struct ModelMeshPart::Impl {
		GraphicsDevice* m_graphicsDevice{ nullptr };
		int32_t m_vertexOffset{ 0 };
		int32_t m_numVertices{ 0 };
		int32_t m_startIndex{ 0 };
		int32_t m_primitiveCount{ 0 };
		Xna::VertexBuffer m_vertexBuffer{ nullptr };
		Xna::IndexBuffer m_indexBuffer{ nullptr };
		Xna::Effect m_effect{ nullptr };
		std::any m_tag;
	};

	struct ModelMesh::Impl {
		GraphicsDevice* m_graphicsDevice{ nullptr };
		std::string m_name;
		ModelBone m_parentBone;
		Xna::BoundingSphere m_boundingSphere{};
		ModelMeshPartCollection m_meshParts;
		ModelEffectCollection m_effects;
		std::any m_tag;

		void RebuildEffectsList();
	};

	struct Model::Impl {
		GraphicsDevice* m_graphicsDevice{ nullptr };
		ModelBone m_root;
		ModelBoneCollection m_bones;
		ModelMeshCollection m_meshes;
		std::any m_tag;
	};
}