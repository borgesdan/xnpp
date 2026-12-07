#pragma once
#include <Xna/Framework/Game/Game.hpp>
#include <memory>
#include <SDL3/SDL.h>
#include <Xna/Framework/Game/Game.hpp>
#include <Xna/Macros/CoreAssert.hpp>

namespace Xna {
	struct SdlGameHost final : public GameHost {
		SdlGameHost() {
			gameWindow = std::make_unique<GameWindow>();
		}

		~SdlGameHost() override = default;

		void Tick() override;
		GameWindow* Window() const noexcept override { return gameWindow.get(); }

		std::unique_ptr<GameWindow> gameWindow{nullptr};
		static int MouseWheelAccumulator;
	};
}