#pragma once

#include "Xna/ContentPipeline/Audio/SongContent.hpp"
#include "Xna/ContentPipeline/Serialization/Compiler/BuiltinTypeWriter.hpp"
#include <stdexcept>
#include <Xna/Macros/Api.hpp>

namespace Xna::Pipeline {
	struct SongWriter : public BuiltinTypeWriter<SongContent> {
		inline std::string GetRuntimeReader(TargetPlatform targetPlatform) override {
			return "SongReader";
		}
	protected:
		XNPP_API void WriteT(ContentWriter& output, const SongContent* value) override;
	};
}
