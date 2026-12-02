#include <Xna/Framework/Graphics/Graphics.hpp>

//////////////////////////////////////////////////////////////////
// INDEX BUFFER													//
//////////////////////////////////////////////////////////////////
namespace Xna {
    struct IndexBuffer::Impl {
        virtual ~Impl() = default;
        virtual void Init() {}
        virtual void Bind() const {}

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
        GraphicsDevice* m_graphicsDevice = nullptr;
    };
}

//////////////////////////////////////////////////////////////////
// VERTEX BUFFER												//
//////////////////////////////////////////////////////////////////
namespace Xna {
    struct VertexBuffer::Impl {
        virtual ~Impl() = default;
        virtual void Init() {}
        virtual void Bind(uint8_t stream) const {}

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

        AdapterDescription m_description;
        DisplayModeCollection m_supportedDisplayModes;
    };
}