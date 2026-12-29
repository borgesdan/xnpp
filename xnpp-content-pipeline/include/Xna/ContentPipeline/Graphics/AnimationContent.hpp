// include/Xna/ContentPipeline/Graphics/AnimationContent.hpp
#pragma once

#include <chrono>
#include <map>
#include <memory>
#include <string>
#include <vector>
#include <Xna/Framework/Framework.hpp>
#include <Xna/Macros/Api.hpp>
#include "Xna/ContentPipeline/ContentItem.hpp"

namespace Xna::Pipeline {
	struct XNPP_API AnimationKeyframe final {
		// Duração em ticks (100ns) ou segundos — usando int64_t ticks (compatível com TimeSpan)
		int64_t TimeTicks{ 0 };
		Matrix Transform{ Matrix::Identity() };

		AnimationKeyframe() = default;
		AnimationKeyframe(int64_t timeTicks, Matrix const& transform) noexcept
			: TimeTicks(timeTicks), Transform(transform) {}
	};

	// Lista de keyframes de um único osso
	using AnimationChannel = std::vector<AnimationKeyframe>;

	// Mapeia nome do osso -> keyframes
	using AnimationChannelDictionary = std::map<std::string, AnimationChannel>;

	struct XNPP_API AnimationContent final : public ContentItem {
		~AnimationContent() override = default;

		int64_t DurationTicks{ 0 };
		AnimationChannelDictionary Channels;
	};

	// Mapeia nome do clipe (ex: "Idle", "Walk") -> AnimationContent
	using AnimationContentDictionary = std::map<std::string, std::shared_ptr<AnimationContent>>;
}