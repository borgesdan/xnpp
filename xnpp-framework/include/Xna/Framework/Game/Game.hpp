#pragma once

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <concepts>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>
#include <Xna/Macros/CoreAssert.hpp>
#include <Xna/CSharp/Collection.hpp>
#include <Xna/CSharp/Event.hpp>
#include <Xna/CSharp/TimeSpan.hpp>
#include <Xna/Macros/Api.hpp>
#include <Xna/Macros/Utils.hpp>
#include <Xna/Framework/MathTypes.hpp>


//////////////////////////////////////////////////////////////////
// GAME TIME													//
//////////////////////////////////////////////////////////////////
namespace Xna {
	
	struct GameTime {
		//Creates a new instance of GameTime.
		GameTime() noexcept = default;
		//Creates a new instance of GameTime.
		GameTime(TimeSpan const& totalRealTime,
			TimeSpan const& elapsedRealTime,
			TimeSpan const& totalGameTime,
			TimeSpan const& elapsedGameTime)
			noexcept : TotalRealTime(totalRealTime), ElapsedRealTime(elapsedRealTime), TotalGameTime(totalGameTime), ElapsedGameTime(elapsedGameTime) {}
		//Creates a new instance of GameTime.
		GameTime(TimeSpan const& totalRealTime,
			TimeSpan const& elapsedRealTime,
			TimeSpan const& totalGameTime,
			TimeSpan const& elapsedGameTime,
			bool isRunningSlowly)
			noexcept : TotalRealTime(totalRealTime), ElapsedRealTime(elapsedRealTime), TotalGameTime(totalGameTime), ElapsedGameTime(elapsedGameTime), IsRunningSlowly(isRunningSlowly) {}

		//The amount of elapsed game time since the last update.
		TimeSpan ElapsedGameTime{};
		//The amount of elapsed real time (wall clock) since the last frame.
		TimeSpan ElapsedRealTime{};
		//Gets a value indicating that the game loop is taking longer than its TargetElapsedTime. 
		//In this case, the game loop can be considered to be running too slowly and should do something to "catch up."
		bool IsRunningSlowly{ false };
		//The amount of game time since the start of the game.
		TimeSpan TotalGameTime{};
		//The amount of real time (wall clock) since the start of the game.
		TimeSpan TotalRealTime{};
	};
}

//////////////////////////////////////////////////////////////////
// GAME COMPONENT												//
//////////////////////////////////////////////////////////////////
namespace Xna {
	class Game;

	//Defines an interface for a game component that should be updated in Game.Update.
	class IUpdateable {
	public:
		virtual ~IUpdateable() = default;
		//Indicates whether the game component's Update method should be called in Game.Update.
		virtual bool Enabled() const noexcept = 0;
		//Indicates when the game component should be updated relative to other game components. Lower values are updated first.
		virtual int UpdateOrder() const noexcept = 0;
		//Called when the game component should be updated.
		virtual void Update(GameTime& gameTime) = 0;
	};
	
	//Defines the interface for a drawable game component.
	class IDrawable {
	public:
		virtual ~IDrawable() = default;
		//Indicates whether IDrawable.Draw should be called in Game.Draw for this game component.
		virtual bool Visible() const noexcept = 0;
		//The order in which to draw this object relative to other objects. Objects with a lower value are drawn first.
		virtual int DrawOrder() const noexcept = 0;
		//Draws the IDrawable.
		virtual void Draw(GameTime& gameTime) = 0;
	};
	
	//Defines an interface for game components.
	class IGameComponent {
	public:
		virtual ~IGameComponent() = 0;
		//Called when the component should be initialized. This method can be used for tasks like querying for services the component needs and setting up non-graphics resources.
		virtual void Initialize() = 0;
	};
	
	//A game component that is notified when it needs to draw itself.
	class GameComponent : public IGameComponent, public IUpdateable {
	public:
		//Initializes a new instance of this class.
		GameComponent(Xna::Game* game) : game(game) {}

		virtual ~GameComponent() override = default;

		//Indicates whether GameComponent.Update should be called when Game.Update is called.
		bool Enabled() const noexcept override { return enabled; }
		//Indicates whether GameComponent.Update should be called when Game.Update is called.
		void Enabled(bool value) { enabled = value; }
		//Indicates the order in which the GameComponent should be updated relative to other GameComponent instances. Lower values are updated first.
		int32_t UpdateOrder() const noexcept override { return updateOrder; }
		//Indicates the order in which the GameComponent should be updated relative to other GameComponent instances. Lower values are updated first.
		void UpdateOrder(int32_t value) { updateOrder = value; }
		//Gets the Game associated with this GameComponent.
		Xna::Game* Game() const { return game; }
		//Called when the GameComponent needs to be initialized.
		virtual void Initialize() override {}
		//Called when the GameComponent needs to be updated. Override this method with component-specific update code.
		virtual void Update(GameTime& gameTime) override {}

	private:
		bool enabled{ true };
		int32_t updateOrder{ 0 };
		Xna::Game* game;
	};
	
	//A game component that is notified when it needs to draw itself.
	class DrawableGameComponent : public GameComponent, public IDrawable {
	public:
		//Creates a new instance of DrawableGameComponent.
		DrawableGameComponent(Xna::Game* game) : GameComponent(game) {}

		virtual ~DrawableGameComponent() override = default;

		//Order in which the component should be drawn, relative to other components that are in the same GameComponentCollection.
		int32_t DrawOrder() const noexcept override { return drawOrder; }
		//Order in which the component should be drawn, relative to other components that are in the same GameComponentCollection.
		void DrawOrder(int32_t value) { drawOrder = value; }
		//Indicates whether Draw should be called.
		bool Visible() const noexcept override { return visible; }
		//Indicates whether Draw should be called.
		void Visible(bool value) { visible = value; }

		//Called when the DrawableGameComponent needs to be drawn. Override this method with component-specific drawing code.
		virtual void Draw(GameTime& gameTime) {}
		// 	Initializes the component. Override this method to load any non-graphics resources and query for any required services.
		virtual void Initialize() override {
			//TODO: GameComponent::Initialize()
			LoadContent();
		}

	protected:
		//Called when graphics resources need to be loaded. Override this method to load any component-specific graphics resources.
		virtual void LoadContent() {}
		//Called when graphics resources need to be unloaded. Override this method to unload any component-specific graphics resources.
		virtual void UnloadContent() {}

	private:
		bool visible{ true };
		int32_t drawOrder{ 0 };
	};
		
	struct GameComponentCollectionEventArgs : public EventArgs {
	public:
		GameComponentCollectionEventArgs(IGameComponent* gameComponent)
			: gameComponent(gameComponent) {}

		IGameComponent* GameComponent() const { return gameComponent; }

	private:
		IGameComponent* gameComponent;
	};

	//A collection of game components.
	class GameComponentCollection final : public Collection<IGameComponent*> {
		using base = Collection<IGameComponent*>;
	public:
		GameComponentCollection() = default;

		~GameComponentCollection() override = default;

		IEvent<GameComponentCollectionEventArgs>& ComponentAdded() { return componentAdded; }
		IEvent<GameComponentCollectionEventArgs>& ComponentRemoved() { return componentRemoved; }

	protected:
		XNPP_API void InsertItem(size_t index, IGameComponent* item);
		XNPP_API void RemoveItem(size_t index) override;
		XNPP_API void SetItem(size_t index, IGameComponent* item);
		XNPP_API void ClearItems() override;

	private:
		void OnComponentAdded(GameComponentCollectionEventArgs eventArgs) {
			componentAdded.Invoke(this, eventArgs);
		}

		void OnComponentRemoved(GameComponentCollectionEventArgs eventArgs) {
			componentRemoved.Invoke(this, eventArgs);
		}

		Event<GameComponentCollectionEventArgs> componentAdded;
		Event<GameComponentCollectionEventArgs> componentRemoved;
	};

}

//////////////////////////////////////////////////////////////////
// GAME WINDOW													//
//////////////////////////////////////////////////////////////////
namespace Xna {
	//Defines the display orientation.
	enum class DisplayOrientation
	{
		//The default orientation.
		Default = 0,
		//The display is rotated counterclockwise into a landscape orientation. Width is greater than height.
		LandscapeLeft = 1,
		//The display is rotated clockwise into a landscape orientation. Width is greater than height.
		LandscapeRight = 2,
		//The display is rotated as portrait, where height is greater than width.
		Portrait = 4,
	};

	enum class GameWindowStyle {
		Fullscreen,
		Windowed,
		Borderless,
	};

	class GameWindow {
	public:
		virtual ~GameWindow() = default;

		//
		// Funções que devem ser sobrecarregadas
		//

		//Gets and sets the title of the system window.
		virtual void Title(std::string_view value) { title = value; }
		//Specifies whether to allow the user to resize the game window.
		virtual void AllowUserResizing(bool value) { allowUserResizing = value; }
		//Gets or sets a value indicating whether the mouse cursor should be visible.
		virtual void IsMouseVisible(bool value) { isMouseVisible = value; }
		//Gets or sets whether the window should be minimized
		virtual void IsMinimized(bool value) { isMinimized = value; }

		//
		// Funções virtuais puras que devem ser implementadas pela classe derivada
		//

	public:
		//The screen dimensions of the game window's client rectangle.
		[[nodiscard]] virtual Rectangle ClientBounds() const = 0;
		//Gets the handle to the system window.
		[[nodiscard]] virtual intptr_t Handle() const = 0;
		[[nodiscard]] virtual intptr_t DisplayHandle() const { return 0; }
	protected:
		//Atualização da janela, aplica mudança de estilo, tamanho e outras características).
		virtual void Update() = 0;

	public:
		//Gets the current display orientation, which reflects the physical orientation of the phone in the user's hand.
		[[nodiscard]] DisplayOrientation CurrentOrientation() const noexcept { return displayOrientation; }
		//Gets and sets the title of the system window.
		[[nodiscard]] const std::string& Title() const noexcept { return title; }
		//Specifies whether to allow the user to resize the game window.
		[[nodiscard]] bool AllowUserResizing() const { return allowUserResizing; }
		//Gets or sets a value indicating whether the mouse cursor should be visible.
		[[nodiscard]] constexpr bool IsMouseVisible() const noexcept { return isMouseVisible; }
		//Gets or sets whether the window should be minimized.
		[[nodiscard]] constexpr bool IsMinimized() const { return isMinimized; }
		[[nodiscard]] constexpr int32_t Width() const noexcept { return width; }
		[[nodiscard]] constexpr int32_t Height() const noexcept { return height; }
		[[nodiscard]] constexpr GameWindowStyle GetStyle() const noexcept { return style; }

		[[nodiscard]] IEvent<EventArgs>& ScreenDeviceNameChanged() noexcept { return screenDeviceNameChanged; }
		[[nodiscard]] IEvent<EventArgs>& ClientSizeChanged() noexcept { return clientSizeChanged; }
		[[nodiscard]] IEvent<EventArgs>& OrientationChanged() noexcept { return orientationChanged; }
		[[nodiscard]] IEvent<EventArgs>& Activated() noexcept { return activated; }
		[[nodiscard]] IEvent<EventArgs>& Deactivated() noexcept { return deactivated; }
		[[nodiscard]] IEvent<EventArgs>& Paint() noexcept { return paint; }
		[[nodiscard]] IEvent<EventArgs>& Suspend() noexcept { return suspend; }
		[[nodiscard]] IEvent<EventArgs>& Resume() noexcept { return resume; }

		virtual void Tick() {}
		virtual void Close() { deactivated.Invoke(this, EventArgs::Empty()); }
		virtual void Create() { activated.Invoke(this, EventArgs::Empty()); }

		virtual void SetSupportedOrientations(DisplayOrientation orientations) { displayOrientation = orientations; }
		constexpr void BeginScreenDeviceChange(bool willBeFullScreen) noexcept { style = willBeFullScreen ? GameWindowStyle::Fullscreen : GameWindowStyle::Windowed; }

		void EndScreenDeviceChange(int32_t clientWidth, int32_t clientHeight) {
			UpdateSize(clientWidth, clientHeight);
			Update();
			ClientSizeChanged();
		}

	protected:
		void UpdateSize(int32_t w, int32_t h) noexcept {
			width = w;
			height = h;
		}

	private:
		bool allowUserResizing{ false };
		bool isMouseVisible{ false };
		bool isMinimized{ false };

		DisplayOrientation displayOrientation{ DisplayOrientation::Default };

		int32_t width{ 800 };
		int32_t height{ 600 };

		GameWindowStyle style{ GameWindowStyle::Windowed };

		std::string title{ "Super XNPP Game" };

		Event<EventArgs> screenDeviceNameChanged;
		Event<EventArgs> clientSizeChanged;
		Event<EventArgs> orientationChanged;
		Event<EventArgs> activated;
		Event<EventArgs> deactivated;
		Event<EventArgs> paint;
		Event<EventArgs> suspend;
		Event<EventArgs> resume;
	};
}

//////////////////////////////////////////////////////////////////
// GAME HOST													//
//////////////////////////////////////////////////////////////////
namespace Xna {
	class GameHost {
	public:
		virtual ~GameHost() = default;
		virtual void Tick() = 0;
		virtual GameWindow* Window() const noexcept = 0;
		virtual void Run() {
			XNPP_CORE_ASSERT(!doneRun, "A função Run já foi chamada anteriormente.");
			XNPP_ENGINE_INFO("Executando Host.");

			Window()->Activated().Add([this](void* sender, EventArgs args) { OnActivated();	});
			Window()->Deactivated().Add([this](void* sender, EventArgs args) { OnDeactivated(); });

			Window()->Create();

			Tick();

			doneRun = true;
			OnExiting();
		}

		virtual void RunOneFrame() {
			Window()->Tick();
			OnIdle();
		}

		virtual void StartGameLoop() {}
		virtual void Exit() noexcept { exitRequested = true; }

		[[nodiscard]] IEvent<EventArgs>& Suspend() noexcept { return suspend; }
		[[nodiscard]] IEvent<EventArgs>& Resume() noexcept { return resume; }
		[[nodiscard]] IEvent<EventArgs>& Activated() noexcept { return activated; }
		[[nodiscard]] IEvent<EventArgs>& Deactivated() noexcept { return deactivated; }
		[[nodiscard]] IEvent<EventArgs>& Idle() noexcept { return idle; }
		[[nodiscard]] IEvent<EventArgs>& Exiting() noexcept { return exiting; }

	protected:
		virtual void OnSuspend() { suspend.Invoke(this, EventArgs::Empty()); }
		virtual void OnResume() { resume.Invoke(this, EventArgs::Empty()); }
		virtual void OnActivated() { activated.Invoke(this, EventArgs::Empty()); }
		virtual void OnDeactivated() { deactivated.Invoke(this, EventArgs::Empty()); }
		virtual void OnIdle() { idle.Invoke(this, EventArgs::Empty()); }
		virtual void OnExiting() { exiting.Invoke(this, EventArgs::Empty()); }
		[[nodiscard]] bool ExitRequested() const noexcept { return exitRequested; }

	private:
		Event<EventArgs> suspend;
		Event<EventArgs> resume;
		Event<EventArgs> activated;
		Event<EventArgs> deactivated;
		Event<EventArgs> idle;
		Event<EventArgs> exiting;
		bool exitRequested{ false };
		bool doneRun{ false };
	};
}

//////////////////////////////////////////////////////////////////
// GAME SERVICE													//
//////////////////////////////////////////////////////////////////
namespace Xna {
	// A collection of game services.
	class GameServiceContainer final {
	public:
		constexpr GameServiceContainer() noexcept = default;
		~GameServiceContainer() = default;

		GameServiceContainer(const GameServiceContainer&) = delete;
		GameServiceContainer& operator=(const GameServiceContainer&) = delete;
		GameServiceContainer(GameServiceContainer&&) noexcept = default;
		GameServiceContainer& operator=(GameServiceContainer&&) noexcept = default;

		// 1. Transfere a posse de um std::unique_ptr<T> para o container
		template <typename T>
		void AddService(std::unique_ptr<T> item) {
			XNPP_CORE_ASSERT(item != nullptr, "Service pointer cannot be null.");
			XNPP_CORE_ASSERT(ContainsService<T>() == false, "A service of this type is already registered.");

			items.push_back(std::make_unique<GameServiceItem<T>>(std::move(item)));
		}

		// 2. Transfere a posse de um std::unique_ptr<TDerived> registrado como TBase
		template <typename TBase, std::derived_from<TBase> TDerived>
		void AddService(std::unique_ptr<TDerived> item) {
			XNPP_CORE_ASSERT(item != nullptr, "Service pointer cannot be null.");
			XNPP_CORE_ASSERT(ContainsService<TBase>() == false, "A service of this type is already registered.");

			std::unique_ptr<TBase> basePtr = std::move(item);
			items.push_back(std::make_unique<GameServiceItem<TBase>>(std::move(basePtr)));
		}

		// 3. Registra um ponteiro cru nao-proprietario (o ciclo de vida pertence a quem chamou, ex: Game)
		template <typename T>
		void AddService(T* item) {
			XNPP_CORE_ASSERT(item != nullptr, "Service pointer cannot be null.");
			XNPP_CORE_ASSERT(ContainsService<T>() == false, "A service of this type is already registered.");

			items.push_back(std::make_unique<GameServiceItem<T>>(item));
		}

		// 4. Registra um ponteiro cru derivado TDerived* como TBase (nao-proprietario)
		template <typename TBase, std::derived_from<TBase> TDerived>
		void AddService(TDerived* item) {
			XNPP_CORE_ASSERT(item != nullptr, "Service pointer cannot be null.");
			XNPP_CORE_ASSERT(ContainsService<TBase>() == false, "A service of this type is already registered.");

			items.push_back(std::make_unique<GameServiceItem<TBase>>(static_cast<TBase*>(item)));
		}

		// 5. Cria uma copia interna propria a partir de uma instancia
		template <typename T>
			requires (!std::is_pointer_v<T>) && std::copy_constructible<T>
		void AddService(const T& item) {
			AddService<T>(std::make_unique<T>(item));
		}

		// 6. Cria uma copia interna propria de TDerived registrada como TBase
		template <typename TBase, std::derived_from<TBase> TDerived>
			requires (!std::is_pointer_v<TDerived>) && std::copy_constructible<TDerived>
		void AddService(const TDerived& item) {
			AddService<TBase>(std::make_unique<TDerived>(item));
		}

		// Remove o servico registrado para o tipo T
		template <typename T>
		bool RemoveService() noexcept {
			const auto count = std::erase_if(items, [](const std::unique_ptr<IGameServiceItem>& entry) noexcept {
				return dynamic_cast<const GameServiceItem<T>*>(entry.get()) != nullptr;
				});

			return count > 0;
		}

		// Retorna um ponteiro observador (nao-proprietario) para o servico, ou nullptr se nao existir
		template <typename T>
		[[nodiscard]] T* GetService() const noexcept {
			for (const auto& entry : items) {
				if (const auto* item = dynamic_cast<const GameServiceItem<T>*>(entry.get())) {
					return item->ptr;
				}
			}

			return nullptr;
		}

		// Verifica se ha um servico do tipo T registrado
		template <typename T>
		[[nodiscard]] bool ContainsService() const noexcept {
			return GetService<T>() != nullptr;
		}

		// Remove todos os servicos
		void Clear() noexcept {
			items.clear();
		}

		// Retorna a quantidade de servicos registrados
		[[nodiscard]] std::size_t Count() const noexcept {
			return items.size();
		}

	private:
		struct IGameServiceItem {
			virtual ~IGameServiceItem() = default;
		};

		template <typename T>
		struct GameServiceItem final : public IGameServiceItem {
			explicit GameServiceItem(std::unique_ptr<T> ownedPtr) noexcept
				: owned(std::move(ownedPtr)), ptr(owned.get()) {}

			explicit GameServiceItem(T* rawPtr) noexcept
				: owned(nullptr), ptr(rawPtr) {}

			~GameServiceItem() override = default;

			std::unique_ptr<T> owned;
			T* ptr{ nullptr };
		};

	private:
		std::vector<std::unique_ptr<IGameServiceItem>> items;
	};
}

//////////////////////////////////////////////////////////////////
// GAME															//
//////////////////////////////////////////////////////////////////
namespace Xna{
	class ContentManager;
	class GraphicsDevice;
	class GameServiceContainer;
	class GameWindow;

	//Provides basic graphics device initialization, game logic, and rendering code.
	class Game {
	public:
		//Initializes a new instance of this class, which provides basic graphics device initialization, game logic, rendering code, and a game loop.
		XNPP_API Game();
		XNPP_API virtual ~Game();

		//Gets the collection of GameComponents owned by the game.
		XNPP_API [[nodiscard]] GameComponentCollection& Components() noexcept;
		//Gets the current ContentManager.
		XNPP_API [[nodiscard]] ContentManager* Content() const noexcept;
		//Gets the current GraphicsDevice.
		XNPP_API [[nodiscard]] Xna::GraphicsDevice* GraphicsDevice() const noexcept;
		//Gets or sets the time to sleep when the game is inactive.
		XNPP_API [[nodiscard]] TimeSpan InactiveSleepTime() const noexcept;
		//Gets or sets the time to sleep when the game is inactive.
		XNPP_API void InactiveSleepTime(TimeSpan value) noexcept;
		//Indicates whether the game is currently the active application.
		XNPP_API [[nodiscard]] bool IsActive() const noexcept;
		//Gets or sets a value indicating whether to use fixed time steps.
		XNPP_API [[nodiscard]] bool IsFixedTimeStep() const noexcept;
		//Gets or sets a value indicating whether to use fixed time steps.
		XNPP_API void IsFixedTimeStep(bool value) noexcept;		
		//Gets the GameServiceContainer holding all the service providers attached to the Game.
		XNPP_API [[nodiscard]] GameServiceContainer* Services() const noexcept;
		//Gets or sets the target time between calls to Update when IsFixedTimeStep is true.
		XNPP_API [[nodiscard]] TimeSpan TargetElapsedTime() const noexcept;
		//Gets or sets the target time between calls to Update when IsFixedTimeStep is true.
		XNPP_API void TargetElapsedTime(TimeSpan value) noexcept;
		//Gets the underlying operating system window.
		XNPP_API [[nodiscard]] GameWindow* Window() const noexcept;

		//Exits the game.
		XNPP_API void Exit();
		//Resets the elapsed time counter.
		XNPP_API void ResetElapsedTime();
		//Call this method to initialize the game, begin running the game loop, and start processing events for the game.
		XNPP_API void Run();
		//Run the game through what would happen in a single tick of the game clock; this method is designed for debugging only.
		XNPP_API void RunOneFrame() const;
		//Prevents calls to Draw until the next Update.
		XNPP_API void SuppressDraw() const;
		//Updates the game's clock and calls Update and Draw.
		XNPP_API void Tick();

		//Raised when the game gains focus.
		XNPP_API [[nodiscard]] IEvent<EventArgs>& Activated() const;
		//Raised when the game loses focus.
		XNPP_API [[nodiscard]] IEvent<EventArgs>& Deactivated() const;
		//Raised when the game is being disposed.
		XNPP_API [[nodiscard]] IEvent<EventArgs>& Disposed() const;
		//Raised when the game is exiting.
		XNPP_API [[nodiscard]] IEvent<EventArgs>& Exiting() const;

	protected:		
		//Starts the drawing of a frame. This method is followed by calls to Draw and EndDraw.
		XNPP_API virtual bool BeginDraw();
		//Called after all components are initialized but before the first update in the game loop.
		virtual void BeginRun() {};
		//Called when the game determines it is time to draw a frame.
		XNPP_API virtual void Draw(GameTime& gameTime);
		//Ends the drawing of a frame. This method is preceeded by calls to Draw and BeginDraw.
		XNPP_API virtual void EndDraw();
		//Called after the game loop has stopped running before exiting.
		virtual void EndRun() {}
		//Called after the Game and GraphicsDevice are created, but before LoadContent.
		XNPP_API virtual void Initialize();
		//Called when graphics resources need to be loaded.
		virtual void LoadContent() {}
		//Called when graphics resources need to be unloaded. Override this method to unload any game-specific graphics resources.
		virtual void UnloadContent() {}
		//Called when the game has determined that game logic needs to be processed.
		XNPP_API virtual void Update(GameTime& gameTime);

		//Raises the Activated event. Override this method to add code to handle when the game gains focus.
		XNPP_API virtual void OnActivated(void* sender, EventArgs args);
		//Raises the Deactivated event. Override this method to add code to handle when the game loses focus.
		XNPP_API virtual void OnDeactivated(void* sender, EventArgs args);
		//Raises an Exiting event. Override this method to add code to handle when the game is exiting.
		XNPP_API virtual void OnExiting(void* sender, EventArgs args);

	private:
		void RunGame();
		bool ShouldExit();
		void DrawFrame();
		void Paint();
		void EnsureHost();
		void HookDeviceEvents();
		void UnhookDeviceEvents();

		void HostSuspend(void* sender, EventArgs e);
		void HostResume(void* sender, EventArgs e);
		void HostExiting(void* sender, EventArgs e);
		void HostIdle(void* sender, EventArgs e);
		void HostDeactivated(void* sender, EventArgs e);
		void HostActivated(void* sender, EventArgs e);
		void DeviceResetting(void* sender, EventArgs e);
		void DeviceReset(void* sender, EventArgs e);
		void DeviceCreated(void* sender, EventArgs e);
		void GameComponentAdded(void* sender, GameComponentCollectionEventArgs e);
		void GameComponentRemoved(void* sender, GameComponentCollectionEventArgs e);

		void InternalRunGame();

	private:
		struct Implementation;
		std::unique_ptr<Implementation> impl = nullptr;
	};
}