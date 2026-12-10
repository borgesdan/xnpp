#pragma once

#include "AudioContent.hpp"
#include "Shared.hpp"
#include <filesystem>
#include <memory>
#include <optional>
#include <Xna/Macros/Api.hpp>
#include <Xna/Macros/Utils.hpp>

namespace Xna {
	class XNPP_API AudioHelper {
	public:
		AudioHelper();
		bool OpenFile(std::filesystem::path const& filename);
		bool IsSupportedAudioFile(AudioFileType& audioFileType);
		int64_t GetDuration();
		bool Convert(ConversionFormat conversionFormat, ConversionQuality quality, std::optional<std::filesystem::path> const& targetFileName, AudioContent& audioContent);

		struct Implementation;
		AudioHelper(std::shared_ptr<Implementation> const& impl) : impl(impl) {}
	private:
		std::shared_ptr<Implementation> impl;
	};
}