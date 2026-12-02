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

    void BgfxVertexBufferImpl::Init() {
        const size_t totalBytes = m_vertexCount * m_vertexDeclaration.VertexStride;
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
}