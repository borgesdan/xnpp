#include "Xna/ContentPipeline/Serialization/Compiler/Writers/SkinnedMaterialWriter.hpp"
#include <stdexcept>

namespace Xna::Pipeline {
	void SkinnedMaterialWriter::WriteT(ContentWriter& output, const SkinnedMaterialContent* value) {
		if (value == nullptr) {
			throw std::invalid_argument("SkinnedMaterialContent value is null.");
		}

		BinaryWriter& bin = output;

		const auto texRef = value->Texture();
		output.WriteExternalReference(&texRef);

		output.Write(value->DiffuseColor.value_or(Vector3::One()));
		output.Write(value->EmissiveColor.value_or(Vector3::Zero()));
		output.Write(value->SpecularColor.value_or(Vector3::Zero()));
		bin.Write(value->SpecularPower.value_or(16.0f));
		bin.Write(value->Alpha.value_or(1.0f));
		bin.Write(value->WeightsPerVertex);
	}
}