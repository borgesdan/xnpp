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