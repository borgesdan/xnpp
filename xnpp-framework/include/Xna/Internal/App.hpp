#pragma once

#include "Xna/Internal/TypeRegistry.hpp"
#include "Xna/Framework/Content/ContentManager.hpp"
#include "Xna/Macros/Api.hpp"

namespace Xna {
	//Class responsible for runtime operations related to the game executable.
	struct XNPP_API App final {
		//Registers the data types required for use at runtime.
		static void RegisterContentTypeReaders();

		static TypeRegistry<ContentTypeReader>& GetContentTypeReaderActivator();

		static void InitializeAudioEngine();
		static void ShutdownAudioEngine();

		App() = delete;
		App(App&) = delete;
		App(App&&) = delete;		
	};
}