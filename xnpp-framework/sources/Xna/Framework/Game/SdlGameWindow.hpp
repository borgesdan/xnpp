#pragma once

#include <SDL3/SDL.h>
#include <Xna/Framework/Game/GameWindow.hpp>
#include <Xna/Macros/Platform.hpp>

namespace Xna {
	struct SdlGameWindow final : public GameWindow {
		SDL_Window* window;
		static SDL_Window* CurrentWindow;

		intptr_t Handle() const override {
#if PLATFORM_WINDOWS
			auto winPtr = SDL_GetPointerProperty(SDL_GetWindowProperties(window), SDL_PROP_WINDOW_WIN32_HWND_POINTER, NULL);
			return reinterpret_cast<intptr_t>(winPtr);
#elif PLATFORM_LINUX
			SDL_PropertiesID props = SDL_GetWindowProperties(window);
			const char* videoDriver = SDL_GetCurrentVideoDriver();

			if (SDL_strcmp(videoDriver, "x11") == 0) {
				// O Window no X11 é um número (XID), precisamos fazer o cast para void*
				auto x11Ptr = (void*)(uintptr_t)SDL_GetNumberProperty(props, SDL_PROP_WINDOW_X11_WINDOW_NUMBER, 0);
				return reinterpret_cast<intptr_t>(linPtr);
			}
			else if (SDL_strcmp(videoDriver, "wayland") == 0) {
				auto wPtr = SDL_GetPointerProperty(props, SDL_PROP_WINDOW_WAYLAND_SURFACE_POINTER, nullptr);
				return reinterpret_cast<intptr_t>(wPtr);
			}
#elif PLATFORM_MACOS
			SDL_PropertiesID props = SDL_GetWindowProperties(sdlWindow);
			auto macPtr = SDL_GetPointerProperty(props, SDL_PROP_WINDOW_COCOA_WINDOW_POINTER, nullptr);
			return reinterpret_cast<intptr_t>(wPtr);
#endif	
			return 0;
		}

		intptr_t DisplayHandle() const override {
#if PLATFORM_LINUX
			SDL_PropertiesID props = SDL_GetWindowProperties(window);
			const char* videoDriver = SDL_GetCurrentVideoDriver();

			if (SDL_strcmp(videoDriver, "x11") == 0) {
				// No X11, precisamos passar o Display (ndt) e o Window (nwh)
				auto x11Ptr = SDL_GetPointerProperty(props, SDL_PROP_WINDOW_X11_DISPLAY_POINTER, nullptr);
				return reinterpret_cast<intptr_t>(x11Ptr);
			}
			else if (SDL_strcmp(videoDriver, "wayland") == 0) {
				// No Wayland, passamos o Display e a Surface
				auto wPtr = SDL_GetPointerProperty(props, SDL_PROP_WINDOW_WAYLAND_DISPLAY_POINTER, nullptr);
				return reinterpret_cast<intptr_t>(wPtr);
			}
#endif
			return 0;
		}

		void Title(std::string_view value) override;
		void AllowUserResizing(bool value) override;
		void Close() override;
		void Create() override;
		void IsMouseVisible(bool value) override;
		void IsMinimized(bool value) override;
		void Update() override;
		Rectangle ClientBounds() const override;
	};
}