#pragma once

#include <Xna/CSharp/Collection.hpp>
#include "MipmapChain.hpp"
#include <memory>
#include <optional>
#include <cstddef>
#include <Xna/Macros/Api.hpp>

namespace Xna {
	class XNPP_API MipmapChainCollection : public Collection<MipmapChain> {
	public:
		MipmapChainCollection(size_t initialSize, bool fixedSize);

		MipmapChainCollection() : Collection<MipmapChain>(), fixedSize{ false } { }

		~MipmapChainCollection() override = default;

	protected:
		void ClearItems() override;
		void InsertItem(size_t index, MipmapChain const& item) override;
		void RemoveItem(size_t index) override;
		void SetItem(size_t index, MipmapChain const& item) override;

	private:
		bool fixedSize{ false };
	};
}
