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
		std::vector<Vector3> Positions;
		std::vector<Vector3> Normals;
		std::vector<Vector2> TextureCoordinates;
		std::vector<Color> Colors;
		std::vector<int32_t> PositionIndices;

		[[nodiscard]] size_t VertexCount() const noexcept { return Positions.size(); }
		[[nodiscard]] bool HasNormals() const noexcept { return Normals.size() == Positions.size() && !Normals.empty(); }
		[[nodiscard]] bool HasTexCoords() const noexcept { return TextureCoordinates.size() == Positions.size() && !TextureCoordinates.empty(); }
		[[nodiscard]] bool HasColors() const noexcept { return Colors.size() == Positions.size() && !Colors.empty(); }
	};

	struct XNPP_API GeometryContent final : public ContentItem {
		~GeometryContent() override = default;

		MeshContent* Parent{ nullptr };
		std::shared_ptr<MaterialContent> Material;
		VertexContent Vertices;
		std::vector<int32_t> Indices;
	};
}