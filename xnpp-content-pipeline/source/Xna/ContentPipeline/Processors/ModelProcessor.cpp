#include "Xna/ContentPipeline/Processors/ModelProcessor.hpp"
#include <cmath>
#include <cstring>
#include <stdexcept>
#include <unordered_map>

namespace Xna::Pipeline {
	namespace {
		template <typename T>
		void AppendBytes(std::vector<uint8_t>& buffer, const T& value) {
			const auto* ptr = reinterpret_cast<const uint8_t*>(&value);
			buffer.insert(buffer.end(), ptr, ptr + sizeof(T));
		}

		std::shared_ptr<VertexBufferContent> BuildVertexBuffer(const VertexContent& vertices) {
			auto vb = std::make_shared<VertexBufferContent>();
			vb->VertexCount = static_cast<uint32_t>(vertices.VertexCount());

			int32_t offset = 0;
			vb->VertexDeclaration.VertexElements.emplace_back(offset, VertexElementFormat::Vector3, VertexElementUsage::Position, 0);
			offset += sizeof(Vector3);

			const bool hasNormals = vertices.HasNormals();
			if (hasNormals) {
				vb->VertexDeclaration.VertexElements.emplace_back(offset, VertexElementFormat::Vector3, VertexElementUsage::Normal, 0);
				offset += sizeof(Vector3);
			}

			const bool hasTexCoords = vertices.HasTexCoords();
			if (hasTexCoords) {
				vb->VertexDeclaration.VertexElements.emplace_back(offset, VertexElementFormat::Vector2, VertexElementUsage::TextureCoordinate, 0);
				offset += sizeof(Vector2);
			}

			const bool hasColors = vertices.HasColors();
			if (hasColors) {
				vb->VertexDeclaration.VertexElements.emplace_back(offset, VertexElementFormat::Color, VertexElementUsage::Color, 0);
				offset += sizeof(uint32_t);
			}

			const bool hasRandomValues = vertices.HasRandomValues();
			if (hasRandomValues) {
				vb->VertexDeclaration.VertexElements.emplace_back(offset, VertexElementFormat::Single, VertexElementUsage::TextureCoordinate, 1);
				offset += sizeof(float);
			}

			const bool hasBoneWeights = vertices.HasBoneWeights();
			if (hasBoneWeights) {
				vb->VertexDeclaration.VertexElements.emplace_back(offset, VertexElementFormat::Byte4, VertexElementUsage::BlendIndices, 0);
				offset += 4;
				vb->VertexDeclaration.VertexElements.emplace_back(offset, VertexElementFormat::Vector4, VertexElementUsage::BlendWeight, 0);
				offset += sizeof(Vector4);
			}

			vb->VertexDeclaration.VertexStride = static_cast<uint32_t>(offset);
			vb->VertexData.reserve(static_cast<size_t>(vb->VertexCount) * offset);

			for (size_t i = 0; i < vertices.VertexCount(); ++i) {
				AppendBytes(vb->VertexData, vertices.Positions[i]);
				if (hasNormals) {
					AppendBytes(vb->VertexData, vertices.Normals[i]);
				}
				if (hasTexCoords) {
					AppendBytes(vb->VertexData, vertices.TextureCoordinates[i]);
				}
				if (hasColors) {
					AppendBytes(vb->VertexData, vertices.Colors[i].PackedValue());
				}
				if (hasRandomValues) {
					AppendBytes(vb->VertexData, vertices.RandomValues[i]);
				}
				if (hasBoneWeights) {
					const auto& bw = vertices.BoneWeights[i];
					AppendBytes(vb->VertexData, bw.Indices);
					AppendBytes(vb->VertexData, bw.Weights);
				}
			}

			return vb;
		}

		std::shared_ptr<IndexBufferContent> BuildIndexBuffer(const std::vector<int32_t>& indices, bool swapWinding) {
			auto ib = std::make_shared<IndexBufferContent>();

			int32_t maxIndex = 0;
			for (int32_t idx : indices) {
				if (idx > maxIndex) maxIndex = idx;
			}

			ib->Is16Bit = (maxIndex <= 0xFFFF);
			const size_t stride = ib->Is16Bit ? sizeof(uint16_t) : sizeof(uint32_t);
			ib->IndexData.reserve(indices.size() * stride);

			for (size_t i = 0; i < indices.size(); i += 3) {
				const int32_t i0 = indices[i];
				const int32_t i1 = swapWinding ? indices[i + 2] : indices[i + 1];
				const int32_t i2 = swapWinding ? indices[i + 1] : indices[i + 2];

				if (ib->Is16Bit) {
					AppendBytes(ib->IndexData, static_cast<uint16_t>(i0));
					AppendBytes(ib->IndexData, static_cast<uint16_t>(i1));
					AppendBytes(ib->IndexData, static_cast<uint16_t>(i2));
				}
				else {
					AppendBytes(ib->IndexData, static_cast<uint32_t>(i0));
					AppendBytes(ib->IndexData, static_cast<uint32_t>(i1));
					AppendBytes(ib->IndexData, static_cast<uint32_t>(i2));
				}
			}

			return ib;
		}

		BoundingSphere ComputeBoundingSphere(const std::vector<Vector3>& points) {
			if (points.empty()) {
				return BoundingSphere(Vector3::Zero(), 0.0f);
			}

			Vector3 center = Vector3::Zero();
			for (const auto& p : points) {
				center.X += p.X;
				center.Y += p.Y;
				center.Z += p.Z;
			}
			const float invCount = 1.0f / static_cast<float>(points.size());
			center.X *= invCount;
			center.Y *= invCount;
			center.Z *= invCount;

			float maxDistSq = 0.0f;
			for (const auto& p : points) {
				const float dx = p.X - center.X;
				const float dy = p.Y - center.Y;
				const float dz = p.Z - center.Z;
				const float distSq = dx * dx + dy * dy + dz * dz;
				if (distSq > maxDistSq) {
					maxDistSq = distSq;
				}
			}

			return BoundingSphere(center, std::sqrt(maxDistSq));
		}

		// Ordenação topológica garante que Parent->Index < Child->Index (requisito do CopyAbsoluteBoneTransformsTo)
		void FlattenBones(
			const std::shared_ptr<NodeContent>& node,
			ModelBoneContent* parentBone,
			std::vector<std::shared_ptr<ModelBoneContent>>& outBones,
			std::unordered_map<const NodeContent*, ModelBoneContent*>& nodeToBone) {

			auto bone = std::make_shared<ModelBoneContent>();
			bone->Name = node->Name;
			bone->Index = static_cast<int32_t>(outBones.size());
			bone->Transform = node->Transform;
			bone->Parent = parentBone;
			bone->SourceNode = node;

			ModelBoneContent* rawBone = bone.get();
			if (parentBone != nullptr) {
				parentBone->Children.push_back(rawBone);
			}

			outBones.push_back(std::move(bone));
			nodeToBone[node.get()] = rawBone;

			for (const auto& child : node->Children) {
				FlattenBones(child, rawBone, outBones, nodeToBone);
			}
		}
	}

	void ModelProcessor::ApplyParameters(OpaqueDataDictionary const& parameters) {
		auto dict = parameters;
		Scale = dict.GetValue<float>("Scale", Scale);
		RotationX = dict.GetValue<float>("RotationX", RotationX);
		RotationY = dict.GetValue<float>("RotationY", RotationY);
		RotationZ = dict.GetValue<float>("RotationZ", RotationZ);
		GenerateMipmaps = dict.GetValue<bool>("GenerateMipmaps", GenerateMipmaps);
		PremultiplyTextureAlpha = dict.GetValue<bool>("PremultiplyTextureAlpha", PremultiplyTextureAlpha);
		ColorKeyEnabled = dict.GetValue<bool>("ColorKeyEnabled", ColorKeyEnabled);
		ColorKeyColor = dict.GetValue<Color>("ColorKeyColor", ColorKeyColor);
		SwapWindingOrder = dict.GetValue<bool>("SwapWindingOrder", SwapWindingOrder);
	}

	ModelContent ModelProcessor::ProcessT(std::shared_ptr<NodeContent>& input, ContentProcessorContext& context) {
		if (!input) {
			throw std::invalid_argument("ModelProcessor input NodeContent is null.");
		}

		// Aplica transformação global na raiz (escala e rotação em graus -> radianos)
		constexpr float degToRad = 3.14159265358979323846f / 180.0f;
		const Matrix rootAdjustment =
			Matrix::CreateScale(Scale) *
			Matrix::CreateRotationX(RotationX * degToRad) *
			Matrix::CreateRotationY(RotationY * degToRad) *
			Matrix::CreateRotationZ(RotationZ * degToRad);

		input->Transform = Matrix::Multiply(input->Transform, rootAdjustment);

		ModelContent model;
		std::unordered_map<const NodeContent*, ModelBoneContent*> nodeToBone;
		FlattenBones(input, nullptr, model.Bones, nodeToBone);

		if (!model.Bones.empty()) {
			model.Root = model.Bones[0].get();
		}

		// Cache de materiais processados para compartilhar instâncias de BasicEffect
		std::unordered_map<MaterialContent*, std::shared_ptr<MaterialContent>> processedMaterials;		

		auto getOrConvertMaterial = [&](const std::shared_ptr<MaterialContent>& srcMat) -> std::shared_ptr<MaterialContent> {
			if (srcMat) {
				if (auto it = processedMaterials.find(srcMat.get()); it != processedMaterials.end()) {
					return it->second;
				}
			}

			auto converted = ConvertMaterial(srcMat, context);
			if (srcMat) {
				processedMaterials[srcMat.get()] = converted;
			}
			return converted;
			};

		// Converte cada MeshContent em ModelMeshContent
		for (const auto& bone : model.Bones) {
			auto* meshNode = dynamic_cast<MeshContent*>(bone->SourceNode.get());
			if (!meshNode) {
				continue;
			}

			ModelMeshContent modelMesh;
			modelMesh.Name = meshNode->Name;
			modelMesh.ParentBone = bone.get();
			modelMesh.BoundingSphere = ComputeBoundingSphere(meshNode->Positions);

			for (const auto& geom : meshNode->Geometry) {
				if (!geom || geom->Vertices.VertexCount() == 0 || geom->Indices.empty()) {
					continue;
				}

				ModelMeshPartContent part;
				part.VertexOffset = 0;
				part.NumVertices = static_cast<int32_t>(geom->Vertices.VertexCount());
				part.StartIndex = 0;
				part.PrimitiveCount = static_cast<int32_t>(geom->Indices.size() / 3);
				part.VertexBuffer = BuildVertexBuffer(geom->Vertices);
				part.IndexBuffer = BuildIndexBuffer(geom->Indices, SwapWindingOrder);
				part.Material = getOrConvertMaterial(geom->Material);

				modelMesh.MeshParts.push_back(std::move(part));
			}

			model.Meshes.push_back(std::move(modelMesh));
		}

		return model;
	}

	std::shared_ptr<MaterialContent> ModelProcessor::ConvertMaterial(
		const std::shared_ptr<MaterialContent>& material,
		ContentProcessorContext& context) {

		auto target = material ? material : std::make_shared<BasicMaterialContent>();

		OpaqueDataDictionary texParams;
		texParams.Add("GenerateMipMaps", GenerateMipmaps);
		texParams.Add("PremultiplyAlpha", PremultiplyTextureAlpha);
		texParams.Add("ColorKeyEnabled", ColorKeyEnabled);
		texParams.Add("ColorKeyColor", ColorKeyColor);

		for (auto& [key, texRef] : target->Textures) {
			if (!texRef.Filename().empty()) {
				// Compila a textura externa para .xnb e atualiza a referência para relativa
				auto compiledTex = context.BuildAsset<TextureContent, TextureContent>(
					texRef,
					"Texture2DProcessor",
					texParams,
					"",
					""
				);
				texRef = compiledTex;
			}
		}

		return target;
	}
}