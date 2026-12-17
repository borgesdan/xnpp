#pragma once

#include "BuildRequest.hpp"
#include <array>
#include <string>
#include "CompileItem.hpp"

namespace Xna {
	struct BuildRequestProxy {
		static void FixRequest(CompileItem const& item, std::string& importer, std::string& processor);
	};
}