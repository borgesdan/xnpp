#pragma once

#include "Shared.hpp"
#include <filesystem>
#include <memory>
#include <Xna/Macros/Api.hpp>

namespace Xna::Pipeline {
	class XNPP_API AudioHelper {
	public:
		AudioHelper();
		bool OpenFile(std::filesystem::path const& filename);
		bool IsSupportedAudioFile(AudioFileType& audioFileType);
		int64_t GetDuration();		

		struct Implementation;
		AudioHelper(std::shared_ptr<Implementation> const& impl) : impl(impl) {}
	private:
		std::shared_ptr<Implementation> impl;
	};
}