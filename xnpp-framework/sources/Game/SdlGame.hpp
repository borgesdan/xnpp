#pragma once

#include "Impls.hpp"
#include <SDL3/SDL.h>

namespace Xna {
	struct SdlGameWindowImpl final : public GameWindow::Impl {
		using base = GameWindow::Impl;

		intptr_t Handle() const override;
		intptr_t DisplayHandle() const override;
		void Title(std::string_view value) override;
		void AllowUserResizing(bool value) override;
		void IsMouseVisible(bool value) override;
		void IsMinimized(bool value) override;
		Rectangle ClientBounds() const override;
		DisplayOrientation CurrentOrientation() const override;		
		GameWindowStyle GetStyle() const override;
		void UpdateSize(int32_t w, int32_t h) override;
		bool IsWayland() const override;

		void Update(int32_t clientWidth, int32_t clientHeight, bool fullscreen) override;
		
		void Close() override;
		void Create() override;

		SDL_Window* m_window;
		static SDL_Window* SCurrentWindow;
	};
}

namespace Xna {
	struct SdlGameHostImpl : public GameHost::Impl {
		void Tick() override;
		
		static int SMouseWheelAccumulator;
	};
}