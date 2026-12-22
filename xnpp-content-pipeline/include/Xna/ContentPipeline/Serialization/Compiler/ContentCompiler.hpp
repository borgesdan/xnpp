#pragma once

#include "_ContentCompiler.hpp"
#include <Xna/Internal/TypeRegistry.hpp>

namespace Xna::Pipeline {
	struct ContentCompiler::Implementation {
		std::unordered_map<Type, std::shared_ptr<ContentTypeWriter>> writerInstances;
		std::unordered_map<std::shared_ptr<ContentTypeWriter>, std::vector<Type>> writerDependencies;
		std::stack<std::shared_ptr<ContentTypeWriter>> initializeContext;
	};
}
