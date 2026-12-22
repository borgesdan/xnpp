#pragma once

#include "MipmapChain.hpp"
#include <memory>

//---------------------------------------------------//
//TEXTURE CONTENT
//---------------------------------------------------//
namespace Xna::Pipeline {
	class TextureContent {
	public:
		virtual ~TextureContent() = default;
		MipmapChainCollection& Faces() { return faces; }
		const MipmapChainCollection& Faces() const { return faces; }

	protected:
		TextureContent(MipmapChainCollection faces) : faces(std::move(faces)){}

	private:
		MipmapChainCollection faces{};
	};
}

//---------------------------------------------------//
//TEXTURE 2D CONTENT
//---------------------------------------------------//
namespace Xna::Pipeline {
	struct Texture2DContent : public TextureContent {
		~Texture2DContent() override = default;

		Texture2DContent() : TextureContent(MipmapChainCollection(1, true)) {}

		MipmapChain& Mipmaps() { return Faces()[0]; }
		void Mipmaps(MipmapChain const& value) { Faces()[0] = value; }
	};
}
