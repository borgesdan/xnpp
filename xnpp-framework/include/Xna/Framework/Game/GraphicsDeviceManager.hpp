#pragma once

#include "Xna/Framework/Game/Game.hpp"
#include <Xna/Framework/Graphics/Graphics.hpp>
#include "Xna/Macros/Api.hpp"
#include <cstdint>
#include <memory>
#include <Xna/CSharp/TimeSpan.hpp>
#include <array>

namespace Xna {
	class Game;

	//Holds the settings for creating a graphics device on Windows.
	class GraphicsDeviceInformation {
	public:
		//Initializes a new instance of this class.
		GraphicsDeviceInformation() = default;

		//Specifies which graphics adapter to create the device on.
		GraphicsAdapter* Adapter;
		//Specifies the presentation parameters to use when creating a graphics device.
		Xna::PresentationParameters PresentationParameters;

		bool operator==(const GraphicsDeviceInformation& other) const noexcept = default;
	};

	//Defines the interface for an object that manages a GraphicsDevice.
	class IGraphicsDeviceManager {
	public:
		virtual ~IGraphicsDeviceManager() = default;
		//Called to ensure that the device manager has created a valid device.
		virtual void CreateDevice() = 0;
		//Starts the drawing of a frame.
		virtual bool BeginDraw() = 0;
		//Called by the game at the end of drawing; presents the final rendering.
		virtual void EndDraw() = 0;
	};

	struct PreparingDeviceSettingsEventArgs : public EventArgs {
		PreparingDeviceSettingsEventArgs(GraphicsDeviceInformation* graphicsDeviceInformation)
			: graphicsDeviceInformation(graphicsDeviceInformation)
		{}

		GraphicsDeviceInformation* graphicsDeviceInformation;
	};

	//Handles the configuration and management of the graphics device.
	class XNPP_API GraphicsDeviceManager : public IGraphicsDeviceManager, public IGraphicsDeviceService {
	public:
		GraphicsDeviceManager() {}

		//Creates a new GraphicsDeviceManager and registers it to handle the configuration and management of the graphics device for the specified Game.
		GraphicsDeviceManager(Game* game) : game(game) {
			events = std::make_shared<Events>();
			eventTokens.fill(EVENT_INVALID_TOKEN_ID);
		}

		~GraphicsDeviceManager() override;

		void Init();

		//Gets the GraphicsDevice associated with the GraphicsDeviceManager.
		Xna::GraphicsDevice* GraphicsDevice() override { return &device; }

		//Gets or sets a value that indicates whether the device should start in full-screen mode.
		constexpr bool IsFullScreen() const noexcept { return isFullScreen; }

		//Gets or sets a value that indicates whether the device should start in full-screen mode.
		constexpr void IsFullScreen(bool value) {
			isFullScreen = value;
			isDeviceDirty = true;
		}

		//Gets or sets a value that indicates whether to enable a multisampled back buffer.
		constexpr bool PreferMultiSampling() const noexcept {
			return allowMultiSampling;
		}

		//Gets or sets a value that indicates whether to enable a multisampled back buffer.
		constexpr void PreferMultiSampling(bool value) {
			allowMultiSampling = value;
			isDeviceDirty = true;
		}

		//Gets or sets the format of the back buffer.
		constexpr SurfaceFormat PreferredBackBufferFormat() const noexcept { 
			return backBufferFormat; 
		}

		//Gets or sets the format of the back buffer.
		constexpr void PreferredBackBufferFormat(SurfaceFormat value) {
			backBufferFormat = value;
			isDeviceDirty = true;
		}

		//Gets or sets the preferred back-buffer height.
		constexpr int32_t PreferredBackBufferHeight() const noexcept {
			return backBufferHeight; 
		}

		//Gets or sets the preferred back-buffer height.
		constexpr void PreferredBackBufferHeight(int32_t value) noexcept {
			if (value <= 0)	value = 1;

			backBufferHeight = value;
			useResizedBackBuffer = false;
			isDeviceDirty = true;
		}

		//Gets or sets the preferred back-buffer width.
		constexpr int32_t PreferredBackBufferWidth() const noexcept { return backBufferWidth; }

		//Gets or sets the preferred back-buffer width.
		constexpr void PreferredBackBufferWidth(int32_t value) noexcept {
			if (value <= 0)
				value = 1;

			backBufferWidth = value;
			useResizedBackBuffer = false;
			isDeviceDirty = true;
		}

		//Gets or sets the format of the depth stencil.
		constexpr DepthFormat PreferredDepthStencilFormat() const noexcept { 
			return depthStencilFormat; 
		}

		//Gets or sets the format of the depth stencil.
		constexpr void PreferredDepthStencilFormat(DepthFormat value) noexcept {
			depthStencilFormat = value;
			isDeviceDirty = true;
		}

		//Gets or sets the display orientations that are available if automatic rotation and scaling is enabled.
		constexpr DisplayOrientation SupportedOrientations() const noexcept { 
			return supportedOrientations; 
		}

		//Gets or sets the display orientations that are available if automatic rotation and scaling is enabled.
		constexpr void SupportedOrientations(DisplayOrientation value) noexcept{
			supportedOrientations = value;
			isDeviceDirty = true;
		}

		//Gets or sets a value that indicates whether to sync to the vertical trace (vsync) when presenting the back buffer.		
		constexpr bool SynchronizeWithVerticalRetrace() const { 
			return synchronizeWithVerticalRetrace; 
		}
		
		//Gets or sets a value that indicates whether to sync to the vertical trace (vsync) when presenting the back buffer.
		constexpr void SynchronizeWithVerticalRetrace(bool value) noexcept {
			synchronizeWithVerticalRetrace = value;
			isDeviceDirty = true;
		}

		//Applies any changes to device-related properties, changing the graphics device as necessary.
		void ApplyChanges();
		//Toggles between full screen and windowed mode.
		void ToggleFullScreen();

		IEvent<EventArgs>& DeviceCreated() override { return events->deviceCreated; }
		IEvent<EventArgs>& DeviceReset() override { return events->deviceReset; }		
		IEvent<PreparingDeviceSettingsEventArgs>& PreparingDeviceSettings() const { return events->preparingDeviceSettings; }

		//Specifies the default minimum back-buffer height.
		static constexpr int DefaultBackBufferHeight = 480;
		//Specifies the default minimum back-buffer width.
		static constexpr int DefaultBackBufferWidth = 800;

	protected:		
		GraphicsDeviceInformation FindBestDevice(bool anySuitableDevice);
		void RankDevices(std::vector<GraphicsDeviceInformation>& foundDevices);
		void OnDeviceCreated(void* sender, EventArgs e) const;
		void OnDeviceDisposing(void* sender, EventArgs e);
		void OnDeviceReset(void* sender, EventArgs e) const;
		void OnDeviceResetting(void* sender, EventArgs e);
		void OnPreparingDeviceSettings(void* sender, PreparingDeviceSettingsEventArgs const& e) const;

		virtual void CreateDevice() override { ChangeDevice(true); };
		virtual bool BeginDraw() override;
		virtual void EndDraw() override;

	private:		
		void GameWindowClientSizeChanged(void* sender, EventArgs e);
		void GameWindowOrientationChanged(void* sender, EventArgs e);

		bool EnsureDevice();
		void CreateDevice(GraphicsDeviceInformation& newInfo);
		void ChangeDevice(bool forceCreate);
		void MassagePresentParameters(PresentationParameters& pp) const;
		
		void HandleDeviceReset(void* sender, EventArgs e);
		void RankDevicesPlatform(std::vector<GraphicsDeviceInformation>& foundDevices);
		GraphicsDeviceInformation FindBestPlatformDevice(bool anySuitableDevice);
		void AddDevices(bool anySuitableDevice, std::vector<GraphicsDeviceInformation>& foundDevices);
		void AddDevices(GraphicsAdapter const& adapter, DisplayMode const& mode, GraphicsDeviceInformation const& baseDeviceInfo, std::vector<GraphicsDeviceInformation>& foundDevices) const;
		bool EnsureDevicePlatform() const;		

	public:
		bool beginDrawOk{ false };
		bool isInitialized{ false };
		bool isReallyFullScreen{ false };
		bool isDeviceDirty{ false };
		bool inDeviceTransition{ false };
		bool synchronizeWithVerticalRetrace{ true };
		bool isFullScreen{ false };
		bool allowMultiSampling{ false };
		bool useResizedBackBuffer{ false };

		int32_t backBufferWidth{ DefaultBackBufferWidth };
		int32_t backBufferHeight{ DefaultBackBufferHeight };
		int32_t resizedBackBufferWidth{ 0 };
		int32_t resizedBackBufferHeight{ 0 };

		TimeSpan deviceLostSleepTime{ 50 };
		Game* game;
		Xna::GraphicsDevice device{};
		SurfaceFormat backBufferFormat{ SurfaceFormat::Color };
		DepthFormat depthStencilFormat{ DepthFormat::Depth24 };

		DisplayOrientation supportedOrientations{ DisplayOrientation::Default };
		DisplayOrientation currentWindowOrientation{ DisplayOrientation::Default };

		struct Events {
			Event<EventArgs> deviceCreated;
			Event<EventArgs> deviceReset;
			Event<PreparingDeviceSettingsEventArgs> preparingDeviceSettings;
		};

		std::shared_ptr<Events> events;
		
		//0 - Window::ClientSizeChanged
		//1 - Window::OrientationChangedToken
		std::array<int, 2> eventTokens;
	};

	struct XNPP_API GraphicsDeviceInformationComparer {
		GraphicsDeviceManager* graphics;

		GraphicsDeviceInformationComparer(GraphicsDeviceManager* graphicsComponent) : graphics(graphicsComponent) {}

		 bool operator()(GraphicsDeviceInformation const& d1, GraphicsDeviceInformation const& d2) const;

		inline int RankFormat(SurfaceFormat format) const
		{
			if (format == graphics->PreferredBackBufferFormat())
				return 0;

			return SurfaceFormatBitDepth(format) == SurfaceFormatBitDepth(graphics->PreferredBackBufferFormat()) ? 1 : 99;//int.MaxValue
		}

		static constexpr int SurfaceFormatBitDepth(SurfaceFormat format)
		{
			switch (format)
			{
			case SurfaceFormat::Color:
			case SurfaceFormat::Rgba1010102:
				return 32;
			case SurfaceFormat::Bgr565:
			case SurfaceFormat::Bgra5551:
			case SurfaceFormat::Bgra4444:
				return 16;
			default:
				return 0;
			}
		}
	};
}