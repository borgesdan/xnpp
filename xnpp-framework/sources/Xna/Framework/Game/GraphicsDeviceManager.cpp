#include "Xna/Framework/Game/GraphicsDeviceManager.hpp"
#include "Xna/Framework/Game/Game.hpp"
#include <algorithm>
#include <Xna/CSharp/Platform.hpp>
#include <Xna/Macros/CoreAssert.hpp>
#include <cmath>
#include <Xna/Framework/Game/GameWindow.hpp>
#include <Xna/Framework/Game/GameServiceContainer.hpp>

//Helpers
namespace Xna {
	static DisplayOrientation ChooseOrientation(DisplayOrientation orientation, int32_t width, int32_t height, bool allowLandscapeLeftAndRight) {
		if (((int)orientation & ((int)DisplayOrientation::LandscapeLeft | (int)DisplayOrientation::LandscapeRight | (int)DisplayOrientation::Portrait)) != 0)
			return orientation;

		if (width > height) {
			if (allowLandscapeLeftAndRight) {
				return static_cast<DisplayOrientation>((int)DisplayOrientation::LandscapeLeft | (int)DisplayOrientation::LandscapeRight);
			}

			return DisplayOrientation::LandscapeLeft;
		}

		return DisplayOrientation::Portrait;
	}
}

namespace Xna {
	GraphicsDeviceManager::~GraphicsDeviceManager() {
		game->Window()->ClientSizeChanged().Remove(eventTokens[0]);
		game->Window()->OrientationChanged().Remove(eventTokens[1]);
		
		game->Services()->RemoveService<IGraphicsDeviceManager>();
		game->Services()->RemoveService<IGraphicsDeviceService>();

		XNPP_ENGINE_INFO("GraphicsDeviceManager destruido.");
		XNPP_ENGINE_INFO("->x[E]: removidos eventos se adicionado.");
		XNPP_ENGINE_INFO("->x[S]: removidos servicos se adicionado.");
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

		XNPP_ENGINE_INFO("->[E]: GraphicsDeviceManager se registrou nos eventos da janela.");

		game->Services()->AddService<IGraphicsDeviceManager, GraphicsDeviceManager>(this);
		game->Services()->AddService<IGraphicsDeviceService, GraphicsDeviceManager>(this);

		XNPP_ENGINE_INFO("->[S]: GraphicsDeviceManager se registrou nos servicos do jogo.");

		isInitialized = true;
	}

	void GraphicsDeviceManager::ApplyChanges() {
		if (device.GetImpl() && !isDeviceDirty)
			return;

		XNPP_ENGINE_INFO("Aplicando mudanças no dispositivo gráfico.");

		ChangeDevice(false);
	}

	void GraphicsDeviceManager::ToggleFullScreen() {
		const auto isFullScreen = IsFullScreen();
		IsFullScreen(!isFullScreen);

		XNPP_ENGINE_INFO("Modo fullscreen alterado.");

		ChangeDevice(false);
	}

	void GraphicsDeviceManager::GameWindowClientSizeChanged(void* sender, EventArgs e) {
		XNPP_ENGINE_INFO("[E]->: Callback do evento ClientSizeChanged, da janela de jogo, foi chamado em GraphicsDeviceManager.");

		auto clientBounds = game->Window()->ClientBounds();

		if (inDeviceTransition || (clientBounds.Height == 0 && clientBounds.Width == 0))
			return;

		resizedBackBufferWidth = clientBounds.Width;
		resizedBackBufferHeight = clientBounds.Height;
		useResizedBackBuffer = true;

		ChangeDevice(false);
	}

	void GraphicsDeviceManager::GameWindowOrientationChanged(void* sender, EventArgs e) {
		XNPP_ENGINE_INFO("[E]->: Callback do evento OrientationChanged, da janela de jogo, foi chamado em GraphicsDeviceManager.");

		auto clientBounds = game->Window()->ClientBounds();
		auto orientation = game->Window()->CurrentOrientation();

		if (inDeviceTransition || (clientBounds.Height == 0 && clientBounds.Width == 0) || orientation == currentWindowOrientation)
			return;

		ChangeDevice(false);
	}

	bool GraphicsDeviceManager::EnsureDevice() {
		return device.GetImpl() && EnsureDevicePlatform();
	}

	void GraphicsDeviceManager::CreateDevice(GraphicsDeviceInformation& newInfo) {
		XNPP_ENGINE_INFO("Criando dispositivo grafico.");

		device.Dispose();

		OnPreparingDeviceSettings(this, PreparingDeviceSettingsEventArgs(&newInfo));
		MassagePresentParameters(newInfo.PresentationParameters);

		device = Xna::GraphicsDevice(newInfo.PresentationParameters);

		OnDeviceCreated(this, EventArgs::Empty());
	}

	void GraphicsDeviceManager::ChangeDevice(bool forceCreate) {
		inDeviceTransition = true;

		const auto preferredBbWidth = PreferredBackBufferWidth();
		const auto preferredBbHeight = PreferredBackBufferHeight();

		auto orientation = ChooseOrientation(supportedOrientations, preferredBbWidth, preferredBbHeight, true);

		auto window = game->Window();
		window->SetSupportedOrientations(orientation);

		auto bestDevice = FindBestDevice(forceCreate);
		window->BeginScreenDeviceChange(bestDevice.PresentationParameters.IsFullScreen);

		bool createFlag = true;

		if (!forceCreate && device.GetImpl()) {
			OnPreparingDeviceSettings(this, PreparingDeviceSettingsEventArgs(&bestDevice));

			MassagePresentParameters(bestDevice.PresentationParameters);
			device.Reset(bestDevice.PresentationParameters);

			createFlag = false;
		}

		if (createFlag)
			CreateDevice(bestDevice);

		auto& presentationParameters = device.PresentationParameters();
		isReallyFullScreen = presentationParameters.IsFullScreen;

		const auto clientBounds = window->ClientBounds();
		auto clientWidth = clientBounds.Width;
		auto clientHeight = clientBounds.Height;

		if (presentationParameters.BackBufferWidth != 0)
			clientWidth = presentationParameters.BackBufferWidth;

		if (presentationParameters.BackBufferHeight != 0)
			clientHeight = presentationParameters.BackBufferHeight;

		isDeviceDirty = false;

		window->EndScreenDeviceChange(clientWidth, clientHeight);

		currentWindowOrientation = window->CurrentOrientation();
		inDeviceTransition = false;
	}

	void GraphicsDeviceManager::MassagePresentParameters(PresentationParameters& pp) const {
		if (pp.IsFullScreen)
			return;

		if (pp.BackBufferWidth == 0)
			pp.BackBufferWidth = 1;
		if (pp.BackBufferHeight == 0)
			pp.BackBufferHeight = 1;
	}

	GraphicsDeviceInformation GraphicsDeviceManager::FindBestDevice(bool anySuitableDevice) {
		return FindBestPlatformDevice(anySuitableDevice);
	}

	void GraphicsDeviceManager::RankDevices(std::vector<GraphicsDeviceInformation>& foundDevices) {
		RankDevicesPlatform(foundDevices);
	}

	void GraphicsDeviceManager::HandleDeviceReset(void* sender, EventArgs e) {
		OnDeviceReset(this, EventArgs::Empty());
	}

	void GraphicsDeviceManager::OnDeviceCreated(void* sender, EventArgs e) const {
		events->deviceCreated.Invoke(sender, e);
	}

	void GraphicsDeviceManager::OnDeviceReset(void* sender, EventArgs e) const {
		events->deviceReset.Invoke(sender, e);
	}

	void GraphicsDeviceManager::OnPreparingDeviceSettings(void* sender, PreparingDeviceSettingsEventArgs const& e) const {
		events->preparingDeviceSettings.Invoke(sender, e);
	}

	bool GraphicsDeviceManager::BeginDraw() {
		if (!EnsureDevice())
			return false;

		beginDrawOk = true;

		return true;
	}

	void GraphicsDeviceManager::EndDraw() {
		if (!beginDrawOk)
			return;

		if (!device.GetImpl())
			return;

		device.Present();
	}

	void GraphicsDeviceManager::RankDevicesPlatform(std::vector<GraphicsDeviceInformation>& foundDevices) {
		std::sort(foundDevices.begin(), foundDevices.end(), GraphicsDeviceInformationComparer(this));
	}

	GraphicsDeviceInformation GraphicsDeviceManager::FindBestPlatformDevice(bool anySuitableDevice) {
		auto foundDevices = std::vector<GraphicsDeviceInformation>();
		AddDevices(anySuitableDevice, foundDevices);

		if (foundDevices.empty() && PreferMultiSampling())
		{
			PreferMultiSampling(false);
			AddDevices(anySuitableDevice, foundDevices);
		}

		XNPP_CORE_ASSERT(!foundDevices.empty(), "No compatible devices");

		RankDevices(foundDevices);

		XNPP_CORE_ASSERT(!foundDevices.empty(), "No compatible devices after ranking.");

		return foundDevices[0];
	}

	void GraphicsDeviceManager::AddDevices(bool anySuitableDevice, std::vector<GraphicsDeviceInformation>& foundDevices) {
		auto handle = game->Window()->Handle();
		auto displayHandle = game->Window()->DisplayHandle();
		auto adapters = GraphicsAdapter::Adapters();

		for (auto& adapter : adapters) {
			auto baseDeviceInfo = GraphicsDeviceInformation();

			baseDeviceInfo.Adapter = adapter;
			baseDeviceInfo.PresentationParameters.DeviceWindowHandle = handle;
			baseDeviceInfo.PresentationParameters.DeviceDisplayHandle = displayHandle;
			baseDeviceInfo.PresentationParameters.MultiSampleCount = 0;
			baseDeviceInfo.PresentationParameters.IsFullScreen = IsFullScreen();

			auto synchroV = SynchronizeWithVerticalRetrace();

			baseDeviceInfo.PresentationParameters.PresentationInterval = synchroV ? PresentationInterval::One : PresentationInterval::Immediate;

			AddDevices(*adapter, adapter->CurrentDisplayMode(), baseDeviceInfo, foundDevices);

			if (IsFullScreen())
			{
				auto& modes = adapter->SupportedDisplayModes();
				for (auto& supportedDisplayMode : modes)
				{
					if (supportedDisplayMode.Width >= 640 && supportedDisplayMode.Height >= 480)
						AddDevices(*adapter, supportedDisplayMode, baseDeviceInfo, foundDevices);
				}
			}
		}
	}

	void GraphicsDeviceManager::AddDevices(GraphicsAdapter const& adapter, DisplayMode const& mode, GraphicsDeviceInformation const& baseDeviceInfo, std::vector<GraphicsDeviceInformation>& foundDevices) const {
		auto deviceInformation = baseDeviceInfo;

		if (IsFullScreen())
		{
			deviceInformation.PresentationParameters.BackBufferWidth = mode.Width;
			deviceInformation.PresentationParameters.BackBufferHeight = mode.Height;
		}
		else if (useResizedBackBuffer)
		{
			deviceInformation.PresentationParameters.BackBufferWidth = resizedBackBufferWidth;
			deviceInformation.PresentationParameters.BackBufferHeight = resizedBackBufferHeight;
		}
		else
		{
			deviceInformation.PresentationParameters.BackBufferWidth = PreferredBackBufferWidth();
			deviceInformation.PresentationParameters.BackBufferHeight = PreferredBackBufferHeight();
		}

		if (std::find(foundDevices.begin(), foundDevices.end(), deviceInformation) != foundDevices.end())
			return;

		foundDevices.push_back(deviceInformation);
	}

	bool GraphicsDeviceManager::EnsureDevicePlatform() const {
		if (isReallyFullScreen)
			return false;

		return true;
	}

	bool GraphicsDeviceInformationComparer::operator()(GraphicsDeviceInformation const& d1, GraphicsDeviceInformation const& d2) const {
		const auto& presentationParameters1 = d1.PresentationParameters;
		const auto& presentationParameters2 = d2.PresentationParameters;

		if (presentationParameters1.IsFullScreen != presentationParameters2.IsFullScreen)
			return graphics->IsFullScreen() == presentationParameters1.IsFullScreen;

		const auto num1 = RankFormat(presentationParameters1.BackBufferFormat);
		const auto num2 = RankFormat(presentationParameters2.BackBufferFormat);

		if (num1 != num2)
			return num1 < num2;

		if (presentationParameters1.MultiSampleCount != presentationParameters2.MultiSampleCount)
			return presentationParameters1.MultiSampleCount < presentationParameters2.MultiSampleCount;

		const auto num3 = graphics->PreferredBackBufferWidth() == 0
			|| graphics->PreferredBackBufferHeight() == 0
			? static_cast<float>(GraphicsDeviceManager::DefaultBackBufferWidth) / static_cast<float>(GraphicsDeviceManager::DefaultBackBufferHeight)
			: static_cast<float>(graphics->PreferredBackBufferWidth()) / static_cast<float>(graphics->PreferredBackBufferHeight());

		const auto num4 = (float)presentationParameters1.BackBufferWidth / (float)presentationParameters1.BackBufferHeight;
		const auto num5 = (float)presentationParameters2.BackBufferWidth / (float)presentationParameters2.BackBufferHeight;
		const auto num6 = std::abs(num4 - num3);
		const auto num7 = std::abs(num5 - num3);

		if ((double)std::abs(num6 - num7) > 0.20000000298023224)
			return num6 < num7 ? 1 : -1;

		int num8{ 0 };
		int num9{ 0 };

		if (graphics->IsFullScreen())
		{
			if (graphics->PreferredBackBufferWidth() == 0 || graphics->PreferredBackBufferHeight() == 0)
			{
				const auto adapter1 = d1.Adapter;
				num8 = adapter1->CurrentDisplayMode().Width * adapter1->CurrentDisplayMode().Height;
				const auto& adapter2 = d2.Adapter;
				num9 = adapter2->CurrentDisplayMode().Width * adapter2->CurrentDisplayMode().Height;
			}
			else
				num8 = num9 = graphics->PreferredBackBufferWidth() * graphics->PreferredBackBufferHeight();
		}
		else
			num8 = graphics->PreferredBackBufferWidth() == 0
			|| graphics->PreferredBackBufferHeight() == 0
			? (num9 = GraphicsDeviceManager::DefaultBackBufferWidth * GraphicsDeviceManager::DefaultBackBufferHeight)
			: (num9 = graphics->PreferredBackBufferWidth() * graphics->PreferredBackBufferHeight());

		const auto num10 = std::abs(presentationParameters1.BackBufferWidth * presentationParameters1.BackBufferHeight - num8);
		const auto num11 = std::abs(presentationParameters2.BackBufferWidth * presentationParameters2.BackBufferHeight - num9);
		if (num10 != num11)
			return num10 < num11;

		if (d1.Adapter != d2.Adapter)
		{
			if (d1.Adapter->Description().isDefaultAdapter)
				return true;
			if (d2.Adapter->Description().isDefaultAdapter)
				return false;
		}

		return false;
	}
}