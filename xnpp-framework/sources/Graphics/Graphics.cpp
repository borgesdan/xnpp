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
    Texture2D::Texture2D(GraphicsDevice& /*device*/, size_t width, size_t height, bool mipMap, SurfaceFormat format, Xna::BufferUsage usage) {
        auto bgfxImpl = std::make_shared<BgfxTexture2DImpl>();
        bgfxImpl->m_width = width;
        bgfxImpl->m_height = height;
        bgfxImpl->m_mipMap = mipMap;
        bgfxImpl->m_format = format;
        bgfxImpl->m_usage = usage;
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

    // Pendentes (podem usar stb_image / stb_image_write posteriormente)
    void Texture2D::SaveAsJpeg(Stream& /*stream*/, size_t /*width*/, size_t /*height*/) {
        XNPP_CORE_ASSERT(false, "Texture2D::SaveAsJpeg ainda nao implementado.");
    }

    void Texture2D::SaveAsPng(Stream& /*stream*/, size_t /*width*/, size_t /*height*/) {
        XNPP_CORE_ASSERT(false, "Texture2D::SaveAsPng ainda nao implementado.");
    }

    Texture2D Texture2D::FromStream(GraphicsDevice* /*device*/, Stream& /*stream*/, size_t /*width*/, size_t /*height*/, bool /*zoom*/) {
        XNPP_CORE_ASSERT(false, "Texture2D::FromStream ainda nao implementado.");
        return Texture2D{};
    }
}