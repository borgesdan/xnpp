#pragma once
#include <Xna/Framework/Game/Game.hpp>

namespace Xna {
	struct GameWindow::Impl {
		virtual ~Impl() = default;

		virtual intptr_t Handle() const = 0;
		virtual intptr_t DisplayHandle() const { return 0; }
		virtual void Title(std::string_view value) { m_title = value; }
		virtual const std::string& Title() const { return m_title; }
		virtual void AllowUserResizing(bool value) { m_allowUserResizing = value; }
		virtual bool AllowUserResizing() const { return m_allowUserResizing; }
		virtual void IsMouseVisible(bool value) { m_isMouseVisible = value; }
		virtual bool IsMouseVisible() const { return m_isMouseVisible; }
		virtual void IsMinimized(bool value) { m_isMinimized = value; }
		virtual bool IsMinimized() const { return m_isMinimized; }
		virtual Rectangle ClientBounds() const = 0;
		virtual DisplayOrientation CurrentOrientation() const = 0;
		virtual GameWindowStyle GetStyle() const = 0;
		virtual void UpdateSize(int32_t w, int32_t h) = 0;
		virtual	bool IsWayland() const { return false; }

		virtual void Update(int32_t clientWidth, int32_t clientHeight, bool fullScreen) {
			m_clientSizeChanged.Invoke(this, EventArgs::Empty());
		}
		virtual void Tick() {}
		virtual void Close() { m_deactivated.Invoke(this, EventArgs::Empty()); }
		virtual void Create() { m_activated.Invoke(this, EventArgs::Empty()); }

		bool m_allowUserResizing{ false };
		bool m_isMouseVisible{ false };
		bool m_isMinimized{ false };
		std::string m_title{ "Super Xn++" };

		Event<EventArgs> m_clientSizeChanged;
		Event<EventArgs> m_orientationChanged;
		Event<EventArgs> m_activated;
		Event<EventArgs> m_deactivated;
		Event<EventArgs> m_paint;
		Event<EventArgs> m_suspend;
		Event<EventArgs> m_resume;
	};
}

namespace Xna {
	struct GameHost::Impl {
		virtual ~Impl() = default;

		virtual void Tick() = 0;
		virtual void Exit() { m_exitRequested = true; }
		void StartGameLoop() {}

		virtual void RunOneFrame() {
			m_window.Tick();
			m_idle.Invoke(this, EventArgs::Empty());
		}

		virtual void Run() {
			XNPP_CORE_ASSERT(!m_doneRun, "The GameHost::Run function has already been called previously.");
			XNPP_ENGINE_INFO("Running Host.");

			m_window.Activated().Add([this](void* sender, EventArgs args) {
				m_activated.Invoke(this, EventArgs::Empty());
				});

			m_window.Deactivated().Add([this](void* sender, EventArgs args) {
				m_deactivated.Invoke(this, EventArgs::Empty());
				});

			m_window.Create();

			Tick();

			m_doneRun = true;

			m_exiting.Invoke(this, EventArgs::Empty());
		}

		GameWindow m_window{};

		Event<EventArgs> m_suspend; //Nunca é chamado
		Event<EventArgs> m_resume; //Nunca é chamado
		Event<EventArgs> m_activated;
		Event<EventArgs> m_deactivated;
		Event<EventArgs> m_idle;
		Event<EventArgs> m_exiting;
		bool m_exitRequested{ false };
		bool m_doneRun{ false };
	};
}