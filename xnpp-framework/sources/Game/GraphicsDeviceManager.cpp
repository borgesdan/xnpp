#include "Xna/Framework/Game/GraphicsDeviceManager.hpp"
#include "Xna/Framework/Game/Game.hpp"
#include "../pch.hpp"

namespace Xna {
	GraphicsDeviceManager::GraphicsDeviceManager(Game* game, GameWindow* window, GameServiceContainer* services) : game(game) {
		XNPP_CORE_ASSERT(game && window && services, "Argument is null");

		eventTokens[0] = window->ClientSizeChanged().Add([this](void* sender, EventArgs const& e) {
			GameWindowClientSizeChanged(sender, e);
			});

		eventTokens[1] = window->OrientationChanged().Add([this](void* sender, EventArgs const& e) {
			GameWindowOrientationChanged(sender, e);
			});

		services->AddService<IGraphicsDeviceManager, GraphicsDeviceManager>(this);
		services->AddService<IGraphicsDeviceService, GraphicsDeviceManager>(this);

		isInitialized = true;
	}

	GraphicsDeviceManager::~GraphicsDeviceManager() {
		auto window = game->Window();

		if (window) {
			window->ClientSizeChanged().Remove(eventTokens[0]);
			window->OrientationChanged().Remove(eventTokens[1]);
		}

		auto services = game->Services();

		if (services) {
			services->RemoveService<IGraphicsDeviceManager>();
			services->RemoveService<IGraphicsDeviceService>();
		}
	}

	void GraphicsDeviceManager::Init() {
		if (isInitialized)
			return;

		eventTokens[0] = game->Window()->ClientSizeChanged().Add([this](void* sender, EventArgs const& e) {
			GameWindowClientSizeChanged(sender, e);
			});

		eventTokens[1] = game->Window()->OrientationChanged().Add([this](void* sender, EventArgs const& e) {
			GameWindowOrientationChanged(sender, e);
			});

		game->Services()->AddService<IGraphicsDeviceManager, GraphicsDeviceManager>(this);
		game->Services()->AddService<IGraphicsDeviceService, GraphicsDeviceManager>(this);

		isInitialized = true;
	}

	void GraphicsDeviceManager::ApplyChanges() {
		if (device.GetImpl() && !isDeviceDirty)
			return;

		XNPP_ENGINE_INFO("Aplicando mudanças no dispositivo gráfico.");

		ChangeDevice();
	}

	void GraphicsDeviceManager::ToggleFullScreen() {
		const auto isFullScreen = IsFullScreen();
		IsFullScreen(!isFullScreen);

		XNPP_ENGINE_INFO("Modo fullscreen alterado.");

		ChangeDevice();
	}

	void GraphicsDeviceManager::GameWindowClientSizeChanged(void* sender, EventArgs e) {
		XNPP_ENGINE_INFO("[E]->: Callback do evento ClientSizeChanged, da janela de jogo, foi chamado em GraphicsDeviceManager.");

		auto clientBounds = game->Window()->ClientBounds();

		if (inDeviceTransition || (clientBounds.Height == 0 && clientBounds.Width == 0))
			return;

		resizedBackBufferWidth = clientBounds.Width;
		resizedBackBufferHeight = clientBounds.Height;
		useResizedBackBuffer = true;

		ChangeDevice();
	}

	void GraphicsDeviceManager::GameWindowOrientationChanged(void* sender, EventArgs e) {
		XNPP_ENGINE_INFO("[E]->: Callback do evento OrientationChanged, da janela de jogo, foi chamado em GraphicsDeviceManager.");

		auto clientBounds = game->Window()->ClientBounds();
		auto orientation = game->Window()->CurrentOrientation();

		if (inDeviceTransition || (clientBounds.Height == 0 && clientBounds.Width == 0) || orientation == currentWindowOrientation)
			return;

		ChangeDevice();
	}

	bool GraphicsDeviceManager::EnsureDevice() {
		return device.GetImpl();
	}

	void GraphicsDeviceManager::CreateDevice(PresentationParameters const& pp) {
		XNPP_ENGINE_INFO("Criando dispositivo grafico...");

		device.Dispose();

		device = Xna::GraphicsDevice(pp);

		OnDeviceCreated(this, EventArgs::Empty());
	}

	void GraphicsDeviceManager::ChangeDevice() {
		inDeviceTransition = true;

		PresentationParameters pp{};
		pp.BackBufferFormat = backBufferFormat;
		pp.BackBufferHeight = backBufferHeight;
		pp.BackBufferWidth = backBufferWidth;
		pp.DepthStencilFormat = depthStencilFormat;
		pp.IsFullScreen = isFullScreen;
		pp.MultiSampleCount = 0;

		auto window = game->Window();

		pp.DeviceDisplayHandle = window->DisplayHandle();
		pp.DeviceWindowHandle = window->Handle();
		pp.IsWayland = window->IsWayland();

		window->ChangeScreen(
			pp.BackBufferWidth,
			pp.BackBufferHeight,
			pp.IsFullScreen);

		auto bounds = window->ClientBounds();
		pp.BackBufferWidth = bounds.Width;
		pp.BackBufferHeight = bounds.Height;

		XNPP_ENGINE_INFO("Parametros de apresentacao definidos.");
		XNPP_ENGINE_TRACE("Backbuffer w: {0}, h: {1}", pp.BackBufferWidth, pp.BackBufferHeight);
		XNPP_ENGINE_TRACE("Is fullscreen? '{0}'", pp.IsFullScreen ? "Y" : "N");
		XNPP_ENGINE_TRACE("Window handle: '{0}'", pp.DeviceWindowHandle);
		XNPP_ENGINE_TRACE("Display handle: '{0}'", pp.DeviceDisplayHandle);
		XNPP_ENGINE_TRACE("Is wayland: '{0}'", pp.IsFullScreen ? "Y" : "N");

		//Reset
		if (device.GetImpl()) {
			device.Reset(pp);
			OnDeviceReset(this, EventArgs::Empty());
		}
		else {
			CreateDevice(pp);
		}

		isDeviceDirty = false;
		currentWindowOrientation = window->CurrentOrientation();
		inDeviceTransition = false;
	}	

	void GraphicsDeviceManager::OnDeviceCreated(void* sender, EventArgs e) {
		deviceCreated.Invoke(sender, e);
	}

	void GraphicsDeviceManager::OnDeviceReset(void* sender, EventArgs e) {
		deviceReset.Invoke(sender, e);
	}

	bool GraphicsDeviceManager::BeginDraw() {
		return true;
	}

	void GraphicsDeviceManager::EndDraw() {
		if (!device.GetImpl())
			return;

		device.Present();
	}	
}