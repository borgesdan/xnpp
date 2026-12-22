#pragma once

#include "Xna/ContentPipeline/Audio/SoundEffectContent.hpp"
#include "Xna/ContentPipeline/Serialization/Compiler/BuiltinTypeWriter.hpp"
#include <stdexcept>
#include <Xna/Macros/Api.hpp>

namespace Xna::Pipeline {
	struct SoundEffectWriter : public BuiltinTypeWriter<SoundEffectContent> {
		std::string GetRuntimeReader(TargetPlatform targetPlatform) override {
			return "SoundEffectReader";
		}
	protected:
		XNPP_API void WriteT(ContentWriter& output, const SoundEffectContent* value) override;
	};
}
