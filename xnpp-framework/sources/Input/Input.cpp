#include "SdlInput.hpp"

//////////////////////////////////////////////////////////////////
// KEYBOARD														//
//////////////////////////////////////////////////////////////////
namespace Xna {	
	std::unique_ptr<Keyboard> Keyboard::s_instance = nullptr;

	KeyboardState Keyboard::GetState() {
		return s_instance->m_impl->GetState();
	}


	void Keyboard::Initialize() {
		s_instance = std::unique_ptr<Keyboard>(new Keyboard());
		s_instance->m_impl->Init();
	}

	void Keyboard::Shutdown() {
		s_instance = nullptr;
	}

	Keyboard::Keyboard() {
		m_impl = std::make_unique<SdlKeyboardImpl>();
	}

	Keyboard::~Keyboard() = default;
}

//////////////////////////////////////////////////////////////////
// MOUSE														//
//////////////////////////////////////////////////////////////////
namespace Xna {
	std::unique_ptr<Mouse> Mouse::s_instance = nullptr;

	Mouse::Mouse() {
		m_impl = std::make_unique<SdlMouseImpl>();
	}

	Mouse::~Mouse() = default;

	void Mouse::SetPosition(float x, float y) {
		s_instance->m_impl->SetPosition(x, y);
	}

	MouseState Mouse::GetState() {
		return s_instance->m_impl->GetState();
	}

	void Mouse::Shutdown() {
		s_instance = nullptr;
	}

	void Mouse::Initialize() {
		s_instance = std::unique_ptr<Mouse>(new Mouse());
		s_instance->m_impl->Init();
	}
}

//////////////////////////////////////////////////////////////////
// GAMEPAD														//
//////////////////////////////////////////////////////////////////
namespace Xna {
	std::unique_ptr<GamePad> GamePad::s_instance = nullptr;

	GamePad::GamePad() {
		m_impl = std::make_unique<SdlGamePadImpl>();
	}

	GamePad::~GamePad() = default;
	
	GamePadState GamePad::GetState(PlayerIndex index, GamePadDeadZone deadZone) {
		return s_instance->m_impl->GetState(index, deadZone);
	}

	GamePadCapabilities GamePad::GetCapabilities(PlayerIndex index) {
		return s_instance->m_impl->GetCapabilities(index);
	}

	bool GamePad::SetVibration(PlayerIndex index, float leftMotor, float rightMotor, float leftTrigger, float rightTrigger, int durationMs) {
		return s_instance->m_impl->SetVibration(index, leftMotor, rightMotor, leftTrigger, rightTrigger, durationMs);
	}

	void GamePad::Shutdown() {
		s_instance = nullptr;
	}

	void GamePad::Initialize() {
		s_instance = std::unique_ptr<GamePad>(new GamePad());
		s_instance->m_impl->Init();
	}
}