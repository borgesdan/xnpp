#pragma once

#include <memory>
#include <vector>
#include <Xna/Framework/Framework.hpp>
#include <Xna/Macros/Api.hpp>
#include "Xna/ContentPipeline/ContentItem.hpp"
#include "Xna/ContentPipeline/Graphics/GeometryContent.hpp"
#include "Xna/ContentPipeline/Graphics/AnimationContent.hpp"

namespace Xna::Pipeline {
	struct XNPP_API NodeContent : public ContentItem {
		~NodeContent() override = default;

		Matrix Transform{ Matrix::Identity() };
		NodeContent* Parent{ nullptr };
		std::vector<std::shared_ptr<NodeContent>> Children;
		AnimationContentDictionary Animations;

		[[nodiscard]] Matrix AbsoluteTransform() const noexcept {
			Matrix result = Transform;
			for (const NodeContent* p = Parent; p != nullptr; p = p->Parent) {
				result = Matrix::Multiply(result, p->Transform);
			}
			return result;
		}
	};

	struct XNPP_API BoneContent : public NodeContent {
		~BoneContent() override = default;
	};

	struct XNPP_API MeshContent final : public NodeContent {
		~MeshContent() override = default;

		std::vector<Vector3> Positions;
		std::vector<std::shared_ptr<GeometryContent>> Geometry;
	};
}