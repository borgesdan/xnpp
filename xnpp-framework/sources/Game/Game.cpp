#include "SdlGame.hpp"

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