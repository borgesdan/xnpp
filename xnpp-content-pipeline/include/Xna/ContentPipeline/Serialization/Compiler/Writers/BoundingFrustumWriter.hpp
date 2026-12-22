#pragma once

#include "../BuiltinTypeWriter.hpp"
#include <Xna/Framework/Framework.hpp>

namespace Xna::Pipeline {
	struct BoundingFrustumWriter final : public BuiltinTypeWriter<BoundingFrustum> {
		std::string GetRuntimeReader(TargetPlatform targetPlatform) override {
			return "BoundingFrustumReader";
		}
	protected:
		inline void WriteT(ContentWriter& output, const BoundingFrustum* value) override {
			output.Write(value->Matrix());
		}
	};
}
