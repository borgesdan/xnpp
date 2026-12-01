#pragma once

#include <Xna/Framework/Input/Input.hpp>
#include <SDL3/SDL.h>

//////////////////////////////////////////////////////////////////
// SDL GAMEPAD													//
//////////////////////////////////////////////////////////////////
namespace Xna {	
	struct SdlGamePad : public GamePad {
		~SdlGamePad() override = default;

		static void Initialize();
		static void Shutdown() {
			s_instance.reset();
		}

		GamePadState OnGetState(PlayerIndex index, GamePadDeadZone deadZone = GamePadDeadZone::IndependentAxes) override;		
		GamePadCapabilities OnGetCapabilities(PlayerIndex index) override;
		bool OnSetVibration(PlayerIndex index, float leftMotor, float rightMotor, float leftTrigger = 0, float rightTrigger = 0, int durationMs = 60000) override;
	};

}

//////////////////////////////////////////////////////////////////
// SDL MOUSE													//
//////////////////////////////////////////////////////////////////
namespace Xna {
	struct SdlMouse : public Mouse {
		~SdlMouse() override = default;
		static void Initialize();
		static void Shutdown() {
			s_instance.reset();
		}

		MouseState OnGetState() override;
		void OnSetPosition(float x, float y) override;
	};
}

//////////////////////////////////////////////////////////////////
// SDL KEYBOARD													//
//////////////////////////////////////////////////////////////////
namespace Xna {
	struct SdlKeyboard : public Keyboard {
		~SdlKeyboard() override = default;
		
		static void Initialize();
		
		static void Shutdown() {
			s_instance.reset();
		}

		KeyboardState OnGetState() override;
	};

}