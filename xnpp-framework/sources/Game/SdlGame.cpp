#include "SdlGame.hpp"
#include <Xna/Macros/Platform.hpp>
#include <Xna/Framework/Game/GraphicsDeviceManager.hpp>

namespace Xna {
	SDL_Window* SdlGameWindowImpl::SCurrentWindow = nullptr;

	intptr_t SdlGameWindowImpl::Handle() const {
		if (!m_window)
			return 0;

#if PLATFORM_WINDOWS
		auto winPtr = SDL_GetPointerProperty(SDL_GetWindowProperties(m_window), SDL_PROP_WINDOW_WIN32_HWND_POINTER, NULL);
		return reinterpret_cast<intptr_t>(winPtr);
#elif PLATFORM_LINUX
		SDL_PropertiesID props = SDL_GetWindowProperties(m_window);
		const char* videoDriver = SDL_GetCurrentVideoDriver();

		if (SDL_strcmp(videoDriver, "x11") == 0) {
			// O Window no X11 é um número (XID), precisamos fazer o cast para void*
			auto x11Ptr = (void*)(uintptr_t)SDL_GetNumberProperty(props, SDL_PROP_WINDOW_X11_WINDOW_NUMBER, 0);
			return reinterpret_cast<intptr_t>(x11Ptr);
		}
		else if (SDL_strcmp(videoDriver, "wayland") == 0) {
			auto wPtr = SDL_GetPointerProperty(props, SDL_PROP_WINDOW_WAYLAND_SURFACE_POINTER, nullptr);
			return reinterpret_cast<intptr_t>(wPtr);
		}
#elif PLATFORM_MACOS
		SDL_PropertiesID props = SDL_GetWindowProperties(m_window);
		auto macPtr = SDL_GetPointerProperty(props, SDL_PROP_WINDOW_COCOA_WINDOW_POINTER, nullptr);
		return reinterpret_cast<intptr_t>(macPtr);
#endif	
		return 0;
	}

	intptr_t SdlGameWindowImpl::DisplayHandle() const {
#if PLATFORM_LINUX
		SDL_PropertiesID props = SDL_GetWindowProperties(m_window);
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

	bool SdlGameWindowImpl::IsWayland() const {
#if PLATFORM_LINUX
		const char* videoDriver = SDL_GetCurrentVideoDriver();

		if (!videoDriver)
			return false;

		return videoDriver && SDL_strcmp(videoDriver, "wayland") == 0;
#else
		return false;
#endif
	}

	void SdlGameWindowImpl::Title(std::string_view value) {
		if (m_window) {
			auto result = SDL_SetWindowTitle(m_window, value.data());

			XNPP_CORE_ASSERT(result, SDL_GetError());
		}

		base::Title(value);
	}

	void SdlGameWindowImpl::AllowUserResizing(bool value) {
		if (m_window) {
			auto result = SDL_SetWindowResizable(m_window, value);
			XNPP_CORE_ASSERT(result, SDL_GetError());
		}

		base::AllowUserResizing(value);
	}

	void SdlGameWindowImpl::IsMouseVisible(bool value) {
		if (m_window) {
			bool result;
			if (value)
				result = SDL_ShowCursor();
			else
				result = SDL_HideCursor();

			XNPP_CORE_ASSERT(result, SDL_GetError());
		}

		base::IsMouseVisible(value);
	}

	void SdlGameWindowImpl::IsMinimized(bool value) {
		if (m_window) {
			bool result;
			if (value) {
				result = SDL_MinimizeWindow(m_window);
				XNPP_CORE_ASSERT(result, SDL_GetError());
			}
			else {
				result = SDL_RestoreWindow(m_window);
				XNPP_CORE_ASSERT(result, SDL_GetError());
				result = SDL_RaiseWindow(m_window);
				XNPP_CORE_ASSERT(result, SDL_GetError());
			}
		}

		base::IsMinimized(value);
	}

	Rectangle SdlGameWindowImpl::ClientBounds() const {
		if (m_window) {
			int x = 0, y = 0, w = 0, h = 0;
			bool result;

			if (!IsWayland()) {
				result = SDL_GetWindowPosition(m_window, &x, &y);
				XNPP_CORE_ASSERT(result, SDL_GetError());
			}
			
			result = SDL_GetWindowSize(m_window, &w, &h);
			XNPP_CORE_ASSERT(result, SDL_GetError());

			return { x, y, w, h, };
		}

		return {};
	}

	DisplayOrientation SdlGameWindowImpl::CurrentOrientation() const {
		if (m_window) {
			auto displayId = SDL_GetDisplayForWindow(m_window);

			SDL_DisplayOrientation sdlOri = SDL_GetCurrentDisplayOrientation(displayId);

			switch (sdlOri) {
			case SDL_ORIENTATION_LANDSCAPE:
				// O Landscape do SDL significa lado direito para cima, próximo do LandscapeLeft do XNA
				return DisplayOrientation::LandscapeLeft;
			case SDL_ORIENTATION_LANDSCAPE_FLIPPED:
				// Lado esquerdo para cima, próximo do LandscapeRight do XNA
				return DisplayOrientation::LandscapeRight;
			case SDL_ORIENTATION_PORTRAIT:
				return DisplayOrientation::Portrait;
			case SDL_ORIENTATION_PORTRAIT_FLIPPED:
				// XNA não tem enum de retrato invertido, aqui retornamos Portrait ou tratamos separadamente conforme necessário
				return DisplayOrientation::Portrait;
			case SDL_ORIENTATION_UNKNOWN:
			default:
				return DisplayOrientation::Default;
			}
		}

		return DisplayOrientation::Default;
	}

	GameWindowStyle SdlGameWindowImpl::GetStyle() const {
		if (!m_window)
			return GameWindowStyle::Windowed;

		SDL_WindowFlags flags = SDL_GetWindowFlags(m_window);

		if ((flags & SDL_WINDOW_FULLSCREEN) != 0) {
			return GameWindowStyle::Fullscreen;
		}

		//((flags & SDL_WINDOW_RESIZABLE) != 0)
		return GameWindowStyle::Windowed;
	}

	void SdlGameWindowImpl::UpdateSize(int32_t w, int32_t h) {
		if (m_window)
			return;

		int width = w;
		int height = h;

		SDL_SetWindowSize(m_window, width, height);
	}

	void SdlGameWindowImpl::Update(int32_t clientWidth, int32_t clientHeight, bool fullScreen) {
		if (!m_window)
			return;

		const SDL_WindowFlags flags = SDL_GetWindowFlags(m_window);

		const bool currentFullscreen =
			(flags & SDL_WINDOW_FULLSCREEN) != 0;		

		auto result = true;

		// Alterna entre fullscreen e windowed.
		if (currentFullscreen != fullScreen)
		{
			//SDL_SetWindowFullscreen já usa borderless
			//Como implementar caso borderlesse seja false?
			result = SDL_SetWindowFullscreen(m_window, fullScreen);
			XNPP_CORE_ASSERT(result, SDL_GetError());
		}

		// Atualiza a resolução somente em modo janela.
		if (!fullScreen)
		{
			int currentWidth = 0;
			int currentHeight = 0;

			if (SDL_GetWindowSize(m_window, &currentWidth, &currentHeight))
			{
				if (currentWidth != clientWidth ||
					currentHeight != clientHeight)
				{
					result = SDL_SetWindowSize(m_window, clientWidth, clientHeight);
					XNPP_CORE_ASSERT(result, SDL_GetError());

					if (!IsWayland()) {
						result = SDL_SetWindowPosition(m_window, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED);
						XNPP_CORE_ASSERT(result, SDL_GetError());
					}					
				}
			}
		}

		base::Update(clientWidth, clientHeight, fullScreen);
	}

	void SdlGameWindowImpl::Close() {
		if (m_window) {
			SDL_DestroyWindow(m_window);
			SCurrentWindow = nullptr;
		}

		base::Close();
	}

	void SdlGameWindowImpl::Create() {
		if (m_window)
			return;

		bool result = true;

		result = SDL_Init(SDL_INIT_VIDEO);
		XNPP_CORE_ASSERT(result, SDL_GetError());

		m_window = SDL_CreateWindow(
			m_title.c_str(),
			GraphicsDeviceManager::DefaultBackBufferWidth,
			GraphicsDeviceManager::DefaultBackBufferHeight,
			NULL
		);

		XNPP_CORE_ASSERT(m_window, SDL_GetError());

		SCurrentWindow = m_window;

		if (!IsWayland()) {
			result = SDL_SetWindowPosition(m_window, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED);
			XNPP_CORE_ASSERT(result, SDL_GetError());
		}		

		if (m_isMinimized)
			IsMinimized(m_isMinimized);
		if (m_isMouseVisible)
			IsMouseVisible(m_isMouseVisible);
		if (m_allowUserResizing)
			AllowUserResizing(m_allowUserResizing);

		XNPP_ENGINE_INFO("Janela de jogo criada com sucesso.");

		base::Create();
	}
}

namespace Xna {
	int SdlGameHostImpl::SMouseWheelAccumulator = 0;

	// Guarda os handles abertos para fechamento seguro e acesso rápido por PlayerIndex
	static std::array<SDL_Gamepad*, 4> ConnectedGamepads = { nullptr, nullptr, nullptr, nullptr };

	static void OnGamepadAdded(SDL_JoystickID instanceId) {
		SDL_Gamepad* gamepad = SDL_OpenGamepad(instanceId);
		if (!gamepad) {
			SDL_Log("Falha ao abrir gamepad (ID %u): %s", instanceId, SDL_GetError());
			return;
		}

		// O SDL3 atribui automaticamente o menor player_index livre (0, 1, 2, 3...)
		int playerIdx = SDL_GetGamepadPlayerIndex(gamepad);
		if (playerIdx >= 0 && playerIdx < static_cast<int>(ConnectedGamepads.size())) {
			ConnectedGamepads[playerIdx] = gamepad;
		}
		else {
			// Mais de 4 controles conectados: fecha ou trata como excedente
			SDL_CloseGamepad(gamepad);
		}
	}

	static void OnGamepadRemoved(SDL_JoystickID instanceId) {
		// Recupera o ponteiro aberto a partir do ID da instância desconectada
		SDL_Gamepad* gamepad = SDL_GetGamepadFromID(instanceId);
		if (!gamepad) {
			return;
		}

		for (auto& slot : ConnectedGamepads) {
			if (slot == gamepad) {
				slot = nullptr;
				break;
			}
		}

		// Obrigatório chamar SDL_CloseGamepad para liberar o handle e o slot de PlayerIndex
		SDL_CloseGamepad(gamepad);
	}

	void SdlGameHostImpl::Tick() {
		SDL_Event event;
		bool running = true;

		while (running) {
			while (SDL_PollEvent(&event)) {
				switch (event.type) {
				case SDL_EVENT_QUIT:
					running = false;
					break;
				case SDL_EVENT_WINDOW_DESTROYED:
					running = false;
					break;

				case SDL_EVENT_WINDOW_FOCUS_GAINED:
				case SDL_EVENT_WINDOW_RESTORED:
					m_resume.Invoke(this, EventArgs::Empty());
					break;

				case SDL_EVENT_WINDOW_FOCUS_LOST:
				case SDL_EVENT_WINDOW_MINIMIZED:
					m_suspend.Invoke(this, EventArgs::Empty());
					break;

				case SDL_EVENT_MOUSE_WHEEL:
					// Multiplica por 120.0f para manter compatibilidade com o WHEEL_DELTA do XNA
					SMouseWheelAccumulator += event.wheel.y * 120.0f;
					break;

				case SDL_EVENT_GAMEPAD_ADDED:
					OnGamepadAdded(event.gdevice.which);
					break;

				case SDL_EVENT_GAMEPAD_REMOVED:
					OnGamepadRemoved(event.gdevice.which);
					break;

					
				}
			}

			if (m_exitRequested || !running) {
				// Fecha todos os gamepads restantes antes de encerrar a janela/SDL
				for (auto& slot : ConnectedGamepads) {
					if (slot) {
						SDL_CloseGamepad(slot);
						slot = nullptr;
					}
				}
				m_window.Close();
			}
			else {
				RunOneFrame();
			}
		}
	}
}