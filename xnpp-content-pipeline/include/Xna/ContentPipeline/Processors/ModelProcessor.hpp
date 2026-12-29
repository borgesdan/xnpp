#pragma once

#include <memory>
#include <Xna/Framework/Framework.hpp>
#include <Xna/Macros/Api.hpp>
#include "Xna/ContentPipeline/ContentProcessor.hpp"
#include "Xna/ContentPipeline/Graphics/ModelContent.hpp"
#include "Xna/ContentPipeline/Graphics/NodeContent.hpp"

namespace Xna::Pipeline {
	struct XNPP_API ModelProcessor : public ContentProcessor<std::shared_ptr<NodeContent>, ModelContent> {
		float Scale{ 1.0f };
		float RotationX{ 0.0f };
		float RotationY{ 0.0f };
		float RotationZ{ 0.0f };
		bool GenerateMipmaps{ true };
		bool PremultiplyTextureAlpha{ true };
		bool ColorKeyEnabled{ false };
		Color ColorKeyColor{ Color::Magenta() };
		bool SwapWindingOrder{ true };

		void ApplyParameters(OpaqueDataDictionary const& parameters) override;
		virtual ModelContent ProcessT(std::shared_ptr<NodeContent>& input, ContentProcessorContext& context) override;

	protected:
		virtual std::shared_ptr<MaterialContent> ConvertMaterial(const std::shared_ptr<MaterialContent>& material, ContentProcessorContext& context);
	};
}