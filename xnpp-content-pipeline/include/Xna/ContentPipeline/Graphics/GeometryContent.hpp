#pragma once

#include <cstdint>
#include <memory>
#include <vector>
#include <cstddef>
#include <Xna/Framework/Framework.hpp>
#include <Xna/Macros/Api.hpp>
#include "Xna/ContentPipeline/ContentItem.hpp"
#include "Xna/ContentPipeline/Graphics/MaterialContent.hpp"

namespace Xna::Pipeline {
	struct MeshContent;	

	struct XNPP_API VertexContent {
		struct BoneWeightData {
			uint8_t Indices[4]{ 0, 0, 0, 0 };
			float Weights[4]{ 0.0f, 0.0f, 0.0f, 0.0f };
		};

		std::vector<Vector3> Positions;
		std::vector<Vector3> Normals;
		std::vector<Vector2> TextureCoordinates;
		std::vector<float> RandomValues; // equivalente ao TextureCoordinate(1) do Billboard Sample
		std::vector<Color> Colors;
		std::vector<int32_t> PositionIndices;
		std::vector<BoneWeightData> BoneWeights;

		[[nodiscard]] size_t VertexCount() const noexcept { return Positions.size(); }
		[[nodiscard]] bool HasNormals() const noexcept { return Normals.size() == Positions.size() && !Normals.empty(); }
		[[nodiscard]] bool HasTexCoords() const noexcept { return TextureCoordinates.size() == Positions.size() && !TextureCoordinates.empty(); }
		[[nodiscard]] bool HasRandomValues() const noexcept { return RandomValues.size() == Positions.size() && !RandomValues.empty(); }
		[[nodiscard]] bool HasColors() const noexcept { return Colors.size() == Positions.size() && !Colors.empty(); }
		[[nodiscard]] bool HasBoneWeights() const noexcept { return BoneWeights.size() == Positions.size() && !BoneWeights.empty(); }
	};

	struct XNPP_API GeometryContent final : public ContentItem {
		~GeometryContent() override = default;

		MeshContent* Parent{ nullptr };
		std::shared_ptr<MaterialContent> Material;
		VertexContent Vertices;
		std::vector<int32_t> Indices;
	};
}