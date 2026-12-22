#pragma once

#include "../BuiltinTypeWriter.hpp"
#include <Xna/Framework/Framework.hpp>

namespace Xna::Pipeline {
	struct BoundingSphereWriter final : public BuiltinTypeWriter<BoundingSphere> {
		std::string GetRuntimeReader(TargetPlatform targetPlatform) override {
			return "BoundingSphereReader";
		}
	protected:
		inline void WriteT(ContentWriter& output, const BoundingSphere* value) override {
			output.Write(value->Center);
			
			BinaryWriter& output1 = output;
			output1.Write(value->Radius);
		}
	};
}
