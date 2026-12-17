#pragma once

#include "Xna/Internal/TypeRegistry.hpp"
#include "Xna/Framework/Content/Content.hpp"
#include "Xna/Macros/Api.hpp"

namespace Xna {
	//Class responsible for runtime operations related to the game executable.
	class XNPP_API App final {
	public:
		//Registers the data types required for use at runtime.
		static void RegisterContentTypeReaders();

		static TypeRegistry<ContentTypeReader>& GetContentTypeReaderActivator();

		static void InitSubSystems();
		static void ShutdownSubSystems();

		App() = delete;
		App(App&) = delete;
		App(App&&) = delete;		
	};
}