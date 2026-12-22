#pragma once

#include "../BuiltinTypeWriter.hpp"
#include "Xna/ContentPipeline/Graphics/TextureContent.hpp"
#include <memory>

namespace Xna::Pipeline {
	struct TextureWriter : BuiltinTypeWriter<std::shared_ptr<TextureContent>>{
		inline std::string GetRuntimeReader(TargetPlatform targetPlatform) override {
			return "TextureReader";
		}
	protected:
		inline void WriteT(ContentWriter& output, const std::shared_ptr<TextureContent>* value) override {
		}
	};
}
