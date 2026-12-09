#pragma once

#include <Xna/Framework/Input/Input.hpp>
#include <SDL3/SDL.h>
#include "Impl.hpp"

//////////////////////////////////////////////////////////////////
// SDL GAMEPAD													//
//////////////////////////////////////////////////////////////////
namespace Xna {	
	struct SdlGamePadImpl final : public GamePad::Impl {
		virtual ~SdlGamePadImpl() {
			if (SDL_WasInit(SDL_INIT_GAMEPAD))
				SDL_QuitSubSystem(SDL_INIT_GAMEPAD);

			XNPP_ENGINE_INFO("GamePad com SDL3 desligado.");
		}

		GamePadState GetState(PlayerIndex index, GamePadDeadZone deadZone) override;
		GamePadCapabilities GetCapabilities(PlayerIndex index) override;
		bool SetVibration(PlayerIndex index, float leftMotor, float rightMotor, float leftTrigger, float rightTrigger, int durationMs) override;
		void Init() override;
	};
}

//////////////////////////////////////////////////////////////////
// SDL MOUSE													//
//////////////////////////////////////////////////////////////////
namespace Xna {
	struct SdlMouseImpl final : public Mouse::Impl {
		~SdlMouseImpl() override {
			if (SDL_WasInit(SDL_INIT_EVENTS))
				SDL_QuitSubSystem(SDL_INIT_EVENTS);

			XNPP_ENGINE_INFO("Mouse com SDL3 desligado.");
		}

		MouseState GetState() override;
		void SetPosition(float x, float y) override;
		void Init() override;
	};	
}

//////////////////////////////////////////////////////////////////
// SDL KEYBOARD													//
//////////////////////////////////////////////////////////////////
namespace Xna {
	struct SdlKeyboardImpl final : public Keyboard::Impl {
		~SdlKeyboardImpl() override {
			if (SDL_WasInit(SDL_INIT_EVENTS))
				SDL_QuitSubSystem(SDL_INIT_EVENTS);

			XNPP_ENGINE_INFO("Teclado com SDL3 desligado.");
		}

		KeyboardState GetState() override;

		void Init() override;
	};
}