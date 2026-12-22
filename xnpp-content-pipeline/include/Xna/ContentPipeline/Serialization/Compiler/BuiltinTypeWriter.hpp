#pragma once

#include "ContentTypeWriter.hpp"
#include <vector>
#include <optional>

namespace Xna::Pipeline {
	template <typename T>
	struct BuiltinTypeWriter : public ContentTypeWriterT<T> {
	protected:			
		~BuiltinTypeWriter() override = default;

		virtual std::string GetRuntimeReader(TargetPlatform targetPlatform) = 0;
	};
}