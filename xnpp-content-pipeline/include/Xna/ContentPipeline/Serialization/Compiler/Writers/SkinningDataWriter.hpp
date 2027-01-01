#pragma once

#include "Xna/ContentPipeline/Serialization/Compiler/ContentTypeWriter.hpp"
#include <Xna/Framework/Graphics/Graphics.hpp>

namespace Xna::Pipeline {
	class XNPP_API SkinningDataWriter final : public ContentTypeWriterT<SkinningData> {
	public:
		void WriteT(ContentWriter& output, const SkinningData* value) override;

		std::string GetRuntimeReader(TargetPlatform targetPlatform) override {
			return "SkinningDataReader";
		}
	};
}