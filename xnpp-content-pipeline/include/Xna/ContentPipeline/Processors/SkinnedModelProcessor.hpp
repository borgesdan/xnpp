#pragma once

#include <cstdint>
#include "Xna/ContentPipeline/Processors/ModelProcessor.hpp"


namespace Xna::Pipeline {
	struct XNPP_API SkinnedModelProcessor : public ModelProcessor {
		static constexpr int32_t MaxBones = 72; // Deve bater com u_bones[72] no shader bgfx

		ModelContent ProcessT(std::shared_ptr<NodeContent>& input, ContentProcessorContext& context) override;

	protected:
		std::shared_ptr<MaterialContent> ConvertMaterial(
			const std::shared_ptr<MaterialContent>& material,
			ContentProcessorContext& context) override;
	};
}