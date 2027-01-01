#include "Xna/ContentPipeline/Processors/SkinnedModelProcessor.hpp"
#include "Xna/ContentPipeline/Graphics/MeshHelper.hpp"
#include <Xna/Framework/Graphics/Graphics.hpp>
#include <algorithm>
#include <stdexcept>
#include <unordered_map>

namespace Xna::Pipeline {
	namespace {
		AnimationClip ProcessAnimation(
			const AnimationContent& animation,
			const std::unordered_map<std::string, int32_t>& boneMap) {

			std::vector<Keyframe> keyframes;

			for (const auto& [boneName, channel] : animation.Channels) {
				auto it = boneMap.find(boneName);
				if (it == boneMap.end()) {
					std::cout << "Osso não rastreado: " << boneName << "\n";
					continue;
				}

				const int32_t boneIndex = it->second;
				for (const auto& kf : channel) {
					keyframes.emplace_back(boneIndex, kf.TimeTicks, kf.Transform);
				}
			}

			// Ordena por tempo (e por índice do osso em caso de empate)
			std::sort(keyframes.begin(), keyframes.end(), [](const Keyframe& a, const Keyframe& b) {
				if (a.TimeTicks != b.TimeTicks) {
					return a.TimeTicks < b.TimeTicks;
				}
				return a.Bone < b.Bone;
				});

			if (keyframes.empty()) {
				throw std::runtime_error("Animation has no keyframes.");
			}

			if (animation.DurationTicks <= 0) {
				throw std::runtime_error("Animation has a zero duration.");
			}

			return AnimationClip(animation.DurationTicks, std::move(keyframes));
		}

		std::map<std::string, AnimationClip> ProcessAnimations(
			const AnimationContentDictionary& animations,
			const std::vector<std::shared_ptr<BoneContent>>& bones) {

			std::unordered_map<std::string, int32_t> boneMap;
			for (size_t i = 0; i < bones.size(); ++i) {
				boneMap[bones[i]->Name] = static_cast<int32_t>(i);
			}

			std::map<std::string, AnimationClip> clips;
			for (const auto& [name, animContent] : animations) {
				if (!animContent) {
					continue;
				}
				clips.emplace(name, ProcessAnimation(*animContent, boneMap));
			}

			return clips;
		}
	}

	std::shared_ptr<MaterialContent> SkinnedModelProcessor::ConvertMaterial(
		const std::shared_ptr<MaterialContent>& material,
		ContentProcessorContext& context) {

		auto skinned = std::make_shared<SkinnedMaterialContent>();

		if (const auto* basic = dynamic_cast<const BasicMaterialContent*>(material.get())) {
			skinned->DiffuseColor = basic->DiffuseColor;
			skinned->EmissiveColor = basic->EmissiveColor;
			skinned->SpecularColor = basic->SpecularColor;
			skinned->SpecularPower = basic->SpecularPower;
			skinned->Alpha = basic->Alpha;
			skinned->Textures = basic->Textures;
		}
		else if (material) {
			skinned->Textures = material->Textures;
		}

		skinned->WeightsPerVertex = 4;
		return ModelProcessor::ConvertMaterial(skinned, context);
	}

	ModelContent SkinnedModelProcessor::ProcessT(std::shared_ptr<NodeContent>& input, ContentProcessorContext& context) {
		// 1. Encontra o esqueleto na hierarquia de nós
		auto skeleton = MeshHelper::FindSkeleton(input);
		if (!skeleton) {
			throw std::runtime_error("Input skeleton not found.");
		}

		// 2. Achata a hierarquia de ossos
		auto bones = MeshHelper::FlattenSkeleton(skeleton);
		if (static_cast<int32_t>(bones.size()) > MaxBones) {
			throw std::runtime_error(
				"Skeleton has " + std::to_string(bones.size()) +
				" bones, but the maximum supported is " + std::to_string(MaxBones) + ".");
		}

		// 3. Extrai BindPose, InverseBindPose e SkeletonHierarchy
		std::vector<Matrix> bindPose;
		std::vector<Matrix> inverseBindPose;
		std::vector<int32_t> skeletonHierarchy;

		bindPose.reserve(bones.size());
		inverseBindPose.reserve(bones.size());
		skeletonHierarchy.reserve(bones.size());

		std::unordered_map<const NodeContent*, int32_t> nodeToIndex;
		for (size_t i = 0; i < bones.size(); ++i) {
			nodeToIndex[bones[i].get()] = static_cast<int32_t>(i);
		}

		for (const auto& bone : bones) {
			bindPose.push_back(bone->Transform);
			inverseBindPose.push_back(Matrix::Invert(bone->AbsoluteTransform()));

			int32_t parentIndex = -1;
			for (NodeContent* p = bone->Parent; p != nullptr; p = p->Parent) {
				if (auto it = nodeToIndex.find(p); it != nodeToIndex.end()) {
					parentIndex = it->second;
					break;
				}
			}
			skeletonHierarchy.push_back(parentIndex);
		}

		// 4. Converte os clipes de animação
		auto animationClips = ProcessAnimations(skeleton->Animations, bones);

		// 5. Processa o modelo base (malhas, buffers, materiais via ConvertMaterial)
		ModelContent model = ModelProcessor::ProcessT(input, context);

		// 6. Empacota SkinningData em Model.Tag
		model.Tag = SkinningData(
			std::move(animationClips),
			std::move(bindPose),
			std::move(inverseBindPose),
			std::move(skeletonHierarchy));

		return model;
	}
}