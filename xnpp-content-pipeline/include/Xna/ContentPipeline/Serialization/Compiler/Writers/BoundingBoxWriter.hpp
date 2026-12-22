#pragma once

#include "../BuiltinTypeWriter.hpp"
#include <Xna/Framework/Framework.hpp>

namespace Xna::Pipeline {
	struct BoundingBoxWriter final : public BuiltinTypeWriter<BoundingBox> {
		std::string GetRuntimeReader(TargetPlatform targetPlatform) override{
			return "BoundingBoxReader";
		}
	protected:
		inline void WriteT(ContentWriter& output, const BoundingBox* value) override {
			output.Write(value->Min);
			output.Write(value->Max);
		}
	};
}
