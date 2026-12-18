#pragma once

#include "MipmapChainCollection.hpp"
#include <memory>

namespace Xna {
	struct TextureContent {
		virtual ~TextureContent() = default;

		MipmapChainCollection& Faces() const { return impl->faces; }

		TextureContent(std::nullptr_t) { impl = nullptr; }
		bool operator==(TextureContent const& other) const noexcept { return impl == other.impl; }
		bool operator==(std::nullptr_t) const noexcept { return impl == nullptr; }
		explicit operator bool() const noexcept { return impl != nullptr; }

	protected:
		TextureContent(MipmapChainCollection const& faces) {
			impl = std::make_shared<Implementation>();
			impl->faces = faces;
		}
	
	private:
		struct Implementation {
			MipmapChainCollection faces{ };
		};
		
		std::shared_ptr<Implementation> impl;
	};
}
