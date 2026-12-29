// include/Xna/ContentPipeline/Graphics/MeshHelper.hpp
#pragma once

#include <memory>
#include <vector>
#include "Xna/ContentPipeline/Graphics/NodeContent.hpp"

namespace Xna::Pipeline {
	struct MeshHelper final {
		static std::shared_ptr<BoneContent> FindSkeleton(const std::shared_ptr<NodeContent>& input) {
			if (!input) {
				return nullptr;
			}
			if (auto bone = std::dynamic_pointer_cast<BoneContent>(input)) {
				return bone;
			}
			for (const auto& child : input->Children) {
				if (auto found = FindSkeleton(child)) {
					return found;
				}
			}
			return nullptr;
		}

		static std::vector<std::shared_ptr<BoneContent>> FlattenSkeleton(const std::shared_ptr<BoneContent>& skeleton) {
			std::vector<std::shared_ptr<BoneContent>> result;
			if (!skeleton) {
				return result;
			}
			result.push_back(skeleton);
			for (const auto& child : skeleton->Children) {
				if (auto bone = std::dynamic_pointer_cast<BoneContent>(child)) {
					auto sub = FlattenSkeleton(bone);
					result.insert(result.end(), sub.begin(), sub.end());
				}
			}
			return result;
		}
	};
}