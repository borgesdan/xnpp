#pragma once

#include <string>
#include "ContentIdentity.hpp"
#include "OpaqueDataDictionary.hpp"

namespace Xna::Pipeline {
	struct ContentItem {
		virtual ~ContentItem() = default;

		//[ContentSerializer(Optional = true)]
		std::string Name;
		//[ContentSerializer(Optional = true)]
		ContentIdentity Identity;
		//[ContentSerializer(Optional = true)]
		OpaqueDataDictionary OpaqueData;
	};
}

