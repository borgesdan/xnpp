#include "Impls.hpp"
#include "BgfxGraphics.hpp"

#include "../pch.hpp"

//////////////////////////////////////////////////////////////////
// INDEX BUFFER													//
//////////////////////////////////////////////////////////////////
namespace Xna {
	IndexBuffer::IndexBuffer(GraphicsDevice& device, Xna::IndexElementSize elementSize,
		size_t indexCount, Xna::BufferUsage usage, bool isDynamic) {

		m_impl = std::make_shared<BgfxIndexBufferImpl>();
		m_impl->m_elementSize = elementSize;
		m_impl->m_indexCount = indexCount;
		m_impl->m_usage = usage;
		m_impl->m_isDynamic = isDynamic;
		m_impl->m_deviceImpl = device.GetSharedImpl();

		m_impl->Init();
	}

	Xna::BufferUsage IndexBuffer::BufferUsage() const {
		return m_impl->m_usage;
	}

	Xna::IndexElementSize IndexBuffer::IndexElementSize() const {
		return m_impl->m_elementSize;
	}

	size_t IndexBuffer::IndexCount() const {
		return m_impl->m_indexCount;
	}

	void IndexBuffer::InternalSetData(size_t offsetInBytes, const void* data, size_t startIndex, size_t elementCount, size_t dataElementSize, SetDataOptions options) {
		m_impl->SetData(offsetInBytes, data, startIndex, elementCount, dataElementSize, options);
	}

	void IndexBuffer::InternalGetData(size_t offsetInBytes, void* data, size_t startIndex, size_t elementCount, size_t dataElementSize) const {
		m_impl->GetData(offsetInBytes, data, startIndex, elementCount, dataElementSize);
	}

	void IndexBuffer::Bind(uint32_t firstIndex, uint32_t numIndices) const {
		m_impl->Bind(firstIndex, numIndices);
	}
}

//////////////////////////////////////////////////////////////////
// VERTEX BUFFER												//
//////////////////////////////////////////////////////////////////
namespace Xna {
	VertexBuffer::VertexBuffer(const Xna::GraphicsDevice& device, const Xna::VertexDeclaration& vertexDeclaration, size_t vertexCount, Xna::BufferUsage usage, bool isDynamic) {
		m_impl = std::make_shared<BgfxVertexBufferImpl>();
		m_impl->m_vertexCount = vertexCount;
		m_impl->m_usage = usage;
		m_impl->m_isDynamic = isDynamic;
		m_impl->m_vertexDeclaration = vertexDeclaration;
		m_impl->m_deviceImpl = device.GetSharedImpl();
		m_impl->Init();
	}

	Xna::BufferUsage VertexBuffer::BufferUsage() const {
		return m_impl->m_usage;
	}

	size_t VertexBuffer::VertexCount() const {
		return m_impl->m_vertexCount;
	}

	const Xna::VertexDeclaration& VertexBuffer::VertexDeclaration() const {
		return m_impl->m_vertexDeclaration;
	}

	void VertexBuffer::Bind(uint8_t stream, uint32_t startVertex, uint32_t numVertices) const {
		m_impl->Bind(stream, startVertex, numVertices);
	}

	void VertexBuffer::SetDataInternal(size_t offsetInBytes, const void* data, size_t startIndex,
		size_t elementCount, size_t vertexStride, SetDataOptions options) {
		m_impl->SetData(offsetInBytes, data, startIndex, elementCount, vertexStride, options);
	}

	void VertexBuffer::GetDataInternal(size_t offsetInBytes, void* data, size_t startIndex,
		size_t elementCount, size_t vertexStride) const {
		m_impl->GetData(offsetInBytes, data, startIndex, elementCount, vertexStride);
	}
}

//////////////////////////////////////////////////////////////////
// GRAPHICS ADAPTER												//
//////////////////////////////////////////////////////////////////
namespace Xna {
	namespace {
		std::vector<GraphicsAdapter>& GetCachedAdapters() {
			static std::vector<GraphicsAdapter> s_adapters = []() {
				std::vector<GraphicsAdapter> list;
				auto impls = BgfxGraphicsAdapterImpl::EnumerateAdapters();
				list.reserve(impls.size());

				for (auto& impl : impls) {
					list.push_back(GraphicsAdapter(std::move(impl)));
				}
				return list;
				}();

			return s_adapters;
		}
	}

	const bool GraphicsAdapter::operator==(const GraphicsAdapter& other) const noexcept {
		return m_impl == other.m_impl;
	}

	std::vector<GraphicsAdapter*> GraphicsAdapter::Adapters() {
		auto& cached = GetCachedAdapters();
		std::vector<GraphicsAdapter*> ptrs;
		ptrs.reserve(cached.size());

		for (auto& adapter : cached) {
			ptrs.push_back(&adapter);
		}
		return ptrs;
	}

	GraphicsAdapter* GraphicsAdapter::DefaultAdapter() {
		auto& cached = GetCachedAdapters();
		if (cached.empty()) {
			return nullptr;
		}

		for (auto& adapter : cached) {
			if (adapter.Description().isDefaultAdapter) {
				return &adapter;
			}
		}

		return &cached.front();
	}

	DisplayMode GraphicsAdapter::CurrentDisplayMode() const {
		return m_impl ? m_impl->GetCurrentDisplayMode() : DisplayMode{};
	}

	const DisplayModeCollection& GraphicsAdapter::SupportedDisplayModes() const {
		return m_impl->m_supportedDisplayModes;
	}

	const AdapterDescription& GraphicsAdapter::Description() const {
		if (m_impl) {
			m_impl->RefreshHardwareInfo();
		}
		return m_impl->m_description;
	}
}

//////////////////////////////////////////////////////////////////
// TEXTURE2D													//
//////////////////////////////////////////////////////////////////
namespace Xna {
	Texture2D::Texture2D(GraphicsDevice& device, size_t width, size_t height, bool mipMap, SurfaceFormat format, Xna::BufferUsage usage) {
		auto bgfxImpl = std::make_shared<BgfxTexture2DImpl>();
		bgfxImpl->m_width = width;
		bgfxImpl->m_height = height;
		bgfxImpl->m_mipMap = mipMap;
		bgfxImpl->m_format = format;
		bgfxImpl->m_usage = usage;
		bgfxImpl->m_deviceImpl = device.GetSharedImpl();
		bgfxImpl->Init();

		impl = std::move(bgfxImpl);
	}

	SurfaceFormat Texture2D::Format() const {
		return impl ? impl->m_format : SurfaceFormat::Unknown;
	}

	int32_t Texture2D::LevelCount() const {
		return impl ? impl->m_levelCount : 0;
	}

	Rectangle Texture2D::Bounds() const {
		return impl ? Rectangle{ 0, 0, static_cast<int32_t>(impl->m_width), static_cast<int32_t>(impl->m_height) } : Rectangle{};
	}

	size_t Texture2D::Width() const {
		return impl ? impl->m_width : 0;
	}

	size_t Texture2D::Height() const {
		return impl ? impl->m_height : 0;
	}

	void Texture2D::Bind(uint8_t stage, uint16_t samplerHandle) const {
		if (impl) {
			impl->Bind(stage, samplerHandle);
		}
	}

	Xna::BufferUsage Texture2D::BufferUsage() const {
		return impl ? impl->m_usage : BufferUsage::WriteOnly;
	}

	void Texture2D::InternalSetData(
		size_t level, const Rectangle* rect,
		const void* data, size_t startIndex,
		size_t elementCount, size_t dataElementSize) {
		XNPP_CORE_ASSERT(impl != nullptr, "Texture2D nao inicializada ou ja descartada.");
		impl->SetData(level, rect, data, startIndex, elementCount, dataElementSize);
	}

	void Texture2D::InternalGetData(
		size_t level, const Rectangle* rect,
		void* data, size_t startIndex,
		size_t elementCount, size_t dataElementSize) const {
		XNPP_CORE_ASSERT(impl != nullptr, "Texture2D nao inicializada ou ja descartada.");
		impl->GetData(level, rect, data, startIndex, elementCount, dataElementSize);
	}

	//Funções auxiliares para leitura/escrita de streams e redimensionamento de imagens
	namespace {
		// Lê todo o conteúdo restante do Stream para memória
		std::vector<uint8_t> ReadAllBytes(Stream& stream) {
			XNPP_CORE_ASSERT(stream.CanRead(), "O Stream nao suporta leitura.");
			std::vector<uint8_t> buffer;

			if (stream.CanSeek()) {
				const int64_t remaining = stream.Length() - stream.Position();
				if (remaining > 0) {
					buffer.resize(static_cast<size_t>(remaining));
					// Aproveita o ReadExactly que você já implementou no Stream!
					[[maybe_unused]] const int64_t read = stream.ReadExactly(buffer);
				}
				return buffer;
			}

			// Fallback para streams sem Seek (usando int64_t para evitar warning de sinal)
			uint8_t chunk[4096];
			int64_t bytesRead = 0;
			while ((bytesRead = stream.Read(std::span<uint8_t>(chunk), 0, sizeof(chunk))) > 0) {
				buffer.insert(buffer.end(), chunk, chunk + static_cast<size_t>(bytesRead));
			}
			return buffer;
		}

		// Callback passado para stbi_write_png_to_func / stbi_write_jpg_to_func
		void StbWriteToStreamCallback(void* context, void* data, int size) {
			if (!context || !data || size <= 0) return;

			auto* stream = static_cast<Stream*>(context);
			XNPP_CORE_ASSERT(stream->CanWrite(), "O Stream nao suporta escrita.");

			stream->Write(std::span<const uint8_t>(static_cast<const uint8_t*>(data), static_cast<size_t>(size)));
		}

		// Redimensionamento bilinear simples para RGBA8 (4 canais)
		std::vector<uint8_t> ResizeRGBA8(const uint8_t* src, size_t srcW, size_t srcH, size_t dstW, size_t dstH) {
			std::vector<uint8_t> dst(dstW * dstH * 4);
			const float scaleX = static_cast<float>(srcW) / static_cast<float>(dstW);
			const float scaleY = static_cast<float>(srcH) / static_cast<float>(dstH);

			for (size_t y = 0; y < dstH; ++y) {
				const float fy = (y + 0.5f) * scaleY - 0.5f;
				const size_t y0 = static_cast<size_t>(std::max(0.0f, std::floor(fy)));
				const size_t y1 = std::min(srcH - 1, y0 + 1);
				const float wy = fy - static_cast<float>(y0);

				for (size_t x = 0; x < dstW; ++x) {
					const float fx = (x + 0.5f) * scaleX - 0.5f;
					const size_t x0 = static_cast<size_t>(std::max(0.0f, std::floor(fx)));
					const size_t x1 = std::min(srcW - 1, x0 + 1);
					const float wx = fx - static_cast<float>(x0);

					const uint8_t* p00 = src + (y0 * srcW + x0) * 4;
					const uint8_t* p10 = src + (y0 * srcW + x1) * 4;
					const uint8_t* p01 = src + (y1 * srcW + x0) * 4;
					const uint8_t* p11 = src + (y1 * srcW + x1) * 4;
					uint8_t* out = dst.data() + (y * dstW + x) * 4;

					for (int c = 0; c < 4; ++c) {
						const float top = p00[c] * (1.0f - wx) + p10[c] * wx;
						const float bot = p01[c] * (1.0f - wx) + p11[c] * wx;
						out[c] = static_cast<uint8_t>(top * (1.0f - wy) + bot * wy + 0.5f);
					}
				}
			}
			return dst;
		}
	}

	void Texture2D::SaveAsJpeg(Stream& stream, size_t width, size_t height) {
		XNPP_CORE_ASSERT(impl != nullptr, "Texture2D invalida.");
		XNPP_CORE_ASSERT(impl->m_format == SurfaceFormat::Color, "SaveAsJpeg suporta apenas SurfaceFormat::Color.");
		XNPP_CORE_ASSERT(impl->m_usage == BufferUsage::None, "A textura precisa ser criada com BufferUsage::None para ser salva.");

		const size_t srcW = Width();
		const size_t srcH = Height();
		const size_t dstW = (width > 0) ? width : srcW;
		const size_t dstH = (height > 0) ? height : srcH;

		std::vector<uint8_t> pixels(srcW * srcH * 4);
		GetData(std::span<uint8_t>(pixels));

		if (dstW != srcW || dstH != srcH) {
			pixels = ResizeRGBA8(pixels.data(), srcW, srcH, dstW, dstH);
		}

		// Qualidade 90 é o padrão equilibrado utilizado pelo MonoGame
		constexpr int jpegQuality = 90;
		const int ok = stbi_write_jpg_to_func(
			&StbWriteToStreamCallback,
			&stream,
			static_cast<int>(dstW),
			static_cast<int>(dstH),
			4,
			pixels.data(),
			jpegQuality
		);

		XNPP_CORE_ASSERT(ok != 0, "Falha ao codificar JPEG com stb_image_write.");
	}

	void Texture2D::SaveAsPng(Stream& stream, size_t width, size_t height) {
		XNPP_CORE_ASSERT(impl != nullptr, "Texture2D invalida.");
		XNPP_CORE_ASSERT(impl->m_format == SurfaceFormat::Color, "SaveAsPng suporta apenas SurfaceFormat::Color.");
		XNPP_CORE_ASSERT(impl->m_usage == BufferUsage::None, "A textura precisa ser criada com BufferUsage::None para ser salva.");

		const size_t srcW = Width();
		const size_t srcH = Height();
		const size_t dstW = (width > 0) ? width : srcW;
		const size_t dstH = (height > 0) ? height : srcH;

		std::vector<uint8_t> pixels(srcW * srcH * 4);
		GetData(std::span<uint8_t>(pixels));

		if (dstW != srcW || dstH != srcH) {
			pixels = ResizeRGBA8(pixels.data(), srcW, srcH, dstW, dstH);
		}

		const int strideInBytes = static_cast<int>(dstW * 4);
		const int ok = stbi_write_png_to_func(
			&StbWriteToStreamCallback,
			&stream,
			static_cast<int>(dstW),
			static_cast<int>(dstH),
			4,
			pixels.data(),
			strideInBytes
		);

		XNPP_CORE_ASSERT(ok != 0, "Falha ao codificar PNG com stb_image_write.");
	}

	Texture2D Texture2D::FromStream(GraphicsDevice* device, Stream& stream, size_t width, size_t height, bool zoom) {
		XNPP_CORE_ASSERT(device != nullptr, "GraphicsDevice nao pode ser nulo em FromStream.");

		const std::vector<uint8_t> fileBytes = ReadAllBytes(stream);
		XNPP_CORE_ASSERT(!fileBytes.empty(), "Stream vazio ao carregar Texture2D.");

		int imgWidth = 0;
		int imgHeight = 0;
		int channelsInFile = 0;

		// Força 4 canais (RGBA8 -> SurfaceFormat::Color)
		stbi_uc* decoded = stbi_load_from_memory(
			fileBytes.data(),
			static_cast<int>(fileBytes.size()),
			&imgWidth,
			&imgHeight,
			&channelsInFile,
			STBI_rgb_alpha
		);

		XNPP_CORE_ASSERT(decoded != nullptr, "Falha ao decodificar imagem com stb_image.");

		size_t finalWidth = static_cast<size_t>(imgWidth);
		size_t finalHeight = static_cast<size_t>(imgHeight);
		std::vector<uint8_t> pixelBuffer(decoded, decoded + (finalWidth * finalHeight * 4));
		stbi_image_free(decoded);

		// Redimensionamento opcional conforme regras do XNA
		if (width > 0 && height > 0 && (width != finalWidth || height != finalHeight)) {
			if (!zoom) {
				// Preserva a proporção original (fit)
				const float scale = std::min(
					static_cast<float>(width) / static_cast<float>(finalWidth),
					static_cast<float>(height) / static_cast<float>(finalHeight)
				);
				finalWidth = std::max<size_t>(1, static_cast<size_t>(finalWidth * scale));
				finalHeight = std::max<size_t>(1, static_cast<size_t>(finalHeight * scale));
			}
			else {
				// Preenche exatamente (width, height)
				finalWidth = width;
				finalHeight = height;
			}

			pixelBuffer = ResizeRGBA8(pixelBuffer.data(), static_cast<size_t>(imgWidth), static_cast<size_t>(imgHeight), finalWidth, finalHeight);
		}

		// Padrão do XNA: converte para Premultiplied Alpha no carregamento
		for (size_t i = 0; i < pixelBuffer.size(); i += 4) {
			const uint32_t a = pixelBuffer[i + 3];
			if (a < 255) {
				pixelBuffer[i + 0] = static_cast<uint8_t>((pixelBuffer[i + 0] * a) / 255);
				pixelBuffer[i + 1] = static_cast<uint8_t>((pixelBuffer[i + 1] * a) / 255);
				pixelBuffer[i + 2] = static_cast<uint8_t>((pixelBuffer[i + 2] * a) / 255);
			}
		}

		Texture2D texture(*device, finalWidth, finalHeight, false, SurfaceFormat::Color);
		texture.SetData(std::span<const uint8_t>(pixelBuffer));
		return texture;
	}
}

//////////////////////////////////////////////////////////////////
// TEXTURE3D													//
//////////////////////////////////////////////////////////////////
namespace Xna {
	Texture3D::Texture3D(
		GraphicsDevice& device,
		size_t width, size_t height, size_t depth,
		bool mipMap, SurfaceFormat format, Xna::BufferUsage usage) {

		auto bgfxImpl = std::make_shared<BgfxTexture3DImpl>();
		bgfxImpl->m_width = width;
		bgfxImpl->m_height = height;
		bgfxImpl->m_depth = depth;
		bgfxImpl->m_mipMap = mipMap;
		bgfxImpl->m_format = format;
		bgfxImpl->m_usage = usage;
		bgfxImpl->m_deviceImpl = device.GetSharedImpl();
		bgfxImpl->Init();

		m_impl = std::move(bgfxImpl);
	}

	void Texture3D::Bind(uint8_t stage, uint16_t samplerHandle) const {
		if (m_impl) {
			m_impl->Bind(stage, samplerHandle);
		}
	}

	Xna::BufferUsage Texture3D::BufferUsage() const {
		return m_impl ? m_impl->m_usage : BufferUsage::WriteOnly;
	}

	SurfaceFormat Texture3D::Format() const {
		return m_impl ? m_impl->m_format : SurfaceFormat::Unknown;
	}

	int32_t Texture3D::LevelCount() const {
		return m_impl ? m_impl->m_levelCount : 0;
	}

	size_t Texture3D::Width() const {
		return m_impl ? m_impl->m_width : 0;
	}

	size_t Texture3D::Height() const {
		return m_impl ? m_impl->m_height : 0;
	}

	size_t Texture3D::Depth() const {
		return m_impl ? m_impl->m_depth : 0;
	}

	void Texture3D::InternalSetData(
		size_t level, size_t left, size_t top, size_t right,
		size_t bottom, size_t front, size_t back,
		const void* data, size_t startIndex,
		size_t elementCount, size_t dataElementSize) {
		XNPP_CORE_ASSERT(m_impl != nullptr, "Texture3D nao inicializada ou ja descartada.");
		m_impl->SetData(level, left, top, right, bottom, front, back, data, startIndex, elementCount, dataElementSize);
	}

	void Texture3D::InternalGetData(
		size_t level, size_t left, size_t top, size_t right,
		size_t bottom, size_t front, size_t back,
		void* data, size_t startIndex,
		size_t elementCount, size_t dataElementSize) const {
		XNPP_CORE_ASSERT(m_impl != nullptr, "Texture3D nao inicializada ou ja descartada.");
		m_impl->GetData(level, left, top, right, bottom, front, back, data, startIndex, elementCount, dataElementSize);
	}
}

//////////////////////////////////////////////////////////////////
// TEXTURE CUBE													//
//////////////////////////////////////////////////////////////////
namespace Xna {
	TextureCube::TextureCube(
		GraphicsDevice& device,
		size_t size,
		bool mipMap,
		SurfaceFormat format,
		Xna::BufferUsage usage) {

		auto bgfxImpl = std::make_shared<BgfxTextureCubeImpl>();
		bgfxImpl->m_size = size;
		bgfxImpl->m_mipMap = mipMap;
		bgfxImpl->m_format = format;
		bgfxImpl->m_usage = usage;
		bgfxImpl->m_deviceImpl = device.GetSharedImpl();
		bgfxImpl->Init();

		m_impl = std::move(bgfxImpl);
	}

	void TextureCube::Bind(uint8_t stage, uint16_t samplerHandle) const {
		if (m_impl) {
			m_impl->Bind(stage, samplerHandle);
		}
	}

	Xna::BufferUsage TextureCube::BufferUsage() const {
		return m_impl ? m_impl->m_usage : BufferUsage::WriteOnly;
	}

	SurfaceFormat TextureCube::Format() const {
		return m_impl ? m_impl->m_format : SurfaceFormat::Unknown;
	}

	int32_t TextureCube::LevelCount() const {
		return m_impl ? m_impl->m_levelCount : 0;
	}

	size_t TextureCube::Size() const {
		return m_impl ? m_impl->m_size : 0;
	}

	void TextureCube::InternalSetData(
		CubeMapFace cubeMapFace,
		size_t level, const Rectangle* rect,
		const void* data, size_t startIndex,
		size_t elementCount, size_t dataElementSize) {
		XNPP_CORE_ASSERT(m_impl != nullptr, "TextureCube nao inicializado ou ja descartado.");
		m_impl->SetData(cubeMapFace, level, rect, data, startIndex, elementCount, dataElementSize);
	}

	void TextureCube::InternalGetData(
		CubeMapFace cubeMapFace,
		size_t level, const Rectangle* rect,
		void* data, size_t startIndex,
		size_t elementCount, size_t dataElementSize) const {
		XNPP_CORE_ASSERT(m_impl != nullptr, "TextureCube nao inicializado ou ja descartado.");
		m_impl->GetData(cubeMapFace, level, rect, data, startIndex, elementCount, dataElementSize);
	}
}

//////////////////////////////////////////////////////////////////
// RENDERTARGET 2D												//
//////////////////////////////////////////////////////////////////
namespace Xna {
	RenderTarget2D::RenderTarget2D(
		GraphicsDevice& /*graphicsDevice*/,
		size_t width,
		size_t height,
		bool mipMap,
		SurfaceFormat preferredFormat,
		DepthFormat preferredDepthFormat,
		int32_t preferredMultiSampleCount,
		Xna::RenderTargetUsage usage,
		Xna::BufferUsage bufferUsage) {

		auto bgfxImpl = std::make_shared<BgfxRenderTarget2DImpl>();
		bgfxImpl->m_width = width;
		bgfxImpl->m_height = height;
		bgfxImpl->m_mipMap = mipMap;
		bgfxImpl->m_format = preferredFormat;
		bgfxImpl->m_depthFormat = preferredDepthFormat;
		bgfxImpl->m_multiSampleCount = preferredMultiSampleCount;
		bgfxImpl->m_rtUsage = usage;
		bgfxImpl->m_usage = bufferUsage;
		bgfxImpl->Init();

		// Armazena no ponteiro 'impl' herdado de Texture2D
		impl = std::move(bgfxImpl);
	}

	DepthFormat RenderTarget2D::DepthStencilFormat() const {
		if (!impl) return DepthFormat::None;
		return static_cast<const RenderTarget2D::Impl*>(impl.get())->m_depthFormat;
	}

	int32_t RenderTarget2D::MultiSampleCount() const {
		if (!impl) return 0;
		return static_cast<const RenderTarget2D::Impl*>(impl.get())->m_multiSampleCount;
	}

	Xna::RenderTargetUsage RenderTarget2D::RenderTargetUsage() const {
		if (!impl) return RenderTargetUsage::DiscardContents;
		return static_cast<const RenderTarget2D::Impl*>(impl.get())->m_rtUsage;
	}

	void RenderTarget2D::RenderTargetUsage(Xna::RenderTargetUsage usage) {
		if (impl) {
			static_cast<RenderTarget2D::Impl*>(impl.get())->m_rtUsage = usage;
		}
	}

	void RenderTarget2D::BindAsTarget(uint16_t viewId) const {
		if (impl) {
			static_cast<const RenderTarget2D::Impl*>(impl.get())->BindAsTarget(viewId);
		}
	}
}

//////////////////////////////////////////////////////////////////
// RENDER TARGET CUBE											//
//////////////////////////////////////////////////////////////////
namespace Xna {
	RenderTargetCube::RenderTargetCube(
		GraphicsDevice& /*graphicsDevice*/,
		size_t size,
		bool mipMap,
		SurfaceFormat preferredFormat,
		DepthFormat preferredDepthFormat,
		int32_t preferredMultiSampleCount,
		Xna::RenderTargetUsage usage,
		Xna::BufferUsage bufferUsage) {

		auto bgfxImpl = std::make_shared<BgfxRenderTargetCubeImpl>();
		bgfxImpl->m_size = size;
		bgfxImpl->m_mipMap = mipMap;
		bgfxImpl->m_format = preferredFormat;
		bgfxImpl->m_depthFormat = preferredDepthFormat;
		bgfxImpl->m_multiSampleCount = preferredMultiSampleCount;
		bgfxImpl->m_rtUsage = usage;
		bgfxImpl->m_usage = bufferUsage;
		bgfxImpl->Init();

		// Armazena no ponteiro 'm_impl' herdado de TextureCube
		m_impl = std::move(bgfxImpl);
	}

	DepthFormat RenderTargetCube::DepthStencilFormat() const {
		if (!m_impl) return DepthFormat::None;
		return static_cast<const RenderTargetCube::Impl*>(m_impl.get())->m_depthFormat;
	}

	int32_t RenderTargetCube::MultiSampleCount() const {
		if (!m_impl) return 0;
		return static_cast<const RenderTargetCube::Impl*>(m_impl.get())->m_multiSampleCount;
	}

	Xna::RenderTargetUsage RenderTargetCube::RenderTargetUsage() const {
		if (!m_impl) return RenderTargetUsage::DiscardContents;
		return static_cast<const RenderTargetCube::Impl*>(m_impl.get())->m_rtUsage;
	}

	void RenderTargetCube::RenderTargetUsage(Xna::RenderTargetUsage usage) {
		if (m_impl) {
			static_cast<RenderTargetCube::Impl*>(m_impl.get())->m_rtUsage = usage;
		}
	}

	void RenderTargetCube::BindAsTarget(uint16_t viewId, CubeMapFace face) const {
		if (m_impl) {
			static_cast<const RenderTargetCube::Impl*>(m_impl.get())->BindAsTarget(viewId, face);
		}
	}
}

//////////////////////////////////////////////////////////////////
// SPRITE BATCH													//
//////////////////////////////////////////////////////////////////
namespace Xna {
	namespace {
		template <typename T> void static InternalDrawSpriteFont(
			T text,
			SpriteFont const& spriteFont,
			SpriteBatch& spriteBatch,
			Vector2 textblockPosition,
			Color color,
			float rotation,
			Vector2 origin,
			Vector2 scale,
			SpriteEffects spriteEffects, float depth) {

			auto result1 = Matrix::CreateRotationZ(rotation);
			auto result2 = Matrix::CreateTranslation(-origin.X * scale.X, -origin.Y * scale.Y, 0.0f);

			result1 = Matrix::Multiply(result2, result1);

			int32_t num1 = 1;
			float num2 = 0.0f;
			Vector2 vector2;
			bool flag = true;

			if (((int)spriteEffects & (int)SpriteEffects::FlipHorizontally) == (int)SpriteEffects::FlipHorizontally) {
				num2 = spriteFont.MeasureString(text).X * scale.X;
				num1 = -1;
			}

			vector2.Y = ((int)spriteEffects & (int)SpriteEffects::FlipVertically) != (int)SpriteEffects::FlipVertically
				? 0.0f : (spriteFont.MeasureString(text).Y - spriteFont.LineSpacing()) * scale.Y;

			vector2.X = num2;

			for (size_t index = 0; index < text.size(); ++index) {
				const auto character = text[index];
				switch (character)
				{
				case '\n':
					flag = true;
					vector2.X = num2;

					if (((int)spriteEffects & (int)SpriteEffects::FlipVertically) == (int)SpriteEffects::FlipVertically) {
						vector2.Y -= spriteFont.LineSpacing() * scale.Y;
						continue;
					}

					vector2.Y += spriteFont.LineSpacing() * scale.Y;
					continue;
				case '\r':
					continue;
				default:
					const auto indexForCharacter = spriteFont.GetIndexForCharacter(character);

					auto kerning = spriteFont.Kerning();
					auto vector3 = kerning[indexForCharacter];

					if (flag)
						vector3.X = std::max(vector3.X, 0.0f);
					else
						vector2.X += spriteFont.Spacing() * scale.X * num1;

					vector2.X += vector3.X * scale.X * num1;

					auto glyphData = spriteFont.GlyphData();
					auto croppingData = spriteFont.CroppingData();

					auto rectangle1 = glyphData[indexForCharacter];
					auto rectangle2 = croppingData[indexForCharacter];

					if (((int)spriteEffects & (int)SpriteEffects::FlipVertically) == (int)SpriteEffects::FlipVertically)
						rectangle2.Y = spriteFont.LineSpacing() - rectangle1.Height - rectangle2.Y;

					if (((int)spriteEffects & (int)SpriteEffects::FlipHorizontally) == (int)SpriteEffects::FlipHorizontally)
						rectangle2.X -= rectangle2.Width;

					auto result3 = vector2;
					result3.X += rectangle2.X * scale.X;
					result3.Y += rectangle2.Y * scale.Y;

					result3 = Vector2::Transform(result3, result1);

					result3 = result3 + textblockPosition;

					spriteBatch.Draw(
						spriteFont.Texture(),
						result3,
						color,
						&rectangle1,
						rotation,
						Vector2::Zero(),
						scale,
						spriteEffects,
						depth);

					flag = false;
					vector2.X += (vector3.Y + vector3.Z) * scale.X * (float)num1;
					continue;
				}
			}
		}
	}

	SpriteBatch::SpriteBatch(GraphicsDevice& device) {
		m_impl = std::make_shared<BgfxSpriteBatchImpl>();
		m_impl->m_graphicsDevice = &device;
		m_impl->m_deviceImpl = device.GetSharedImpl();
		m_impl->Init();
	}

	void SpriteBatch::Begin(SpriteSortMode sortMode,
		const BlendState* blendState,
		const SamplerState* samplerState,
		const DepthStencilState* depthStencilState,
		const RasterizerState* rasterizerState,
		const Effect* effect,
		const Matrix* transformMatrix)
	{
		m_impl->Begin(sortMode, blendState, samplerState, depthStencilState, rasterizerState, effect, transformMatrix);
	}

	static void normalizeLayerDepth(float& layerDepth) {
		if (layerDepth < 0)
			layerDepth = 0.0f;
		else if (layerDepth > 1.0f)
			layerDepth = 1.0f;
	}

	void SpriteBatch::Draw(
		Texture2D const& texture,
		Vector2 position,
		Color color,
		const Rectangle* sourceRectangle,
		float rotationInRadians,
		Vector2 origin,
		Vector2 scale,
		SpriteEffects effects,
		float layerDepth)
	{
		if (scale.X == 0.0f || scale.Y == 0.0f)
			return;

		normalizeLayerDepth(layerDepth);

		m_impl->Draw(texture, position, color, sourceRectangle, rotationInRadians, origin, scale, effects, layerDepth);
	}	

	void SpriteBatch::DrawString(
		SpriteFont const& spriteFont,
		std::string_view text,
		Vector2 position,
		Color color,
		float rotationInRadians,
		Vector2 origin,
		Vector2 scale,
		SpriteEffects effects,
		float layerDepth) 
	{
		if (text.empty()) return;

		if (scale.X == 0.0f || scale.Y == 0.0f)
			return;

		normalizeLayerDepth(layerDepth);

		InternalDrawSpriteFont(text, spriteFont, *this, position, color, rotationInRadians, origin, scale, effects, layerDepth);
	}

	void SpriteBatch::DrawString(
		SpriteFont const& spriteFont,
		std::u32string_view text,
		Vector2 position,
		Color color,
		float rotationInRadians,
		Vector2 origin,
		Vector2 scale,
		SpriteEffects effects,
		float layerDepth)
	{
		if (text.empty()) return;

		if (scale.X == 0.0f || scale.Y == 0.0f)
			return;

		normalizeLayerDepth(layerDepth);

		InternalDrawSpriteFont(text, spriteFont, *this, position, color, rotationInRadians, origin, scale, effects, layerDepth);
	}

	void SpriteBatch::End() {
		m_impl->End();
	}
}

//////////////////////////////////////////////////////////////////
// SPRITE FONT													//
//////////////////////////////////////////////////////////////////
namespace Xna {
	size_t SpriteFont::GetIndexForCharacter(char32_t character) const {
		size_t num1 = 0;
		size_t num2 = characterMap.size() - 1;

		while (num1 <= num2) {
			auto index = num1 + (num2 - num1 >> 1);
			const auto character1 = characterMap[index];

			if (character1 == character)
				return index;

			if (character1 < character)
				num1 = index + 1;
			else
				num2 = index - 1;
		}

		XNPP_CORE_ASSERT(defaultCharacter, "Default character is empty.");

		const auto character2 = *defaultCharacter;

		XNPP_CORE_ASSERT(character != character2, "Invalid default character!.");

		if (character != character2)
			return GetIndexForCharacter(character2);

		return 0;
	}	
}

//////////////////////////////////////////////////////////////////
// EFFECT														//
//////////////////////////////////////////////////////////////////
namespace Xna {
	const EffectPassCollection& EffectTechnique::Passes() const {
		return m_impl->m_passes;
	}

	const EffectTechnique& Effect::CurrentTechnique() const {
		return m_impl->m_currentTechnique;
	}

	void EffectParameter::SetValue(float value) {
		m_impl->m_floatData.resize(4, 0.0f);
		m_impl->m_floatData[0] = value;
		m_impl->m_dirty = true;
	}

	void EffectParameter::SetValue(Vector2 const& value) {
		m_impl->m_floatData.resize(4, 0.0f);
		m_impl->m_floatData[0] = value.X;
		m_impl->m_floatData[1] = value.Y;
		m_impl->m_dirty = true;
	}

	void EffectParameter::SetValue(Vector3 const& value) {
		m_impl->m_floatData.resize(4, 0.0f);
		m_impl->m_floatData[0] = value.X;
		m_impl->m_floatData[1] = value.Y;
		m_impl->m_floatData[2] = value.Z;
		m_impl->m_dirty = true;
	}

	void EffectParameter::SetValue(Vector4 const& value) {
		m_impl->m_floatData = { value.X, value.Y, value.Z, value.W };
		m_impl->m_dirty = true;
	}

	void EffectParameter::SetValue(Matrix const& value) {
		m_impl->m_floatData.resize(16);
		std::memcpy(m_impl->m_floatData.data(), &value.M11, 16 * sizeof(float));
		m_impl->m_dirty = true;
	}
	
	void EffectParameter::SetValue(Texture2D const& value) {
		m_impl->m_texture2D = value;
		m_impl->m_dirty = true;
	}

	void EffectParameter::SetValue(std::span<const Matrix> value) {
		if (value.empty() || m_impl->m_floatData.empty()) {
			m_impl->m_dirty = true;
			return;
		}

		const size_t maxMatrices = m_impl->m_floatData.size() / 16;
		const size_t count = std::min(value.size(), maxMatrices);

		for (size_t i = 0; i < count; ++i) {
			std::memcpy(
				m_impl->m_floatData.data() + (i * 16),
				&value[i].M11,
				16 * sizeof(float));
		}
		m_impl->m_dirty = true;
	}
	
	void EffectParameter::SetValue(Texture3D const& value) {
		m_impl->m_texture3D = value;
		m_impl->m_dirty = true;
	}
	
	void EffectParameter::SetValue(TextureCube const& value) {
		m_impl->m_textureCube = value;
		m_impl->m_dirty = true;
	}

	void EffectPass::Apply() const {
		if (m_impl) {
			m_impl->Apply();
		}
	}

	Effect::Effect(
		GraphicsDevice& graphicsDevice,
		std::span<const uint8_t> vertexShaderCode,
		std::span<const uint8_t> fragmentShaderCode) {
		auto bgfxImpl = std::make_shared<BgfxEffectImpl>();
		bgfxImpl->m_graphicsDevice = &graphicsDevice;
		bgfxImpl->Init(vertexShaderCode, fragmentShaderCode);
		m_impl = std::move(bgfxImpl);
	}

	Effect::Effect(
		std::shared_ptr<Impl> impl,
		GraphicsDevice& graphicsDevice,
		std::span<const uint8_t> vertexShaderCode,
		std::span<const uint8_t> fragmentShaderCode)
		: m_impl(std::move(impl)) {
		auto bgfxImpl = std::make_shared<BgfxEffectImpl>();
		bgfxImpl->m_graphicsDevice = &graphicsDevice;
		bgfxImpl->Init(vertexShaderCode, fragmentShaderCode, m_impl);

		if (m_impl) {
			m_impl->m_graphicsDevice = &graphicsDevice;
			m_impl->m_parameters = bgfxImpl->m_parameters;
			m_impl->m_techniques = bgfxImpl->m_techniques;
			m_impl->m_currentTechnique = bgfxImpl->m_currentTechnique;
			m_impl->m_backend = std::move(bgfxImpl);
		}
		else {
			m_impl = std::move(bgfxImpl);
		}
	}

	// Em Effect.hpp / Graphics.cpp
	EffectParameterCollection const& Effect::Parameters() const {
		return m_impl->m_parameters;
	}

	// Em EffectParameter.hpp / Graphics.cpp
	EffectParameter const* EffectParameterCollection::operator[](std::string_view name) const {
		for (const auto& param : m_parameters) {
			if (param.Name() == name) {
				return &param;
			}
		}
		return nullptr;
	}

	EffectParameterCollection::EffectParameterCollection(std::vector<EffectParameter> parameters)
		: m_parameters(std::move(parameters)) {}

	std::string const& EffectParameter::Name() const {
		return m_impl->m_name;
	}
}

//////////////////////////////////////////////////////////////////
// GRAPHICS DEVICE												//
//////////////////////////////////////////////////////////////////
namespace Xna {
	GraphicsDevice::GraphicsDevice(::Xna::PresentationParameters const& presentationParameters) {
		auto bgfxImpl = std::make_shared<BgfxGraphicsDeviceImpl>();
		bgfxImpl->m_presentationParameters = presentationParameters;
		bgfxImpl->Init();
		m_impl = std::move(bgfxImpl);
	}

	void GraphicsDevice::SetActiveProgram(uint16_t programHandle) {
		m_impl->SetActiveProgram(programHandle);
	}

	const ::Xna::BlendState& GraphicsDevice::BlendState() const {
		return m_impl->m_blendState;
	}

	void GraphicsDevice::BlendState(::Xna::BlendState const& value) {
		m_impl->m_blendState = value;
	}

	Color GraphicsDevice::BlendFactor() const {
		return m_impl->m_blendState.BlendFactor;
	}

	void GraphicsDevice::BlendFactor(Color const& color) {
		m_impl->m_blendState.BlendFactor = color;
	}

	const ::Xna::DepthStencilState& GraphicsDevice::DepthStencilState() const {
		return m_impl->m_depthStencilState;
	}

	void GraphicsDevice::DepthStencilState(::Xna::DepthStencilState const& value) {
		m_impl->m_depthStencilState = value;
	}

	int32_t GraphicsDevice::MultiSampleMask() const {
		return m_impl->m_blendState.MultiSampleMask;
	}

	void GraphicsDevice::MultiSampleMask(int32_t value) {
		m_impl->m_blendState.MultiSampleMask = value;
	}

	const ::Xna::PresentationParameters& GraphicsDevice::PresentationParameters() const {
		return m_impl->m_presentationParameters;
	}

	const ::Xna::RasterizerState& GraphicsDevice::RasterizerState() const {
		return m_impl->m_rasterizerState;
	}

	void GraphicsDevice::RasterizerState(::Xna::RasterizerState const& value) {
		m_impl->m_rasterizerState = value;
	}

	int32_t GraphicsDevice::ReferenceStencil() const {
		return m_impl->m_depthStencilState.ReferenceStencil;
	}

	void GraphicsDevice::ReferenceStencil(int32_t value) {
		m_impl->m_depthStencilState.ReferenceStencil = value;
	}

	SamplerStateCollection& GraphicsDevice::SamplerStates() const {
		return m_impl->m_samplerStates;
	}

	::Xna::Viewport GraphicsDevice::Viewport() const {
		return m_impl->m_viewport;
	}

	void GraphicsDevice::Viewport(::Xna::Viewport const& viewport) {
		m_impl->m_viewport = viewport;
		if (m_impl) {
			bgfx::setViewRect(
				m_impl->CurrentViewId(),
				static_cast<uint16_t>(viewport.X),
				static_cast<uint16_t>(viewport.Y),
				static_cast<uint16_t>(viewport.Width),
				static_cast<uint16_t>(viewport.Height)
			);
		}
	}

	void GraphicsDevice::Clear(Color const& color) {
		Clear(ClearOptions::Target | ClearOptions::DepthBuffer | ClearOptions::Stencil, color, 1.0f, 0);
	}

	void GraphicsDevice::Clear(ClearOptions options, Color const& color, float depth, int32_t stencil) {
		if (m_impl) {
			m_impl->Clear(options, color, depth, stencil);
		}
	}

	void GraphicsDevice::Present() {
		if (m_impl) {
			m_impl->Present();
		}
	}

	void GraphicsDevice::Reset(::Xna::PresentationParameters const& presentationParameters) {
		if (m_impl) {
			m_impl->Reset(presentationParameters);
		}
	}

	void GraphicsDevice::SetRenderTarget(RenderTarget2D const& renderTarget) {
		if (m_impl) {
			m_impl->SetRenderTarget(renderTarget);
		}
	}

	void GraphicsDevice::SetRenderTarget(RenderTargetCube const& renderTarget, CubeMapFace cubeMapFace) {
		if (m_impl) {
			m_impl->SetRenderTarget(renderTarget, cubeMapFace);
		}
	}

	void GraphicsDevice::SetVertexBuffer(VertexBuffer const& vertexBuffer, uint32_t vertexOffset) {
		if (m_impl) {
			m_impl->SetVertexBuffer(vertexBuffer, vertexOffset);
		}
	}

	const IndexBuffer& GraphicsDevice::Indices() const {
		return m_impl->m_currentIndexBuffer;
	}

	void GraphicsDevice::Indices(IndexBuffer const& indexBuffer) {
		m_impl->m_currentIndexBuffer = indexBuffer;
	}

	uint16_t GraphicsDevice::CurrentViewId() const {
		return m_impl ? m_impl->CurrentViewId() : 0;
	}

	void GraphicsDevice::DrawPrimitives(PrimitiveType primitiveType, int32_t startVertex, int32_t primitiveCount) {
		if (m_impl) {
			m_impl->DrawPrimitives(primitiveType, startVertex, primitiveCount);
		}
	}

	void GraphicsDevice::DrawIndexedPrimitives(
		PrimitiveType primitiveType,
		int32_t baseVertex, int32_t minVertexIndex,
		int32_t numVertices, int32_t startIndex,
		int32_t primitiveCount) {
		if (m_impl) {
			m_impl->DrawIndexedPrimitives(primitiveType, baseVertex, minVertexIndex, numVertices, startIndex, primitiveCount);
		}
	}

	void GraphicsDevice::InternalDrawUserPrimitives(
		PrimitiveType primitiveType,
		const void* vertexData,
		size_t vertexDataLength,
		int32_t vertexOffset,
		int32_t primitiveCount,
		VertexDeclaration const& vertexDeclaration) {
		if (m_impl) {
			m_impl->DrawUserPrimitives(
				primitiveType, vertexData, vertexDataLength,
				vertexOffset, primitiveCount, vertexDeclaration);
		}
	}

	void GraphicsDevice::InternalDrawUserIndexedPrimitives(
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
		if (m_impl) {
			m_impl->DrawUserIndexedPrimitives(
				primitiveType, vertexData, vertexDataLength,
				vertexOffset, numVertices, indexData, indexDataLength,
				indexElementSize, indexOffset, primitiveCount, vertexDeclaration);
		}
	}

	// =========================================================================
	// PENDENTES PARA IMPLEMENTAÇÃO POSTERIOR
	// =========================================================================
	void GraphicsDevice::DrawInstancedPrimitives(
		PrimitiveType /*primitiveType*/,
		int32_t /*baseVertex*/, int32_t /*minVertexIndex*/,
		int32_t /*numVertices*/, int32_t /*startIndex*/,
		int32_t /*primitiveCount*/, int32_t /*instanceCount*/) {
		XNPP_CORE_ASSERT(false, "GraphicsDevice::DrawInstancedPrimitives ainda nao implementado.");
	}

	void GraphicsDevice::GetBackBufferData(std::vector<Color>& /*data*/) {
		// Requer criar uma textura CPU-readable e chamar bgfx::requestScreenShot / bgfx::readTexture
		XNPP_CORE_ASSERT(false, "GraphicsDevice::GetBackBufferData ainda nao implementado.");
	}
}

//////////////////////////////////////////////////////////////////
// BASIC EFFECT                                                 //
//////////////////////////////////////////////////////////////////
namespace Xna {
	struct BasicEffect::State final : public Effect::Impl {
		~State() override = default;

		uint32_t m_dirtyFlags{ DirtyFlagsAll };

		Matrix m_world{ Matrix::Identity() };
		Matrix m_view{ Matrix::Identity() };
		Matrix m_projection{ Matrix::Identity() };
		Matrix m_worldView{ Matrix::Identity() };

		Vector3 m_diffuseColor{ Vector3::One() };
		Vector3 m_emissiveColor{ Vector3::Zero() };
		Vector3 m_specularColor{ Vector3::One() };
		float m_specularPower{ 16.0f };
		float m_alpha{ 1.0f };

		bool m_vertexColorEnabled{ false };
		bool m_textureEnabled{ false };
		Texture2D m_texture{};

		bool m_lightingEnabled{ false };
		bool m_preferPerPixelLighting{ false };
		Vector3 m_ambientLightColor{ Vector3::Zero() };
		DirectionalLight m_light0{};
		DirectionalLight m_light1{};
		DirectionalLight m_light2{};

		bool m_fogEnabled{ false };
		float m_fogStart{ 0.0f };
		float m_fogEnd{ 1.0f };
		Vector3 m_fogColor{ Vector3::Zero() };
	};

	void BasicEffect::BindOnApply() {
		if (!m_state) {
			return;
		}

		// weak_ptr evita referência circular entre m_state e a closure m_onApply
		std::weak_ptr<State> weakState = m_state;
		m_state->m_onApply = [weakState]() {
			if (auto state = weakState.lock()) {
				ApplyState(*state);
			}
			};
	}

	BasicEffect::BasicEffect(GraphicsDevice& graphicsDevice)
		: Effect(
			std::make_shared<State>(),
			graphicsDevice,
			GetPlatformShaderByte("engine/shaders", "vs_basic_effect"),
			GetPlatformShaderByte("engine/shaders", "fs_basic_effect")) {
		m_state = std::static_pointer_cast<State>(m_impl);

		m_state->m_light0.Enabled(true);
		m_state->m_light0.Direction(Vector3(0.0f, -1.0f, 0.0f));
		m_state->m_light0.DiffuseColor(Vector3::One());
		m_state->m_light0.SpecularColor(Vector3::Zero());

		BindOnApply();
	}

	BasicEffect::BasicEffect(std::shared_ptr<State> state) noexcept
		: Effect(state), m_state(std::move(state)) {}

	std::optional<BasicEffect> BasicEffect::TryCast(const Effect& effect) noexcept {
		auto& impl = effect.GetSharedImpl();
		if (auto state = std::dynamic_pointer_cast<State>(impl)) {
			return BasicEffect(std::move(state));
		}
		return std::nullopt;
	}

	// --- Matrizes (IEffectMatrices) ---
	const Matrix& BasicEffect::World() const noexcept { return m_state->m_world; }
	void BasicEffect::World(Matrix const& value) noexcept {
		m_state->m_world = value;
		m_state->m_dirtyFlags |= DirtyWorld | DirtyWorldViewProj | DirtyFog;
	}

	const Matrix& BasicEffect::View() const noexcept { return m_state->m_view; }
	void BasicEffect::View(Matrix const& value) noexcept {
		m_state->m_view = value;
		m_state->m_dirtyFlags |= DirtyWorldViewProj | DirtyEyePosition | DirtyFog;
	}

	const Matrix& BasicEffect::Projection() const noexcept { return m_state->m_projection; }
	void BasicEffect::Projection(Matrix const& value) noexcept {
		m_state->m_projection = value;
		m_state->m_dirtyFlags |= DirtyWorldViewProj;
	}

	// --- Material & Cor ---
	Vector3 BasicEffect::DiffuseColor() const noexcept { return m_state->m_diffuseColor; }
	void BasicEffect::DiffuseColor(Vector3 const& value) noexcept {
		m_state->m_diffuseColor = value;
		m_state->m_dirtyFlags |= DirtyMaterialColor;
	}

	Vector3 BasicEffect::EmissiveColor() const noexcept { return m_state->m_emissiveColor; }
	void BasicEffect::EmissiveColor(Vector3 const& value) noexcept {
		m_state->m_emissiveColor = value;
		m_state->m_dirtyFlags |= DirtyMaterialColor;
	}

	Vector3 BasicEffect::SpecularColor() const noexcept { return m_state->m_specularColor; }
	void BasicEffect::SpecularColor(Vector3 const& value) noexcept {
		m_state->m_specularColor = value;
		m_state->m_dirtyFlags |= DirtyMaterialColor;
	}

	float BasicEffect::SpecularPower() const noexcept { return m_state->m_specularPower; }
	void BasicEffect::SpecularPower(float value) noexcept {
		m_state->m_specularPower = value;
		m_state->m_dirtyFlags |= DirtyMaterialColor;
	}

	float BasicEffect::Alpha() const noexcept { return m_state->m_alpha; }
	void BasicEffect::Alpha(float value) noexcept {
		m_state->m_alpha = value;
		m_state->m_dirtyFlags |= DirtyMaterialColor;
	}

	bool BasicEffect::VertexColorEnabled() const noexcept { return m_state->m_vertexColorEnabled; }
	void BasicEffect::VertexColorEnabled(bool value) noexcept {
		m_state->m_vertexColorEnabled = value;
		m_state->m_dirtyFlags |= DirtyMaterialColor;
	}

	// --- Textura ---
	const Texture2D& BasicEffect::Texture() const noexcept { return m_state->m_texture; }
	void BasicEffect::Texture(Texture2D const& value) {
		m_state->m_texture = value;
		if (auto* param = m_state->m_parameters["s_texture"]) {
			const_cast<EffectParameter*>(param)->SetValue(value);
		}
	}

	bool BasicEffect::TextureEnabled() const noexcept { return m_state->m_textureEnabled; }
	void BasicEffect::TextureEnabled(bool value) noexcept {
		m_state->m_textureEnabled = value;
		m_state->m_dirtyFlags |= DirtyMaterialColor;
	}

	// --- Iluminação (IEffectLights) ---
	bool BasicEffect::LightingEnabled() const noexcept { return m_state->m_lightingEnabled; }
	void BasicEffect::LightingEnabled(bool value) noexcept {
		m_state->m_lightingEnabled = value;
		m_state->m_dirtyFlags |= DirtyMaterialColor | DirtyLights;
	}

	bool BasicEffect::PreferPerPixelLighting() const noexcept { return m_state->m_preferPerPixelLighting; }
	void BasicEffect::PreferPerPixelLighting(bool value) noexcept {
		m_state->m_preferPerPixelLighting = value;
	}

	Vector3 BasicEffect::AmbientLightColor() const noexcept { return m_state->m_ambientLightColor; }
	void BasicEffect::AmbientLightColor(Vector3 const& value) noexcept {
		m_state->m_ambientLightColor = value;
		m_state->m_dirtyFlags |= DirtyMaterialColor;
	}

	DirectionalLight& BasicEffect::DirectionalLight0() noexcept {
		m_state->m_dirtyFlags |= DirtyLights;
		return m_state->m_light0;
	}
	const DirectionalLight& BasicEffect::DirectionalLight0() const noexcept {
		return m_state->m_light0;
	}

	DirectionalLight& BasicEffect::DirectionalLight1() noexcept {
		m_state->m_dirtyFlags |= DirtyLights;
		return m_state->m_light1;
	}
	const DirectionalLight& BasicEffect::DirectionalLight1() const noexcept {
		return m_state->m_light1;
	}

	DirectionalLight& BasicEffect::DirectionalLight2() noexcept {
		m_state->m_dirtyFlags |= DirtyLights;
		return m_state->m_light2;
	}
	const DirectionalLight& BasicEffect::DirectionalLight2() const noexcept {
		return m_state->m_light2;
	}

	void BasicEffect::EnableDefaultLighting() {
		LightingEnabled(true);
		AmbientLightColor(Vector3(0.05333332f, 0.09882354f, 0.1819608f));

		// Key light (luz principal)
		m_state->m_light0.Enabled(true);
		m_state->m_light0.Direction(Vector3(-0.5265408f, -0.5735765f, -0.6275069f));
		m_state->m_light0.DiffuseColor(Vector3(1.0f, 0.9607844f, 0.8078432f));
		m_state->m_light0.SpecularColor(Vector3(1.0f, 0.9607844f, 0.8078432f));

		// Fill light (preenchimento)
		m_state->m_light1.Enabled(true);
		m_state->m_light1.Direction(Vector3(0.7198464f, 0.3420201f, 0.6040227f));
		m_state->m_light1.DiffuseColor(Vector3(0.9647059f, 0.7607844f, 0.4078432f));
		m_state->m_light1.SpecularColor(Vector3::Zero());

		// Back light (contra-luz)
		m_state->m_light2.Enabled(true);
		m_state->m_light2.Direction(Vector3(0.4545195f, -0.7660444f, 0.4545195f));
		m_state->m_light2.DiffuseColor(Vector3(0.3231373f, 0.3607844f, 0.3937255f));
		m_state->m_light2.SpecularColor(Vector3(0.3231373f, 0.3607844f, 0.3937255f));

		m_state->m_dirtyFlags |= DirtyLights;
	}

	// --- Neblina / Fog (IEffectFog) ---
	bool BasicEffect::FogEnabled() const noexcept { return m_state->m_fogEnabled; }
	void BasicEffect::FogEnabled(bool value) noexcept {
		if (m_state->m_fogEnabled != value) {
			m_state->m_fogEnabled = value;
			m_state->m_dirtyFlags |= DirtyFogEnable | DirtyFog;
		}
	}

	float BasicEffect::FogStart() const noexcept { return m_state->m_fogStart; }
	void BasicEffect::FogStart(float value) noexcept {
		m_state->m_fogStart = value;
		m_state->m_dirtyFlags |= DirtyFog;
	}

	float BasicEffect::FogEnd() const noexcept { return m_state->m_fogEnd; }
	void BasicEffect::FogEnd(float value) noexcept {
		m_state->m_fogEnd = value;
		m_state->m_dirtyFlags |= DirtyFog;
	}

	Vector3 BasicEffect::FogColor() const noexcept { return m_state->m_fogColor; }
	void BasicEffect::FogColor(Vector3 const& value) noexcept {
		m_state->m_fogColor = value;
		m_state->m_dirtyFlags |= DirtyFog;
	}

	void BasicEffect::OnApply() {
		if (m_state) {
			ApplyState(*m_state);
		}
	}

	void BasicEffect::ApplyState(State& state) {
		auto setParam = [&state](std::string_view name, auto const& val) {
			if (const auto* p = state.m_parameters[name]) {
				const_cast<EffectParameter*>(p)->SetValue(val);
			}
			};

		// 1. WorldViewProj
		if (state.m_dirtyFlags & DirtyWorldViewProj) {
			state.m_worldView = Matrix::Multiply(state.m_world, state.m_view);
			const Matrix worldViewProj = Matrix::Multiply(state.m_worldView, state.m_projection);
			setParam("u_worldViewProj", worldViewProj);
			state.m_dirtyFlags &= ~DirtyWorldViewProj;
		}

		// 2. World e WorldInverseTranspose (para normais)
		if (state.m_dirtyFlags & DirtyWorld) {
			const Matrix worldInverse = Matrix::Invert(state.m_world);
			const Matrix worldInverseTranspose = Matrix::Transpose(worldInverse);
			setParam("u_world", state.m_world);
			setParam("u_worldInverseTranspose", worldInverseTranspose);
			state.m_dirtyFlags &= ~DirtyWorld;
		}

		// 3. Posição da câmera no espaço do mundo (extraída da inversa da View)
		if (state.m_dirtyFlags & DirtyEyePosition) {
			const Matrix viewInverse = Matrix::Invert(state.m_view);
			setParam("u_eyePosition", Vector3(viewInverse.M41, viewInverse.M42, viewInverse.M43));
			state.m_dirtyFlags &= ~DirtyEyePosition;
		}

		// 4. Cores do Material e Flags de Estado (empacotadas em Vec4 para o bgfx)
		if (state.m_dirtyFlags & DirtyMaterialColor) {
			if (state.m_lightingEnabled) {
				setParam("u_diffuseColor", Vector4(
					state.m_diffuseColor.X * state.m_alpha,
					state.m_diffuseColor.Y * state.m_alpha,
					state.m_diffuseColor.Z * state.m_alpha,
					state.m_alpha));

				setParam("u_emissiveColor", Vector3(
					(state.m_emissiveColor.X + state.m_ambientLightColor.X * state.m_diffuseColor.X) * state.m_alpha,
					(state.m_emissiveColor.Y + state.m_ambientLightColor.Y * state.m_diffuseColor.Y) * state.m_alpha,
					(state.m_emissiveColor.Z + state.m_ambientLightColor.Z * state.m_diffuseColor.Z) * state.m_alpha));
			}
			else {
				setParam("u_diffuseColor", Vector4(
					(state.m_diffuseColor.X + state.m_emissiveColor.X) * state.m_alpha,
					(state.m_diffuseColor.Y + state.m_emissiveColor.Y) * state.m_alpha,
					(state.m_diffuseColor.Z + state.m_emissiveColor.Z) * state.m_alpha,
					state.m_alpha));
			}

			setParam("u_specularColor", Vector4(
				state.m_specularColor.X,
				state.m_specularColor.Y,
				state.m_specularColor.Z,
				state.m_specularPower));

			// Flags empacotadas em um único Vec4: (TextureEnabled, VertexColorEnabled, LightingEnabled, FogEnabled)
			setParam("u_shaderFlags", Vector4(
				state.m_textureEnabled ? 1.0f : 0.0f,
				state.m_vertexColorEnabled ? 1.0f : 0.0f,
				state.m_lightingEnabled ? 1.0f : 0.0f,
				state.m_fogEnabled ? 1.0f : 0.0f));

			state.m_dirtyFlags &= ~DirtyMaterialColor;
		}

		// 5. Luzes Direcionais
		if (state.m_dirtyFlags & DirtyLights) {
			auto uploadLight = [&](int idx, DirectionalLight const& light) {
				const std::string prefix = "u_dirLight" + std::to_string(idx);
				if (state.m_lightingEnabled && light.Enabled()) {
					setParam(prefix + "Direction", light.Direction());
					setParam(prefix + "DiffuseColor", light.DiffuseColor());
					setParam(prefix + "SpecularColor", light.SpecularColor());
				}
				else {
					setParam(prefix + "Direction", Vector3::Zero());
					setParam(prefix + "DiffuseColor", Vector3::Zero());
					setParam(prefix + "SpecularColor", Vector3::Zero());
				}
				};

			uploadLight(0, state.m_light0);
			uploadLight(1, state.m_light1);
			uploadLight(2, state.m_light2);
			state.m_dirtyFlags &= ~DirtyLights;
		}

		// 6. Neblina (Fog)
		if (state.m_dirtyFlags & (DirtyFog | DirtyFogEnable)) {
			if (state.m_fogEnabled) {
				const float range = (state.m_fogStart == state.m_fogEnd) ? 0.0001f : (state.m_fogStart - state.m_fogEnd);
				const float scale = 1.0f / range;
				// Vetor de projeção da distância da câmera (fórmula oficial do XNA BasicEffect)
				setParam("u_fogVector", Vector4(
					state.m_worldView.M13 * scale,
					state.m_worldView.M23 * scale,
					state.m_worldView.M33 * scale,
					(state.m_worldView.M43 + state.m_fogStart) * scale));
				setParam("u_fogColor", state.m_fogColor);
			}
			else {
				setParam("u_fogVector", Vector4::Zero());
			}

			state.m_dirtyFlags &= ~(DirtyFog | DirtyFogEnable);
		}
	}
}

//////////////////////////////////////////////////////////////////
// MODEL		                                                //
//////////////////////////////////////////////////////////////////
namespace Xna {
	// =========================================================================
	// MODEL BONE
	// =========================================================================
	const std::string& ModelBone::Name() const { return m_impl->m_name; }
	int32_t ModelBone::Index() const noexcept { return m_impl->m_index; }
	const Matrix& ModelBone::Transform() const noexcept { return m_impl->m_transform; }
	void ModelBone::Transform(Matrix const& value) noexcept { m_impl->m_transform = value; }

	ModelBone ModelBone::Parent() const noexcept {
		return ModelBone(m_impl->m_parent.lock());
	}

	const std::vector<ModelBone>& ModelBone::Children() const noexcept {
		return m_impl->m_children;
	}

	// =========================================================================
	// MODEL MESH PART
	// =========================================================================
	int32_t ModelMeshPart::VertexOffset() const noexcept { return m_impl->m_vertexOffset; }
	int32_t ModelMeshPart::NumVertices() const noexcept { return m_impl->m_numVertices; }
	int32_t ModelMeshPart::StartIndex() const noexcept { return m_impl->m_startIndex; }
	int32_t ModelMeshPart::PrimitiveCount() const noexcept { return m_impl->m_primitiveCount; }
	const VertexBuffer& ModelMeshPart::VertexBuffer() const noexcept { return m_impl->m_vertexBuffer; }
	const IndexBuffer& ModelMeshPart::IndexBuffer() const noexcept { return m_impl->m_indexBuffer; }
	Effect& ModelMeshPart::Effect() const noexcept { return m_impl->m_effect; }
	std::any& ModelMeshPart::Tag() noexcept { return m_impl->m_tag; }
	const std::any& ModelMeshPart::Tag() const noexcept { return m_impl->m_tag; }

	void ModelMeshPart::Effect(Xna::Effect const& effect) {
		m_impl->m_effect = effect;
	}

	// =========================================================================
	// MODEL MESH
	// =========================================================================
	void ModelMesh::Impl::RebuildEffectsList() {
		m_effects.clear();
		for (const auto& part : m_meshParts) {
			const auto& eff = part.Effect();
			if (!eff.GetImpl()) continue;

			const bool alreadyAdded = std::any_of(m_effects.begin(), m_effects.end(),
				[&](const Xna::Effect& existing) { return existing.GetImpl() == eff.GetImpl(); });

			if (!alreadyAdded) {
				m_effects.push_back(eff);
			}
		}
	}

	const std::string& ModelMesh::Name() const { return m_impl->m_name; }
	ModelBone ModelMesh::ParentBone() const noexcept { return m_impl->m_parentBone; }
	const BoundingSphere& ModelMesh::BoundingSphere() const noexcept { return m_impl->m_boundingSphere; }
	ModelMeshPartCollection& ModelMesh::MeshParts() const noexcept { return m_impl->m_meshParts; }
	ModelEffectCollection& ModelMesh::Effects() const noexcept { return m_impl->m_effects; }
	std::any& ModelMesh::Tag() noexcept { return m_impl->m_tag; }
	const std::any& ModelMesh::Tag() const noexcept { return m_impl->m_tag; }

	void ModelMesh::Draw() const {
		XNPP_CORE_ASSERT(m_impl && m_impl->m_graphicsDevice, "ModelMesh invalido.");
		auto& device = *m_impl->m_graphicsDevice;

		for (const auto& part : m_impl->m_meshParts) {
			if (part.PrimitiveCount() <= 0) continue;

			device.SetVertexBuffer(part.VertexBuffer());
			device.Indices(part.IndexBuffer());

			for (const auto& pass : part.Effect().CurrentTechnique().Passes()) {
				pass.Apply();
				device.DrawIndexedPrimitives(
					PrimitiveType::TriangleList,
					part.VertexOffset(),
					0,
					part.NumVertices(),
					part.StartIndex(),
					part.PrimitiveCount()
				);
			}
		}
	}

	// =========================================================================
	// MODEL
	// =========================================================================
	ModelBone Model::Root() const noexcept { return m_impl->m_root; }
	ModelBoneCollection& Model::Bones() const noexcept { return m_impl->m_bones; }
	ModelMeshCollection& Model::Meshes() const noexcept { return m_impl->m_meshes; }
	std::any& Model::Tag() noexcept { return m_impl->m_tag; }
	const std::any& Model::Tag() const noexcept { return m_impl->m_tag; }

	void Model::CopyAbsoluteBoneTransformsTo(std::span<Matrix> destinationBoneTransforms) const {
		const size_t count = m_impl->m_bones.size();
		XNPP_CORE_ASSERT(destinationBoneTransforms.size() >= count, "Span de destino menor que Bones().size().");

		for (size_t i = 0; i < count; ++i) {
			const auto& bone = m_impl->m_bones[i];
			const auto parent = bone.Parent();

			if (parent.IsValid()) {
				// No XNA, ossos são ordenados topologicamente (pai sempre possui índice menor que filho)
				destinationBoneTransforms[i] = Matrix::Multiply(
					bone.Transform(),
					destinationBoneTransforms[parent.Index()]
				);
			}
			else {
				destinationBoneTransforms[i] = bone.Transform();
			}
		}
	}

	void Model::CopyBoneTransformsFrom(std::span<const Matrix> sourceBoneTransforms) {
		const size_t count = m_impl->m_bones.size();
		XNPP_CORE_ASSERT(sourceBoneTransforms.size() >= count, "Span de origem menor que Bones().size().");

		for (size_t i = 0; i < count; ++i) {
			m_impl->m_bones[i].Transform(sourceBoneTransforms[i]);
		}
	}

	void Model::CopyBoneTransformsTo(std::span<Matrix> destinationBoneTransforms) const {
		const size_t count = m_impl->m_bones.size();
		XNPP_CORE_ASSERT(destinationBoneTransforms.size() >= count, "Span de destino menor que Bones().size().");

		for (size_t i = 0; i < count; ++i) {
			destinationBoneTransforms[i] = m_impl->m_bones[i].Transform();
		}
	}

	void Model::Draw(Matrix const& world, Matrix const& view, Matrix const& projection) const {
		XNPP_CORE_ASSERT(m_impl && m_impl->m_graphicsDevice, "Model invalido.");

		std::vector<Matrix> boneTransforms(m_impl->m_bones.size());
		CopyAbsoluteBoneTransformsTo(boneTransforms);

		for (const auto& mesh : m_impl->m_meshes) {
			const Matrix meshWorld = mesh.ParentBone().IsValid()
				? Matrix::Multiply(boneTransforms[mesh.ParentBone().Index()], world)
				: world;

			// Atualiza matrizes nos BasicEffects (ou IEffectMatrices) vinculados à malha
			for (const auto& effect : mesh.Effects()) {
				if (auto* pWvp = effect.Parameters()["u_worldViewProj"]) {
					const Matrix wvp = Matrix::Multiply(Matrix::Multiply(meshWorld, view), projection);
					const_cast<EffectParameter*>(pWvp)->SetValue(wvp);
				}
				if (auto* pWorld = effect.Parameters()["u_world"]) {
					const_cast<EffectParameter*>(pWorld)->SetValue(meshWorld);
				}
				if (auto* pWit = effect.Parameters()["u_worldInverseTranspose"]) {
					const Matrix wit = Matrix::Transpose(Matrix::Invert(meshWorld));
					const_cast<EffectParameter*>(pWit)->SetValue(wit);
				}
			}

			mesh.Draw();
		}
	}
}

//////////////////////////////////////////////////////////////////
// EFFECT MATERIAL (BILLBOARD EFFECT)                           //
//////////////////////////////////////////////////////////////////
namespace Xna {
	struct EffectMaterial::State final : public Effect::Impl {
		std::string m_effectName;
		Texture2D m_texture{};
		float m_billboardWidth{ 1.0f };
		float m_billboardHeight{ 1.0f };
		float m_windAmount{ 0.0f };
		bool m_dirty{ true };
	};

	void EffectMaterial::BindOnApply() {
		if (!m_state) return;

		std::weak_ptr<State> weakState = m_state;
		m_state->m_onApply = [weakState]() {
			if (auto state = weakState.lock()) {
				ApplyState(*state);
			}
			};
	}

	EffectMaterial::EffectMaterial(
		GraphicsDevice& graphicsDevice,
		std::string effectName,
		std::span<const uint8_t> vsCode,
		std::span<const uint8_t> fsCode)
		: Effect(std::make_shared<State>(), graphicsDevice, vsCode, fsCode) {
		m_state = std::static_pointer_cast<State>(m_impl);
		m_state->m_effectName = std::move(effectName);
		BindOnApply();
	}

	EffectMaterial::EffectMaterial(GraphicsDevice& graphicsDevice, std::string effectName)
		: Effect(std::make_shared<State>()) {
		m_state = std::static_pointer_cast<State>(m_impl);
		m_state->m_graphicsDevice = &graphicsDevice;
		m_state->m_effectName = std::move(effectName);
		BindOnApply();
	}

	EffectMaterial::EffectMaterial(std::shared_ptr<State> state) noexcept
		: Effect(state), m_state(std::move(state)) {}

	std::optional<EffectMaterial> EffectMaterial::TryCast(const Effect& effect) noexcept {
		auto& impl = effect.GetSharedImpl();
		if (auto state = std::dynamic_pointer_cast<State>(impl)) {
			return EffectMaterial(std::move(state));
		}
		return std::nullopt;
	}

	const std::string& EffectMaterial::EffectName() const noexcept { return m_state->m_effectName; }

	const Texture2D& EffectMaterial::Texture() const noexcept { return m_state->m_texture; }
	void EffectMaterial::Texture(Texture2D const& value) {
		m_state->m_texture = value;
		if (const auto* param = m_state->m_parameters["s_texture"]) {
			const_cast<EffectParameter*>(param)->SetValue(value);
		}
	}

	float EffectMaterial::BillboardWidth() const noexcept { return m_state->m_billboardWidth; }
	void EffectMaterial::BillboardWidth(float value) noexcept {
		m_state->m_billboardWidth = value;
		m_state->m_dirty = true;
	}

	float EffectMaterial::BillboardHeight() const noexcept { return m_state->m_billboardHeight; }
	void EffectMaterial::BillboardHeight(float value) noexcept {
		m_state->m_billboardHeight = value;
		m_state->m_dirty = true;
	}

	float EffectMaterial::WindAmount() const noexcept { return m_state->m_windAmount; }
	void EffectMaterial::WindAmount(float value) noexcept {
		m_state->m_windAmount = value;
		m_state->m_dirty = true;
	}

	void EffectMaterial::ApplyState(State& state) {
		if (!state.m_dirty) return;

		auto setParam = [&state](std::string_view name, auto const& val) {
			if (const auto* p = state.m_parameters[name]) {
				const_cast<EffectParameter*>(p)->SetValue(val);
			}
			};

		// No bgfx, cada float é empacotado em Vec4[0] automaticamente por EffectParameter::SetValue(float)
		setParam("u_billboardParams", Vector4(state.m_billboardWidth, state.m_billboardHeight, state.m_windAmount, 0.0f));
		if (!state.m_texture.IsDisposed()) {
			setParam("s_texture", state.m_texture);
		}

		state.m_dirty = false;
	}
}

//////////////////////////////////////////////////////////////////
// SKINNED EFFECT                                               //
//////////////////////////////////////////////////////////////////
namespace Xna {
	struct SkinnedEffect::State final : public Effect::Impl {
		~State() override = default;

		uint32_t m_dirtyFlags{ DirtyFlagsAll };

		int32_t m_weightsPerVertex{ 4 };
		std::array<Matrix, MaxBones> m_bones{};

		Matrix m_world{ Matrix::Identity() };
		Matrix m_view{ Matrix::Identity() };
		Matrix m_projection{ Matrix::Identity() };
		Matrix m_worldView{ Matrix::Identity() };

		Vector3 m_diffuseColor{ Vector3::One() };
		Vector3 m_emissiveColor{ Vector3::Zero() };
		Vector3 m_specularColor{ Vector3::One() };
		float m_specularPower{ 16.0f };
		float m_alpha{ 1.0f };

		Texture2D m_texture{};

		Vector3 m_ambientLightColor{ Vector3::Zero() };
		DirectionalLight m_light0{};
		DirectionalLight m_light1{};
		DirectionalLight m_light2{};

		bool m_fogEnabled{ false };
		float m_fogStart{ 0.0f };
		float m_fogEnd{ 1.0f };
		Vector3 m_fogColor{ Vector3::Zero() };
	};

	void SkinnedEffect::BindOnApply() {
		if (!m_state) {
			return;
		}

		// weak_ptr evita referência circular entre m_state e a closure m_onApply
		std::weak_ptr<State> weakState = m_state;
		m_state->m_onApply = [weakState]() {
			if (auto state = weakState.lock()) {
				ApplyState(*state);
			}
			};
	}

	SkinnedEffect::SkinnedEffect(GraphicsDevice& graphicsDevice)
		: Effect(
			std::make_shared<State>(),
			graphicsDevice,
			GetPlatformShaderByte("engine/shaders", "vs_skinned"),
			GetPlatformShaderByte("engine/shaders", "fs_skinned")) {
		m_state = std::static_pointer_cast<State>(m_impl);
		m_state->m_bones.fill(Matrix::Identity());

		m_state->m_light0.Enabled(true);
		m_state->m_light0.Direction(Vector3(0.0f, -1.0f, 0.0f));
		m_state->m_light0.DiffuseColor(Vector3::One());
		m_state->m_light0.SpecularColor(Vector3::Zero());

		BindOnApply();
	}

	SkinnedEffect::SkinnedEffect(std::shared_ptr<State> state) noexcept
		: Effect(state), m_state(std::move(state)) {}

	std::optional<SkinnedEffect> SkinnedEffect::TryCast(const Effect& effect) noexcept {
		auto& impl = effect.GetSharedImpl();
		if (auto state = std::dynamic_pointer_cast<State>(impl)) {
			return SkinnedEffect(std::move(state));
		}
		return std::nullopt;
	}

	// --- Ossos ---
	int32_t SkinnedEffect::WeightsPerVertex() const noexcept { return m_state->m_weightsPerVertex; }
	void SkinnedEffect::WeightsPerVertex(int32_t value) noexcept {
		m_state->m_weightsPerVertex = std::clamp(value, 1, 4);
	}

	void SkinnedEffect::SetBoneTransforms(std::span<const Matrix> boneTransforms) {
		XNPP_CORE_ASSERT(boneTransforms.size() <= MaxBones, "boneTransforms exceeds SkinnedEffect::MaxBones (72).");
		const size_t count = std::min(boneTransforms.size(), static_cast<size_t>(MaxBones));
		std::copy_n(boneTransforms.begin(), count, m_state->m_bones.begin());
		m_state->m_dirtyFlags |= DirtyBones;
	}

	std::vector<Matrix> SkinnedEffect::GetBoneTransforms(size_t count) const {
		XNPP_CORE_ASSERT(count <= MaxBones, "count exceeds SkinnedEffect::MaxBones (72).");

		return std::vector<Matrix>(m_state->m_bones.begin(), m_state->m_bones.begin() + count);
	}

	// --- Matrizes (IEffectMatrices) ---
	const Matrix& SkinnedEffect::World() const noexcept { return m_state->m_world; }
	void SkinnedEffect::World(Matrix const& value) noexcept {
		m_state->m_world = value;
		m_state->m_dirtyFlags |= DirtyWorld | DirtyWorldViewProj;
	}

	const Matrix& SkinnedEffect::View() const noexcept { return m_state->m_view; }
	void SkinnedEffect::View(Matrix const& value) noexcept {
		m_state->m_view = value;
		m_state->m_dirtyFlags |= DirtyWorldViewProj;
	}

	const Matrix& SkinnedEffect::Projection() const noexcept { return m_state->m_projection; }
	void SkinnedEffect::Projection(Matrix const& value) noexcept {
		m_state->m_projection = value;
		m_state->m_dirtyFlags |= DirtyWorldViewProj;
	}

	// --- Material & Cor ---
	Vector3 SkinnedEffect::DiffuseColor() const noexcept { return m_state->m_diffuseColor; }
	void SkinnedEffect::DiffuseColor(Vector3 const& value) noexcept {
		m_state->m_diffuseColor = value;
		m_state->m_dirtyFlags |= DirtyMaterialColor;
	}

	Vector3 SkinnedEffect::EmissiveColor() const noexcept { return m_state->m_emissiveColor; }
	void SkinnedEffect::EmissiveColor(Vector3 const& value) noexcept {
		m_state->m_emissiveColor = value;
		m_state->m_dirtyFlags |= DirtyMaterialColor;
	}

	Vector3 SkinnedEffect::SpecularColor() const noexcept { return m_state->m_specularColor; }
	void SkinnedEffect::SpecularColor(Vector3 const& value) noexcept {
		m_state->m_specularColor = value;
		m_state->m_dirtyFlags |= DirtyMaterialColor;
	}

	float SkinnedEffect::SpecularPower() const noexcept { return m_state->m_specularPower; }
	void SkinnedEffect::SpecularPower(float value) noexcept {
		m_state->m_specularPower = value;
		m_state->m_dirtyFlags |= DirtyMaterialColor;
	}

	float SkinnedEffect::Alpha() const noexcept { return m_state->m_alpha; }
	void SkinnedEffect::Alpha(float value) noexcept {
		m_state->m_alpha = value;
		m_state->m_dirtyFlags |= DirtyMaterialColor;
	}

	// --- Textura ---
	const Texture2D& SkinnedEffect::Texture() const noexcept { return m_state->m_texture; }
	void SkinnedEffect::Texture(Texture2D const& value) {
		m_state->m_texture = value;
		if (auto* param = m_state->m_parameters["s_texColor"]) {
			const_cast<EffectParameter*>(param)->SetValue(value);
		}
		m_state->m_dirtyFlags |= DirtyMaterialColor;
	}

	// --- Iluminação (IEffectLights) ---
	Vector3 SkinnedEffect::AmbientLightColor() const noexcept { return m_state->m_ambientLightColor; }
	void SkinnedEffect::AmbientLightColor(Vector3 const& value) noexcept {
		m_state->m_ambientLightColor = value;
		m_state->m_dirtyFlags |= DirtyMaterialColor;
	}

	DirectionalLight& SkinnedEffect::DirectionalLight0() noexcept {
		m_state->m_dirtyFlags |= DirtyLights;
		return m_state->m_light0;
	}
	const DirectionalLight& SkinnedEffect::DirectionalLight0() const noexcept {
		return m_state->m_light0;
	}

	DirectionalLight& SkinnedEffect::DirectionalLight1() noexcept {
		m_state->m_dirtyFlags |= DirtyLights;
		return m_state->m_light1;
	}
	const DirectionalLight& SkinnedEffect::DirectionalLight1() const noexcept {
		return m_state->m_light1;
	}

	DirectionalLight& SkinnedEffect::DirectionalLight2() noexcept {
		m_state->m_dirtyFlags |= DirtyLights;
		return m_state->m_light2;
	}
	const DirectionalLight& SkinnedEffect::DirectionalLight2() const noexcept {
		return m_state->m_light2;
	}

	void SkinnedEffect::EnableDefaultLighting() {
		AmbientLightColor(Vector3(0.05333332f, 0.09882354f, 0.1819608f));

		m_state->m_light0.Enabled(true);
		m_state->m_light0.Direction(Vector3(-0.5265408f, -0.5735765f, -0.6275069f));
		m_state->m_light0.DiffuseColor(Vector3(1.0f, 0.9607844f, 0.8078432f));
		m_state->m_light0.SpecularColor(Vector3(1.0f, 0.9607844f, 0.8078432f));

		m_state->m_light1.Enabled(true);
		m_state->m_light1.Direction(Vector3(0.7198464f, 0.3420201f, 0.6040227f));
		m_state->m_light1.DiffuseColor(Vector3(0.9647059f, 0.7607844f, 0.4078432f));
		m_state->m_light1.SpecularColor(Vector3::Zero());

		m_state->m_light2.Enabled(true);
		m_state->m_light2.Direction(Vector3(0.4545195f, -0.7660444f, 0.4545195f));
		m_state->m_light2.DiffuseColor(Vector3(0.3231373f, 0.3607844f, 0.3937255f));
		m_state->m_light2.SpecularColor(Vector3(0.3231373f, 0.3607844f, 0.3937255f));

		m_state->m_dirtyFlags |= DirtyLights;
	}

	// --- Fog (IEffectFog) ---
	bool SkinnedEffect::FogEnabled() const noexcept { return m_state->m_fogEnabled; }
	void SkinnedEffect::FogEnabled(bool value) noexcept {
		if (m_state->m_fogEnabled != value) {
			m_state->m_fogEnabled = value;
			m_state->m_dirtyFlags |= DirtyFogEnable;
		}
	}

	float SkinnedEffect::FogStart() const noexcept { return m_state->m_fogStart; }
	void SkinnedEffect::FogStart(float value) noexcept {
		if (m_state->m_fogStart != value) {
			m_state->m_fogStart = value;
			m_state->m_dirtyFlags |= DirtyFog;
		}
	}

	float SkinnedEffect::FogEnd() const noexcept { return m_state->m_fogEnd; }
	void SkinnedEffect::FogEnd(float value) noexcept {
		if (m_state->m_fogEnd != value) {
			m_state->m_fogEnd = value;
			m_state->m_dirtyFlags |= DirtyFog;
		}
	}

	Vector3 SkinnedEffect::FogColor() const noexcept { return m_state->m_fogColor; }
	void SkinnedEffect::FogColor(Vector3 const& value) noexcept {
		m_state->m_fogColor = value;
		m_state->m_dirtyFlags |= DirtyFog;
	}

	void SkinnedEffect::OnApply() {
		if (m_state) {
			ApplyState(*m_state);
		}
	}

	void SkinnedEffect::ApplyState(State& state) {
		auto setParam = [&state](std::string_view name, auto const& val) {
			if (const auto* p = state.m_parameters[name]) {
				const_cast<EffectParameter*>(p)->SetValue(val);
			}
			};

		// 1. WorldViewProj + u_eyePos + invalidação do Fog
		if (state.m_dirtyFlags & DirtyWorldViewProj) {
			state.m_worldView = Matrix::Multiply(state.m_world, state.m_view);
			const Matrix worldViewProj = Matrix::Multiply(state.m_worldView, state.m_projection);
			setParam("u_worldViewProj", worldViewProj);

			const Matrix invView = Matrix::Invert(state.m_view);
			setParam("u_eyePos", Vector4(invView.M41, invView.M42, invView.M43, 0.0f));

			// Como u_fogVector depende de m_worldView, recalcula sempre que World/View mudar
			state.m_dirtyFlags |= DirtyFog;
			state.m_dirtyFlags &= ~DirtyWorldViewProj;
		}

		// 2. World
		if (state.m_dirtyFlags & DirtyWorld) {
			setParam("u_world", state.m_world);
			state.m_dirtyFlags &= ~DirtyWorld;
		}

		// 3. Ossos (array de 72 matrizes no vs_skinned.sc)
		if (state.m_dirtyFlags & DirtyBones) {
			setParam("u_bones", std::span<const Matrix>(state.m_bones));
			state.m_dirtyFlags &= ~DirtyBones;
		}

		// 4. Material, specular e flags
		if (state.m_dirtyFlags & DirtyMaterialColor) {
			setParam("u_diffuseColor", Vector4(
				state.m_diffuseColor.X * state.m_alpha,
				state.m_diffuseColor.Y * state.m_alpha,
				state.m_diffuseColor.Z * state.m_alpha,
				state.m_alpha));

			setParam("u_emissiveColor", Vector4(
				state.m_emissiveColor.X * state.m_alpha,
				state.m_emissiveColor.Y * state.m_alpha,
				state.m_emissiveColor.Z * state.m_alpha,
				0.0f));

			setParam("u_specularColor", Vector4(
				state.m_specularColor.X,
				state.m_specularColor.Y,
				state.m_specularColor.Z,
				state.m_specularPower));

			setParam("u_ambientColor", Vector4(
				state.m_ambientLightColor.X,
				state.m_ambientLightColor.Y,
				state.m_ambientLightColor.Z,
				0.0f));

			setParam("u_flags", Vector4(
				!state.m_texture.IsDisposed() ? 1.0f : 0.0f,
				static_cast<float>(state.m_weightsPerVertex),
				0.0f,
				0.0f));

			state.m_dirtyFlags &= ~DirtyMaterialColor;
		}

		// 5. 3 luzes direcionais (alinhado com u_lightDir0..2, u_lightDiffuse0..2, u_lightSpecular0..2)
		if (state.m_dirtyFlags & DirtyLights) {
			auto setLight = [&setParam](
				std::string_view dirName,
				std::string_view diffName,
				std::string_view specName,
				const DirectionalLight& light) {
					if (light.Enabled()) {
						const auto dir = light.Direction();
						const auto diff = light.DiffuseColor();
						const auto spec = light.SpecularColor();
						setParam(dirName, Vector4(dir.X, dir.Y, dir.Z, 0.0f));
						setParam(diffName, Vector4(diff.X, diff.Y, diff.Z, 0.0f));
						setParam(specName, Vector4(spec.X, spec.Y, spec.Z, 0.0f));
					}
					else {
						setParam(dirName, Vector4::Zero());
						setParam(diffName, Vector4::Zero());
						setParam(specName, Vector4::Zero());
					}
				};

			setLight("u_lightDir0", "u_lightDiffuse0", "u_lightSpecular0", state.m_light0);
			setLight("u_lightDir1", "u_lightDiffuse1", "u_lightSpecular1", state.m_light1);
			setLight("u_lightDir2", "u_lightDiffuse2", "u_lightSpecular2", state.m_light2);

			state.m_dirtyFlags &= ~DirtyLights;
		}

		// 6. Fog linear (padrão XNA 4.0)
		if (state.m_dirtyFlags & (DirtyFog | DirtyFogEnable)) {
			setParam("u_fogColor", Vector4(
				state.m_fogColor.X,
				state.m_fogColor.Y,
				state.m_fogColor.Z,
				0.0f));

			if (!state.m_fogEnabled) {
				setParam("u_fogVector", Vector4::Zero());
			}
			else if (state.m_fogStart == state.m_fogEnd) {
				setParam("u_fogVector", Vector4(0.0f, 0.0f, 0.0f, 1.0f));
			}
			else {
				const float scale = 1.0f / (state.m_fogStart - state.m_fogEnd);
				const Matrix& wv = state.m_worldView;
				setParam("u_fogVector", Vector4(
					wv.M13 * scale,
					wv.M23 * scale,
					wv.M33 * scale,
					(wv.M43 + state.m_fogStart) * scale));
			}

			state.m_dirtyFlags &= ~(DirtyFog | DirtyFogEnable);
		}
	}
}

//////////////////////////////////////////////////////////////////
// MODEL ANIMATION                                              //
//////////////////////////////////////////////////////////////////
namespace Xna {
	namespace {
		Matrix InterpolateTransform(Matrix const& a, Matrix const& b, float amount) {
			Vector3 scaleA, scaleB;
			Quaternion rotA, rotB;
			Vector3 transA, transB;

			if (!a.Decompose(scaleA, rotA, transA) || !b.Decompose(scaleB, rotB, transB)) {
				return (amount < 0.5f) ? a : b;
			}

			const Vector3 scale = Vector3::Lerp(scaleA, scaleB, amount);
			const Quaternion rot = Quaternion::Slerp(rotA, rotB, amount);
			const Vector3 trans = Vector3::Lerp(transA, transB, amount);

			return Matrix::CreateScale(scale)
				* Matrix::CreateFromQuaternion(rot)
				* Matrix::CreateTranslation(trans);
		}
	}

	AnimationPlayer::AnimationPlayer(const SkinningData& skinningData)
		: m_skinningDataValue(skinningData) {
		const size_t boneCount = skinningData.BindPose.size();
		
		XNPP_CORE_ASSERT(boneCount > 0, "SkinningData has no bones.");

		m_boneKeyframes.resize(boneCount);
		m_boneCursors.assign(boneCount, 0);
		m_boneTransforms.assign(boneCount, Matrix::Identity());
		m_worldTransforms.assign(boneCount, Matrix::Identity());
		m_skinTransforms.assign(boneCount, Matrix::Identity());
	}

	void AnimationPlayer::StartClip(const AnimationClip& clip) {
		m_currentClipValue = &clip;
		m_currentTimeTicks = 0;

		const size_t boneCount = m_skinningDataValue.BindPose.size();
		m_boneTransforms = m_skinningDataValue.BindPose;
		std::fill(m_boneCursors.begin(), m_boneCursors.end(), 0);

		for (auto& list : m_boneKeyframes) {
			list.clear();
		}

		for (size_t i = 0; i < clip.Keyframes.size(); ++i) {
			const int32_t bone = clip.Keyframes[i].Bone;
			if (bone >= 0 && static_cast<size_t>(bone) < boneCount) {
				m_boneKeyframes[bone].push_back(i);
			}
		}

		size_t mappedBones = 0;
		size_t mappedKeys = 0;
		for (const auto& list : m_boneKeyframes) {
			if (!list.empty()) {
				++mappedBones;
				mappedKeys += list.size();
			}
		}
	}

	void AnimationPlayer::Update(int64_t timeTicks, bool relativeToCurrentTime, Matrix const& rootTransform) {
		UpdateBoneTransforms(timeTicks, relativeToCurrentTime);
		UpdateWorldTransforms(rootTransform);
		UpdateSkinTransforms();
	}

	void AnimationPlayer::UpdateBoneTransforms(int64_t timeTicks, bool relativeToCurrentTime) {
		XNPP_CORE_ASSERT(m_currentClipValue, "AnimationPlayer::StartClip must be called before Update.");

		const int64_t duration = m_currentClipValue->DurationTicks;
		if (relativeToCurrentTime) {
			timeTicks += m_currentTimeTicks;
			if (duration > 0) {
				while (timeTicks >= duration) {
					timeTicks -= duration;
				}
			}
		}

		XNPP_CORE_ASSERT(timeTicks >= 0 && timeTicks < duration, "Animation time is out of range.");

		// Se o tempo voltou (loop ou seek), reinicia os cursores
		if (timeTicks < m_currentTimeTicks) {
			std::fill(m_boneCursors.begin(), m_boneCursors.end(), 0);
			m_boneTransforms = m_skinningDataValue.BindPose;
		}

		m_currentTimeTicks = timeTicks;

		const auto& keyframes = m_currentClipValue->Keyframes;
		const size_t boneCount = m_boneTransforms.size();

		for (size_t bone = 0; bone < boneCount; ++bone) {
			const auto& indices = m_boneKeyframes[bone];
			if (indices.empty()) {
				continue;
			}

			size_t& cursor = m_boneCursors[bone];
			while (cursor + 1 < indices.size() && keyframes[indices[cursor + 1]].TimeTicks <= m_currentTimeTicks) {
				++cursor;
			}

			const Keyframe& prev = keyframes[indices[cursor]];

			if (!m_interpolationEnabled || cursor + 1 >= indices.size()) {
				m_boneTransforms[bone] = prev.Transform;
				continue;
			}

			const Keyframe& next = keyframes[indices[cursor + 1]];
			const int64_t span = next.TimeTicks - prev.TimeTicks;

			if (span <= 0) {
				m_boneTransforms[bone] = prev.Transform;
				continue;
			}

			const float amount = std::clamp(
				static_cast<float>(m_currentTimeTicks - prev.TimeTicks) / static_cast<float>(span),
				0.0f,
				1.0f);

			m_boneTransforms[bone] = InterpolateTransform(prev.Transform, next.Transform, amount);
		}
	}

	void AnimationPlayer::UpdateWorldTransforms(Matrix const& rootTransform) {
		const auto& hierarchy = m_skinningDataValue.SkeletonHierarchy;
		const size_t boneCount = m_boneTransforms.size();

		if (boneCount == 0) {
			return;
		}

		m_worldTransforms[0] = Matrix::Multiply(m_boneTransforms[0], rootTransform);

		for (size_t i = 1; i < boneCount; ++i) {
			const int32_t parentBone = hierarchy[i];
			if (parentBone >= 0 && static_cast<size_t>(parentBone) < boneCount) {
				m_worldTransforms[i] = Matrix::Multiply(m_boneTransforms[i], m_worldTransforms[parentBone]);
			}
			else {
				m_worldTransforms[i] = Matrix::Multiply(m_boneTransforms[i], rootTransform);
			}
		}
	}

	void AnimationPlayer::UpdateSkinTransforms() {
		const auto& inverseBindPose = m_skinningDataValue.InverseBindPose;
		const size_t boneCount = m_skinTransforms.size();

		for (size_t i = 0; i < boneCount; ++i) {
			m_skinTransforms[i] = Matrix::Multiply(inverseBindPose[i], m_worldTransforms[i]);
		}
	}
}