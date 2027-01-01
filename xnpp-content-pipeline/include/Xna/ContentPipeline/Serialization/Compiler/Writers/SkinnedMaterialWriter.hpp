#pragma once

#include "Xna/ContentPipeline/Graphics/MaterialContent.hpp"
#include "Xna/ContentPipeline/Serialization/Compiler/ContentTypeWriter.hpp"

namespace Xna::Pipeline {
	class XNPP_API SkinnedMaterialWriter final : public ContentTypeWriterT<SkinnedMaterialContent> {
	public:
		void WriteT(ContentWriter& output, const SkinnedMaterialContent* value) override;
		std::string GetRuntimeReader(TargetPlatform targetPlatform) override {
			return "SkinnedEffectReader";
		}
	};
}