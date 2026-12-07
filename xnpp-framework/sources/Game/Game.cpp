#include "../pch.hpp"
#include "SdlGame.hpp"
#include <Xna/CSharp/Exception.hpp>
#include <Xna/Framework/Content/Content.hpp>
#include <Xna/Framework/Game/Game.hpp>
#include <Xna/Framework/Game/GraphicsDeviceManager.hpp>
#include <Xna/Framework/Graphics/Graphics.hpp>
#include <Xna/Internal/App.hpp>
#include <Xna/Macros/CoreAssert.hpp>

//////////////////////////////////////////////////////////////////
// GAME WINDOW													//
//////////////////////////////////////////////////////////////////
namespace Xna {
	GameWindow::GameWindow() {
		m_impl = std::make_shared<SdlGameWindowImpl>();		
	}

	intptr_t GameWindow::Handle() const {
		return m_impl->Handle();
	}

	intptr_t GameWindow::DisplayHandle() const {
		return m_impl->DisplayHandle();
	}

	void GameWindow::Title(std::string_view value) {
		m_impl->Title(value);
	}

	const std::string& GameWindow::Title() const {
		return m_impl->Title();
	}
		
	void GameWindow::AllowUserResizing(bool value) {
		m_impl->AllowUserResizing(value);
	}
	
	bool GameWindow::AllowUserResizing() const {
		return m_impl->AllowUserResizing();
	}
	
	void GameWindow::IsMouseVisible(bool value) {
		m_impl->IsMouseVisible(value);
	}
	
	bool GameWindow::IsMouseVisible() const {
		return m_impl->IsMouseVisible();
	}
	
	void GameWindow::IsMinimized(bool value) {
		m_impl->IsMinimized(value);
	}
	
	bool GameWindow::IsMinimized() const {
		return m_impl->IsMinimized();
	}
	
	Rectangle GameWindow::ClientBounds() const {
		return m_impl->ClientBounds();
	}

	DisplayOrientation GameWindow::CurrentOrientation() const {
		return m_impl->CurrentOrientation();
	}	

	GameWindowStyle GameWindow::GetStyle() const {
		return m_impl->GetStyle();
	}

	void GameWindow::Update(int32_t clientWidth, int32_t clientHeight, bool fullScreen) {
		return m_impl->Update(clientWidth, clientHeight, fullScreen);
	}

	void GameWindow::Tick() {
		m_impl->Tick();
	}

	void GameWindow::Close() {
		m_impl->Close();
	}

	void GameWindow::Create() {
		m_impl->Create();
	}

	IEvent<EventArgs>& GameWindow::ClientSizeChanged() { return m_impl->m_clientSizeChanged; }
	IEvent<EventArgs>& GameWindow::OrientationChanged() { return m_impl->m_orientationChanged; }
	IEvent<EventArgs>& GameWindow::Activated() { return m_impl->m_activated; }
	IEvent<EventArgs>& GameWindow::Deactivated() { return m_impl->m_deactivated; }
	IEvent<EventArgs>& GameWindow::Paint() { return m_impl->m_paint; }
	IEvent<EventArgs>& GameWindow::Suspend() { return m_impl->m_suspend; }
	IEvent<EventArgs>& GameWindow::Resume() { return m_impl->m_resume; }	
}

//////////////////////////////////////////////////////////////////
// GAME HOST													//
//////////////////////////////////////////////////////////////////
namespace Xna {
	GameHost::GameHost() {
		m_impl = std::make_shared<SdlGameHostImpl>();
	}

	void GameHost::Tick() {
		m_impl->Tick();
	}

	void GameHost::Run() {
		m_impl->Run();
	}

	void GameHost::RunOneFrame() {
		m_impl->RunOneFrame();
	}

	void GameHost::StartGameLoop() {
		m_impl->StartGameLoop();
	}

	void GameHost::Exit() {
		m_impl->Exit();
	}

	bool GameHost::ExitRequested() const {
		return m_impl->m_exitRequested;
	}

	GameWindow* GameHost::Window() const {
		return &m_impl->m_window;
	}

	IEvent<EventArgs>& GameHost::Suspend() {
		return m_impl->m_suspend;
	}

	IEvent<EventArgs>& GameHost::Resume() {
		return m_impl->m_resume;
	}

	IEvent<EventArgs>& GameHost::Activated() {
		return m_impl->m_activated;
	}

	IEvent<EventArgs>& GameHost::Deactivated() {
		return m_impl->m_deactivated;
	}

	IEvent<EventArgs>& GameHost::Idle() {
		return m_impl->m_idle;
	}

	IEvent<EventArgs>& GameHost::Exiting() {
		return m_impl->m_exiting;
	}
}

//////////////////////////////////////////////////////////////////
// GAME COMPONENT COLLECTION									//
//////////////////////////////////////////////////////////////////
namespace Xna {
	void GameComponentCollection::InsertItem(size_t index, IGameComponent* item) {
		if (base::IndexOf(item) != -1)
			return;

		base::InsertItem(index, item);

		OnComponentAdded(GameComponentCollectionEventArgs(item));
	}

	void GameComponentCollection::RemoveItem(size_t index) {
		auto gameComponent = (*this)[index];

		base::RemoveItem(index);

		OnComponentRemoved(GameComponentCollectionEventArgs(gameComponent));
	}
	void GameComponentCollection::SetItem(size_t index, IGameComponent* item) {
		return;
	}

	void GameComponentCollection::ClearItems() {
		for (size_t index = 0; index < Count(); ++index)
			OnComponentRemoved(GameComponentCollectionEventArgs((*this)[index]));

		ClearItems();
	}
}

//////////////////////////////////////////////////////////////////
// GAME CLOCK													//
//////////////////////////////////////////////////////////////////
namespace Xna {
	constexpr int64_t TicksPerSecond = 10000000; // 1 tick = 100 nanossegundos (padrão XNA/.NET)

	struct GameClock {
	public:
		GameClock() noexcept { Reset(); }

		[[nodiscard]] constexpr TimeSpan CurrentTime() const noexcept { return currentTimeBase + currentTimeOffset; }
		[[nodiscard]] constexpr TimeSpan ElapsedTime() const noexcept { return elapsedTime; }
		[[nodiscard]] constexpr TimeSpan ElapsedAdjustedTime() const noexcept { return elapsedAdjustedTime; }

		constexpr void Reset() noexcept {
			currentTimeBase = TimeSpan::Zero();
			currentTimeOffset = TimeSpan::Zero();
			baseRealTime = GameClock::Counter();
			lastRealTimeValid = false;
		}

		constexpr void Step() noexcept {
			const int64_t counter = GameClock::Counter();
			if (!lastRealTimeValid) {
				lastRealTime = counter;
				lastRealTimeValid = true;
			}

			if (!TryCounterToTimeSpan(counter - baseRealTime, currentTimeOffset)) {
				currentTimeBase = currentTimeBase.Add(currentTimeOffset);
				baseRealTime = lastRealTime;

				if (!TryCounterToTimeSpan(counter - baseRealTime, currentTimeOffset)) {
					baseRealTime = counter;
					currentTimeOffset = TimeSpan::Zero();
				}
			}

			if (!TryCounterToTimeSpan(counter - lastRealTime, elapsedTime)) {
				elapsedTime = TimeSpan::Zero();
			}

			const int64_t adjustedLastTime = lastRealTime + timeLostToSuspension;
			if (TryCounterToTimeSpan(counter - adjustedLastTime, elapsedAdjustedTime)) {
				timeLostToSuspension = 0;
			}
			else {
				elapsedAdjustedTime = TimeSpan::Zero();
			}

			lastRealTime = counter;
		}

		constexpr void Suspend() noexcept {
			++suspendCount;
			if (suspendCount != 1)
				return;
			suspendStartTime = GameClock::Counter();
		}

		constexpr void Resume() noexcept {
			--suspendCount;
			if (suspendCount > 0)
				return;
			timeLostToSuspension += GameClock::Counter() - suspendStartTime;
			suspendStartTime = 0;
		}

		[[nodiscard]] constexpr static int64_t Counter() noexcept {
			using Clock = std::chrono::steady_clock;
			return static_cast<int64_t>(Clock::now().time_since_epoch().count());
		}

		[[nodiscard]] constexpr static int64_t Frequency() noexcept {
			using Period = std::chrono::steady_clock::period;
			return static_cast<int64_t>(Period::den / Period::num);
		}

		[[nodiscard]] static constexpr TimeSpan CounterToTimeSpan(int64_t delta) noexcept {
			TimeSpan result{};
			if (TryCounterToTimeSpan(delta, result)) {
				return result;
			}
			return delta >= 0
				? TimeSpan::FromTicks(std::numeric_limits<int64_t>::max())
				: TimeSpan::FromTicks(std::numeric_limits<int64_t>::min());
		}

	private:
		static constexpr bool TryCounterToTimeSpan(int64_t delta, TimeSpan& outTimeSpan) noexcept {
			const int64_t freq = GameClock::Frequency();
			if (freq <= 0) {
				outTimeSpan = TimeSpan::Zero();
				return false;
			}

			constexpr int64_t maxInt64 = std::numeric_limits<int64_t>::max();
			constexpr int64_t minInt64 = std::numeric_limits<int64_t>::min();

			// Separa segundos inteiros do resto para evitar overflow prematuro em (delta * TicksPerSecond)
			const int64_t wholeSeconds = delta / freq;
			const int64_t remainder = delta % freq;

			if (wholeSeconds > maxInt64 / TicksPerSecond || wholeSeconds < minInt64 / TicksPerSecond) {
				return false;
			}

			const int64_t wholeTicks = wholeSeconds * TicksPerSecond;

			int64_t remainderTicks = 0;
			if (remainder > maxInt64 / TicksPerSecond || remainder < minInt64 / TicksPerSecond) {
				// Fallback seguro caso a frequência do relógio seja extremamente alta
				remainderTicks = static_cast<int64_t>(
					(static_cast<long double>(remainder) * TicksPerSecond) / static_cast<long double>(freq)
					);
			}
			else {
				remainderTicks = (remainder * TicksPerSecond) / freq;
			}

			// Verifica se a soma final ultrapassa os limites de int64_t
			if ((remainderTicks > 0 && wholeTicks > maxInt64 - remainderTicks) ||
				(remainderTicks < 0 && wholeTicks < minInt64 - remainderTicks)) {
				return false;
			}

			outTimeSpan = TimeSpan::FromTicks(wholeTicks + remainderTicks);
			return true;
		}

		bool lastRealTimeValid{ false };
		int32_t suspendCount{ 0 };
		int64_t baseRealTime{ 0 };
		int64_t lastRealTime{ 0 };
		int64_t suspendStartTime{ 0 };
		int64_t timeLostToSuspension{ 0 };
		TimeSpan currentTimeOffset{};
		TimeSpan currentTimeBase{};
		TimeSpan elapsedTime{};
		TimeSpan elapsedAdjustedTime{};
	};
}

//////////////////////////////////////////////////////////////////
// GAME															//
//////////////////////////////////////////////////////////////////
namespace Xna {
	struct Game::Implementation {
		//Eventos
		Event<EventArgs> Activated;
		Event<EventArgs> Deactivated;
		Event<EventArgs> Disposed;
		Event<EventArgs> Exiting;

		GameComponentCollection gameComponents;

		GameClock clock;
		TimeSpan totalGameTime{ TimeSpan::Zero() };
		TimeSpan accumulatedElapsedGameTime{ TimeSpan::Zero() };
		TimeSpan lastFrameElapsedGameTime{ TimeSpan::Zero() };
		TimeSpan targetElapsedTime{ TimeSpan::FromTicks(166667L) };
		TimeSpan inactiveSleepTime{ TimeSpan::FromMilliseconds(20.0) };

		bool isRun{ false };
		bool isRunnningSlowly{ false };
		bool doneFirstUpdate{ false };
		bool doneFirstDraw{ false };
		bool endRunRequired{ false };
		bool isActive{ false };
		bool forceElapsedTimeToZero{ false };
		bool isFixedTimeStep{ true };
		bool drawRunningSlowly{ false };
		bool suppressDraw{ false };
		bool exitRequest{ false };
		bool inRun{ false };
		bool isMouseVisible{ false };
		int32_t updatesSinceRunningSlowly1{ 0 };
		int32_t updatesSinceRunningSlowly2{ 0 };

		static constexpr TimeSpan maximumElapsedTime = TimeSpan::FromMilliseconds(500.0);

		Xna::GameTime gameTime;

		std::vector<IGameComponent*> notYetInitialized;
		std::vector<IUpdateable*> updateableComponents;
		std::vector<IDrawable*> drawableComponents;
		std::vector<IDrawable*> currentlyDrawingComponents;

		// Ponteiros observadores
		IGraphicsDeviceManager* graphicsDeviceManager;
		IGraphicsDeviceService* graphicsDeviceService;

		std::unique_ptr<GameHost> host;
		std::unique_ptr<ContentManager> content;
		std::unique_ptr<GameServiceContainer> gameServices;
	};

	Game::Game() {
		Log::Init();

		impl = std::make_unique<Implementation>();
		impl->gameServices = std::make_unique<GameServiceContainer>();
		impl->content = std::make_unique<ContentManager>(impl->gameServices.get());
		impl->host = std::make_unique<GameHost>();
	}

	Game::~Game() {
		XNPP_ENGINE_INFO("Shutting down game.");

		App::ShutdownSubSystems();
		Log::Shutdown();
	}

	GameComponentCollection& Game::Components() noexcept { return impl->gameComponents; }
	ContentManager* Game::Content() const noexcept { return impl->content.get(); }
	GameServiceContainer* Game::Services() const noexcept { return impl->gameServices.get(); }

	IEvent<EventArgs>& Game::Activated() const { return impl->Activated; }
	IEvent<EventArgs>& Game::Deactivated() const { return impl->Deactivated; }
	IEvent<EventArgs>& Game::Disposed() const { return impl->Disposed; }
	IEvent<EventArgs>& Game::Exiting() const { return impl->Exiting; }

	void Game::OnActivated(void* sender, EventArgs args) { impl->Activated.Invoke(this, args); }
	void Game::OnDeactivated(void* sender, EventArgs args) { impl->Deactivated.Invoke(this, args); }
	void Game::OnExiting(void* sender, EventArgs args) { impl->Exiting.Invoke(this, args); }

	void Game::Run() {
		try {
			XNPP_ENGINE_INFO("Starting game loop.");

			XNPP_ENGINE_INFO("Initialize audio engine.");
			App::InitSubSystems();

			XNPP_ENGINE_INFO("Registering content type readers.");
			App::RegisterContentTypeReaders();

			XNPP_ENGINE_INFO("Initialization of the game's logical resources before the loop.");
			BeginRun();

			EnsureHost();

			impl->gameComponents.ComponentAdded().Add([this](void* sender, GameComponentCollectionEventArgs const& e) {
				GameComponentAdded(sender, e);
				});

			impl->gameComponents.ComponentRemoved().Add([this](void* sender, GameComponentCollectionEventArgs const& e) {
				GameComponentRemoved(sender, e);
				});

			XNPP_ENGINE_INFO("Running game.");
			RunGame();
		}
		catch (std::exception& ex) {
			auto _ex = dynamic_cast<CSharp::Exception*>(&ex);

			std::string message = "Game::Run() - Unhandled exception: ";

			if (_ex == nullptr) {
				message += ex.what();
			}
			else {
#if DEBUG || _DEBUG
				message += _ex->FullMessage();
#else
				message += _ex->Message();
#endif
			}

			XNPP_ENGINE_CRITICAL(message);
		}
	}

	void Game::InternalRunGame() {
		Initialize();
		impl->isRun = true;
		BeginRun();
		impl->gameTime.ElapsedGameTime = TimeSpan::Zero();
		impl->gameTime.TotalGameTime = impl->totalGameTime;
		impl->isRunnningSlowly = false;
		Update(impl->gameTime);
		impl->doneFirstUpdate = true;
	}

	void Game::RunGame() {
		impl->graphicsDeviceManager = impl->gameServices->GetService<IGraphicsDeviceManager>();

		XNPP_CORE_ASSERT(impl->graphicsDeviceManager != nullptr, "No IGraphicsDeviceManager was found in the GameServiceContainer. Please add one before calling Game::Run().");

		if (impl->host)
			impl->host->Run();
		else
			XNPP_ENGINE_WARN("No GameHost was found.");

		EndRun();
	}

	void Game::RunOneFrame() const {
		if (!impl->host)
			return;

		impl->host->RunOneFrame();
	}

	void Game::Tick() {
		if (ShouldExit())
			return;

		if (!impl->isActive)
			std::this_thread::sleep_for(std::chrono::seconds((static_cast<long long>(impl->inactiveSleepTime.TotalMilliseconds()))));

		impl->clock.Step();

		bool flag = true;
		auto timeSpan1 = impl->clock.ElapsedAdjustedTime();

		if (timeSpan1 < TimeSpan::Zero())
			timeSpan1 = TimeSpan::Zero();

		if (impl->forceElapsedTimeToZero) {
			timeSpan1 = TimeSpan::Zero();
			impl->forceElapsedTimeToZero = false;
		}

		if (timeSpan1 > impl->maximumElapsedTime)
			timeSpan1 = impl->maximumElapsedTime;

		if (impl->isFixedTimeStep)
		{
			const auto _ticks = timeSpan1.Ticks();
			const auto _elapsedTicks = impl->targetElapsedTime.Ticks();
			const auto _absTicks = std::abs(_ticks - _elapsedTicks);
			const auto _elapsedTicks6 = impl->targetElapsedTime.Ticks() >> 6;

			if (_absTicks < _elapsedTicks6)
				timeSpan1 = impl->targetElapsedTime;

			impl->accumulatedElapsedGameTime = impl->accumulatedElapsedGameTime.Add(timeSpan1);

			auto num = impl->accumulatedElapsedGameTime.Ticks() / impl->targetElapsedTime.Ticks();
			impl->accumulatedElapsedGameTime = TimeSpan::FromTicks(impl->accumulatedElapsedGameTime.Ticks() % impl->targetElapsedTime.Ticks());

			impl->lastFrameElapsedGameTime = TimeSpan::Zero();

			if (num == 0L)
				return;

			TimeSpan targetElapsedTime = impl->targetElapsedTime;

			if (num > 1L)
			{
				impl->updatesSinceRunningSlowly2 = impl->updatesSinceRunningSlowly1;
				impl->updatesSinceRunningSlowly1 = 0;
			}
			else
			{
				if (impl->updatesSinceRunningSlowly1 < std::numeric_limits<int32_t>::max())
					++impl->updatesSinceRunningSlowly1;
				if (impl->updatesSinceRunningSlowly2 < std::numeric_limits<int32_t>::max())
					++impl->updatesSinceRunningSlowly2;
			}

			impl->drawRunningSlowly = impl->updatesSinceRunningSlowly2 < 20;

			//TODO: no Xna existe o FrameworkDispatcher que remove as instâncias do pool de SoundEffect e realizar outras operações aqui			

			while (num > 0L && !ShouldExit())
			{
				--num;
				try
				{
					impl->gameTime.ElapsedGameTime = targetElapsedTime;
					impl->gameTime.TotalGameTime = impl->totalGameTime;
					impl->gameTime.IsRunningSlowly = impl->drawRunningSlowly;
					Update(impl->gameTime);

					flag &= impl->suppressDraw;
					impl->suppressDraw = false;
				}
				catch (std::exception& ex) {
					//TODO: fazer alguma coisa aqui?
				}

				impl->lastFrameElapsedGameTime = impl->lastFrameElapsedGameTime.Add(targetElapsedTime);
				impl->totalGameTime = impl->totalGameTime.Add(targetElapsedTime);
			}
		}
		else
		{
			auto timeSpan2 = timeSpan1;
			impl->drawRunningSlowly = false;
			impl->updatesSinceRunningSlowly1 = std::numeric_limits<int32_t>::max();
			impl->updatesSinceRunningSlowly2 = std::numeric_limits<int32_t>::max();

			if (!ShouldExit())
			{
				try
				{
					impl->lastFrameElapsedGameTime = timeSpan2;
					impl->gameTime.ElapsedGameTime = impl->lastFrameElapsedGameTime;
					impl->gameTime.TotalGameTime = impl->totalGameTime;
					impl->gameTime.IsRunningSlowly = false;
					Update(impl->gameTime);
					flag &= impl->suppressDraw;
					impl->suppressDraw = false;
				}
				catch (std::exception& ex)
				{

				}

				impl->totalGameTime.Add(timeSpan2);
			}
		}

		if (flag)
			return;

		DrawFrame();
	}

	void Game::SuppressDraw() const { impl->suppressDraw = true; }

	void Game::Exit() {
		impl->exitRequest = true;
		impl->host->Exit();

		if (!impl->inRun || !impl->endRunRequired)
			return;

		EndRun();
		impl->isRun = false;
	}

	void Game::Update(GameTime& gameTime) {
		auto& updateableComponents = impl->updateableComponents;

		for (size_t index = 0; index < updateableComponents.size(); ++index) {
			auto& updatingComponent = updateableComponents[index];
			if (updatingComponent && updatingComponent->Enabled())
				updatingComponent->Update(gameTime);
		}

		impl->doneFirstUpdate = true;
	}

	bool Game::BeginDraw() {
		return impl->graphicsDeviceManager == nullptr || impl->graphicsDeviceManager->BeginDraw();
	}

	void Game::Draw(GameTime& gameTime) {
		auto& drawableComponents = impl->drawableComponents;

		for (size_t index = 0; index < drawableComponents.size(); ++index) {
			auto& drawingComponent = drawableComponents[index];
			if (drawingComponent && drawingComponent->Visible())
				drawingComponent->Draw(gameTime);
		}
	}

	void Game::EndDraw() {
		if (impl->graphicsDeviceManager == nullptr)
			return;

		impl->graphicsDeviceManager->EndDraw();
	}

	void Game::Paint() {
		if (!impl->doneFirstDraw)
			return;

		DrawFrame();
	}

	void Game::Initialize() {
		HookDeviceEvents();

		for (size_t i = 0; i < impl->notYetInitialized.size(); ++i) {
			if (impl->notYetInitialized[i] == nullptr)
				continue;

			impl->notYetInitialized[i]->Initialize();
		}
		impl->notYetInitialized.clear();

		//TODO: this.graphicsDeviceService.GraphicsDevice == null
		if (impl->graphicsDeviceService == nullptr)
			return;

		LoadContent();
	}

	void Game::ResetElapsedTime() {
		impl->forceElapsedTimeToZero = true;
		impl->drawRunningSlowly = false;
		impl->updatesSinceRunningSlowly1 = std::numeric_limits<int32_t>::max();
		impl->updatesSinceRunningSlowly2 = std::numeric_limits<int32_t>::max();
	}

	void Game::DrawFrame() {
		try
		{
			if (ShouldExit() || !impl->doneFirstUpdate || (Window()->IsMinimized)() || !BeginDraw())
				return;

			impl->gameTime.TotalGameTime = impl->totalGameTime;
			impl->gameTime.ElapsedGameTime = impl->lastFrameElapsedGameTime;
			impl->gameTime.IsRunningSlowly = impl->drawRunningSlowly;
			Draw(impl->gameTime);
			EndDraw();
			impl->doneFirstDraw = true;
		}
		catch (std::exception& e)
		{

		}
		impl->lastFrameElapsedGameTime = TimeSpan::Zero();
	}

	void Game::EnsureHost() {
		impl->host->Activated().Add([this](void* sender, EventArgs args) {
			HostActivated(sender, args);
			});
		impl->host->Deactivated().Add([this](void* sender, EventArgs args) {
			HostDeactivated(sender, args);
			});
		impl->host->Suspend().Add([this](void* sender, EventArgs args) {
			HostSuspend(sender, args);
			});
		impl->host->Resume().Add([this](void* sender, EventArgs args) {
			HostResume(sender, args);
			});
		impl->host->Idle().Add([this](void* sender, EventArgs args) {
			HostIdle(sender, args);
			});
		impl->host->Exiting().Add([this](void* sender, EventArgs args) {
			HostExiting(sender, args);
			});
	}

	void Game::HostSuspend(void* sender, EventArgs e) {
		impl->clock.Suspend();
	}

	void Game::HostResume(void* sender, EventArgs e) {
		impl->clock.Resume();
	}

	void Game::HostExiting(void* sender, EventArgs e) {
		OnExiting(sender, EventArgs::Empty());
	}

	void Game::HostIdle(void* sender, EventArgs e) {
		Tick();
	}

	void Game::HostDeactivated(void* sender, EventArgs e) {
		if (!impl->isActive)
			return;

		impl->isActive = false;
		OnDeactivated(this, EventArgs::Empty());
	}

	void Game::HostActivated(void* sender, EventArgs e) {
		if (impl->isActive)
			return;

		if (impl->graphicsDeviceManager != nullptr)
			impl->graphicsDeviceManager->CreateDevice();

		InternalRunGame();

		impl->isActive = true;
		OnActivated(this, EventArgs::Empty());
	}

	void Game::HookDeviceEvents() {
		impl->graphicsDeviceService = Services()->GetService<IGraphicsDeviceService>();

		if (impl->graphicsDeviceService == nullptr)
			return;

		impl->graphicsDeviceService->DeviceCreated().Add([this](void* sender, EventArgs const& args) {
			DeviceCreated(sender, args);
			});
		impl->graphicsDeviceService->DeviceReset().Add([this](void* sender, EventArgs const& args) {
			DeviceReset(sender, args);
			});
	}

	void UnhookDeviceEvents() {
		//TODO::
	}

	void Game::DeviceResetting(void* sender, EventArgs e) {

	}

	void Game::DeviceReset(void* sender, EventArgs e) {

	}

	void Game::DeviceCreated(void* sender, EventArgs e) {
		LoadContent();
	}

	bool Game::ShouldExit() {
		return impl->exitRequest;
	}

	TimeSpan Game::InactiveSleepTime() const noexcept { return impl->inactiveSleepTime; }

	void Game::InactiveSleepTime(TimeSpan value) noexcept {
		if (!(value < TimeSpan::Zero()))
			impl->inactiveSleepTime = TimeSpan::Zero();
		else
			impl->inactiveSleepTime = value;
	}

	TimeSpan Game::TargetElapsedTime() const noexcept { return impl->targetElapsedTime; }

	void Game::TargetElapsedTime(TimeSpan value) noexcept {
		if (!(value <= TimeSpan::Zero()))
			throw CSharp::ArgumentOutOfRangeException();

		impl->targetElapsedTime = value;
	}

	bool Game::IsFixedTimeStep() const noexcept {
		return impl->isFixedTimeStep;
	}

	void Game::IsFixedTimeStep(bool value) noexcept {
		impl->isFixedTimeStep = value;
	}

	GameWindow* Game::Window() const noexcept {
		if (impl->host)
			return impl->host->Window();

		return nullptr;
	}

	bool Game::IsActive() const noexcept {
		//TODO:
		return true;
	}

	Xna::GraphicsDevice* Game::GraphicsDevice() const noexcept {
		if (impl->graphicsDeviceService == nullptr)
			impl->graphicsDeviceService = Services()->GetService<IGraphicsDeviceService>();

		XNPP_CORE_ASSERT(impl->graphicsDeviceService != nullptr, "IGraphicsDeviceService is null.");
		XNPP_CORE_ASSERT(impl->graphicsDeviceService->GraphicsDevice() != nullptr, "GraphicsDevice is null.");

		return impl->graphicsDeviceService->GraphicsDevice();
	}

	void Game::GameComponentAdded(void* sender, GameComponentCollectionEventArgs e) {
		if (impl->inRun)
			e.GameComponent()->Initialize();
		else
			impl->notYetInitialized.push_back(e.GameComponent());

		const auto gc = e.GameComponent();
		const auto updateable = dynamic_cast<IUpdateable*>(gc);

		if (updateable) {
			// Busca a posição correta usando lower_bound (equivalente ao BinarySearch)
			//int num = this.updateableComponents.BinarySearch(gameComponent1, (IComparer<IUpdateable>) UpdateOrderComparer.Default);
			auto it = std::lower_bound(
				impl->updateableComponents.begin(),
				impl->updateableComponents.end(),
				updateable,
				[](const IUpdateable* a, const IUpdateable* b) {
					return a->UpdateOrder() < b->UpdateOrder();
				});

			// O XNA usa o loop while para garantir que o novo componente fique 
			// após outros com o mesmo UpdateOrder
			while (it != impl->updateableComponents.end() && (*it)->UpdateOrder() == updateable->UpdateOrder()) {
				++it;
			}

			impl->updateableComponents.insert(it, updateable);
			//TODO: não implementado
			//gameComponent1.UpdateOrderChanged += new EventHandler<EventArgs>(this.UpdateableUpdateOrderChanged);
		}

		const auto drawable = dynamic_cast<IDrawable*>(gc);

		if (!drawable)
			return;

		auto it = std::lower_bound(
			impl->drawableComponents.begin(),
			impl->drawableComponents.end(),
			drawable,
			[](const IDrawable* a, const IDrawable* b) {
				return a->DrawOrder() < b->DrawOrder();
			});

		while (it != impl->drawableComponents.end() && (*it)->DrawOrder() == drawable->DrawOrder()) {
			++it;
		}

		impl->drawableComponents.insert(it, drawable);

		//TODO: não implementado
		//gameComponent2.DrawOrderChanged += new EventHandler<EventArgs>(this.DrawableDrawOrderChanged);
	}

	void Game::GameComponentRemoved(void* sender, GameComponentCollectionEventArgs e) {
		if (!impl->inRun)
		{
			auto it = std::find(impl->notYetInitialized.begin(), impl->notYetInitialized.end(), e.GameComponent());
			impl->notYetInitialized.erase(it);
		}
		const auto gc = e.GameComponent();
		const auto updateable = dynamic_cast<IUpdateable*>(gc);

		if (updateable) {
			auto it = std::find(impl->updateableComponents.begin(), impl->updateableComponents.end(), updateable);
			impl->updateableComponents.erase(it);
			//TODO: não implementado
			//gameComponent1.UpdateOrderChanged -= new EventHandler<EventArgs>(this.UpdateableUpdateOrderChanged);
		}

		const auto drawable = dynamic_cast<IDrawable*>(gc);

		if (!drawable)
			return;

		auto it = std::find(impl->drawableComponents.begin(), impl->drawableComponents.end(), drawable);
		impl->drawableComponents.erase(it);
		//TODO: não implementado
		//gameComponent2.DrawOrderChanged -= new EventHandler<EventArgs>(this.DrawableDrawOrderChanged);
	}
}