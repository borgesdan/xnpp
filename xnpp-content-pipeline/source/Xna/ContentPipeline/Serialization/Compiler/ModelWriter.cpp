#include "Xna/ContentPipeline/Serialization/Compiler/Writers/ModelWriter.hpp"
#include <stdexcept>

namespace Xna::Pipeline {
	namespace {
		void WriteBoneReference(ContentWriter& output, const ModelBoneContent* bone, size_t boneCount) {
			BinaryWriter& bin = output;
			const uint32_t encodedIndex = (bone == nullptr) ? 0u : static_cast<uint32_t>(bone->Index + 1);

			if (boneCount < 255) {
				bin.Write(static_cast<uint8_t>(encodedIndex));
			}
			else {
				bin.Write(encodedIndex);
			}
		}

		void WriteTag(ContentWriter& output, const std::any& tag) {
			if (!tag.has_value()) {
				output.Write7BitEncodedInt(0);
			}
			else {
				output.WriteObject(&tag);
			}
		}
	}

	void ModelWriter::WriteT(ContentWriter& output, const ModelContent* value) {
		if (value == nullptr) {
			throw std::invalid_argument("ModelContent value is null.");
		}

		BinaryWriter& bin = output;
		const size_t boneCount = value->Bones.size();

		// 1. Gravar ossos (nomes e matrizes locais)
		bin.Write(static_cast<uint32_t>(boneCount));
		for (const auto& bone : value->Bones) {
			output.WriteObject(&bone->Name);
			output.Write(bone->Transform);
		}

		// 2. Gravar hierarquia Parent / Children
		for (const auto& bone : value->Bones) {
			WriteBoneReference(output, bone->Parent, boneCount);
			bin.Write(static_cast<uint32_t>(bone->Children.size()));
			for (const auto* child : bone->Children) {
				WriteBoneReference(output, child, boneCount);
			}
		}

		// 3. Gravar Meshes e MeshParts
		bin.Write(static_cast<uint32_t>(value->Meshes.size()));
		for (const auto& mesh : value->Meshes) {
			output.WriteObject(&mesh.Name);
			WriteBoneReference(output, mesh.ParentBone, boneCount);
			
			output.Write(mesh.BoundingSphere.Center);
			bin.Write(mesh.BoundingSphere.Radius);

			WriteTag(output, mesh.Tag);

			bin.Write(static_cast<uint32_t>(mesh.MeshParts.size()));
			for (const auto& part : mesh.MeshParts) {
				bin.Write(part.VertexOffset);
				bin.Write(part.NumVertices);
				bin.Write(part.StartIndex);
				bin.Write(part.PrimitiveCount);

				WriteTag(output, part.Tag);

				output.WriteSharedResource(part.VertexBuffer.get());
				output.WriteSharedResource(part.IndexBuffer.get());

				if (const auto* basicMat = dynamic_cast<const BasicMaterialContent*>(part.Material.get())) {
					output.WriteSharedResource(basicMat);
				}
				else if (const auto* effectMat = dynamic_cast<const EffectMaterialContent*>(part.Material.get())) {
					output.WriteSharedResource(effectMat);
				}
				else if (const auto* skinnedMat = dynamic_cast<const SkinnedMaterialContent*>(part.Material.get())) {
					output.WriteSharedResource(skinnedMat);
				}
				else {
					output.Write7BitEncodedInt(0); // nullptr
				}
			}
		}

		// 4. Gravar Root e Tag global do Model
		WriteBoneReference(output, value->Root, boneCount);
		WriteTag(output, value->Tag);
	}
}