#pragma once

#include <Xna/CSharp/Collection.hpp>
#include "BitmapContent.hpp"
#include <vector>

namespace Xna {
	class MipmapChain : public Collection<std::shared_ptr<BitmapContent>>{
	public:
		MipmapChain(): Collection<std::shared_ptr<BitmapContent>>() {}

		MipmapChain(std::shared_ptr<BitmapContent> const& bitmap) : Collection<std::shared_ptr<BitmapContent>>() {
			Add(bitmap);
		}		
	};
}
