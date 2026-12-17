#pragma once

namespace Xna {
	struct Keyboard::Impl {
		virtual ~Impl() = default;
		virtual KeyboardState GetState() = 0;
		virtual void Init() = 0;
	};

	struct Mouse::Impl {
		virtual ~Impl() = default;

		virtual MouseState GetState() = 0;
		virtual void SetPosition(float x, float y) = 0;
		virtual void Init() = 0;
	};

	struct GamePad::Impl {
		virtual ~Impl() = default;

		virtual GamePadState GetState(PlayerIndex index, GamePadDeadZone deadZone) = 0;
		virtual GamePadCapabilities GetCapabilities(PlayerIndex index) = 0;
		virtual bool SetVibration(PlayerIndex index, float leftMotor, float rightMotor, float leftTrigger, float rightTrigger, int durationMs) = 0;
		virtual void Init() = 0;
	};
}