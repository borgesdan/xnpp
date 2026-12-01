#pragma once

#include <cstdint>
#include <Xna/Macros/Api.hpp>
#include <Xna/Framework/MathTypes.hpp>
#include <Xna/Framework/Game/GameHost.hpp>
#include <memory>

namespace Xna {
	//Identifies the state of a controller button. 
	enum class ButtonState
	{
		//The button is released.
		Released,
		//The button is pressed.
		Pressed,
	};
}

//////////////////////////////////////////////////////////////////
// KEYBOARD														//
//////////////////////////////////////////////////////////////////
namespace Xna {

	//Identifies the state of a keyboard key. 
	enum class KeyState {
		//Key is pressed.
		Up,
		//Key is released.
		Down,
	};

	//Identifies a particular key on a keyboard.
	enum class Keys : unsigned char {
		None = 0,

		Back = 0x8,
		Tab = 0x9,

		Enter = 0xd,

		Pause = 0x13,
		CapsLock = 0x14,
		Kana = 0x15,
		ImeOn = 0x16,

		Kanji = 0x19,

		ImeOff = 0x1a,
		Escape = 0x1b,
		ImeConvert = 0x1c,
		ImeNoConvert = 0x1d,

		Space = 0x20,
		PageUp = 0x21,
		PageDown = 0x22,
		End = 0x23,
		Home = 0x24,
		Left = 0x25,
		Up = 0x26,
		Right = 0x27,
		Down = 0x28,
		Select = 0x29,
		Print = 0x2a,
		Execute = 0x2b,
		PrintScreen = 0x2c,
		Insert = 0x2d,
		Delete = 0x2e,
		Help = 0x2f,
		D0 = 0x30,
		D1 = 0x31,
		D2 = 0x32,
		D3 = 0x33,
		D4 = 0x34,
		D5 = 0x35,
		D6 = 0x36,
		D7 = 0x37,
		D8 = 0x38,
		D9 = 0x39,

		A = 0x41,
		B = 0x42,
		C = 0x43,
		D = 0x44,
		E = 0x45,
		F = 0x46,
		G = 0x47,
		H = 0x48,
		I = 0x49,
		J = 0x4a,
		K = 0x4b,
		L = 0x4c,
		M = 0x4d,
		N = 0x4e,
		O = 0x4f,
		P = 0x50,
		Q = 0x51,
		R = 0x52,
		S = 0x53,
		T = 0x54,
		U = 0x55,
		V = 0x56,
		W = 0x57,
		X = 0x58,
		Y = 0x59,
		Z = 0x5a,
		LeftWindows = 0x5b,
		RightWindows = 0x5c,
		Apps = 0x5d,

		Sleep = 0x5f,
		NumPad0 = 0x60,
		NumPad1 = 0x61,
		NumPad2 = 0x62,
		NumPad3 = 0x63,
		NumPad4 = 0x64,
		NumPad5 = 0x65,
		NumPad6 = 0x66,
		NumPad7 = 0x67,
		NumPad8 = 0x68,
		NumPad9 = 0x69,
		Multiply = 0x6a,
		Add = 0x6b,
		Separator = 0x6c,
		Subtract = 0x6d,

		Decimal = 0x6e,
		Divide = 0x6f,
		F1 = 0x70,
		F2 = 0x71,
		F3 = 0x72,
		F4 = 0x73,
		F5 = 0x74,
		F6 = 0x75,
		F7 = 0x76,
		F8 = 0x77,
		F9 = 0x78,
		F10 = 0x79,
		F11 = 0x7a,
		F12 = 0x7b,
		F13 = 0x7c,
		F14 = 0x7d,
		F15 = 0x7e,
		F16 = 0x7f,
		F17 = 0x80,
		F18 = 0x81,
		F19 = 0x82,
		F20 = 0x83,
		F21 = 0x84,
		F22 = 0x85,
		F23 = 0x86,
		F24 = 0x87,

		NumLock = 0x90,
		Scroll = 0x91,

		LeftShift = 0xa0,
		RightShift = 0xa1,
		LeftControl = 0xa2,
		RightControl = 0xa3,
		LeftAlt = 0xa4,
		RightAlt = 0xa5,
		BrowserBack = 0xa6,
		BrowserForward = 0xa7,
		BrowserRefresh = 0xa8,
		BrowserStop = 0xa9,
		BrowserSearch = 0xaa,
		BrowserFavorites = 0xab,
		BrowserHome = 0xac,
		VolumeMute = 0xad,
		VolumeDown = 0xae,
		VolumeUp = 0xaf,
		MediaNextTrack = 0xb0,
		MediaPreviousTrack = 0xb1,
		MediaStop = 0xb2,
		MediaPlayPause = 0xb3,
		LaunchMail = 0xb4,
		SelectMedia = 0xb5,
		LaunchApplication1 = 0xb6,
		LaunchApplication2 = 0xb7,

		OemSemicolon = 0xba,
		OemPlus = 0xbb,
		OemComma = 0xbc,
		OemMinus = 0xbd,
		OemPeriod = 0xbe,
		OemQuestion = 0xbf,
		OemTilde = 0xc0,

		OemOpenBrackets = 0xdb,
		OemPipe = 0xdc,
		OemCloseBrackets = 0xdd,
		OemQuotes = 0xde,
		Oem8 = 0xdf,

		OemBackslash = 0xe2,

		ProcessKey = 0xe5,

		OemCopy = 0xf2,
		OemAuto = 0xf3,
		OemEnlW = 0xf4,

		Attn = 0xf6,
		Crsel = 0xf7,
		Exsel = 0xf8,
		EraseEof = 0xf9,
		Play = 0xfa,
		Zoom = 0xfb,

		Pa1 = 0xfd,
		OemClear = 0xfe,
	};

	// Garante o alinhamento correto para evitar padding indesejado pelo compilador
#pragma pack(push, 1)
	//Represents a state of keystrokes recorded by a keyboard input device. 
	struct KeyboardState final {		
	public:
		//Returns whether a specified key is currently being pressed.		
		constexpr bool IsKeyDown(Keys key) const {
			const auto k = static_cast<unsigned char>(key);

			if (k <= 0xfe) {
				const unsigned int index = k >> 5;     // k / 32
				const unsigned int bitMask = 1u << (k & 0x1f); // k % 32

				// Agora acessamos o array diretamente da union, sem reinterpret_cast!
				return (bits[index] & bitMask) != 0;
			}
			return false;
		}

		//Returns whether a specified key is currently not pressed.
		constexpr bool IsKeyUp(Keys key) const {
			return !IsKeyDown(key);
		}

		//Returns the state of a particular key. 
		KeyState operator[](Keys key) const {
			return static_cast<KeyState>(IsKeyDown(key) ? 1 : 0);
		}

		// A union permite acessar os mesmos 32 bytes de duas formas diferentes
		union {
			uint32_t bits[8]; // 8 * 32 = 256 bits
			struct {
				bool Reserved0 : 8;
				bool Back : 1;              // VK_BACK, 0x8
				bool Tab : 1;               // VK_TAB, 0x9
				bool Reserved1 : 3;
				bool Enter : 1;             // VK_RETURN, 0xD
				bool Reserved2 : 2;
				bool Reserved3 : 3;
				bool Pause : 1;             // VK_PAUSE, 0x13
				bool CapsLock : 1;          // VK_CAPITAL, 0x14
				bool Kana : 1;              // VK_KANA, 0x15
				bool ImeOn : 1;             // VK_IME_ON, 0x16
				bool Reserved4 : 1;
				bool Reserved5 : 1;
				bool Kanji : 1;             // VK_KANJI, 0x19
				bool ImeOff : 1;            // VK_IME_OFF, 0X1A
				bool Escape : 1;            // VK_ESCAPE, 0x1B
				bool ImeConvert : 1;        // VK_CONVERT, 0x1C
				bool ImeNoConvert : 1;      // VK_NONCONVERT, 0x1D
				bool Reserved7 : 2;
				bool Space : 1;             // VK_SPACE, 0x20
				bool PageUp : 1;            // VK_PRIOR, 0x21
				bool PageDown : 1;          // VK_NEXT, 0x22
				bool End : 1;               // VK_END, 0x23
				bool Home : 1;              // VK_HOME, 0x24
				bool Left : 1;              // VK_LEFT, 0x25
				bool Up : 1;                // VK_UP, 0x26
				bool Right : 1;             // VK_RIGHT, 0x27
				bool Down : 1;              // VK_DOWN, 0x28
				bool Select : 1;            // VK_SELECT, 0x29
				bool Print : 1;             // VK_PRINT, 0x2A
				bool Execute : 1;           // VK_EXECUTE, 0x2B
				bool PrintScreen : 1;       // VK_SNAPSHOT, 0x2C
				bool Insert : 1;            // VK_INSERT, 0x2D
				bool Delete : 1;            // VK_DELETE, 0x2E
				bool Help : 1;              // VK_HELP, 0x2F
				bool D0 : 1;                // 0x30
				bool D1 : 1;                // 0x31
				bool D2 : 1;                // 0x32
				bool D3 : 1;                // 0x33
				bool D4 : 1;                // 0x34
				bool D5 : 1;                // 0x35
				bool D6 : 1;                // 0x36
				bool D7 : 1;                // 0x37
				bool D8 : 1;                // 0x38
				bool D9 : 1;                // 0x39
				bool Reserved8 : 6;
				bool Reserved9 : 1;
				bool A : 1;                 // 0x41
				bool B : 1;                 // 0x42
				bool C : 1;                 // 0x43
				bool D : 1;                 // 0x44
				bool E : 1;                 // 0x45
				bool F : 1;                 // 0x46
				bool G : 1;                 // 0x47
				bool H : 1;                 // 0x48
				bool I : 1;                 // 0x49
				bool J : 1;                 // 0x4A
				bool K : 1;                 // 0x4B
				bool L : 1;                 // 0x4C
				bool M : 1;                 // 0x4D
				bool N : 1;                 // 0x4E
				bool O : 1;                 // 0x4F
				bool P : 1;                 // 0x50
				bool Q : 1;                 // 0x51
				bool R : 1;                 // 0x52
				bool S : 1;                 // 0x53
				bool T : 1;                 // 0x54
				bool U : 1;                 // 0x55
				bool V : 1;                 // 0x56
				bool W : 1;                 // 0x57
				bool X : 1;                 // 0x58
				bool Y : 1;                 // 0x59
				bool Z : 1;                 // 0x5A
				bool LeftWindows : 1;       // VK_LWIN, 0x5B
				bool RightWindows : 1;      // VK_RWIN, 0x5C
				bool Apps : 1;              // VK_APPS, 0x5D
				bool Reserved10 : 1;
				bool Sleep : 1;             // VK_SLEEP, 0x5F
				bool NumPad0 : 1;           // VK_NUMPAD0, 0x60
				bool NumPad1 : 1;           // VK_NUMPAD1, 0x61
				bool NumPad2 : 1;           // VK_NUMPAD2, 0x62
				bool NumPad3 : 1;           // VK_NUMPAD3, 0x63
				bool NumPad4 : 1;           // VK_NUMPAD4, 0x64
				bool NumPad5 : 1;           // VK_NUMPAD5, 0x65
				bool NumPad6 : 1;           // VK_NUMPAD6, 0x66
				bool NumPad7 : 1;           // VK_NUMPAD7, 0x67
				bool NumPad8 : 1;           // VK_NUMPAD8, 0x68
				bool NumPad9 : 1;           // VK_NUMPAD9, 0x69
				bool Multiply : 1;          // VK_MULTIPLY, 0x6A
				bool Add : 1;               // VK_ADD, 0x6B
				bool Separator : 1;         // VK_SEPARATOR, 0x6C
				bool Subtract : 1;          // VK_SUBTRACT, 0x6D
				bool Decimal : 1;           // VK_DECIMANL, 0x6E
				bool Divide : 1;            // VK_DIVIDE, 0x6F
				bool F1 : 1;                // VK_F1, 0x70
				bool F2 : 1;                // VK_F2, 0x71
				bool F3 : 1;                // VK_F3, 0x72
				bool F4 : 1;                // VK_F4, 0x73
				bool F5 : 1;                // VK_F5, 0x74
				bool F6 : 1;                // VK_F6, 0x75
				bool F7 : 1;                // VK_F7, 0x76
				bool F8 : 1;                // VK_F8, 0x77
				bool F9 : 1;                // VK_F9, 0x78
				bool F10 : 1;               // VK_F10, 0x79
				bool F11 : 1;               // VK_F11, 0x7A
				bool F12 : 1;               // VK_F12, 0x7B
				bool F13 : 1;               // VK_F13, 0x7C
				bool F14 : 1;               // VK_F14, 0x7D
				bool F15 : 1;               // VK_F15, 0x7E
				bool F16 : 1;               // VK_F16, 0x7F
				bool F17 : 1;               // VK_F17, 0x80
				bool F18 : 1;               // VK_F18, 0x81
				bool F19 : 1;               // VK_F19, 0x82
				bool F20 : 1;               // VK_F20, 0x83
				bool F21 : 1;               // VK_F21, 0x84
				bool F22 : 1;               // VK_F22, 0x85
				bool F23 : 1;               // VK_F23, 0x86
				bool F24 : 1;               // VK_F24, 0x87
				bool Reserved11 : 8;
				bool NumLock : 1;           // VK_NUMLOCK, 0x90
				bool Scroll : 1;            // VK_SCROLL, 0x91
				bool Reserved12 : 6;
				bool Reserved13 : 8;
				bool LeftShift : 1;         // VK_LSHIFT, 0xA0
				bool RightShift : 1;        // VK_RSHIFT, 0xA1
				bool LeftControl : 1;       // VK_LCONTROL, 0xA2
				bool RightControl : 1;      // VK_RCONTROL, 0xA3
				bool LeftAlt : 1;           // VK_LMENU, 0xA4
				bool RightAlt : 1;          // VK_RMENU, 0xA5
				bool BrowserBack : 1;       // VK_BROWSER_BACK, 0xA6
				bool BrowserForward : 1;    // VK_BROWSER_FORWARD, 0xA7
				bool BrowserRefresh : 1;    // VK_BROWSER_REFRESH, 0xA8
				bool BrowserStop : 1;       // VK_BROWSER_STOP, 0xA9
				bool BrowserSearch : 1;     // VK_BROWSER_SEARCH, 0xAA
				bool BrowserFavorites : 1;  // VK_BROWSER_FAVORITES, 0xAB
				bool BrowserHome : 1;       // VK_BROWSER_HOME, 0xAC
				bool VolumeMute : 1;        // VK_VOLUME_MUTE, 0xAD
				bool VolumeDown : 1;        // VK_VOLUME_DOWN, 0xAE
				bool VolumeUp : 1;          // VK_VOLUME_UP, 0xAF
				bool MediaNextTrack : 1;    // VK_MEDIA_NEXT_TRACK, 0xB0
				bool MediaPreviousTrack : 1;// VK_MEDIA_PREV_TRACK, 0xB1
				bool MediaStop : 1;         // VK_MEDIA_STOP, 0xB2
				bool MediaPlayPause : 1;    // VK_MEDIA_PLAY_PAUSE, 0xB3
				bool LaunchMail : 1;        // VK_LAUNCH_MAIL, 0xB4
				bool SelectMedia : 1;       // VK_LAUNCH_MEDIA_SELECT, 0xB5
				bool LaunchApplication1 : 1;// VK_LAUNCH_APP1, 0xB6
				bool LaunchApplication2 : 1;// VK_LAUNCH_APP2, 0xB7
				bool Reserved14 : 2;
				bool OemSemicolon : 1;      // VK_OEM_1, 0xBA
				bool OemPlus : 1;           // VK_OEM_PLUS, 0xBB
				bool OemComma : 1;          // VK_OEM_COMMA, 0xBC
				bool OemMinus : 1;          // VK_OEM_MINUS, 0xBD
				bool OemPeriod : 1;         // VK_OEM_PERIOD, 0xBE
				bool OemQuestion : 1;       // VK_OEM_2, 0xBF
				bool OemTilde : 1;          // VK_OEM_3, 0xC0
				bool Reserved15 : 7;
				bool Reserved16 : 8;
				bool Reserved17 : 8;
				bool Reserved18 : 3;
				bool OemOpenBrackets : 1;   // VK_OEM_4, 0xDB
				bool OemPipe : 1;           // VK_OEM_5, 0xDC
				bool OemCloseBrackets : 1;  // VK_OEM_6, 0xDD
				bool OemQuotes : 1;         // VK_OEM_7, 0xDE
				bool Oem8 : 1;              // VK_OEM_8, 0xDF
				bool Reserved19 : 2;
				bool OemBackslash : 1;      // VK_OEM_102, 0xE2
				bool Reserved20 : 2;
				bool ProcessKey : 1;        // VK_PROCESSKEY, 0xE5
				bool Reserved21 : 2;
				bool Reserved22 : 8;
				bool Reserved23 : 2;
				bool OemCopy : 1;           // 0XF2
				bool OemAuto : 1;           // 0xF3
				bool OemEnlW : 1;           // 0xF4
				bool Reserved24 : 1;
				bool Attn : 1;              // VK_ATTN, 0xF6
				bool Crsel : 1;             // VK_CRSEL, 0xF7
				bool Exsel : 1;             // VK_EXSEL, 0xF8
				bool EraseEof : 1;          // VK_EREOF, 0xF9
				bool Play : 1;              // VK_PLAY, 0xFA
				bool Zoom : 1;              // VK_ZOOM, 0xFB
				bool Reserved25 : 1;
				bool Pa1 : 1;               // VK_PA1, 0xFD
				bool OemClear : 1;          // VK_OEM_CLEAR, 0xFE
				bool Reserved26 : 1;
			};
		};
	};
#pragma pack(pop)

	// Validação em tempo de compilação para garantir que o tamanho nunca ultrapasse 256 bits (32 bytes)
	static_assert(sizeof(KeyboardState) == 32, "KeyboardState deve ter exatamente 32 bytes.");

	//Allows retrieval of keystrokes from a keyboard input device. 
	struct Keyboard {
	public:
		virtual ~Keyboard() = default;

		//Returns the current keyboard. 
		static KeyboardState GetState() {
			return s_instance->OnGetState();
		}

	protected:
		virtual KeyboardState OnGetState() = 0;

		static std::unique_ptr<Keyboard> s_instance;
	};
}

//////////////////////////////////////////////////////////////////
// MOUSE														//
//////////////////////////////////////////////////////////////////
namespace Xna {
	//Represents the state of a mouse input device, including mouse cursor position and buttons pressed.
	struct MouseState final {
		//Returns the state of the left mouse button.
		ButtonState LeftButton{ ButtonState::Released };
		//Returns the state of the middle mouse button.
		ButtonState MiddleButton{ ButtonState::Released };
		//Returns the state of the right mouse button.
		ButtonState RightButton{ ButtonState::Released };
		//Gets the cumulative mouse scroll wheel value since the game was started.
		int32_t ScroolWheelValue{ 0 };
		//Specifies the horizontal position of the mouse cursor.
		int32_t X{ 0 };
		//Returns the state of XBUTTON1.
		ButtonState XButton1{ ButtonState::Released };
		//Returns the state of XBUTTON2.
		ButtonState XButton2{ ButtonState::Released };
		//Specifies the vertical position of the mouse cursor.
		int32_t Y{ 0 };
	};

	//Allows retrieval of position and button clicks from a mouse input device. 
	class Mouse {
	public:
		virtual ~Mouse() = default;

		//Gets the current state of the mouse, including mouse position and buttons pressed. 
		static MouseState GetState(){
			return s_instance->OnGetState();
		}
		
		//Sets the position of the mouse cursor relative to the upper-left corner of the window.
		static void SetPosition(float x, float y) {
			s_instance->OnSetPosition(x, y);
		}

	protected:
		virtual MouseState OnGetState() = 0;
		virtual void OnSetPosition(float x, float y) = 0;

		static std::unique_ptr<Mouse> s_instance;
	};
}

//////////////////////////////////////////////////////////////////
// GAMEPAD														//
//////////////////////////////////////////////////////////////////
namespace Xna {
	//Specifies the game controller associated with a player.
	enum class PlayerIndex {
		//The first controller.
		One,
		//The second controller.
		Two,
		//The third controller.
		Three,
		//The fourth controller.
		Four
	};

	//Enumerates input device buttons. 
	enum class Buttons {
		A = 4096, // 0x00001000
		B = 8192, // 0x00002000
		X = 16384, // 0x00004000
		Y = 32768, // 0x00008000
		Back = 32, // 0x00000020
		Start = 16, // 0x00000010
		DPadUp = 1,
		DPadDown = 2,
		DPadLeft = 4,
		DPadRight = 8,
		LeftShoulder = 256, // 0x00000100
		RightShoulder = 512, // 0x00000200
		LeftStick = 64, // 0x00000040
		RightStick = 128, // 0x00000080
		BigButton = 2048, // 0x00000800
		LeftThumbstickLeft = 2097152, // 0x00200000
		LeftThumbstickRight = 1073741824, // 0x40000000
		LeftThumbstickDown = 536870912, // 0x20000000
		LeftThumbstickUp = 268435456, // 0x10000000
		RightThumbstickLeft = 134217728, // 0x08000000
		RightThumbstickRight = 67108864, // 0x04000000
		RightThumbstickDown = 33554432, // 0x02000000
		RightThumbstickUp = 16777216, // 0x01000000
		LeftTrigger = 8388608, // 0x00800000
		RightTrigger = 4194304, // 0x00400000
	};

	//Identifies whether buttons on an Xbox Controller are pressed or released. 
	struct GamePadButtons final {
		constexpr GamePadButtons() = default;

		constexpr GamePadButtons(
			ButtonState a,
			ButtonState b,
			ButtonState x,
			ButtonState y,
			ButtonState leftStick,
			ButtonState rightStick,
			ButtonState leftShoulder,
			ButtonState rightShoulder,
			ButtonState back,
			ButtonState start,
			ButtonState bigButton) {
			this->a = a;
			this->b = b;
			this->x = x;
			this->y = y;
			this->leftStick = leftStick;
			this->rightStick = rightStick;
			this->leftShoulder = leftShoulder;
			this->rightShoulder = rightShoulder;
			this->back = back;
			this->start = start;
			this->bigButton = bigButton;
		}

		constexpr GamePadButtons(Buttons buttons) {
			a = static_cast<Buttons>((static_cast<int>(buttons) & static_cast<int>(Buttons::A))) == Buttons::A ? ButtonState::Pressed : ButtonState::Released;
			b = static_cast<Buttons>((static_cast<int>(buttons) & static_cast<int>(Buttons::B))) == Buttons::B ? ButtonState::Pressed : ButtonState::Released;
			x = static_cast<Buttons>((static_cast<int>(buttons) & static_cast<int>(Buttons::X))) == Buttons::X ? ButtonState::Pressed : ButtonState::Released;
			y = static_cast<Buttons>((static_cast<int>(buttons) & static_cast<int>(Buttons::Y))) == Buttons::Y ? ButtonState::Pressed : ButtonState::Released;
			start = static_cast<Buttons>((static_cast<int>(buttons) & static_cast<int>(Buttons::Start))) == Buttons::Start ? ButtonState::Pressed : ButtonState::Released;
			back = static_cast<Buttons>((static_cast<int>(buttons) & static_cast<int>(Buttons::Back))) == Buttons::Back ? ButtonState::Pressed : ButtonState::Released;
			leftStick = static_cast<Buttons>((static_cast<int>(buttons) & static_cast<int>(Buttons::LeftStick))) == Buttons::LeftStick ? ButtonState::Pressed : ButtonState::Released;
			rightStick = static_cast<Buttons>((static_cast<int>(buttons) & static_cast<int>(Buttons::RightStick))) == Buttons::RightStick ? ButtonState::Pressed : ButtonState::Released;
			leftShoulder = static_cast<Buttons>((static_cast<int>(buttons) & static_cast<int>(Buttons::LeftShoulder))) == Buttons::LeftShoulder ? ButtonState::Pressed : ButtonState::Released;
			rightShoulder = static_cast<Buttons>((static_cast<int>(buttons) & static_cast<int>(Buttons::RightShoulder))) == Buttons::RightShoulder ? ButtonState::Pressed : ButtonState::Released;
			bigButton = static_cast<Buttons>((static_cast<int>(buttons) & static_cast<int>(Buttons::BigButton))) == Buttons::BigButton ? ButtonState::Pressed : ButtonState::Released;
		}

		//Identifies if the A button on the Xbox Controller is pressed. 
		constexpr ButtonState A() const { return a; }
		//Identifies if the B button on the Xbox Controller is pressed.
		constexpr ButtonState B() const { return b; }
		//Identifies if the X button on the Xbox Controller is pressed. 
		constexpr ButtonState X() const { return x; }
		//Identifies if the Y button on the Xbox Controller is pressed. 
		constexpr ButtonState Y() const { return y; }
		//Identifies if the left stick button on the Xbox Controller is pressed (the stick is "clicked" in
		constexpr ButtonState LeftStick() const { return leftStick; }
		//Identifies if the right stick button on the Xbox Controller is pressed (the stick is "clicked" in).
		constexpr ButtonState RightStick() const { return rightStick; }
		//Identifies if the left shoulder (bumper) button on the Xbox Controller is pressed.
		constexpr ButtonState LeftShoulder() const { return leftShoulder; }
		//Identifies if the right shoulder (bumper) button on the Xbox Controller is pressed.
		constexpr ButtonState RightShoulder() const { return rightShoulder; }
		//Identifies if the BACK button on the Xbox Controller is pressed. 
		constexpr ButtonState Back() const { return back; }
		//Identifies if the START button on the Xbox Controller is pressed. 
		constexpr ButtonState Start() const { return start; }
		//Identifies if the BigButton button is pressed. 
		constexpr ButtonState BigButton() const { return bigButton; }

	private:
		ButtonState a{};
		ButtonState b{};
		ButtonState x{};
		ButtonState y{};
		ButtonState leftStick{};
		ButtonState rightStick{};
		ButtonState leftShoulder{};
		ButtonState rightShoulder{};
		ButtonState back{};
		ButtonState start{};
		ButtonState bigButton{};
	};

	//Describes the type of a specified Xbox Controller. 
	enum class GamePadCapabilitiesType
	{
		//Controller is an unknown type
		Unknown = 0,
		//Controller is the Standard, Xbox 360, Xbox One, PS3, PS4, PS5 or Nintendo Switch Pro Controller
		GamePad,
		//Controller is an alternate guitar
		AlternateGuitar,
		//Controller is an Arcade stick
		ArcadeStick,
		//Controller is a big button pad
		BigButtonPad,
		//Controller is a dance pad
		DancePad,
		//Controller is a drum kit
		DrumKit,
		//Controller is a flight stick
		FlightStick,
		//Controller is a guitar
		Guitar,
		//Controller is a wheel
		Wheel,
	};

	//Describes the capabilities of an Xbox Controller, including controller type, and identifies if the controller supports voice. 
	struct GamePadCapabilities final {
		constexpr GamePadCapabilities() = default;

		constexpr GamePadCapabilities(bool isConnected, GamePadCapabilitiesType type) : isConnected(isConnected), type(type) {}

		//Indicates whether the Xbox Controller is connected.
		constexpr bool IsConnected() const { return isConnected; }
		//Gets the type of controller.
		constexpr GamePadCapabilitiesType GamePadType() const { return type; }

	private:
		GamePadCapabilitiesType type{ GamePadCapabilitiesType::Unknown };
		bool isConnected{ false };
	};

	//Identifies which directions on the directional pad of an Xbox Controller are being pressed.
	struct GamePadDPad final {
		constexpr GamePadDPad() = default;

		constexpr GamePadDPad(const ButtonState& up, const ButtonState& down,
			const ButtonState& left, const ButtonState& right) : up(up), down(down), left(left), right(right) {}

		//Identifies whether the Up direction on the Xbox Controller directional pad is pressed.
		constexpr ButtonState Up() const { return up; }
		//Identifies whether the Right direction on the Xbox Controller directional pad is pressed.
		constexpr ButtonState Right() const { return right; }
		//Identifies whether the Down direction on the Xbox Controller directional pad is pressed.
		constexpr ButtonState Down() const { return down; }
		//Identifies whether the Left direction on the Xbox Controller directional pad is pressed.
		constexpr ButtonState Left() const { return left; }

	private:
		ButtonState up{};
		ButtonState right{};
		ButtonState down{};
		ButtonState left{};
	};

	//Structure that represents the position of left and right sticks (thumbsticks) on an Xbox Controller.
	struct GamePadThumbSticks final {
		constexpr GamePadThumbSticks() = default;

		constexpr GamePadThumbSticks(Vector2 left, Vector2 right) : _left(left), _right(right) {
			clamp();
		}

		//Returns the position of the left Xbox Controller stick (thumbstick) as a 2D vector.
		constexpr Vector2 Left() const {
			return _left;
		}

		//Returns the position of the right Xbox Controller stick (thumbstick) as a 2D vector.
		constexpr Vector2 Right() const {
			return _right;
		}

		constexpr bool operator==(const GamePadThumbSticks& other) const {
			return _left == other._left && _right == other._right;
		}

	private:
		Vector2 _left{};
		Vector2 _right{};

	private:
		constexpr void clamp() {
			_left = Vector2::Min(_left, Vector2::One());
			_left = Vector2::Max(_left, -Vector2::One());
			_right = Vector2::Min(_right, Vector2::One());
			_right = Vector2::Max(_right, -Vector2::One());
		}
	};

	//Structure that defines the position of the left and right triggers on an Xbox Controller.
	struct GamePadTriggers final {
		constexpr GamePadTriggers() = default;

		constexpr GamePadTriggers(float left, float right)
			: _left(left), _right(right) {
			clamp();
		}

		//Identifies the position of the left trigger on the Xbox Controller.
		constexpr float Left() const {
			return _left;
		}

		//Identifies the position of the right trigger on the Xbox Controller.
		constexpr float Right() const {
			return _right;
		}

		constexpr bool operator==(const GamePadTriggers& other) const {
			return _left == other._left && _right == other._right;
		}

	private:
		float _left{ 0 };
		float _right{ 0 };

	private:
		void constexpr clamp() {
			_left = _left < 1.0F ? _left : 1.0F;
			_left = _left > 0.0F ? _left : 0.0F;
			_right = _right < 1.0F ? _right : 1.0F;
			_right = _right > 0.0F ? _right : 0.0F;
		}
	};

	//Represents specific information about the state of an Xbox Controller, including the current state of buttons and sticks.
	struct GamePadState final {
		constexpr GamePadState() = default;

		constexpr GamePadState(
			GamePadThumbSticks sticks,
			GamePadTriggers triggers,
			GamePadButtons buttons,
			GamePadDPad dpad, bool isConnected
		) : buttons(buttons), dpad(dpad), triggers(triggers), thumbSticks(sticks), isConnected(isConnected) {}

		//Determines whether specified input device buttons are pressed in this GamePadState.
		constexpr bool IsButtonDown(Buttons button) const {
			switch (button)
			{
			case Buttons::A:
				return this->Buttons().A() == ButtonState::Pressed;
			case Buttons::B:
				return this->Buttons().B() == ButtonState::Pressed;
			case Buttons::X:
				return this->Buttons().X() == ButtonState::Pressed;
			case Buttons::Y:
				return this->Buttons().Y() == ButtonState::Pressed;
			case Buttons::Back:
				return this->Buttons().Back() == ButtonState::Pressed;
			case Buttons::Start:
				return this->Buttons().Start() == ButtonState::Pressed;
			case Buttons::DPadUp:
				return this->Dpad().Up() == ButtonState::Pressed;
			case Buttons::DPadDown:
				return this->Dpad().Down() == ButtonState::Pressed;
			case Buttons::DPadLeft:
				return this->Dpad().Left() == ButtonState::Pressed;
			case Buttons::DPadRight:
				return this->Dpad().Right() == ButtonState::Pressed;
			case Buttons::LeftShoulder:
				return this->Buttons().LeftShoulder() == ButtonState::Pressed;
			case Buttons::RightShoulder:
				return this->Buttons().RightShoulder() == ButtonState::Pressed;
			case Buttons::LeftStick:
				return this->Buttons().LeftStick() == ButtonState::Pressed;
			case Buttons::RightStick:
				return this->Buttons().RightStick() == ButtonState::Pressed;
			case Buttons::BigButton:
				return this->Buttons().BigButton() == ButtonState::Pressed;
			case Buttons::LeftThumbstickLeft:
				return this->ThumbSticks().Left().X < 0.5F;
			case Buttons::LeftThumbstickRight:
				return this->ThumbSticks().Left().X > 0.5F;
			case Buttons::LeftThumbstickDown:
				return this->ThumbSticks().Left().Y > 0.5F;
			case Buttons::LeftThumbstickUp:
				return this->ThumbSticks().Left().Y < 0.5F;
			case Buttons::RightThumbstickLeft:
				return this->ThumbSticks().Right().X < 0.5F;
			case Buttons::RightThumbstickRight:
				return this->ThumbSticks().Right().X > 0.5F;
			case Buttons::RightThumbstickDown:
				return this->ThumbSticks().Right().Y > 0.5F;
			case Buttons::RightThumbstickUp:
				return this->ThumbSticks().Right().Y < 0.5F;
			case Buttons::LeftTrigger:
				return this->Triggers().Left() > 0.5F;
			case Buttons::RightTrigger:
				return this->Triggers().Right() > 0.5F;
			default:
				return false;
			}
		}

		//Determines whether specified input device buttons are up (not pressed) in this GamePadState.
		constexpr bool IsButtonUp(Buttons button) const {
			return !IsButtonDown(button);
		}

		//Returns a structure that identifies what buttons on the Xbox controller are pressed.
		constexpr GamePadButtons Buttons() const { return buttons; }
		//Returns a structure that identifies what directions of the directional pad on the Xbox Controller are pressed.
		constexpr GamePadDPad Dpad() const { return dpad; }
		//Indicates whether the Xbox Controller is connected.
		constexpr bool IsConnected() const { return isConnected; }
		//Returns a structure that indicates the position of the Xbox Controller sticks (thumbsticks).
		constexpr GamePadThumbSticks ThumbSticks() const { return thumbSticks; }
		//Returns a structure that identifies the position of triggers on the Xbox controller.
		constexpr GamePadTriggers Triggers() const { return triggers; }

	private:
		GamePadButtons buttons{};
		GamePadDPad dpad{};
		bool isConnected{ false };
		GamePadThumbSticks thumbSticks{};
		GamePadTriggers triggers{};
	};

	//Specifies a type of dead zone processing to apply to Xbox Controller analog sticks when calling GetState. 
	enum class GamePadDeadZone {
		//The X and Y positions of each stick are compared against the dead zone independently. This setting is the default when calling GetState.
		IndependentAxes,
		//The combined X and Y position of each stick is compared to the dead zone. 
		//This provides better control than IndependentAxes when the stick is used as a two-dimensional control surface, such as when controlling a character's view in a first-person game.
		Circular,
		//The values of each stick are not processed and are returned by GetState as "raw" values. This is best if you intend to implement your own dead zone processing.
		None,
	};

	//Allows retrieval of user interaction with an Xbox Controller and setting of controller vibration motors.
	class GamePad {
	public:
		virtual ~GamePad() = default;

		//Gets the current state of a game pad controller. As an option, it specifies a dead zone processing method for the analog sticks.
		static GamePadState GetState(PlayerIndex index, GamePadDeadZone deadZone = GamePadDeadZone::IndependentAxes) {
			s_instance->OnGetState(index, deadZone);
		}

		//Retrieves the capabilities of an Xbox Controller.
		static GamePadCapabilities GetCapabilities(PlayerIndex index) {
			s_instance->OnGetCapabilities(index);
		}

		//Sets the vibration motor speeds on an Xbox Controller.
		//leftMotor: The speed of the left motor, between 0.0 and 1.0.This motor is a low - frequency motor.
		//rightMotor: The speed of the right motor, between 0.0 and 1.0. This motor is a high-frequency motor.
		static bool SetVibration(PlayerIndex index, float leftMotor, float rightMotor, float leftTrigger = 0, float rightTrigger = 0, int durationMs = 60000) {
			s_instance->OnSetVibration(index, leftMotor, rightMotor, leftTrigger, rightTrigger, durationMs);
		}

	protected:
		//Gets the current state of a game pad controller. As an option, it specifies a dead zone processing method for the analog sticks.
		virtual GamePadState OnGetState(PlayerIndex index, GamePadDeadZone deadZone = GamePadDeadZone::IndependentAxes) = 0;
		//Retrieves the capabilities of an Xbox Controller.
		virtual GamePadCapabilities OnGetCapabilities(PlayerIndex index) = 0;
		//Sets the vibration motor speeds on an Xbox Controller.
		//leftMotor: The speed of the left motor, between 0.0 and 1.0.This motor is a low - frequency motor.
		//rightMotor: The speed of the right motor, between 0.0 and 1.0. This motor is a high-frequency motor.
		virtual bool OnSetVibration(PlayerIndex index, float leftMotor, float rightMotor, float leftTrigger = 0, float rightTrigger = 0, int durationMs = 60000) = 0;

	protected:
		static std::unique_ptr<GamePad> s_instance;
	};
}