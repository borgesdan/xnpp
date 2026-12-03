#include "../pch.hpp"
#include "BgfxGraphics.hpp"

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

    void BgfxIndexBufferImpl::Bind() const {
        if (m_isDynamic) {
            auto handle = std::get<bgfx::DynamicIndexBufferHandle>(m_handle);
            assert(bgfx::isValid(handle));
            bgfx::setIndexBuffer(handle);
        }
        else {
            auto handle = std::get<bgfx::IndexBufferHandle>(m_handle);
            assert(bgfx::isValid(handle) && "IndexBuffer estatico usado antes de SetData()!");
            bgfx::setIndexBuffer(handle);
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

    void BgfxVertexBufferImpl::Bind(uint8_t stream) const {
        if (m_isDynamic) {
            auto handle = std::get<bgfx::DynamicVertexBufferHandle>(m_handle);
            XNPP_CORE_ASSERT(bgfx::isValid(handle), "Handle do VertexBuffer dinamico e invalido.");
            bgfx::setVertexBuffer(stream, handle);
        }
        else {
            auto handle = std::get<bgfx::VertexBufferHandle>(m_handle);
            XNPP_CORE_ASSERT(bgfx::isValid(handle), "Handle do VertexBuffer estatico e invalido.");
            bgfx::setVertexBuffer(stream, handle);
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

    namespace {
        bgfx::Attrib::Enum ToBgfxAttrib(VertexElementUsage usage, uint32_t usageIndex) {
            switch (usage) {
            case VertexElementUsage::Position:
                return bgfx::Attrib::Position;

            case VertexElementUsage::Normal:
                return bgfx::Attrib::Normal;

            case VertexElementUsage::Tangent:
                return bgfx::Attrib::Tangent;

            case VertexElementUsage::Binormal:
                return bgfx::Attrib::Bitangent;

            case VertexElementUsage::BlendIndices:
                return bgfx::Attrib::Indices;

            case VertexElementUsage::BlendWeight:
                return bgfx::Attrib::Weight;

            case VertexElementUsage::Color:
                XNPP_CORE_ASSERT(usageIndex < 4, "bgfx suporta no maximo 4 atributos Color (0..3).");
                return static_cast<bgfx::Attrib::Enum>(bgfx::Attrib::Color0 + usageIndex);

            case VertexElementUsage::TextureCoordinate:
                XNPP_CORE_ASSERT(usageIndex < 8, "bgfx suporta no maximo 8 atributos TexCoord (0..7).");
                return static_cast<bgfx::Attrib::Enum>(bgfx::Attrib::TexCoord0 + usageIndex);

            default:
                XNPP_CORE_ASSERT(false, "VertexElementUsage nao suportado pelo backend bgfx.");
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

    namespace {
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
    }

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
    namespace {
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
    }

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
    namespace {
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
    }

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
    namespace {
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
    }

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