#ifndef XNA_CONTENTPIPELINE_GRAPHICS_MIPMAPCHAINCOLLECTION
#define XNA_CONTENTPIPELINE_GRAPHICS_MIPMAPCHAINCOLLECTION

#include <Xna/CSharp/Collection.hpp>
#include "MipmapChain.hpp"
#include <memory>
#include <optional>
#include <cstddef>
#include <Xna/Macros/Api.hpp>

namespace Xna {
	class MipmapChainCollection : public Collection<MipmapChain> {
    public:
        XNPP_API MipmapChainCollection(size_t initialSize, bool fixedSize);       

        MipmapChainCollection() : Collection<MipmapChain>(), fixedSize{ false } { }

    protected:
        XNPP_API void ClearItems() override;
        XNPP_API void InsertItem(size_t index, MipmapChain const& item) override;
        XNPP_API void RemoveItem(size_t index) override;
        XNPP_API void SetItem(size_t index, MipmapChain const& item) override;

    private:
        bool fixedSize{false};
	};
}

#endif