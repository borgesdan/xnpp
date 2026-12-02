#include "Impls.hpp"
#include "BgfxGraphics.hpp"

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
		m_impl->m_graphicsDevice = &device;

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

    void IndexBuffer::Bind() const {
        m_impl->Bind();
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

    void VertexBuffer::Bind(uint8_t stream) const {
        m_impl->Bind(stream);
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